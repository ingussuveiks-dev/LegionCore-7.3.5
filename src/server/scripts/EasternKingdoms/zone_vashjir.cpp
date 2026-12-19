#include "Creature.h"
#include "CreatureTextMgr.h"
#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Group.h"
#include "Item.h"
#include "LosingGround.h"
#include "Map.h"
#include "MotionMaster.h"
#include "NespirahContact.h"
#include "NespirahEscape.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "Spell.h"
#include "SpellScript.h"
#include "VashjirBattlemaiden.h"
#include "VashjirTerraceWavespeaker.h"
#include "vashjir_disguise.h"
#include "vashjir_prisoners.h"
#include "vashjir_torrent.h"
#include "vashjir_ickthys.h"
#include "vashjir_oil_pump.h"
#include "vashjir_wilhai.h"
#include "WakeOfDestruction.h"
#include "Vehicle.h"

namespace
{
using namespace VashjirBattlemaiden;

constexpr uint32 ReveredLady = 25620;
constexpr uint32 Blade = 55171, FirstFocus = 202699, FirstController = 41160, FirstControllerSpawn = 162168;
constexpr uint32 ReplaceBlade = 79478;
constexpr uint32 FirstVehicle = 694, ForceFirst = 77293;
constexpr uint32 FirstVisionCredit = 77283, ReturnFirst = 77287, FirstTerracePhase = 77359;
constexpr uint32 FathomLord = 41049, FathomLordSpawn = 910800;
constexpr uint32 NarsholaTerrace = 5090, WardCredit = 41155;
constexpr uint32 SecondTerracePhase = 77665, ReturnSecond = 77590, SecondVisionCredit = 77284;
constexpr uint32 ChosenBurden = 25863, Culmination = 26191, SecondLady = 42076;
constexpr uint32 Executioner = 41457, HighShaman = 41537, BindHighShaman = 76489, BoundHighShaman = 77653;
constexpr uint32 ThirdInitialPhase = 78263, ThirdTemplePhase = 78322, ThirdBridgePhase = 78323, ThirdAftermathPhase = 78324;
constexpr uint32 ReturnThird = 78262, ThirdVisionCredit = 77285;
constexpr uint64 ArrivalLadySpawn = 910831, CulminationLadySpawn = 160976;
constexpr uint64 ExecutionerSpawn = 202244, HighShamanSpawn = 202245;
Position const FirstFocusPosition{-7199.92f, 4717.62f, -594.558f};
Position const SecondFocusPosition{-7298.87f, 5278.54f, -426.723f};
Position const ThirdFocusPosition{-7271.96f, 5075.87f, -241.702f};

struct VisionEntrance
{
    Position const& Focus;
    uint32 (*Quest)(Player const&);
    uint32 Controller;
    uint64 ControllerSpawn;
    uint32 ForceSpell;
    uint32 SummonSpell;
    uint32 Actor;
    uint32 VehicleId;
};

VisionEntrance const InvasionEntrance{FirstFocusPosition, InvasionQuest, FirstController, FirstControllerSpawn,
    ForceFirst, SummonFirst, FirstBattlemaiden, FirstVehicle};

uint32 SlaughterScope(Player const& player)
{
    uint32 const wrapper = SlaughterQuest(player);
    if (player.FindQuestSlot(wrapper) < MAX_QUEST_LOG_SIZE)
        return wrapper;

    if (player.GetQuestRewardStatus(wrapper) && player.FindQuestSlot(SettingAnExample) < MAX_QUEST_LOG_SIZE)
        return SettingAnExample;
    return 0;
}

VisionEntrance const SlaughterEntrance{SecondFocusPosition, SlaughterScope, 41436, 162054, 77566, SummonSecond, SecondBattlemaiden, 812};
VisionEntrance const RiseEntrance{ThirdFocusPosition, RiseQuest, 41484, 162160, 78265, SummonThird, ThirdBattlemaiden, 848};

Creature* FindController(Player& player, VisionEntrance const& entrance)
{
    uint32 const quest = entrance.Quest(player);
    if (!player.IsAlive() || player.GetMapId() != MapId || player.GetZoneId() != Zone || player.GetVehicle() ||
        player.isInFlight() || player.HasPendingTeleport() || !player.IsWithinDist3d(&entrance.Focus, 15.0f) ||
        !quest || player.FindQuestSlot(quest) >= MAX_QUEST_LOG_SIZE ||
        (player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE && (&entrance != &SlaughterEntrance ||
            player.GetQuestStatus(quest) != QUEST_STATUS_COMPLETE)) || (&entrance == &RiseEntrance && !HasActiveRise(player)))
        return nullptr;

    Creature* controller = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entrance.Controller, entrance.ControllerSpawn));
    return controller && controller->IsAlive() && player.InSamePhase(controller) &&
        player.IsWithinDistInMap(controller, 24.0f) && player.IsWithinLOSInMap(controller) ? controller : nullptr;
}

VisionEntrance const* GetBladeEntrance(Player& player)
{
    for (VisionEntrance const* entrance : {&InvasionEntrance, &SlaughterEntrance, &RiseEntrance})
        if (FindController(player, *entrance))
            return entrance;
    return nullptr;
}

void ClearVision(Player& player)
{
    player.RemoveAurasDueToSpell(FirstTerracePhase);
    player.RemoveAurasDueToSpell(SummonFirst);
}

void UpdateAbilities(Player& player, Creature& maiden)
{
    uint32 const charge = player.GetQuestRewardStatus(ReveredLady) ? 76664 : 0;
    if (maiden.m_templateSpells[2] == charge)
        return;

    maiden.m_templateSpells[2] = charge;
    player.VehicleSpellInitialize();
}

void ApplyTerracePhase(Player& player)
{
    if (player.GetAreaId() == NarsholaTerrace && player.GetQuestRewardStatus(ReveredLady) && !player.HasAura(FirstTerracePhase))
        player.CastSpell(&player, FirstTerracePhase, true);
}

bool CanFinishAtFathomLord(Player& player)
{
    if (!GetFirstBattlemaiden(player) || !player.GetQuestRewardStatus(NotSoonForgotten) || !HasActiveInvasion(player))
        return false;

    auto lord = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, FathomLord, FathomLordSpawn));
    return lord && lord->IsAlive() && player.InSamePhase(lord) && player.IsWithinDistInMap(lord, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(lord);
}

class npc_vashjir_first_battlemaiden : public VehicleScript
{
public:
    npc_vashjir_first_battlemaiden() : VehicleScript("npc_vashjir_first_battlemaiden") { }

    void OnAddPassenger(Vehicle* vehicle, Unit* passenger, int8 seat) override
    {
        Player* player = passenger->ToPlayer();
        if (player && seat == 0)
            if (Creature* maiden = GetFirstBattlemaiden(*player); maiden == vehicle->GetBase())
            {
                UpdateAbilities(*player, *maiden);
                ApplyTerracePhase(*player);
            }
    }

    void OnRemovePassenger(Vehicle* vehicle, Unit* passenger) override
    {
        Player* player = passenger->ToPlayer();
        TempSummon* maiden = vehicle->GetBase()->ToTempSummon();
        if (!player || !maiden || maiden->GetSummonerGUID() != player->GetGUID())
            return;

        ClearVision(*player);
        maiden->DespawnOrUnsummon(100ms);
        player->AddDelayedEvent(100, [player]()
        {
            if (player->IsInWorld() && player->IsAlive() && player->GetMapId() == MapId &&
                player->GetZoneId() == Zone && !player->GetVehicle() && !player->HasPendingTeleport())
                player->CastSpell(player, ReturnFirst, true);
        });
    }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void UpdateLifecycle(uint32 diff) override
        {
            Unit* driver = me->GetVehicleKit()->GetPassenger(0);
            Player* passenger = driver ? driver->ToPlayer() : nullptr;
            if (!passenger)
            {
                if (!_boarded && _boardingWindow <= diff)
                    me->DespawnOrUnsummon();
                else if (!_boarded)
                    _boardingWindow -= diff;
                return;
            }

            _boarded = true;
            if (!HasActiveInvasion(*passenger) || passenger->GetZoneId() != Zone || !passenger->IsAlive())
            {
                passenger->ExitVehicle();
                return;
            }

            ApplyTerracePhase(*passenger);
            if (CanFinishAtFathomLord(*passenger))
                passenger->CastSpell(passenger, FirstVisionCredit, true);
        }

    private:
        bool _boarded = false;
        uint32 _boardingWindow = 3000;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

void ClearSecondVision(Player& player)
{
    player.RemoveAurasDueToSpell(SecondTerracePhase);
    player.RemoveAurasDueToSpell(SummonSecond);
}

bool IsAtSecondLady(Player& player, uint64 spawn)
{
    auto lady = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, SecondLady, spawn));
    return lady && lady->IsAlive() && player.InSamePhase(lady) && player.IsWithinDistInMap(lady, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(lady);
}

bool CanWitnessCulmination(Player& player)
{
    return GetSecondBattlemaiden(player) && HasActiveSlaughter(player) && player.GetQuestRewardStatus(NoTrespassForgiven) &&
        player.GetQuestRewardStatus(ChosenBurden) && player.GetQuestRewardStatus(Culmination) && IsAtSecondLady(player, CulminationLadySpawn);
}

class condition_vashjir_second_vision : public ConditionScript
{
public:
    condition_vashjir_second_vision() : ConditionScript("condition_vashjir_second_vision") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        Player* player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        if (!player || !GetSecondBattlemaiden(*player))
            return false;

        if (condition->SourceEntry == 25858)
            return HasActiveSlaughter(*player) && IsAtSecondLady(*player, ArrivalLadySpawn);
        if (condition->SourceEntry == Culmination)
            return HasActiveSlaughter(*player) && player->GetQuestRewardStatus(NoTrespassForgiven) &&
                player->GetQuestRewardStatus(ChosenBurden) && IsAtSecondLady(*player, CulminationLadySpawn);
        return HasActiveSlaughter(*player) || player->GetQuestStatus(SlaughterQuest(*player)) == QUEST_STATUS_COMPLETE;
    }
};

class npc_vashjir_second_battlemaiden : public VehicleScript
{
public:
    npc_vashjir_second_battlemaiden() : VehicleScript("npc_vashjir_second_battlemaiden") { }

    void OnRemovePassenger(Vehicle* vehicle, Unit* passenger) override
    {
        Player* player = passenger->ToPlayer();
        TempSummon* maiden = vehicle->GetBase()->ToTempSummon();
        if (!player || !maiden || maiden->GetSummonerGUID() != player->GetGUID())
            return;

        ClearSecondVision(*player);
        maiden->DespawnOrUnsummon(100ms);
        player->AddDelayedEvent(100, [player]()
        {
            if (!player->IsInWorld() || !player->IsAlive() || player->GetMapId() != MapId ||
                player->GetZoneId() != Zone || player->GetVehicle() || player->HasPendingTeleport())
                return;

            player->CastSpell(player, ReturnSecond, true);
        });
    }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void UpdateLifecycle(uint32 diff) override
        {
            Unit* driver = me->GetVehicleKit()->GetPassenger(0);
            Player* passenger = driver ? driver->ToPlayer() : nullptr;
            if (!passenger)
            {
                if (_boardingWindow <= diff)
                    me->DespawnOrUnsummon();
                else
                    _boardingWindow -= diff;
                return;
            }

            QuestStatus const status = passenger->GetQuestStatus(SlaughterScope(*passenger));
            if ((status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE) ||
                passenger->GetZoneId() != Zone || !passenger->IsAlive())
            {
                passenger->ExitVehicle();
                return;
            }

            if (passenger->GetAreaId() == NarsholaTerrace && passenger->GetQuestRewardStatus(NoTrespassForgiven) &&
                !passenger->HasAura(SecondTerracePhase))
                passenger->CastSpell(passenger, SecondTerracePhase, true);

            if (CanWitnessCulmination(*passenger))
                passenger->CastSpell(passenger, SecondVisionCredit, true);
        }

    private:
        uint32 _boardingWindow = 3000;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class go_vashjir_narshola_ward : public GameObjectScript
{
public:
    go_vashjir_narshola_ward() : GameObjectScript("go_vashjir_narshola_ward") { }

    struct AI : GameObjectAI
    {
        explicit AI(GameObject* object) : GameObjectAI(object) { }

        bool CanActivate(Player const& player) const
        {
            return player.IsAlive() && GetFirstBattlemaiden(player) && HasActiveInvasion(player) &&
                player.GetQuestStatus(WardQuest) == QUEST_STATUS_INCOMPLETE &&
                player.IsWithinDistInMap(go, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(go);
        }

        bool GossipUse(Player* player) override { return !CanActivate(*player); }
    };

    GameObjectAI* GetAI(GameObject* object) const override { return new AI(object); }
};

class spell_vashjir_narshola_ward_credit : public SpellScript
{
    PrepareSpellScript(spell_vashjir_narshola_ward_credit);

    void Credit(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* player = GetHitPlayer();
        // The goober's temporary trigger keeps the player who used it as the original caster.
        if (!player || player != GetOriginalCaster() || !GetFirstBattlemaiden(*player) || !HasActiveInvasion(*player) ||
            player->GetQuestStatus(WardQuest) != QUEST_STATUS_INCOMPLETE)
            return;

        if (Group* group = player->GetGroup())
        {
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
            {
                Player* member = reference->getSource();
                if (member && member->IsAlive() && player->InSamePhase(member) && member->IsAtGroupRewardDistance(player) &&
                    GetFirstBattlemaiden(*member) && HasActiveInvasion(*member) && member->GetQuestStatus(WardQuest) == QUEST_STATUS_INCOMPLETE)
                    member->KilledMonsterCredit(WardCredit);
            }
        }
        else
            player->KilledMonsterCredit(WardCredit);
    }

    void Register() override { OnEffectHitTarget += SpellEffectFn(spell_vashjir_narshola_ward_credit::Credit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2); }
};

class npc_vashjir_varkul : public CreatureScript
{
public:
    npc_vashjir_varkul() : CreatureScript("npc_vashjir_varkul") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        bool IsFightingPlayer(Unit* attacker) const
        {
            Player* owner = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            return owner && GetFirstBattlemaiden(*owner) && owner->InSamePhase(me) &&
                owner->GetQuestStatus(NotSoonForgotten) == QUEST_STATUS_INCOMPLETE;
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
        {
            if (!IsFightingPlayer(attacker))
                damage = 0;
        }

        void EnterCombat(Unit* /*target*/) override
        {
            _events.ScheduleEvent(1, 5s);
            _events.ScheduleEvent(2, 1s);
        }

        void Reset() override { _events.Reset(); }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;
            if (!IsFightingPlayer(me->getVictim()))
            {
                EnterEvadeMode();
                return;
            }

            _events.Update(diff);
            switch (_events.ExecuteEvent())
            {
                case 1:
                    DoCastVictim(76895);
                    _events.ScheduleEvent(1, 10s);
                    break;
                case 2:
                    if (Creature* witch = me->FindNearestCreature(41117, 45.0f); witch && !witch->isInCombat() && witch->IsWithinLOSInMap(me))
                        witch->CastSpell(me, 76861, false);
                    _events.ScheduleEvent(2, 3s);
                    break;
            }
            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class spell_vashjir_battlemaiden_blade : public SpellScript
{
    PrepareSpellScript(spell_vashjir_battlemaiden_blade);

    VisionEntrance const* Entrance()
    {
        Player* player = GetCaster()->ToPlayer();
        Item const* blade = GetCastItem();
        return player && blade && blade->GetEntry() == Blade && blade->GetOwnerGUID() == player->GetGUID() ? GetBladeEntrance(*player) : nullptr;
    }

    SpellCastResult CheckCast() { return Entrance() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS; }

    void SelectController(WorldObject*& target)
    {
        auto entrance = Entrance();
        target = entrance ? FindController(*GetCaster()->ToPlayer(), *entrance) : nullptr;
    }

    void Begin(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        GameObject const* focus = GetSpell()->GetFocusObject();
        VisionEntrance const* entrance = Entrance();
        if (!entrance)
            return;

        if (Creature* controller = FindController(*GetCaster()->ToPlayer(), *entrance); controller && controller == GetHitUnit() && focus &&
            focus->GetEntry() == FirstFocus && focus->isSpawned() && focus->IsWithinDist3d(&entrance->Focus, 1.0f) &&
            GetCaster()->IsWithinLOSInMap(focus))
            controller->CastSpell(GetCaster(), entrance->ForceSpell, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_battlemaiden_blade::CheckCast);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_vashjir_battlemaiden_blade::SelectController, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_battlemaiden_blade::Begin, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_vashjir_battlemaiden_avatar : public SpellScript
{
    PrepareSpellScript(spell_vashjir_battlemaiden_avatar);

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* owner = GetCaster()->ToPlayer();
        if (!owner)
            return;

        VisionEntrance const* selected = GetBladeEntrance(*owner);
        if (!selected || GetSpellInfo()->Id != selected->SummonSpell || GetExplTargetUnit() != FindController(*owner, *selected))
            return;
        VisionEntrance const& entrance = *selected;

        for (ObjectGuid const& guid : *owner->GetSummonList(entrance.Actor))
            if (Creature const* existing = ObjectAccessor::GetCreature(*owner, guid); existing && !existing->IsDespawn())
                return;

        SpellEffectInfo const* effect = GetSpellInfo()->GetEffect(index);
        auto properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
        if (!properties || uint32(effect->MiscValue) != entrance.Actor)
            return;

        auto maiden = std::make_unique<TempSummon>(properties, owner, false);
        Map* map = owner->GetMap();
        Position const start = owner->GetPosition();
        if (!maiden->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner->GetPhaseMask(),
                entrance.Actor, entrance.VehicleId, owner->GetTeam(), start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation()))
            return;

        maiden->SetPhaseId(owner->GetPhases(), false);
        maiden->AddPlayerInPersonnalVisibilityList(owner->GetGUID());
        owner->BindQuestObject(entrance.Quest(*owner), maiden.get());
        if (!maiden->HasQuestObjectScope() || !maiden->GetVehicleKit())
            return;

        maiden->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, entrance.SummonSpell);
        maiden->SetHomePosition(start);
        maiden->setActive(true);
        maiden->SetReactState(REACT_PASSIVE);
        maiden->InitStats(0);
        maiden->SetTempSummonType(TEMPSUMMON_DEAD_DESPAWN);
        maiden->SetSwim(true);
        if (!map->AddToMap(static_cast<Creature*>(maiden.get())))
        {
            owner->GetSummonList(entrance.Actor)->remove(maiden->GetGUID());
            return;
        }

        TempSummon* actor = maiden.release();
        actor->InitSummon();
        owner->EnterVehicle(actor, 0, true);
    }

    void Register() override { OnEffectHit += SpellEffectFn(spell_vashjir_battlemaiden_avatar::Summon, EFFECT_0, SPELL_EFFECT_SUMMON); }
};

class spell_vashjir_first_vision_reward : public SpellScript
{
    PrepareSpellScript(spell_vashjir_first_vision_reward);

    SpellCastResult CheckCast()
    {
        auto player = GetCaster()->ToPlayer();
        return player && CanFinishAtFathomLord(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void ReturnAfterCredit()
    {
        if (Player* player = GetHitPlayer(); player && player == GetCaster() && GetFirstBattlemaiden(*player) &&
            player->GetQuestStatus(InvasionQuest(*player)) == QUEST_STATUS_COMPLETE)
            player->ExitVehicle();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_first_vision_reward::CheckCast);
        AfterHit += SpellHitFn(spell_vashjir_first_vision_reward::ReturnAfterCredit);
    }
};

class spell_vashjir_second_vision_reward : public SpellScript
{
    PrepareSpellScript(spell_vashjir_second_vision_reward);

    SpellCastResult CheckCast()
    {
        auto player = GetCaster()->ToPlayer();
        return player && CanWitnessCulmination(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_vashjir_second_vision_reward::CheckCast); }
};

class npc_vashjir_wavespeaker : public CreatureScript
{
public:
    npc_vashjir_wavespeaker() : CreatureScript("npc_vashjir_wavespeaker") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanReplaceBlade(*player, *creature))
            return false;

        player->PrepareGossipMenu(creature, creature->GetCreatureTemplate()->GossipMenuId, true);
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
            "I need the Battlemaiden's blade to finish the vision.", GOSSIP_SENDER_MAIN, BladeGossip, "", 0);
        player->SendPreparedGossip(creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != BladeGossip)
            return false;

        if (CanReplaceBlade(*player, *creature))
        {
            creature->CastSpell(player, ReplaceBlade, true);
            if (player->HasItemCount(Blade, 1, false))
                player->PlayerTalkClass->SendCloseGossip();
        }
        return true;
    }

private:
    static constexpr uint32 BladeGossip = GOSSIP_ACTION_INFO_DEF + 1;

    static bool CanReplaceBlade(Player const& player, Creature const& creature)
    {
        uint64 const spawn = player.GetTeam() == ALLIANCE ? 161905 : 161907;
        return creature.GetDBTableGUIDLow() == spawn && player.IsAlive() && player.GetMapId() == MapId &&
            !player.GetVehicle() && player.InSamePhase(&creature) && player.IsWithinDistInMap(&creature, INTERACTION_DISTANCE) &&
            player.IsWithinLOSInMap(&creature) && player.GetQuestRewardStatus(SlaughterQuest(player)) &&
            SlaughterScope(player) == SettingAnExample && !player.HasItemCount(Blade, 1, true);
    }
};

class npc_vashjir_high_shaman : public CreatureScript
{
public:
    npc_vashjir_high_shaman() : CreatureScript("npc_vashjir_high_shaman") { }

    struct AI : SmartAI
    {
        explicit AI(Creature* creature) : SmartAI(creature) { SetCombatMove(false); }

        void MoveInLineOfSight(Unit* unit) override
        {
            if (EligiblePlayer(unit))
                SmartAI::MoveInLineOfSight(unit);
        }

        void EnterCombat(Unit* attacker) override
        {
            Player* player = EligiblePlayer(attacker);
            if (!player || !_owner.IsEmpty())
                return;

            _owner = player->GetGUID();
            _attempt = player->GetQuestCancellationReceipt(SettingAnExample);
            SmartAI::EnterCombat(attacker);
            me->GetMotionMaster()->MoveFollow(GetSecondBattlemaiden(*player), PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
        {
            if (attacker == me && _delivered)
                return;

            Player* player = EligiblePlayer(attacker);
            if (!player || (!_owner.IsEmpty() && _owner != player->GetGUID() && !IsEligibleGroupMember(*player)))
                damage = 0;
            else if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
        }

        void EnterEvadeMode() override
        {
            // SmartAI's combat update can lose its melee victim while this living target follows its rider.
            if (!_delivered && !CurrentOwner())
                SmartAI::EnterEvadeMode();
        }

        void UpdateLifecycle(uint32 diff) override
        {
            if (_owner.IsEmpty())
                return;

            if (_delivered)
            {
                if (_remaining <= diff)
                {
                    TC_LOG_WARN("scripts.ai", "Vashj'ir: the executioner's final order did not reach the bound High-Shaman.");
                    Reset();
                    SmartAI::EnterEvadeMode();
                }
                else
                    _remaining -= diff;
                return;
            }

            Player* player = CurrentOwner();
            if (!player || _remaining <= diff)
            {
                Reset();
                EnterEvadeMode();
                return;
            }
            _remaining -= diff;

            if (_retry > diff)
            {
                _retry -= diff;
                return;
            }
            _retry = 1000;
            if (Creature* executioner = FindExecutioner(); executioner && IsAtExecutioner(*executioner, *player))
            {
                me->GetMotionMaster()->Clear();
                me->StopMoving();
                executioner->CastSpell(me, BindHighShaman, true);
            }
            else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(GetSecondBattlemaiden(*player), PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id != BindHighShaman)
            {
                SmartAI::SpellHit(caster, spell);
                return;
            }

            Player* player = CurrentOwner();
            Creature* executioner = FindExecutioner();
            if (_delivered || !player || !executioner || executioner != caster || !IsAtExecutioner(*executioner, *player))
                return;

            SmartAI::SpellHit(caster, spell);
            if (!me->HasAura(BoundHighShaman))
                return;

            _delivered = true;
            _remaining = 25000;
            executioner->AI()->SetData(1, 1);
            if (Group* group = player->GetGroup())
            {
                for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                    if (Player* member = EligiblePlayer(reference->getSource()); member && member->InSamePhase(player) &&
                        member->IsAtGroupRewardDistance(me))
                        member->KilledMonsterCredit(Executioner);
            }
            else
                player->KilledMonsterCredit(Executioner);
        }

        void SetData(uint32 id, uint32 value) override
        {
            if (id == 2 && value == 2 && !_delivered)
                return;
            SmartAI::SetData(id, value);
        }

        void Reset() override
        {
            _owner.Clear();
            _attempt.reset();
            _delivered = false;
            _remaining = 90000;
            _retry = 0;
            SmartAI::Reset();
        }

    private:
        Player* EligiblePlayer(Unit* unit) const
        {
            Player* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            return player && player->IsAlive() && player->InSamePhase(me) && GetSecondBattlemaiden(*player) &&
                player->GetQuestStatus(SettingAnExample) == QUEST_STATUS_INCOMPLETE ? player : nullptr;
        }

        Player* CurrentOwner() const
        {
            if (!_attempt || _attempt->load())
                return nullptr;

            Player* player = EligiblePlayer(ObjectAccessor::GetPlayer(*me, _owner));
            return player && player->IsWithinDistInMap(me, 90.0f) ? player : nullptr;
        }

        bool IsEligibleGroupMember(Player& player) const
        {
            Player* owner = CurrentOwner();
            return owner && owner->IsInSameGroupWith(&player) && player.IsAtGroupRewardDistance(me);
        }

        Creature* FindExecutioner() const
        {
            auto actor = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Executioner, ExecutionerSpawn));
            return actor && actor->IsAlive() && actor->IsAIEnabled ? actor : nullptr;
        }

        bool IsAtExecutioner(Creature& actor, Player& player) const
        {
            return me->InSamePhase(&actor) && me->IsWithinDistInMap(&actor, 9.0f) && me->IsWithinLOSInMap(&actor) &&
                player.IsWithinDistInMap(&actor, 15.0f);
        }

        ObjectGuid _owner;
        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        bool _delivered = false;
        uint32 _remaining = 90000;
        uint32 _retry = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return creature->GetDBTableGUIDLow() == HighShamanSpawn ? new AI(creature) : new SmartAI(creature);
    }
};

#include "vashjir_rise_from_deep.h"
#include "vashjir_wake_of_destruction.h"
#include "vashjir_damplight_vision.h"
#include "vashjir_damplight_defense.h"
#include "vashjir_losing_ground.h"
#include "vashjir_nespirah_escape.h"
#include "vashjir_rescue_balloon.h"
#include "vashjir_terrace_wavespeaker.h"
#include "vashjir_nespirah_contact.h"
#include "vashjir_deepseeker_crab.h"
#include "vashjir_idrakess_ritual.h"

class vashjir_first_vision : public PlayerScript
{
public:
    vashjir_first_vision() : PlayerScript("vashjir_first_vision") { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != ReveredLady)
            return;

        Creature* maiden = GetFirstBattlemaiden(*player);
        if (!maiden || !HasActiveInvasion(*player))
            return;

        UpdateAbilities(*player, *maiden);
        ApplyTerracePhase(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (GetFirstBattlemaiden(*player))
        {
            player->ExitVehicle();
            player->NearTeleportTo(FirstFocusPosition);
        }
        else if (GetSecondBattlemaiden(*player))
        {
            player->ExitVehicle();
            player->NearTeleportTo(SecondFocusPosition);
        }
        else if (GetThirdBattlemaiden(*player))
        {
            player->ExitVehicle();
            player->NearTeleportTo(ThirdFocusPosition);
        }
        ClearVision(*player);
        ClearSecondVision(*player);
        RiseFromDeep::ClearPhases(*player);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        ClearVision(*player);
        ClearSecondVision(*player);
        RiseFromDeep::ClearPhases(*player);
        RiseFromDeep::RepairIncompleteQuestLog(*player);
    }
};
}

void AddSC_vashjir_rescue_balloon()
{
    new at_vashjir_rescue_balloon();
    RegisterCreatureAI(npc_vashjir_rescue_balloon);
}

void AddSC_vashjir_disguise()
{
    using namespace VashjirDisguise;
    new npc_vashjir_disguise_engineer();
    RegisterCreatureAI(npc_vashjir_disguise_avatar);
    new player_vashjir_disguise();
}

void AddSC_vashjir_oil_pump()
{
    using namespace VashjirOilPump;
    RegisterCreatureAI(npc_vashjir_oil_wildlife);
    RegisterSpellScript(spell_vashjir_extract_oil);
}

void AddSC_vashjir_fuel_station()
{
    new VashjirFuelStation::go_vashjir_fuel_station();
}

void AddSC_vashjir_wilhai()
{
    using namespace VashjirWilhai;
    RegisterCreatureAI(npc_vashjir_tentacle_horror);
    RegisterCreatureAI(npc_vashjir_wilhai);
    RegisterSpellScript(spell_vashjir_shrinkage_totem);
    RegisterSpellScript(spell_vashjir_shrinkage_beam);
}

void AddSC_vashjir_ickthys()
{
    using namespace VashjirIckthys;
    RegisterCreatureAI(npc_vashjir_ickthys);
    new go_vashjir_luring_totem();
}

void AddSC_vashjir_torrent()
{
    using namespace VashjirTorrent;
    RegisterSpellScript(spell_vashjir_attuned_runestone);
    RegisterCreatureAI(npc_vashjir_possessed_torrent);
}

void AddSC_vashjir_prisoners()
{
    using namespace VashjirPrisoners;
    new npc_vashjir_twilight_prisoner();
    RegisterGameObjectAI(go_vashjir_twilight_cage);
    RegisterSpellScript(spell_vashjir_twilight_cage_opening);
}

void AddSC_zone_vashjir()
{
    using namespace RiseFromDeep;
    new npc_vashjir_first_battlemaiden();
    new npc_vashjir_second_battlemaiden();
    new npc_vashjir_high_shaman();
    new npc_vashjir_wavespeaker();
    new condition_vashjir_second_vision();
    new npc_vashjir_third_battlemaiden();
    new condition_vashjir_third_vision();
    new npc_vashjir_temple_orders();
    new npc_vashjir_guard_opponent();
    new npc_vashjir_varkul();
    new go_vashjir_narshola_ward();
    new vashjir_first_vision();
    RegisterCreatureAI(npc_vashjir_dominated_shark);
    RegisterSpellAndAuraScriptPair(spell_vashjir_orb_of_suggestion, spell_vashjir_orb_of_suggestion_aura);
    RegisterSpellScript(spell_vashjir_eat_naga);
    RegisterSpellScript(spell_vashjir_shark_return);
    RegisterCreatureAI(npc_vashjir_gadra_spirit);
    new player_vashjir_damplight_vision();
    RegisterCreatureAI(npc_vashjir_damplight_defense);
    RegisterCreatureAI(npc_vashjir_damplight_attacker);
    RegisterCreatureAI(npc_vashjir_damplight_fathom_lord);
    RegisterSpellScript(spell_vashjir_damplight_tsunami);
    new player_vashjir_damplight_defense();
    new npc_vashjir_earthmender_duarn();
    RegisterCreatureAI(npc_vashjir_erunak_escape_guide);
    RegisterCreatureAI(npc_vashjir_swiftfin_escape);
    RegisterSpellScript(spell_vashjir_swiftfin_launch);
    RegisterSpellScript(spell_vashjir_swiftfin_instruction);
    RegisterCreatureAI(npc_vashjir_injured_lookout);
    RegisterCreatureAI(npc_vashjir_losing_ground_seahorse);
    AddSC_vashjir_rescue_balloon();
    AddSC_vashjir_disguise();
    AddSC_vashjir_oil_pump();
    AddSC_vashjir_fuel_station();
    AddSC_vashjir_wilhai();
    AddSC_vashjir_ickthys();
    AddSC_vashjir_torrent();
    AddSC_vashjir_prisoners();
    RegisterCreatureAI(npc_vashjir_terrace_handoff);
    RegisterCreatureAI(npc_vashjir_terrace_wavespeaker);
    RegisterSpellScript(spell_vashjir_terrace_handoff);
    RegisterCreatureAI(npc_vashjir_deepseeker_crab);
    RegisterSpellScript(spell_vashjir_hurl_crab_net);
    RegisterCreatureAI(npc_vashjir_overseer_idrakess);
    RegisterCreatureAI(npc_vashjir_idrakess_mistress);
    RegisterSpellScript(spell_vashjir_remove_idrakess_sphere);
    RegisterSpellScript(spell_vashjir_battlemaiden_blade);
    RegisterSpellScript(spell_vashjir_battlemaiden_avatar);
    RegisterSpellScript(spell_vashjir_first_vision_reward);
    RegisterSpellScript(spell_vashjir_second_vision_reward);
    RegisterSpellScript(spell_vashjir_temple_orders);
    RegisterSpellScript(spell_vashjir_final_phase_master);
    RegisterSpellScript(spell_vashjir_bridge_checkpoint);
    RegisterSpellScript(spell_vashjir_third_vision_reward);
    RegisterSpellScript(spell_vashjir_narshola_ward_credit);
}
