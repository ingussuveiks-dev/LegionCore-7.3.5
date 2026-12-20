#include "hellfire_citadel.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Group.h"
#include "HellfireAssault.h"
#include "HellfireChaosTomes.h"
#include "HellfireCitadelAttunements.h"
#include "HellfireHighCouncil.h"
#include "HellfireSocrethar.h"
#include "MotionMaster.h"
#include "LootMgr.h"
#include "Random.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include <utility>

namespace
{
bool IsAssaultParticipant(InstanceScript const& script, Player& player)
{
    if (player.IsSpectator() || player.isGameMaster() || !player.CanContact())
        return false;
    if (auto const group = script.GetGuidData(HellfireAssault::PullGroup); group)
        return player.GetGroup() && player.GetGroup()->GetGUID() == group;
    return player.GetGUID() == script.GetGuidData(HellfireAssault::PullPlayer);
}

class HellfireAssaultCannonAI : public SmartAI
{
public:
    explicit HellfireAssaultCannonAI(Creature* creature) : SmartAI(creature) { }

    void InitializeAI() override
    {
        me->SetPowerType(POWER_ENERGY);
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
        SmartAI::InitializeAI();
    }

    void Reset() override
    {
        SmartAI::Reset();
        me->SetPower(POWER_ENERGY, 0);
        _supplier.Clear();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        using namespace HellfireAssault;
        auto* player = who ? who->ToPlayer() : nullptr;
        auto const* script = me->GetInstanceScript();
        if (player && player->IsAlive() && player->HasAura(Munitions) && script &&
            script->GetBossState(DATA_HELLFIRE_ASSAULT) == IN_PROGRESS && IsAssaultParticipant(*script, *player) &&
            me->GetPower(POWER_ENERGY) < 10 && me->IsWithinDistInMap(player, 30.f) && me->IsWithinLOSInMap(player))
        {
            ObjectGuid const previous = std::exchange(_supplier, player->GetGUID());
            GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, player, 4, 4);
            if (player->HasAura(Munitions))
                _supplier = previous;
        }
        SmartAI::MoveInLineOfSight(who);
    }

    Player* GetSupplier() const
    {
        auto* player = ObjectAccessor::GetPlayer(*me, _supplier);
        auto const* script = me->GetInstanceScript();
        return player && player->GetMap() == me->GetMap() && script && IsAssaultParticipant(*script, *player) ? player : nullptr;
    }

private:
    ObjectGuid _supplier;
};

struct npc_hfc_assault_cannon : public CreatureScript
{
    npc_hfc_assault_cannon() : CreatureScript("npc_hfc_assault_cannon") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == HellfireAssault::MapId &&
            HellfireAssault::IsCannon(creature->GetEntry(), creature->GetDBTableGUIDLow()))
            return new HellfireAssaultCannonAI(creature);
        return new SmartAI(creature);
    }
};

class HellfireAssaultGateAI : public SmartAI
{
public:
    explicit HellfireAssaultGateAI(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        _lethalCannon.Clear();
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        using namespace HellfireAssault;
        auto const* script = me->GetInstanceScript();
        auto* cannon = attacker ? attacker->ToCreature() : nullptr;
        if (!script || script->GetBossState(DATA_HELLFIRE_ASSAULT) != IN_PROGRESS || !cannon ||
            !IsCannon(cannon->GetEntry(), cannon->GetDBTableGUIDLow()) || type != SPELL_DIRECT_DAMAGE)
        {
            damage = 0;
            return;
        }
        auto const* ai = dynamic_cast<HellfireAssaultCannonAI const*>(cannon->AI());
        auto* supplier = ai ? ai->GetSupplier() : nullptr;
        if (!supplier)
        {
            damage = 0;
            return;
        }
        SmartAI::DamageTaken(attacker, damage, type);
        if (damage)
        {
            me->SetLootRecipient(supplier);
            me->LowerPlayerDamageReq(damage);
            if (damage >= me->GetHealth())
                _lethalCannon = cannon->GetGUID();
        }
    }

    void JustDied(Unit* killer) override
    {
        if (!killer || killer->GetGUID() != _lethalCannon)
            return;
        if (auto* script = me->GetInstanceScript())
        {
            script->SetGuidData(HellfireAssault::GateVictory, me->GetGUID());
            if (script->GetBossState(DATA_HELLFIRE_ASSAULT) == DONE)
                SmartAI::JustDied(killer);
        }
    }

private:
    ObjectGuid _lethalCannon;
};

struct npc_hfc_assault_gate : public CreatureScript
{
    npc_hfc_assault_gate() : CreatureScript("npc_hfc_assault_gate") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == HellfireAssault::MapId &&
            creature->GetDBTableGUIDLow() == HellfireAssault::GateSpawn)
            return new HellfireAssaultGateAI(creature);
        return new SmartAI(creature);
    }
};

bool IsSocretharParticipant(InstanceScript const& script, Player& player)
{
    using namespace HellfireSocrethar;
    if (player.IsSpectator() || player.isGameMaster() || !player.CanContact())
        return false;
    if (auto const group = script.GetGuidData(PullGroup); group)
        return player.GetGroup() && player.GetGroup()->GetGUID() == group;
    return player.GetGUID() == script.GetGuidData(PullPlayer);
}

class HellfireSocretharConstructAI : public SmartAI
{
public:
    explicit HellfireSocretharConstructAI(Creature* creature) : SmartAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        using namespace HellfireSocrethar;
        auto* script = me->GetInstanceScript();
        if (!script)
            return;

        if (script->GetData(HellfireSocrethar::PhaseData) != Bound)
        {
            SmartAI::DamageTaken(attacker, damage, type);
            return;
        }

        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (player && script->GetBossState(DATA_SOCRETHAR_ETERNAL) == NOT_STARTED && player->CanContact() &&
            !player->IsSpectator() && !player->isGameMaster())
            me->SetInCombatWith(attacker);
        if (!player || !IsSocretharParticipant(*script, *player))
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth())
        {
            damage = 0;
            script->SetGuidData(ConstructDepleted, me->GetGUID());
            return;
        }
        SmartAI::DamageTaken(attacker, damage, type);
    }

    void UpdateAI(uint32 diff) override
    {
        auto const* script = me->GetInstanceScript();
        if (!script || script->GetData(HellfireSocrethar::PhaseData) == HellfireSocrethar::Bound)
            SmartAI::UpdateAI(diff);
    }
};

struct npc_hfc_socrethar_construct : public CreatureScript
{
    npc_hfc_socrethar_construct() : CreatureScript("npc_hfc_socrethar_construct") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == HellfireSocrethar::MapId &&
            creature->GetDBTableGUIDLow() == HellfireSocrethar::ConstructSpawn)
            return new HellfireSocretharConstructAI(creature);
        return new SmartAI(creature);
    }
};

struct npc_hfc_socrethar_soul : public CreatureScript
{
    npc_hfc_socrethar_soul() : CreatureScript("npc_hfc_socrethar_soul") { }

    struct SoulAI : ScriptedAI
    {
        explicit SoulAI(Creature* creature) : ScriptedAI(creature) { }

        void EnterCombat(Unit*) override
        {
            spells.Reset();
            spells.ScheduleEvent(HellfireSocrethar::ExertDominance, 5000);
            spells.ScheduleEvent(HellfireSocrethar::Apocalypse, 50000);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
        {
            using namespace HellfireSocrethar;
            auto const* script = me->GetInstanceScript();
            auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!script || script->GetData(HellfireSocrethar::PhaseData) != Exposed || script->GetGuidData(SoulActor) != me->GetGUID() ||
                me->HasAura(FelBarrier) || !player || !IsSocretharParticipant(*script, *player))
                damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;
            using namespace HellfireSocrethar;
            spells.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
            switch (spells.ExecuteEvent())
            {
                case ExertDominance:
                    if (auto const* script = me->GetInstanceScript())
                        if (auto* construct = me->GetMap()->GetCreature(script->GetGuidData(ConstructActor)); construct && construct->IsAlive())
                            DoCast(construct, ExertDominance);
                    spells.ScheduleEvent(ExertDominance, 5000);
                    break;
                case Apocalypse:
                    DoCast(me, Apocalypse);
                    spells.ScheduleEvent(Apocalypse, 50000);
                    break;
                default:
                    break;
            }
        }

        EventMap spells;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == HellfireSocrethar::MapId && creature->ToTempSummon())
            return new SoulAI(creature);
        return new ScriptedAI(creature);
    }
};

class spell_hfc_socrethar_incomplete_binding : public SpellScript
{
    PrepareSpellScript(spell_hfc_socrethar_incomplete_binding);

    SpellCastResult CheckCast()
    {
        using namespace HellfireSocrethar;
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetExplTargetUnit();
        auto* construct = target ? target->ToCreature() : nullptr;
        auto const* script = construct ? construct->GetInstanceScript() : nullptr;
        if (!player || !player->IsAlive() || player->HasPendingTeleport() || player->GetVehicle() || !construct || !construct->IsAlive() ||
            construct->GetEntry() != Construct || construct->GetDBTableGUIDLow() != ConstructSpawn ||
            construct->GetMapId() != MapId || !script || script->GetData(HellfireSocrethar::PhaseData) != Exposed ||
            script->GetGuidData(ConstructActor) != construct->GetGUID() || !IsSocretharParticipant(*script, *player) ||
            !construct->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) || !player->InSamePhase(construct) ||
            !player->IsWithinDistInMap(construct, INTERACTION_DISTANCE) ||
            !player->IsWithinLOS(construct->GetPositionX(), construct->GetPositionY(), construct->GetPositionZ()))
            return SPELL_FAILED_BAD_TARGETS;
        auto* vehicle = construct->GetVehicleKit();
        return vehicle && vehicle->HasEmptySeat(0) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hfc_socrethar_incomplete_binding::CheckCast);
    }
};

class spell_hfc_socrethar_owned_soul : public SpellScript
{
    PrepareSpellScript(spell_hfc_socrethar_owned_soul);

    void SelectSoul(WorldObject*& target)
    {
        using namespace HellfireSocrethar;
        auto* caster = GetCaster()->ToCreature();
        auto const* script = caster ? caster->GetInstanceScript() : nullptr;
        if (!caster || caster->GetMapId() != MapId || !script || script->GetData(HellfireSocrethar::PhaseData) != Exposed)
        {
            target = nullptr;
            return;
        }

        auto const construct = script->GetGuidData(ConstructActor);
        auto const* summon = caster->ToTempSummon();
        bool const authorized = GetSpellInfo()->Id == EjectSoul
            ? caster->GetGUID() == construct
            : caster->GetEntry() == Dominator && summon && summon->GetSummonerGUID() == construct;
        target = authorized ? caster->GetMap()->GetCreature(script->GetGuidData(SoulActor)) : nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_hfc_socrethar_owned_soul::SelectSoul,
            EFFECT_ALL, TARGET_UNIT_NEARBY_ENTRY);
    }
};

struct npc_hfc_socrethar_reinforcement : public CreatureScript
{
    npc_hfc_socrethar_reinforcement() : CreatureScript("npc_hfc_socrethar_reinforcement") { }

    struct ReinforcementAI : ScriptedAI
    {
        explicit ReinforcementAI(Creature* creature) : ScriptedAI(creature) { }

        void EnterCombat(Unit* target) override
        {
            using namespace HellfireSocrethar;
            switch (me->GetEntry())
            {
                case Dominator:
                    DoCast(me, FelBarrier, true);
                    events.ScheduleEvent(GiftOfTheManari, 5000);
                    break;
                case Shadowcaller:
                    events.ScheduleEvent(ShadowBoltVolley, 2000);
                    events.ScheduleEvent(ShadowWordAgony, 5000);
                    break;
                case HauntingSoul:
                    fixation = target->GetGUID();
                    DoCast(target, GhastlyFixation, true);
                    break;
                case Soulstalker:
                    fixation = target->GetGUID();
                    DoCast(target, EternalHunger, true);
                    break;
                default:
                    break;
            }
        }

        void JustDied(Unit*) override
        {
            using namespace HellfireSocrethar;
            if (me->GetEntry() != Dominator)
                return;
            if (auto const* script = me->GetInstanceScript())
                if (auto* soul = me->GetMap()->GetCreature(script->GetGuidData(SoulActor)))
                    soul->RemoveAurasDueToSpell(FelBarrier, me->GetGUID());
        }

        void UpdateAI(uint32 diff) override
        {
            using namespace HellfireSocrethar;
            if (!UpdateVictim())
                return;
            if (me->GetEntry() == HauntingSoul)
            {
                auto* target = ObjectAccessor::GetUnit(*me, fixation);
                if (!target || !target->IsAlive())
                {
                    target = me->getVictim();
                    if (!target)
                        return;
                    fixation = target->GetGUID();
                    DoCast(target, GhastlyFixation, true);
                    me->GetMotionMaster()->MoveChase(target);
                }
                if (me->IsWithinMeleeRange(target))
                {
                    DoCast(target, VirulentHaunt, true);
                    me->DespawnOrUnsummon(100);
                }
                return;
            }

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (me->GetEntry() == Soulstalker && !regenerated && me->HealthBelowPct(50))
            {
                regenerated = true;
                DoCast(me, SoulRegeneration);
                return;
            }
            switch (auto const spell = events.ExecuteEvent())
            {
                case GiftOfTheManari:
                case ShadowWordAgony:
                case ShadowBoltVolley:
                    if (auto* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.f, true))
                        DoCast(target, spell);
                    if (spell != GiftOfTheManari)
                        events.ScheduleEvent(spell, spell == ShadowBoltVolley ? 4500 : 10000);
                    break;
                default:
                    break;
            }
            DoMeleeAttackIfReady();
        }

        EventMap events;
        ObjectGuid fixation;
        bool regenerated = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        auto const* summon = creature->ToTempSummon();
        auto const* script = creature->GetInstanceScript();
        if (creature->GetMapId() == HellfireSocrethar::MapId && summon && script &&
            summon->GetSummonerGUID() == script->GetGuidData(HellfireSocrethar::ConstructActor))
            return new ReinforcementAI(creature);
        return new ScriptedAI(creature);
    }
};

using namespace HellfireCitadelAttunements;

struct CitadelShortcut
{
    uint32 Portal, Flight, Path, ArrivalSpell;
    uint64 Spawn;
    Position LaunchEnd;
    bool Fel;
};

Position const EntryPoint{3973.25f, -756.733f, 35.1607f, 1.81813f};
CitadelShortcut const Shortcuts[] = {
    {96234, 189647, 457700, 186909, 19616952, {3960.0443f, -710.5609f, 56.f}, false},
    {96233, 189665, 457730, 186911, 19616953, {3962.9530f, -709.8265f, 56.f}, true},
};

bool IsEntrancePortal(Creature const& actor, CitadelShortcut const& route)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == route.Portal && actor.GetDBTableGUIDLow() == route.Spawn;
}

bool HasConduit(Player const& player, RaidDifficulty const& mode, bool fel)
{
    return std::any_of(&mode, Difficulties.data() + Difficulties.size(), [&](RaidDifficulty const& quest)
    {
        return player.GetQuestRewardStatus(fel ? quest.FelQuest : quest.SoulQuest);
    });
}

bool CanSeeShortcut(Player const& player, CitadelShortcut const& route)
{
    if (!player.IsInWorld() || player.GetMapId() != MapId || player.IsSpectator() || !player.GetInstanceScript())
        return false;
    auto const* mode = ForDifficulty(player.GetMap()->GetDifficultyID());
    if (!mode)
        return false;
    if (HasConduit(player, *mode, route.Fel))
        return true;
    if (!player.GetGroup())
        return false;
    for (auto const& reference : player.GetMap()->GetPlayers())
        if (auto* member = reference.getSource(); member && member != &player && member->IsInWorld() &&
            member->GetMap() == player.GetMap() && !member->IsSpectator() && member->GetGroup() == player.GetGroup() &&
            HasConduit(*member, *mode, route.Fel))
            return true;
    return false;
}

bool AtEntranceFlight(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.GetExactDist2d(&EntryPoint) < 70.f;
}

bool HasFlightAura(Player const& player)
{
    return player.HasAura(Shortcuts[0].Flight) || player.HasAura(Shortcuts[1].Flight);
}

struct npc_hfc_attunement_portal final : ScriptedAI
{
    explicit npc_hfc_attunement_portal(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto* player = seer ? seer->ToPlayer() : nullptr;
        auto const& route = Shortcuts[me->GetEntry() == Shortcuts[1].Portal ? 1 : 0];
        return IsEntrancePortal(*me, route) && player && CanSeeShortcut(*player, route);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_refresh > diff)
            _refresh -= diff;
        else
        {
            _refresh = IN_MILLISECONDS;
            me->UpdateObjectVisibility();
        }
    }

private:
    uint32 _refresh = IN_MILLISECONDS;
};

class spell_hfc_attunement_flight final : public SpellScript
{
    PrepareSpellScript(spell_hfc_attunement_flight);

    SpellCastResult CheckEntrance()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const& route = Shortcuts[GetSpellInfo()->Id == Shortcuts[1].Flight ? 1 : 0];
        if (!player || !AtEntranceFlight(*player) || !player->IsAlive() || player->isInCombat() || player->IsMounted() ||
            player->HasPendingTeleport() || player->GetTransport() || player->GetVehicle() || player->IsFlying() ||
            player->IsFalling() || player->isInFlight() || HasFlightAura(*player) || !CanSeeShortcut(*player, route))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto* portal = player->GetMap()->GetCreature(GetOriginalTargetGUID());
        if (!portal || !IsEntrancePortal(*portal, route) || !portal->IsAlive() ||
            !player->IsWithinDistInMap(portal, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(portal))
            return SPELL_FAILED_BAD_TARGETS;
        auto const* path = sWaypointMgr->GetPathScript(route.Path);
        auto const* arrival = sSpellMgr->GetSpellTargetPosition(route.ArrivalSpell);
        if (!path || path->empty() || !arrival || arrival->target_mapId != MapId)
        {
            TC_LOG_ERROR("quest", "Hellfire Citadel entrance portal %u is missing its movement path or arrival", route.Portal);
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        }
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hfc_attunement_flight::CheckEntrance);
    }
};

class spell_hfc_attunement_flight_timeout final : public AuraScript
{
    PrepareAuraScript(spell_hfc_attunement_flight_timeout);

    void BoundFlight(AuraEffect const*, AuraEffectHandleModes)
    {
        GetAura()->SetMaxDuration(12 * IN_MILLISECONDS);
        GetAura()->SetDuration(12 * IN_MILLISECONDS);
    }

    void RestoreMovement(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* player = GetTarget()->ToPlayer();
        if (!player || !AtEntranceFlight(*player) ||
            player->GetMotionMaster()->GetCurrentMovementGeneratorType() != WAYPOINT_MOTION_TYPE)
            return;
        player->StopMoving();
        player->GetMotionMaster()->Initialize();
        if (player->IsAlive() && !player->HasPendingTeleport())
            player->NearTeleportTo(EntryPoint);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hfc_attunement_flight_timeout::BoundFlight, EFFECT_1, SPELL_AURA_FLY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hfc_attunement_flight_timeout::RestoreMovement, EFFECT_1, SPELL_AURA_FLY, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_hfc_attunement_arrival final : public PlayerScript
{
public:
    player_hfc_attunement_arrival() : PlayerScript("player_hfc_attunement_arrival") { }

    void OnMovementInform(Player* player, uint32 type, uint32 id) override
    {
        if (type != WAYPOINT_MOTION_TYPE || !AtEntranceFlight(*player))
            return;
        for (auto const& route : Shortcuts)
        {
            if (id != route.Path || !player->HasAura(route.Flight))
                continue;
            player->RemoveAurasDueToSpell(route.Flight);
            if (!player->IsAlive() || player->HasPendingTeleport())
                return;
            if (player->GetExactDist(&route.LaunchEnd) < 3.f &&
                player->CastSpell(player, route.ArrivalSpell, true) == SPELL_CAST_OK)
                return;
            TC_LOG_WARN("quest", "Hellfire Citadel entrance path %u ended without a valid transfer", id);
            player->NearTeleportTo(EntryPoint);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!AtEntranceFlight(*player) || !HasFlightAura(*player))
            return;
        player->GetMotionMaster()->Initialize();
        for (auto const& route : Shortcuts)
            player->RemoveAurasDueToSpell(route.Flight);
        if (!player->IsAlive() || player->HasPendingTeleport())
            return;
        player->GetTeleportDest().WorldRelocate(MapId, EntryPoint.GetPositionX(), EntryPoint.GetPositionY(),
            EntryPoint.GetPositionZ(), EntryPoint.GetOrientation());
        player->SetSemaphoreTeleportFar(true);
        player->SetSemaphoreTeleportNear(false);
    }
};
}

class instance_hellfire_citadel : public InstanceMapScript
{
public:
    instance_hellfire_citadel() : InstanceMapScript("instance_hellfire_citadel", 1448) {}

    struct instance_hellfire_citadel_InstanceMapScript : public InstanceScript
    {
        instance_hellfire_citadel_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        WorldLocation loc_res_pla;
        struct CouncilMember
        {
            ObjectGuid Guid;
            bool Defeated = false;
        };
        std::array<CouncilMember, HellfireHighCouncil::Members.size()> Council;
        ObjectGuid CouncilVictorySource;
        uint32 CouncilEvadeDelay = 0;
        ObjectGuid AssaultRecipient;
        ObjectGuid AssaultChest;
        ObjectGuid AssaultDoor;
        ObjectGuid AssaultGate;
        ObjectGuid AssaultCommander;
        ObjectGuid AssaultPuller;
        ObjectGuid AssaultGroup;
        std::array<ObjectGuid, 2> AssaultCannons;
        GuidSet AssaultLooters;
        GuidSet AssaultTomeWinners;
        uint32 AssaultEmptyTime = 0;
        HellfireSocrethar::Phase SocretharPhase = HellfireSocrethar::Bound;
        ObjectGuid SocretharConstruct;
        ObjectGuid SocretharSoul;
        ObjectGuid SocretharPuller;
        ObjectGuid SocretharGroup;
        ObjectGuid SocretharChest;
        ObjectGuid SocretharRecipient;
        GuidSet SocretharLooters;
        GuidSet SocretharTomeWinners;
        GuidSet SocretharReinforcements;
        EventMap SocretharEvents;
        float SocretharSoulHealth = 100.f;
        uint32 SocretharEmptyTime = 0;
        uint8 SocretharFailedExposures = 0;
        uint8 SocretharPortalSet = 0;
        bool SocretharRestartPending = false;

        auto FindCouncilMember(ObjectGuid const& guid)
        {
            return std::find_if(Council.begin(), Council.end(), [&guid](CouncilMember const& member) { return member.Guid == guid; });
        }

        bool HasCouncilVictory() const
        {
            auto const* encounter = sDungeonEncounterStore.LookupEntry(HellfireHighCouncil::Encounter);
            return encounter && (GetCompletedEncounterMask() & (1u << encounter->Bit));
        }

        bool CouncilMemberWasDefeated(CouncilMember const& member) const
        {
            if (!member.Defeated)
                return false;
            auto const* creature = instance->GetCreature(member.Guid);
            return !creature || !creature->IsAlive();
        }

        bool HasAssaultVictory() const
        {
            auto const* encounter = sDungeonEncounterStore.LookupEntry(HellfireAssault::Encounter);
            return encounter && (GetCompletedEncounterMask() & (1u << encounter->Bit));
        }

        bool HasSocretharVictory() const
        {
            auto const* encounter = sDungeonEncounterStore.LookupEntry(HellfireSocrethar::Encounter);
            return encounter && (GetCompletedEncounterMask() & (1u << encounter->Bit));
        }

        Player* FindSocretharParticipant(Creature const& construct)
        {
            for (auto const& reference : instance->GetPlayers())
                if (auto* player = reference.getSource(); player && player->IsAlive() &&
                    IsSocretharParticipant(*this, *player) && player->InSamePhase(&construct) &&
                    player->IsWithinDistInMap(&construct, 100.f) &&
                    player->IsWithinDist2d(construct.GetHomePosition().GetPositionX(), construct.GetHomePosition().GetPositionY(), 100.f))
                    return player;
            return nullptr;
        }

        void ClearSocretharReinforcements()
        {
            GuidSet summons;
            summons.swap(SocretharReinforcements);
            for (auto const& guid : summons)
                if (auto* creature = instance->GetCreature(guid))
                    creature->DespawnOrUnsummon(100);
            SocretharEvents.Reset();
        }

        void SummonSocretharWave(Creature& construct, uint32 entry, Player& fallback)
        {
            using namespace HellfireSocrethar;
            // The central room and its two entrances delimit the reconstructed portal positions.
            Position pos;
            switch (entry)
            {
                case Dominator: pos.Relocate(SocretharPortalSet % 2 ? 3754.f : 3834.f, 2322.f, 191.f); break;
                case HauntingSoul: pos.Relocate(3797.f, SocretharPortalSet % 2 ? 2374.f : 2270.f, 193.f); break;
                case Shadowcaller: pos.Relocate(3797.f, SocretharPortalSet % 2 ? 2270.f : 2374.f, 193.f); break;
                default: return;
            }
            if (entry == Dominator)
                if (auto* soul = instance->GetCreature(SocretharSoul))
                    soul->CastSpell(soul, DominatorWarning, true);

            std::vector<Player*> targets;
            if (entry == HauntingSoul)
                for (auto const& reference : instance->GetPlayers())
                    if (auto* player = reference.getSource(); player && player->IsAlive() &&
                        IsSocretharParticipant(*this, *player) && player->IsWithinDistInMap(&construct, 100.f))
                        targets.push_back(player);

            int const count = entry == HauntingSoul ? 6 : 1;
            for (int i = 0; i < count; ++i)
            {
                auto spawn = pos;
                spawn.m_positionX += (i - count / 2) * 2.f;
                construct.UpdateGroundPositionZ(spawn.m_positionX, spawn.m_positionY, spawn.m_positionZ);
                auto* add = construct.SummonCreature(entry, spawn, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000);
                if (!add)
                {
                    TC_LOG_ERROR("scripts", "Socrethar could not summon reinforcement %u in instance %u", entry, instance->GetInstanceId());
                    continue;
                }
                auto* target = targets.empty() ? &fallback : targets[urand(0, uint32(targets.size() - 1))];
                add->AI()->AttackStart(target);
            }
        }

        void ScheduleSocretharBound()
        {
            using namespace HellfireSocrethar;
            SocretharEvents.Reset();
            if (instance->GetDifficultyID() == DIFFICULTY_MYTHIC_RAID)
            {
                SocretharEvents.ScheduleEvent(ApocalypticFelburst, 12000);
                SocretharEvents.ScheduleEvent(SummonSoulstalker, 30000);
            }
        }

        void ExposeSocrethar(Creature& construct)
        {
            using namespace HellfireSocrethar;
            auto* player = FindSocretharParticipant(construct);
            if (!player || SocretharFailedExposures >= 3)
                return;

            Position const position = construct.GetNearPosition(5.f, 0.f);
            auto* soul = construct.GetVehicleKit() ? construct.SummonCreature(Soul, position, TEMPSUMMON_MANUAL_DESPAWN) : nullptr;
            if (!soul)
            {
                ++SocretharFailedExposures;
                TC_LOG_ERROR("scripts", "Socrethar failed to eject the soul in instance %u, attempt %u of 3",
                    instance->GetInstanceId(), unsigned(SocretharFailedExposures));
                return;
            }

            SocretharFailedExposures = 0;
            SocretharSoul = soul->GetGUID();
            SocretharPhase = Exposed;
            SocretharPortalSet = urand(0, 1);
            SocretharEvents.Reset();
            SocretharEvents.ScheduleEvent(Dominator, 12000);
            SocretharEvents.ScheduleEvent(HauntingSoul, 30000);
            SocretharEvents.ScheduleEvent(Shadowcaller, 45000);
            SocretharEvents.ScheduleEvent(RotatePortals, 140000);
            soul->SetHealth(std::max<uint64>(1, CalculatePct(soul->GetMaxHealth(), SocretharSoulHealth)));
            soul->setRegeneratingHealth(false);
            construct.InterruptNonMeleeSpells(true);
            construct.CombatStop(true);
            construct.DeleteThreatList();
            construct.SetReactState(REACT_PASSIVE);
            construct.setFaction(player->getFaction());
            construct.SetFullHealth();
            construct.setRegeneratingHealth(false);
            construct.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
            construct.SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            construct.CastSpell(soul, EjectSoul, true);
            player->CastSpell(player, EjectionConversation, true);
            soul->AI()->AttackStart(player);
            SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, &construct);
            SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, soul);
        }

        void ReturnToSocretharConstruct(Creature& construct)
        {
            if (auto* soul = instance->GetCreature(SocretharSoul))
            {
                SocretharSoulHealth = soul->GetHealthPct();
                SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, soul);
                soul->DespawnOrUnsummon();
            }
            SocretharSoul.Clear();
            SocretharPhase = HellfireSocrethar::Returning;
            ClearSocretharReinforcements();
            construct.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            SocretharRestartPending = true;
        }

        void FinishSocrethar(Creature& soul, Unit* killer)
        {
            using namespace HellfireSocrethar;
            auto* recipient = soul.GetLootRecipient();
            if (SocretharPhase != Exposed || HasSocretharVictory() || soul.IsAlive() || !recipient ||
                !IsSocretharParticipant(*this, *recipient))
                return;

            CreditScriptedEncounter(Construct, &soul, killer);
            if (!HasSocretharVictory())
                return;

            SocretharPhase = Defeated;
            SocretharRecipient = recipient->GetGUID();
            ClearSocretharReinforcements();
            RecordTrophiesLoot(soul, Construct, SocretharLooters, SocretharTomeWinners);
            SetBossState(DATA_SOCRETHAR_ETERNAL, DONE);
            if (auto* construct = instance->GetCreature(SocretharConstruct))
            {
                if (auto* vehicle = construct->GetVehicleKit())
                    vehicle->RemoveAllPassengers();
                construct->DespawnOrUnsummon(100);
            }
            SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, &soul);
            SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, &soul);
            if (instance->GetDifficultyID() != DIFFICULTY_LFR_RAID)
                instance->PermBindAllPlayers(recipient);
            for (auto const& reference : instance->GetPlayers())
                if (auto* player = reference.getSource(); player && SocretharLooters.count(player->GetGUID()))
                    soul.CastSpell(player, BonusRoll, true);
            if (!soul.SummonGameObject(Trophies, 3796.46f, 2402.76f, 189.427f, 0.f, 0.f, 0.f, 0.f, 1.f, 7 * DAY,
                ObjectGuid::Empty, nullptr, false))
                TC_LOG_ERROR("scripts", "Socrethar defeated in instance %u but his trophies could not be published", instance->GetInstanceId());
        }

        void UpdateSocrethar(uint32 diff)
        {
            using namespace HellfireSocrethar;
            if (GetBossState(DATA_SOCRETHAR_ETERNAL) != IN_PROGRESS)
                return;
            auto* construct = instance->GetCreature(SocretharConstruct);
            auto* player = construct ? FindSocretharParticipant(*construct) : nullptr;
            auto* soul = SocretharPhase == Exposed ? instance->GetCreature(SocretharSoul) : nullptr;
            if (!player || SocretharFailedExposures >= 3 || (SocretharPhase == Exposed && !soul))
            {
                SocretharEmptyTime += diff;
                if (SocretharEmptyTime < 6000)
                    return;
                if (player && SocretharPhase == Exposed && !soul)
                    TC_LOG_ERROR("scripts", "Socrethar lost the active soul in instance %u", instance->GetInstanceId());
                if (soul)
                {
                    SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, soul);
                    soul->DespawnOrUnsummon();
                }
                SocretharSoul.Clear();
                SocretharPuller.Clear();
                SocretharGroup.Clear();
                SocretharSoulHealth = 100.f;
                SocretharEmptyTime = 0;
                SocretharFailedExposures = 0;
                SocretharRestartPending = false;
                SocretharPhase = Bound;
                ClearSocretharReinforcements();
                SetBossState(DATA_SOCRETHAR_ETERNAL, NOT_STARTED);
                if (construct)
                {
                    if (auto* vehicle = construct->GetVehicleKit())
                        vehicle->RemoveAllPassengers();
                    construct->setFaction(construct->GetCreatureTemplate()->faction);
                    construct->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    construct->Respawn(true, 1);
                    SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, construct);
                    SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, construct);
                }
                return;
            }
            SocretharEmptyTime = 0;
            if (SocretharPhase == Returning && SocretharRestartPending)
            {
                SocretharRestartPending = false;
                if (auto* vehicle = construct->GetVehicleKit())
                    vehicle->RemoveAllPassengers();
                construct->Respawn(true, 1);
                return;
            }
            if (SocretharPhase == Returning && construct->IsAlive())
            {
                SocretharPhase = Bound;
                construct->setFaction(construct->GetCreatureTemplate()->faction);
                construct->SetReactState(REACT_AGGRESSIVE);
                construct->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                construct->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                construct->AI()->AttackStart(player);
                SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, construct);
                ScheduleSocretharBound();
                return;
            }
            if (SocretharPhase == Exposed && !construct->GetCharmerGUID())
                construct->setFaction(player->getFaction());

            SocretharEvents.Update(diff);
            while (auto const event = SocretharEvents.ExecuteEvent())
            {
                switch (event)
                {
                    case ApocalypticFelburst:
                        construct->CastSpell(player, ApocalypticFelburst, false);
                        SocretharEvents.ScheduleEvent(event, 22000);
                        break;
                    case SummonSoulstalker:
                        if (construct->CastSpell(player->GetPosition(), SummonSoulstalker, true) != SPELL_CAST_OK)
                            TC_LOG_ERROR("scripts", "Socrethar could not cast the native Soulstalker summon in instance %u", instance->GetInstanceId());
                        SocretharEvents.ScheduleEvent(event, 45000);
                        break;
                    case Dominator:
                    case Shadowcaller:
                    case HauntingSoul:
                        SummonSocretharWave(*construct, event, *player);
                        if (event == Dominator && instance->GetDifficultyID() == DIFFICULTY_MYTHIC_RAID)
                            break;
                        SocretharEvents.ScheduleEvent(event, event == Dominator ? 60000 : event == HauntingSoul ? 30000 : 18000);
                        break;
                    case RotatePortals:
                        ++SocretharPortalSet;
                        SocretharEvents.RescheduleEvent(Dominator, 12000);
                        SocretharEvents.RescheduleEvent(HauntingSoul, 30000);
                        SocretharEvents.RescheduleEvent(Shadowcaller, 45000);
                        SocretharEvents.ScheduleEvent(event, 140000);
                        break;
                    default:
                        break;
                }
            }
        }

        void RecordTrophiesLoot(Creature const& defeated, uint32 receiptEntry, GuidSet& looters, GuidSet& tomeWinners)
        {
            std::array const raidModes{DIFFICULTY_NORMAL_RAID, DIFFICULTY_HEROIC_RAID, DIFFICULTY_MYTHIC_RAID, DIFFICULTY_LFR_RAID};
            auto const mode = instance->GetDifficultyID();
            if (instance->GetLootDifficulty() != mode || std::find(raidModes.begin(), raidModes.end(), mode) == raidModes.end())
                return;

            for (auto const& reference : instance->GetPlayers())
            {
                auto* player = reference.getSource();
                if (!player || !player->InSamePhase(&defeated))
                    continue;
                bool const eligible = receiptEntry == HellfireAssault::MarTak
                    ? IsAssaultParticipant(*this, *player) && player->IsWithinDist2d(3981.9f, -655.0f, 160.0f)
                    : IsSocretharParticipant(*this, *player) && player->IsWithinDistInMap(&defeated, 100.f);
                if (!eligible)
                    continue;

                looters.insert(player->GetGUID());
                if (std::any_of(raidModes.begin(), raidModes.end(), [player, receiptEntry](Difficulty previous)
                    { return player->IsPlayerLootCooldown(receiptEntry, TYPE_CREATURE, previous); }))
                    continue;

                if (player->GetQuestStatus(HellfireChaosTomes::Quest) == QUEST_STATUS_INCOMPLETE &&
                    player->HasQuestForItem(HellfireChaosTomes::Tome) && roll_chance_i(HellfireChaosTomes::DropChance))
                    tomeWinners.insert(player->GetGUID());
                player->AddPlayerLootCooldown(receiptEntry, defeated.GetGUIDLow(), TYPE_CREATURE, true, mode);
            }
        }

        void UpdateAssault(uint32 diff)
        {
            using namespace HellfireAssault;
            if (GetBossState(DATA_HELLFIRE_ASSAULT) != IN_PROGRESS)
                return;

            for (auto const& reference : instance->GetPlayers())
                if (auto* player = reference.getSource(); player && player->IsAlive() && IsAssaultParticipant(*this, *player) &&
                    player->IsWithinDist2d(3981.9f, -655.0f, 160.0f))
                {
                    AssaultEmptyTime = 0;
                    return;
                }

            AssaultEmptyTime += diff;
            if (AssaultEmptyTime < 6000)
                return;

            AssaultEmptyTime = 0;
            AssaultPuller.Clear();
            AssaultGroup.Clear();
            SetBossState(DATA_HELLFIRE_ASSAULT, NOT_STARTED);
            for (auto const& reference : instance->GetPlayers())
                if (auto* player = reference.getSource())
                    player->RemoveAurasDueToSpell(Munitions);
            for (auto const& guid : AssaultCannons)
                if (auto* cannon = instance->GetCreature(guid))
                {
                    cannon->CombatStop(true);
                    if (cannon->IsAlive())
                    {
                        cannon->AI()->Reset();
                        cannon->SetFullHealth();
                    }
                    else
                        cannon->Respawn(true, 1);
                    SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, cannon);
                }
            if (auto* gate = instance->GetCreature(AssaultGate))
            {
                gate->CombatStop(true);
                gate->SetLootRecipient(nullptr);
                if (gate->IsAlive())
                {
                    gate->SetFullHealth();
                    gate->ResetPlayerDamageReq();
                }
                else
                    gate->Respawn(true, 1);
            }
            if (auto* commander = instance->GetCreature(AssaultCommander))
            {
                if (auto* ai = dynamic_cast<SmartAI*>(commander->AI()))
                    ai->SetEvadeDisabled(false);
                if (commander->IsAlive())
                    commander->AI()->EnterEvadeMode();
                else
                    commander->Respawn(true, 1);
                SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, commander);
            }
        }

        void Initialize() override
        {
            SetHeaders(DataHeader);
            SetBossNumber(MAX_ENCOUNTER);
            static DoorData const doors[] =
            {
                { HellfireHighCouncil::Entrance, DATA_COUNCIL, DOOR_TYPE_ROOM, 0 },
                { HellfireSocrethar::EntranceNorth, DATA_SOCRETHAR_ETERNAL, DOOR_TYPE_ROOM, 0 },
                { HellfireSocrethar::EntranceSouth, DATA_SOCRETHAR_ETERNAL, DOOR_TYPE_ROOM, 0 },
                {}
            };
            static DungeonEncounterData const encounters[] =
            {
                { DATA_HELLFIRE_ASSAULT, { HellfireAssault::Encounter } },
                { DATA_COUNCIL, { HellfireHighCouncil::Encounter } },
                { DATA_SOCRETHAR_ETERNAL, { HellfireSocrethar::Encounter } }
            };
            LoadDoorData(doors);
            LoadDungeonEncounterData(encounters);
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            InstanceScript::OnGameObjectCreate(object);
            if (object->GetEntry() == HellfireAssault::Door && object->GetDBTableGUIDLow() == HellfireAssault::DoorSpawn)
            {
                AssaultDoor = object->GetGUID();
                if (HasAssaultVictory())
                    object->SetGoState(GO_STATE_ACTIVE);
                return;
            }
            bool const assault = object->GetEntry() == HellfireAssault::Trophies;
            if ((!assault && object->GetEntry() != HellfireSocrethar::Trophies) || object->GetDBTableGUIDLow())
                return;

            auto& chest = assault ? AssaultChest : SocretharChest;
            if (!chest.IsEmpty() || object->GetSummonerGUID() != (assault ? AssaultGate : SocretharSoul) ||
                !(assault ? HasAssaultVictory() : SocretharPhase == HellfireSocrethar::Defeated))
                return;
            auto* recipient = ObjectAccessor::GetPlayer(*object, assault ? AssaultRecipient : SocretharRecipient);
            if (!recipient || recipient->GetMap() != instance)
                return;
            object->SetLootRecipient(recipient);
            for (auto const& looter : assault ? AssaultLooters : SocretharLooters)
                object->AddPlayerInPersonnalVisibilityList(looter);
            chest = object->GetGUID();
        }

        void OnLootChestOpen(Player* player, Loot* loot, GameObject const* chest) override
        {
            if (!chest || (chest->GetEntry() != HellfireAssault::Trophies && chest->GetEntry() != HellfireSocrethar::Trophies))
                return;

            bool const assault = chest->GetEntry() == HellfireAssault::Trophies;
            auto const& looters = assault ? AssaultLooters : SocretharLooters;
            auto const& winners = assault ? AssaultTomeWinners : SocretharTomeWinners;
            if (chest->GetGUID() != (assault ? AssaultChest : SocretharChest) || (loot->personal && !looters.count(player->GetGUID())))
            {
                loot->items.clear();
                loot->quest_items.clear();
                loot->gold = 0;
                return;
            }
            for (auto* list : {&loot->items, &loot->quest_items})
                for (auto& item : *list)
                {
                    item.loot_restricted = true;
                    if (item.item.ItemID != HellfireChaosTomes::Tome)
                        item.allowedGUIDs = looters;
                    else
                    {
                        item.freeforall = true;
                        item.follow_loot_rules = false;
                        item.allowedGUIDs = winners;
                    }
                }
            if (!loot->personal)
                for (auto const& reference : instance->GetPlayers())
                    if (auto* eligible = reference.getSource(); eligible && winners.count(eligible->GetGUID()))
                        loot->FillQuestLoot(eligible);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            uint32 const entry = creature->GetEntry();
            auto const spawn = creature->GetDBTableGUIDLow();
            if (entry == HellfireSocrethar::Construct && spawn == HellfireSocrethar::ConstructSpawn)
            {
                SocretharConstruct = creature->GetGUID();
                creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                if (HasSocretharVictory())
                    creature->DespawnOrUnsummon(100);
                return;
            }
            if (auto const* summon = creature->ToTempSummon(); summon && !SocretharConstruct.IsEmpty() &&
                summon->GetSummonerGUID() == SocretharConstruct &&
                (entry == HellfireSocrethar::Dominator || entry == HellfireSocrethar::Shadowcaller ||
                    entry == HellfireSocrethar::HauntingSoul || entry == HellfireSocrethar::Soulstalker))
                SocretharReinforcements.insert(creature->GetGUID());
            if (entry == HellfireAssault::Gate && spawn == HellfireAssault::GateSpawn)
                AssaultGate = creature->GetGUID();
            else if (entry == HellfireAssault::MarTak && spawn == HellfireAssault::MarTakSpawn)
                AssaultCommander = creature->GetGUID();
            else if (HellfireAssault::IsCannon(entry, spawn))
                AssaultCannons[spawn == HellfireAssault::EastCannon ? 0 : 1] = creature->GetGUID();

            using namespace HellfireHighCouncil;
            if (creature->GetEntry() == Gurtogg && creature->GetDBTableGUIDLow() == GurtoggSpawn)
            {
                Council = {};
                Council.front().Guid = creature->GetGUID();
                return;
            }

            auto const* summon = creature->ToTempSummon();
            if (!summon || Council.front().Guid.IsEmpty() || summon->GetSummonerGUID() != Council.front().Guid)
                return;

            auto const member = std::find(Members.begin() + 1, Members.end(), creature->GetEntry());
            if (member == Members.end())
                return;
            auto& current = Council[std::distance(Members.begin(), member)];
            if (auto const* previous = instance->GetCreature(current.Guid); previous && previous->IsAlive())
            {
                creature->DespawnOrUnsummon(100);
                return;
            }
            current = {creature->GetGUID(), false};
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);
            SocretharReinforcements.erase(creature->GetGUID());
            if (!creature->IsAlive())
                return;
            for (auto& member : Council)
                if (member.Guid == creature->GetGUID())
                {
                    member.Guid.Clear();
                    for (auto& previous : Council)
                        previous.Defeated = false;
                    return;
                }
        }

        void CreatureDies(Creature* creature, Unit* killer) override
        {
            if (creature->GetGUID() == SocretharConstruct)
            {
                if (SocretharPhase == HellfireSocrethar::Exposed && creature->isDead())
                    ReturnToSocretharConstruct(*creature);
                return;
            }
            if (creature->GetGUID() == SocretharSoul)
            {
                FinishSocrethar(*creature, killer);
                return;
            }
            if (!HellfireHighCouncil::IsMember(creature->GetEntry()) || HasCouncilVictory() || creature->IsAlive() ||
                !creature->IsDamageEnoughForLootingAndReward() || !creature->GetLootRecipient())
                return;

            auto defeated = FindCouncilMember(creature->GetGUID());
            if (defeated == Council.end())
                return;
            defeated->Defeated = true;
            SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, creature);

            if (!std::all_of(Council.begin(), Council.end(), [this](CouncilMember const& member) { return CouncilMemberWasDefeated(member); }))
                return;

            CreditScriptedEncounter(HellfireHighCouncil::Gurtogg, creature, killer);
            if (HasCouncilVictory())
            {
                CouncilVictorySource = creature->GetGUID();
                CouncilEvadeDelay = 0;
                SetBossState(DATA_COUNCIL, DONE);
                SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, creature);
            }
        }

        void EnterCombatForScript(Creature* creature, Unit* enemy) override
        {
            InstanceScript::EnterCombatForScript(creature, enemy);
            if (creature->GetGUID() == SocretharConstruct)
            {
                auto* player = enemy ? enemy->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
                if (player && player->GetMap() == instance && player->CanContact() && !player->IsSpectator() &&
                    !player->isGameMaster() && !HasSocretharVictory() && SetBossState(DATA_SOCRETHAR_ETERNAL, IN_PROGRESS))
                {
                    SocretharPuller = player->GetGUID();
                    if (auto const* group = player->GetGroup())
                        SocretharGroup = group->GetGUID();
                    ScheduleSocretharBound();
                    SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_START, creature);
                    SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, creature);
                }
                return;
            }
            if (creature->GetEntry() == HellfireAssault::MarTak && creature->GetDBTableGUIDLow() == HellfireAssault::MarTakSpawn)
            {
                auto* attacker = enemy ? enemy->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
                if (attacker && !attacker->IsSpectator() && !attacker->isGameMaster() && attacker->CanContact() &&
                    !HasAssaultVictory() && SetBossState(DATA_HELLFIRE_ASSAULT, IN_PROGRESS))
                {
                    AssaultPuller = attacker->GetGUID();
                    if (auto const* group = attacker->GetGroup())
                        AssaultGroup = group->GetGUID();
                    SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_START, creature);
                    for (auto const& guid : AssaultCannons)
                        if (auto* cannon = instance->GetCreature(guid))
                            SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, cannon);
                }
                return;
            }
            if (HasCouncilVictory() || FindCouncilMember(creature->GetGUID()) == Council.end())
                return;

            if (SetBossState(DATA_COUNCIL, IN_PROGRESS))
                SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_START, creature);
            SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, creature);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            if (type == HellfireSocrethar::ConstructDepleted)
            {
                if (guid == SocretharConstruct && SocretharPhase == HellfireSocrethar::Bound &&
                    GetBossState(DATA_SOCRETHAR_ETERNAL) == IN_PROGRESS && !HasSocretharVictory())
                    if (auto* construct = instance->GetCreature(guid); construct && construct->IsAlive())
                        ExposeSocrethar(*construct);
                return;
            }
            if (type == HellfireAssault::GateVictory && GetBossState(DATA_HELLFIRE_ASSAULT) == IN_PROGRESS && !HasAssaultVictory())
            {
                auto* gate = instance->GetCreature(guid);
                if (!gate || gate->GetEntry() != HellfireAssault::Gate || gate->GetDBTableGUIDLow() != HellfireAssault::GateSpawn ||
                    gate->IsAlive() || !gate->GetLootRecipient())
                    return;

                AssaultRecipient = gate->GetLootRecipient()->GetGUID();
                CreditScriptedEncounter(HellfireAssault::MarTak, gate, gate->GetLootRecipient());
                if (HasAssaultVictory())
                {
                    RecordTrophiesLoot(*gate, HellfireAssault::MarTak, AssaultLooters, AssaultTomeWinners);
                    SetBossState(DATA_HELLFIRE_ASSAULT, DONE);
                    HandleGameObject(AssaultDoor, true);
                    for (auto const& cannonGuid : AssaultCannons)
                        if (auto* cannon = instance->GetCreature(cannonGuid))
                            SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, cannon);
                    SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, gate);
                }
                else
                    AssaultRecipient.Clear();
                return;
            }
            if (type == HellfireHighCouncil::Evade && !guid.IsEmpty() && !HasCouncilVictory() && FindCouncilMember(guid) != Council.end())
                CouncilEvadeDelay = 1000;
        }

        void Update(uint32 diff) override
        {
            UpdateAssault(diff);
            UpdateSocrethar(diff);
            if (!CouncilEvadeDelay)
                return;
            if (CouncilEvadeDelay > diff)
            {
                CouncilEvadeDelay -= diff;
                return;
            }
            CouncilEvadeDelay = 0;

            for (auto const& member : Council)
                if (auto const* creature = instance->GetCreature(member.Guid); creature && creature->IsAlive() && creature->isInCombat())
                    return;

            auto* gurtogg = instance->GetCreature(Council.front().Guid);
            for (auto& member : Council)
            {
                if (auto* creature = instance->GetCreature(member.Guid))
                {
                    SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, creature);
                    if (creature != gurtogg)
                    {
                        member.Guid.Clear();
                        creature->DespawnOrUnsummon();
                    }
                }
                member.Defeated = false;
            }
            SetBossState(DATA_COUNCIL, NOT_STARTED);
            if (gurtogg)
            {
                SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, gurtogg);
                if (!gurtogg->IsAlive())
                    gurtogg->Respawn(true, 1);
                else
                    gurtogg->SummonCreatureGroup(0);
            }
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == HellfireSocrethar::PhaseData)
                return SocretharPhase;
            if (type == HellfireCitadelAttunements::IronReaverEncounter)
                if (DungeonEncounterEntry const* reaver = sDungeonEncounterStore.LookupEntry(HellfireCitadelAttunements::IronReaverEncounter))
                    return (GetCompletedEncounterMask() & (1u << reaver->Bit)) != 0;
            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            if (type == HellfireSocrethar::ConstructActor)
                return SocretharConstruct;
            if (type == HellfireSocrethar::SoulActor)
                return SocretharSoul;
            if (type == HellfireSocrethar::VictoryChest)
                return SocretharChest;
            if (type == HellfireSocrethar::PullPlayer)
                return SocretharPuller;
            if (type == HellfireSocrethar::PullGroup)
                return SocretharGroup;
            if (type == HellfireAssault::VictoryChest)
                return AssaultChest;
            if (type == HellfireAssault::PullPlayer)
                return AssaultPuller;
            if (type == HellfireAssault::PullGroup)
                return AssaultGroup;
            if (type == HellfireHighCouncil::VictorySource)
                return CouncilVictorySource;
            if (type == HellfireHighCouncil::Encounter && !HasCouncilVictory())
            {
                ObjectGuid finalCandidate;
                for (auto const& member : Council)
                {
                    if (CouncilMemberWasDefeated(member))
                        continue;

                    auto const* creature = instance->GetCreature(member.Guid);
                    if (!finalCandidate.IsEmpty() || !creature || !creature->IsAlive())
                        return ObjectGuid::Empty;
                    finalCandidate = member.Guid;
                }
                return finalCandidate;
            }
            return InstanceScript::GetGuidData(type);
        }

        WorldLocation* GetClosestGraveYard(float x, float y, float z) override
        {
            uint32 graveyardId = 5022;

            if (WorldSafeLocsEntry const* gy = sWorldSafeLocsStore.LookupEntry(graveyardId))
            {
                loc_res_pla.WorldRelocate(gy->MapID, gy->Loc.X, gy->Loc.Y, gy->Loc.Z);
            }

            return &loc_res_pla;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_hellfire_citadel_InstanceMapScript(map);
    }
};

void AddSC_instance_hellfire_citadel()
{
    new instance_hellfire_citadel();
    new npc_hfc_assault_cannon();
    new npc_hfc_assault_gate();
    new npc_hfc_socrethar_construct();
    new npc_hfc_socrethar_soul();
    new npc_hfc_socrethar_reinforcement();
    RegisterSpellScript(spell_hfc_socrethar_incomplete_binding);
    RegisterSpellScript(spell_hfc_socrethar_owned_soul);
    RegisterCreatureAI(npc_hfc_attunement_portal);
    RegisterSpellScript(spell_hfc_attunement_flight);
    RegisterAuraScript(spell_hfc_attunement_flight_timeout);
    new player_hfc_attunement_arrival();
}
