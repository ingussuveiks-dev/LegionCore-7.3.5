#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellScript.h"
#include "VashjirBattlemaiden.h"

namespace
{
using namespace VashjirBattlemaiden;

constexpr uint32 ReveredLady = 25620;
constexpr uint32 Blade = 55171, FirstFocus = 202699, FirstController = 41160, FirstControllerSpawn = 162168;
constexpr uint32 FirstVehicle = 694, ForceFirst = 77293;
constexpr uint32 FirstVisionCredit = 77283, ReturnFirst = 77287, FirstTerracePhase = 77359;
constexpr uint32 FathomLord = 41049, FathomLordSpawn = 910800;
constexpr uint32 NarsholaTerrace = 5090, WardCredit = 41155;
Position const FirstFocusPosition{-7199.92f, 4717.62f, -594.558f};

Creature* FindController(Player& player)
{
    if (!player.IsAlive() || player.GetMapId() != MapId || player.GetZoneId() != Zone ||
        !HasActiveInvasion(player) || player.GetVehicle() || player.isInFlight() || player.HasPendingTeleport() ||
        !player.IsWithinDist3d(&FirstFocusPosition, 15.0f))
        return nullptr;

    Creature* controller = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, FirstController, FirstControllerSpawn));
    return controller && controller->IsAlive() && player.InSamePhase(controller) &&
        player.IsWithinDistInMap(controller, 24.0f) && player.IsWithinLOSInMap(controller) ? controller : nullptr;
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

    Creature* Controller()
    {
        Player* player = GetCaster()->ToPlayer();
        Item const* blade = GetCastItem();
        return player && blade && blade->GetEntry() == Blade && blade->GetOwnerGUID() == player->GetGUID() ? FindController(*player) : nullptr;
    }

    SpellCastResult CheckCast() { return Controller() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS; }
    void SelectController(WorldObject*& target) { target = Controller(); }

    void Begin(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        GameObject const* focus = GetSpell()->GetFocusObject();
        if (Creature* controller = Controller(); controller && controller == GetHitUnit() && focus &&
            focus->GetEntry() == FirstFocus && focus->isSpawned() && focus->IsWithinDist3d(&FirstFocusPosition, 1.0f) &&
            GetCaster()->IsWithinLOSInMap(focus))
            controller->CastSpell(GetCaster(), ForceFirst, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_battlemaiden_blade::CheckCast);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_vashjir_battlemaiden_blade::SelectController, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_battlemaiden_blade::Begin, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_vashjir_first_battlemaiden : public SpellScript
{
    PrepareSpellScript(spell_vashjir_first_battlemaiden);

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* owner = GetCaster()->ToPlayer();
        Creature* controller = owner ? FindController(*owner) : nullptr;
        if (!controller || GetExplTargetUnit() != controller)
            return;

        for (ObjectGuid const& guid : *owner->GetSummonList(FirstBattlemaiden))
            if (Creature const* existing = ObjectAccessor::GetCreature(*owner, guid); existing && !existing->IsDespawn())
                return;

        SpellEffectInfo const* effect = GetSpellInfo()->GetEffect(index);
        auto properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
        if (!properties || effect->MiscValue != FirstBattlemaiden)
            return;

        auto maiden = std::make_unique<TempSummon>(properties, owner, false);
        Map* map = owner->GetMap();
        Position const start = owner->GetPosition();
        if (!maiden->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner->GetPhaseMask(),
                FirstBattlemaiden, FirstVehicle, owner->GetTeam(), start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation()))
            return;

        maiden->SetPhaseId(owner->GetPhases(), false);
        maiden->AddPlayerInPersonnalVisibilityList(owner->GetGUID());
        owner->BindQuestObject(InvasionQuest(*owner), maiden.get());
        if (!maiden->HasQuestObjectScope() || !maiden->GetVehicleKit())
            return;

        maiden->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonFirst);
        maiden->SetHomePosition(start);
        maiden->setActive(true);
        maiden->SetReactState(REACT_PASSIVE);
        maiden->InitStats(0);
        maiden->SetTempSummonType(TEMPSUMMON_DEAD_DESPAWN);
        maiden->SetSwim(true);
        if (!map->AddToMap(static_cast<Creature*>(maiden.get())))
        {
            owner->GetSummonList(FirstBattlemaiden)->remove(maiden->GetGUID());
            return;
        }

        TempSummon* actor = maiden.release();
        actor->InitSummon();
        owner->EnterVehicle(actor, 0, true);
    }

    void Register() override { OnEffectHit += SpellEffectFn(spell_vashjir_first_battlemaiden::Summon, EFFECT_0, SPELL_EFFECT_SUMMON); }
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
        ClearVision(*player);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override { ClearVision(*player); }
};
}

void AddSC_zone_vashjir()
{
    new npc_vashjir_first_battlemaiden();
    new npc_vashjir_varkul();
    new go_vashjir_narshola_ward();
    new vashjir_first_vision();
    RegisterSpellScript(spell_vashjir_battlemaiden_blade);
    RegisterSpellScript(spell_vashjir_first_battlemaiden);
    RegisterSpellScript(spell_vashjir_first_vision_reward);
    RegisterSpellScript(spell_vashjir_narshola_ward_credit);
}
