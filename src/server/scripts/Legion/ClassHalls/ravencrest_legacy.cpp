#include <algorithm>
#include <array>
#include <list>
#include <map>
#include <set>
#include <unordered_set>

#include "ScriptMgr.h"
#include "Creature.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestData.h"
#include "RavencrestLegacy.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "WaypointManager.h"

namespace RavencrestLegacy
{
constexpr uint32 SummonIllidan = 224932, IllidanSummon = 224931;
constexpr uint32 Acolyte = 113988, SummonAcolytes = 227060;
constexpr uint32 Stormrage = 227102, FocusedDeflection = 227153;
constexpr uint32 LowMana = 227089, ClearLowMana = 227091;
constexpr uint32 Warhawk = 227160, FuryOfTheCosmos = 227154, CollapsingStar = 227161;
constexpr uint32 MagebaneShielding = 227553, ReturnToBlackRook = 224940;
constexpr uint32 FelDomination = 227072, EssenceOfTheArcane = 227077;
constexpr uint32 StormrageReady = 227144, FocusedDeflectionReady = 227145, WarhawkReady = 227165;
constexpr uint32 FuryOfTheCosmosReady = 227159, CollapsingStarReady = 227146;
constexpr uint32 Ravencrest = 113046, MoonGuardPortal = 113160, RemainingMoonGuardPortal = 114214;
constexpr uint32 Jarod = 113361, Broxigar = 113355, Lothros = 113786, Malvingeroth = 113825;
constexpr uint32 Xalian = 113555, NihilamPortal = 114112, Balaadur = 114137, ColossalSiegebreaker = 113436;

enum Step : uint8
{
    Report,
    RepairPortal,
    DefeatXalian,
    ReachRamparts,
    RemainingPortals,
    DestroyNihilamPortal,
    RavensGlory
};

constexpr std::array<uint32, 7> StageEvents{{54399, 54547, 54566, 54578, 54594, 54593, 54602}};

Position const EntryPoint{3264.82f, 7287.42f, 90.7698f, 4.13154f};
Position const RavencrestPoint{3253.8f, 7273.8f, 90.7691f, 0.9f};
Position const OpeningPortalPoint{3272.6f, 7301.1f, 90.7691f, 4.2f};
Position const XalianPoint{3144.65f, 7165.13f, 89.9929f, 1.9f};
Position const JarodEntrance{3016.f, 7469.f, 47.6562f, 4.7f};
Position const JarodCrypt{3014.f, 7452.f, 57.5726f, 1.5f};
Position const LothrosPoint{3018.f, 7361.f, 64.7648f, 1.6f};
Position const BroxigarBridge{3116.f, 7190.f, 90.3572f, 1.6f};
Position const BroxigarAfterBattle{3116.f, 7282.f, 90.3572f, 4.7f};
Position const PitLordStart{3113.32f, 7304.22f, 90.3572f, 4.7f};
Position const PitLordArena{3114.76f, 7246.79f, 90.3572f, 4.7f};
std::array<Position, 7> const PitLordRoute{{
    {3114.50f, 7303.29f, 90.3572f}, {3114.45f, 7296.73f, 90.3572f}, {3114.55f, 7290.09f, 90.3572f},
    {3114.78f, 7281.18f, 90.3572f}, {3114.47f, 7273.32f, 90.3572f}, {3114.88f, 7261.27f, 90.3572f}, PitLordArena
}};
Position const NihilamPoint{3032.6318f, 7258.8037f, 53.0774f, 1.6f};
Position const BalaadurPoint{3039.9775f, 7247.7832f, 52.7945f, 4.7f};
Position const SiegebreakerPoint{3201.5813f, 7258.8037f, 30.9415f, 3.1f};
std::array<Position, 3> const MoonGuardPortals{{
    {3082.9492f, 7152.4546f, 90.0017f, 1.6f}, {3074.8691f, 7348.0713f, 64.8908f, 4.7f}, {3094.7021f, 7197.6392f, 52.7933f, 1.6f}
}};
std::array<Position, 3> const UnstablePortals{{
    {3076.f, 7462.f, 51.5541f, 4.7f}, {3092.f, 7367.f, 88.0907f, 1.6f}, {3137.f, 7329.f, 90.0707f, 4.7f}
}};

class Encounter final : public InstanceScript
{
public:
    explicit Encounter(InstanceMap* map) : InstanceScript(map) { }

    void OnPlayerEnter(Player* player) override
    {
        if (OwnerGuid.IsEmpty() && player->GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE)
            OwnerGuid = player->GetGUID();
    }

    void OnPlayerLeave(Player* player) override
    {
        if (player->GetGUID() == OwnerGuid)
            player->RemoveAurasDueToSpell(SummonIllidan);
    }

    Scenario* Progress() const
    {
        auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId());
        return progress && progress->GetScenarioId() == ScenarioId ? progress : nullptr;
    }

    ObjectGuid GetGuidData(uint32 entry) const override
    {
        switch (entry)
        {
            case Ravencrest: return RavencrestActor;
            case MoonGuardPortal: return OpeningPortal;
            case Xalian: return XalianActor;
            case Jarod: return JarodActor;
            case Lothros: return LothrosActor;
            case Broxigar: return BroxigarActor;
            case Malvingeroth: return PitLord;
            case NihilamPortal: return NihilamActor;
            case Balaadur: return BalaadurActor;
            case ColossalSiegebreaker: return SiegebreakerActor;
            default: return InstanceScript::GetGuidData(entry);
        }
    }

    Player* Owner() const
    {
        auto* owner = ObjectAccessor::FindPlayer(OwnerGuid);
        if (!owner || owner->GetMap() != instance || !owner->IsInWorld() || !owner->CanContact() || owner->IsSpectator() ||
            (owner->GetQuestStatus(Legacy) != QUEST_STATUS_INCOMPLETE && owner->GetQuestStatus(Legacy) != QUEST_STATUS_COMPLETE))
            return nullptr;
        return owner;
    }

    void Update(uint32 diff) override
    {
        if (diff < Refresh)
        {
            Refresh -= diff;
            return;
        }
        Refresh = 500;
        auto* player = Owner();
        auto* progress = Progress();
        if (!player || !progress)
            return;
        if (progress->IsCompleted(false))
        {
            if (player->GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE && player->IsAlive() && !player->HasPendingTeleport())
            {
                if (ExitRetry)
                {
                    --ExitRetry;
                    return;
                }
                if (auto* controlled = player->GetVehicleCreatureBase(); controlled && controlled->GetEntry() == Illidan)
                    player->ExitVehicle();
                player->RemoveAurasDueToSpell(SummonIllidan);
                player->CastSpell(player, ReturnToBlackRook, true);
                ExitRetry = 4;
            }
            return;
        }

        auto* illusion = EnsureIllidan(*player);
        if (!illusion)
            return;

        // The player and pet combat timer does not run for a controlled vehicle.
        // End its orphaned combat only after both sides have lost their opponents.
        if (illusion->isInCombat() && (!illusion->getVictim() || !illusion->getVictim()->IsAlive()) &&
            illusion->getAttackers()->empty() && illusion->getHostileRefManager().isEmpty())
            illusion->CombatStop();

        uint32 const step = progress->GetCurrentStep();
        switch (step)
        {
            case Report:
                if (auto* commander = EnsureActor(*player, RavencrestActor, Ravencrest, RavencrestPoint);
                    commander && illusion->IsWithinDist3d(commander, 9.f, false) && illusion->IsWithinLOSInMap(commander))
                {
                    if (auto* ai = commander->AI())
                        ai->Talk(0, player->GetGUID());
                    Advance(*player, Report);
                }
                break;
            case RepairPortal:
                EnsureActor(*player, OpeningPortal, MoonGuardPortal, OpeningPortalPoint);
                break;
            case DefeatXalian:
                EnsureActor(*player, XalianActor, Xalian, XalianPoint);
                break;
            case ReachRamparts:
                if (illusion->IsWithinDist3d(&MoonGuardPortals.front(), 16.f))
                    Advance(*player, ReachRamparts);
                break;
            case RemainingPortals:
                for (uint32 i = 0; i < MainPortals.size(); ++i)
                    if (!(ActivatedPortals & (1u << i)))
                        EnsureActor(*player, MainPortals[i], RemainingMoonGuardPortal, MoonGuardPortals[i]);
                break;
            case DestroyNihilamPortal:
                if (!NihilamDestroyed)
                {
                    if (auto* portal = EnsureActor(*player, NihilamActor, NihilamPortal, NihilamPoint);
                        portal && !NihilamShieldBroken && !portal->HasAura(MagebaneShielding))
                        portal->CastSpell(portal, MagebaneShielding, true);
                }
                else
                    EnsureActor(*player, BalaadurActor, Balaadur, BalaadurPoint);
                break;
            case RavensGlory:
                EnsureActor(*player, SiegebreakerActor, ColossalSiegebreaker, SiegebreakerPoint);
                break;
            default:
                break;
        }

        if (step >= DefeatXalian)
        {
            SyncMana(*illusion, step == DefeatXalian && XalianDomination && !Sacrifices);
            SyncControls(*player, *illusion, step);
            SyncAcolytes(*illusion);
        }

        if (step >= RemainingPortals)
            SyncSideQuests(*player);
    }

    bool Interact(Player& player, Creature& actor)
    {
        auto* progress = Progress();
        if (!progress || progress->IsCompleted(false) || Owner() != &player || !player.IsAlive() ||
            !actor.IsAlive() || !player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(&actor))
            return false;

        auto* illusion = player.GetVehicleCreatureBase();
        if (!illusion || illusion->GetEntry() != Illidan || player.isInCombat() || illusion->isInCombat())
            return false;

        if (actor.GetGUID() == OpeningPortal && progress->GetCurrentStep() == RepairPortal)
        {
            Advance(player, RepairPortal);
            return true;
        }

        if (progress->GetCurrentStep() == RemainingPortals)
            for (uint32 i = 0; i < MainPortals.size(); ++i)
                if (MainPortals[i] == actor.GetGUID() && !(ActivatedPortals & (1u << i)))
                {
                    ActivatedPortals |= 1u << i;
                    Advance(player, RemainingPortals);
                    return true;
                }

        return false;
    }

    bool CanSiphon(Unit& caster, Creature const& ally) const
    {
        auto* player = Owner();
        auto const* progress = Progress();
        auto const* summon = ally.ToTempSummon();
        return player && progress && !progress->IsCompleted(false) && progress->GetCurrentStep() >= DefeatXalian &&
            player->GetVehicleCreatureBase() == &caster && caster.GetEntry() == Illidan && summon && ally.IsAlive() &&
            ally.GetEntry() == Acolyte && summon->GetSummonerGUID() == caster.GetGUID();
    }

    bool AuthorizeBossAbility(Unit& caster, Creature& target, bool collapse)
    {
        auto* player = Owner();
        auto const* progress = Progress();
        if (!player || !progress || progress->IsCompleted(false) || caster.GetEntry() != Illidan ||
            player->GetVehicleCreatureBase() != &caster)
            return false;

        if (collapse)
        {
            if (!CanCollapse(caster, target) || !target.HasAura(CollapsingStar, caster.GetGUID()))
                return false;
            SiegebreakerCollapse = true;
            return true;
        }

        if (progress->GetCurrentStep() != DestroyNihilamPortal || Sacrifices < 3 || target.GetGUID() != NihilamActor)
            return false;
        NihilamShieldBroken = true;
        target.RemoveAurasDueToSpell(MagebaneShielding);
        return true;
    }

    bool CanCollapse(Unit const& caster, Creature const& target) const
    {
        auto* player = Owner();
        auto const* progress = Progress();
        return player && progress && !progress->IsCompleted(false) && progress->GetCurrentStep() == RavensGlory &&
            Sacrifices >= 4 && player->GetVehicleCreatureBase() == &caster && target.GetGUID() == SiegebreakerActor;
    }

    void PrepareFuryTarget(Unit& caster, Creature& target)
    {
        auto* player = Owner();
        auto const* progress = Progress();
        if (player && progress && progress->GetCurrentStep() == DestroyNihilamPortal && Sacrifices >= 3 &&
            player->GetVehicleCreatureBase() == &caster && target.GetGUID() == NihilamActor)
            target.RemoveAurasDueToSpell(MagebaneShielding);
    }

    void OnCreatureDamageTaken(Creature* actor, Unit* attacker, uint32& damage) override
    {
        ObjectGuid const guid = actor->GetGUID();
        if (guid == NihilamActor && !NihilamShieldBroken)
            damage = 0;
        if (guid == SiegebreakerActor && !SiegebreakerCollapse)
            damage = 0;
        if (!attacker)
            return;

        if (guid == PitLord && !actor->IsWithinDist3d(&PitLordArena, 3.f))
            damage = 0;
        if (guid == XalianActor && !Sacrifices && damage)
        {
            uint64 const health = actor->GetHealth(attacker);
            uint64 const transitionHealth = actor->GetMaxHealth(attacker) * 3 / 4;
            if (health <= transitionHealth + damage)
            {
                damage = health > transitionHealth ? uint32(health - transitionHealth) : 0;
                if (!XalianDomination && actor->CastSpell(actor, FelDomination, true) == SPELL_CAST_OK)
                    XalianDomination = true;
            }
        }
        if (damage >= actor->GetHealth(attacker) && CanSiphon(*attacker, *actor) &&
            actor->HasAura(ArcaneSiphon, attacker->GetGUID()))
            SiphonedAcolytes.insert(guid);
    }

    void CloseUnstablePortal(Player& player, Creature& actor)
    {
        auto const* progress = Progress();
        if (!progress || progress->IsCompleted(false) || progress->GetCurrentStep() < RemainingPortals ||
            Owner() != &player || player.GetQuestStatus(RedAxe) != QUEST_STATUS_INCOMPLETE || !player.IsAlive() ||
            !actor.IsAlive() || !player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(&actor))
            return;

        for (uint32 i = 0; i < SidePortals.size(); ++i)
            if (SidePortals[i] == actor.GetGUID() && player.CreditRavencrestPortal(actor, uint8(i)))
            {
                actor.DespawnOrUnsummon();
                return;
            }
    }

    void CreatureDies(Creature* actor, Unit* killer) override
    {
        auto* player = Owner();
        auto* progress = Progress();
        if (!actor || !killer || !player || !progress || progress->IsCompleted(false) ||
            killer->GetCharmerOrOwnerPlayerOrPlayerItself() != player)
            return;

        ObjectGuid const guid = actor->GetGUID();
        if (actor->GetEntry() == Acolyte && SiphonedAcolytes.erase(guid))
        {
            if (Sacrifices < 4)
                ++Sacrifices;
            if (auto* illusion = player->GetVehicleCreatureBase(); illusion == killer)
            {
                illusion->CastSpell(illusion, EssenceOfTheArcane, true);
                SyncControls(*player, *illusion, progress->GetCurrentStep());
            }
        }
        else if (guid == XalianActor && progress->GetCurrentStep() == DefeatXalian && Sacrifices)
            Advance(*player, DefeatXalian);
        else if (guid == NihilamActor && progress->GetCurrentStep() == DestroyNihilamPortal)
            NihilamDestroyed = true;
        else if (guid == BalaadurActor && progress->GetCurrentStep() == DestroyNihilamPortal && NihilamDestroyed)
            Advance(*player, DestroyNihilamPortal);
        else if (guid == SiegebreakerActor && progress->GetCurrentStep() == RavensGlory && Sacrifices >= 4)
            Advance(*player, RavensGlory);
        else if (guid == LothrosActor)
        {
            if (auto* jarod = instance->GetCreature(JarodActor))
                jarod->GetMotionMaster()->MovePoint(1, JarodCrypt);
        }
        else if (guid == PitLord)
        {
            LeftBridgeAfterBattle = true;
            if (auto* broxigar = instance->GetCreature(BroxigarActor))
                broxigar->GetMotionMaster()->MovePoint(1, BroxigarAfterBattle);
        }
    }

private:
    static void Advance(Player& player, Step step)
    {
        player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, StageEvents[step]);
    }

    Creature* EnsureIllidan(Player& player)
    {
        if (auto* controlled = player.GetVehicleCreatureBase())
        {
            auto const* summon = controlled->ToTempSummon();
            if (controlled->GetEntry() == Illidan && summon && summon->GetSummonerGUID() == player.GetGUID() &&
                summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == IllidanSummon)
            {
                if (controlled->GetPowerType() != POWER_MANA)
                {
                    controlled->SetPowerType(POWER_MANA);
                    controlled->SetMaxPower(POWER_MANA, controlled->GetCreateMana());
                    controlled->SetFullPower(POWER_MANA);
                }
                return controlled;
            }
            return nullptr;
        }

        if (!player.IsAlive() || player.IsBeingTeleported() || player.HasAura(SummonIllidan))
            return nullptr;
        player.CastSpell(&player, SummonIllidan, true);
        return nullptr;
    }

    void SyncControls(Player& player, Creature& illusion, uint32 step) const
    {
        std::array<uint32, 6> const spells{{
            Sacrifices >= 1 ? Stormrage : 0,
            Sacrifices >= 2 ? Warhawk : 0,
            Sacrifices >= 3 && step >= DestroyNihilamPortal ? FuryOfTheCosmos : 0,
            Sacrifices >= 4 && step == RavensGlory ? CollapsingStar : 0,
            Sacrifices >= 2 ? FocusedDeflection : 0, ArcaneSiphon
        }};
        std::array<uint32, 5> const requirements{{StormrageReady, WarhawkReady, FuryOfTheCosmosReady, CollapsingStarReady, FocusedDeflectionReady}};
        for (uint32 i = 0; i < requirements.size(); ++i)
            if (spells[i] && !illusion.HasAura(requirements[i]))
                illusion.CastSpell(&illusion, requirements[i], true);

        if (!std::equal(spells.begin(), spells.end(), illusion.m_templateSpells))
        {
            std::copy(spells.begin(), spells.end(), illusion.m_templateSpells);
            player.VehicleSpellInitialize();
        }
    }

    static void SyncMana(Creature& illusion, bool firstSacrifice)
    {
        if (!illusion.GetMaxPower(POWER_MANA))
            return;

        // The native 227090 power-percent proc is only dispatched for Players.
        float const percent = illusion.GetPowerPct(POWER_MANA);
        if ((firstSacrifice || percent <= 20.f) && !illusion.HasAura(LowMana))
            illusion.AddAura(LowMana, &illusion);
        else if (!firstSacrifice && percent >= 21.f && illusion.HasAura(LowMana))
            illusion.CastSpell(&illusion, ClearLowMana, true);
    }

    void SyncAcolytes(Creature& illusion)
    {
        if (Sacrifices >= 4)
            return;

        uint32 followers = 0;
        for (auto const& guid : *illusion.GetSummonList(Acolyte))
            if (auto* ally = instance->GetCreature(guid); ally && ally->IsAlive() && !ally->IsDespawn())
            {
                if (!ally->isInCombat() && ally->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    ally->GetMotionMaster()->MoveFollow(&illusion, 2.f, float(M_PI) * (0.65f + 0.22f * followers));
                ++followers;
            }
        if (followers)
            return;

        if (AcolyteRefill)
        {
            --AcolyteRefill;
            return;
        }
        illusion.CastSpell(&illusion, SummonAcolytes, true);
        AcolyteRefill = 16;
    }

    Creature* EnsureActor(Player& player, ObjectGuid& guid, uint32 entry, Position const& location)
    {
        if (guid)
            if (auto* creature = instance->GetCreature(guid); creature && !creature->IsDespawn())
                return creature;
        auto* creature = player.SummonCreature(entry, location, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player.GetGUID());
        if (creature)
            guid = creature->GetGUID();
        return creature;
    }

    void SyncSideQuests(Player& player)
    {
        auto const felspawns = player.GetQuestStatus(Felspawns);
        auto const redAxe = player.GetQuestStatus(RedAxe);
        auto const hunter = player.GetQuestStatus(HunterOfNight);

        if (redAxe == QUEST_STATUS_NONE && hunter == QUEST_STATUS_NONE)
            EnsureActor(player, JarodActor, Jarod, felspawns == QUEST_STATUS_COMPLETE ? JarodCrypt : JarodEntrance);
        if (felspawns == QUEST_STATUS_INCOMPLETE)
            EnsureActor(player, LothrosActor, Lothros, LothrosPoint);

        if (redAxe != QUEST_STATUS_NONE || hunter != QUEST_STATUS_NONE)
            EnsureActor(player, BroxigarActor, Broxigar, LeftBridgeAfterBattle ? BroxigarAfterBattle : BroxigarBridge);

        if (redAxe == QUEST_STATUS_INCOMPLETE)
        {
            for (uint32 i = 0; i < SidePortals.size(); ++i)
                if (!(player.GetRavencrestClosedPortals() & (1u << i)))
                    EnsureActor(player, SidePortals[i], UnstablePortal, UnstablePortals[i]);
        }
        else
        {
            for (auto& portal : SidePortals)
            {
                if (auto* creature = instance->GetCreature(portal))
                    creature->DespawnOrUnsummon();
                portal.Clear();
            }
        }

        if (hunter == QUEST_STATUS_INCOMPLETE)
            if (auto* boss = EnsureActor(player, PitLord, Malvingeroth, PitLordStart); boss && !PitLordWalked)
            {
                for (Position const& position : PitLordRoute)
                {
                    WaypointData point;
                    point.id = uint32(PitLordPath.size()) + 1;
                    point.x = position.GetPositionX();
                    point.y = position.GetPositionY();
                    point.z = position.GetPositionZ();
                    PitLordPath.push_back(point);
                }
                boss->GetMotionMaster()->MovePath(PitLordPath, false);
                PitLordWalked = true;
            }
    }

    ObjectGuid OwnerGuid;
    ObjectGuid RavencrestActor, OpeningPortal, XalianActor;
    ObjectGuid JarodActor, BroxigarActor, LothrosActor, PitLord;
    ObjectGuid NihilamActor, BalaadurActor, SiegebreakerActor;
    std::array<ObjectGuid, 3> MainPortals{};
    std::array<ObjectGuid, 3> SidePortals{};
    GuidSet SiphonedAcolytes;
    WaypointPath PitLordPath;
    uint32 Refresh = 0;
    uint8 ActivatedPortals = 0;
    uint8 Sacrifices = 0;
    uint8 AcolyteRefill = 0;
    uint8 ExitRetry = 0;
    bool PitLordWalked = false;
    bool LeftBridgeAfterBattle = false;
    bool XalianDomination = false;
    bool NihilamShieldBroken = false;
    bool NihilamDestroyed = false;
    bool SiegebreakerCollapse = false;
};

class Instance final : public InstanceMapScript
{
public:
    Instance() : InstanceMapScript("instance_ravencrest_legacy", MapId) { }
    InstanceScript* GetInstanceScript(InstanceMap* map) const override { return new Encounter(map); }
};

class Interaction final : public CreatureScript
{
public:
    Interaction() : CreatureScript("npc_ravencrest_legacy_interaction") { }
    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (auto* encounter = dynamic_cast<Encounter*>(creature->GetInstanceScript()))
            return encounter->Interact(*player, *creature);
        return false;
    }
};

class Closing final : public SpellScript
{
    PrepareSpellScript(Closing);

    void Close(SpellEffIndex /*effect*/)
    {
        auto* actor = GetHitCreature();
        auto* player = GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (actor && player)
            if (auto* encounter = dynamic_cast<Encounter*>(actor->GetInstanceScript()))
                encounter->CloseUnstablePortal(*player, *actor);
    }

    void Register() override { OnEffectHitTarget += SpellEffectFn(Closing::Close, EFFECT_0, SPELL_EFFECT_DUMMY); }
};

class Siphon final : public SpellScript
{
    PrepareSpellScript(Siphon);

    void SelectAcolyte(std::list<WorldObject*>& targets)
    {
        auto* caster = GetCaster()->ToCreature();
        auto* encounter = caster ? dynamic_cast<Encounter*>(caster->GetInstanceScript()) : nullptr;
        targets.remove_if([caster, encounter](WorldObject const* target)
        {
            auto const* ally = target->ToCreature();
            return !encounter || !ally || !encounter->CanSiphon(*caster, *ally);
        });
        targets.sort([caster](WorldObject const* left, WorldObject const* right)
        {
            return caster->GetExactDistSq(left) < caster->GetExactDistSq(right);
        });
        if (targets.size() > 1)
            targets.resize(1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(Siphon::SelectAcolyte, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(Siphon::SelectAcolyte, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class SiphonLeech final : public AuraScript
{
    PrepareAuraScript(SiphonLeech);

    void ScaleLeech(AuraEffect const* effect, float& damage, Unit* target)
    {
        auto* caster = GetCaster();
        auto* ally = target->ToCreature();
        auto* encounter = ally ? dynamic_cast<Encounter*>(ally->GetInstanceScript()) : nullptr;
        if (!caster || !encounter || !encounter->CanSiphon(*caster, *ally))
            return;

        // The adventure keeps the drain lethal over the authored channel on scaled acolytes.
        uint32 const ticks = effect->GetTotalTicks();
        if (ticks > 1)
            damage = std::max(damage, float(ally->GetMaxHealth(caster)) / (ticks - 1));
    }

    void Register() override
    {
        DoEffectChangeTickDamage += AuraEffectChangeTickDamageFn(SiphonLeech::ScaleLeech, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
    }
};

class FinaleSpell final : public SpellScript
{
    PrepareSpellScript(FinaleSpell);

    void HitPortal(SpellEffIndex index) { RequireTarget(index, false); }
    void HitSiegebreaker(SpellEffIndex index) { RequireTarget(index, true); }

    void PrepareFuryTargets(std::list<WorldObject*>& targets)
    {
        auto* caster = GetCaster()->ToCreature();
        auto* encounter = caster ? dynamic_cast<Encounter*>(caster->GetInstanceScript()) : nullptr;
        if (!encounter)
            return;

        // Reflection is evaluated during target selection, before a hit can acknowledge the beam.
        for (auto* object : targets)
            if (auto* target = object->ToCreature(); target && target->GetEntry() == NihilamPortal)
                encounter->PrepareFuryTarget(*caster, *target);
    }

    void PrepareCollapseTarget(WorldObject*& object)
    {
        auto* target = object ? object->ToCreature() : nullptr;
        auto* encounter = target ? dynamic_cast<Encounter*>(target->GetInstanceScript()) : nullptr;
        if (!encounter || !encounter->CanCollapse(*GetCaster(), *target))
            object = nullptr;
        else
            target->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void RequireTarget(SpellEffIndex index, bool collapse)
    {
        auto* target = GetHitCreature();
        if (target && target->GetEntry() == (collapse ? ColossalSiegebreaker : NihilamPortal))
            if (auto* encounter = dynamic_cast<Encounter*>(target->GetInstanceScript()))
                if (!encounter->AuthorizeBossAbility(*GetCaster(), *target, collapse))
                    PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        if (m_scriptSpellId == 227232)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(FinaleSpell::PrepareFuryTargets, EFFECT_0, TARGET_UNIT_CONE_ENEMY_24);
            OnEffectHitTarget += SpellEffectFn(FinaleSpell::HitPortal, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        }
        else if (m_scriptSpellId == CollapsingStar)
        {
            OnObjectTargetSelect += SpellObjectTargetSelectFn(FinaleSpell::PrepareCollapseTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
            OnObjectTargetSelect += SpellObjectTargetSelectFn(FinaleSpell::PrepareCollapseTarget, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        }
        else
            OnEffectHitTarget += SpellEffectFn(FinaleSpell::HitSiegebreaker, EFFECT_1, SPELL_EFFECT_INSTAKILL);
    }
};

class Launch final : public SpellScript
{
    PrepareSpellScript(Launch);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        return player && player->IsAlive() && !player->GetVehicle() && !player->HasPendingTeleport() &&
            player->GetMapId() == OutsideMap && player->GetAreaId() == OutsideArea &&
            player->GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(Launch::Check); }
};
}

void AddSC_ravencrest_legacy()
{
    new RavencrestLegacy::Instance();
    new RavencrestLegacy::Interaction();
    RegisterSpellScript(RavencrestLegacy::Closing);
    RegisterSpellScript(RavencrestLegacy::Siphon);
    RegisterAuraScript(RavencrestLegacy::SiphonLeech);
    RegisterSpellScript(RavencrestLegacy::FinaleSpell);
    RegisterSpellScript(RavencrestLegacy::Launch);
}
