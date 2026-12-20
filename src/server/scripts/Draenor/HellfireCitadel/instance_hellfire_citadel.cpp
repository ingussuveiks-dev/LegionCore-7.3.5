#include "hellfire_citadel.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Group.h"
#include "HellfireAssault.h"
#include "HellfireChaosTomes.h"
#include "HellfireCitadelAttunements.h"
#include "HellfireHighCouncil.h"
#include "MotionMaster.h"
#include "LootMgr.h"
#include "Random.h"
#include "Player.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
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

        void RecordAssaultLoot(Creature const& gate)
        {
            std::array const raidModes{DIFFICULTY_NORMAL_RAID, DIFFICULTY_HEROIC_RAID, DIFFICULTY_MYTHIC_RAID, DIFFICULTY_LFR_RAID};
            auto const mode = instance->GetDifficultyID();
            if (instance->GetLootDifficulty() != mode || std::find(raidModes.begin(), raidModes.end(), mode) == raidModes.end())
                return;

            for (auto const& reference : instance->GetPlayers())
            {
                auto* player = reference.getSource();
                if (!player || !IsAssaultParticipant(*this, *player) || !player->InSamePhase(&gate) ||
                    !player->IsWithinDist2d(3981.9f, -655.0f, 160.0f))
                    continue;

                AssaultLooters.insert(player->GetGUID());
                if (std::any_of(raidModes.begin(), raidModes.end(), [player](Difficulty previous)
                    { return player->IsPlayerLootCooldown(HellfireAssault::MarTak, TYPE_CREATURE, previous); }))
                    continue;

                if (player->GetQuestStatus(HellfireChaosTomes::Quest) == QUEST_STATUS_INCOMPLETE &&
                    player->HasQuestForItem(HellfireChaosTomes::Tome) && roll_chance_i(HellfireChaosTomes::DropChance))
                    AssaultTomeWinners.insert(player->GetGUID());
                player->AddPlayerLootCooldown(HellfireAssault::MarTak, gate.GetGUIDLow(), TYPE_CREATURE, true, mode);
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
                {}
            };
            static DungeonEncounterData const encounters[] =
            {
                { DATA_HELLFIRE_ASSAULT, { HellfireAssault::Encounter } },
                { DATA_COUNCIL, { HellfireHighCouncil::Encounter } }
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
            if (object->GetEntry() != HellfireAssault::Trophies || object->GetDBTableGUIDLow() ||
                !AssaultChest.IsEmpty() || !HasAssaultVictory())
                return;

            if (object->GetSummonerGUID() != AssaultGate)
                return;
            auto* recipient = ObjectAccessor::GetPlayer(*object, AssaultRecipient);
            if (!recipient || recipient->GetMap() != instance)
                return;
            object->SetLootRecipient(recipient);
            for (auto const& looter : AssaultLooters)
                object->AddPlayerInPersonnalVisibilityList(looter);
            AssaultChest = object->GetGUID();
        }

        void OnLootChestOpen(Player* player, Loot* loot, GameObject const* chest) override
        {
            if (!chest || chest->GetEntry() != HellfireAssault::Trophies)
                return;

            if (chest->GetGUID() != AssaultChest || (loot->personal && !AssaultLooters.count(player->GetGUID())))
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
                        item.allowedGUIDs = AssaultLooters;
                    else
                    {
                        item.freeforall = true;
                        item.follow_loot_rules = false;
                        item.allowedGUIDs = AssaultTomeWinners;
                    }
                }
            if (!loot->personal)
                for (auto const& reference : instance->GetPlayers())
                    if (auto* eligible = reference.getSource(); eligible && AssaultTomeWinners.count(eligible->GetGUID()))
                        loot->FillQuestLoot(eligible);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            uint32 const entry = creature->GetEntry();
            auto const spawn = creature->GetDBTableGUIDLow();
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
                    RecordAssaultLoot(*gate);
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
            if (type == HellfireCitadelAttunements::IronReaverEncounter)
                if (DungeonEncounterEntry const* reaver = sDungeonEncounterStore.LookupEntry(HellfireCitadelAttunements::IronReaverEncounter))
                    return (GetCompletedEncounterMask() & (1u << reaver->Bit)) != 0;
            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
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
    RegisterCreatureAI(npc_hfc_attunement_portal);
    RegisterSpellScript(spell_hfc_attunement_flight);
    RegisterAuraScript(spell_hfc_attunement_flight_timeout);
    new player_hfc_attunement_arrival();
}
