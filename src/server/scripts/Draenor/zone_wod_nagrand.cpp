#include "BrokenPrecipice.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "DraenorTormmok.h"
#include "DynamicTree.h"
#include "Garrison.h"
#include "GossipDef.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Item.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestDef.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SmartScript.h"
#include "Spell.h"
#include "SpellScript.h"
#include "StonecragArchaeology.h"
#include "TemporarySummon.h"
#include <array>
#include <mutex>

namespace
{
using namespace BrokenPrecipice;

constexpr uint32 GreblinLanding = 1;
Position const RescueLanding(3995.0f, 7060.0f, 66.686f, 0.421459f);
constexpr uint32 BrokyoQuest = 35973;
constexpr uint32 Brokyo = 83655;
constexpr uint32 Possession = 83750;
constexpr uint32 Ring = 114121;
constexpr uint32 ProvokeCredit = 177989;
constexpr uint64 BrokyoSpawn = 322405;
constexpr uint64 PossessionSpawn = 322399;
constexpr uint32 BrokyoLanding = 1;

namespace TormmokSword
{
constexpr uint32 AllianceQuest = 37126;
constexpr uint32 HordeQuest = 37180;
constexpr uint32 Vizier = 87538;
constexpr uint32 Sword = 87541;
constexpr uint64 SwordSpawn = 322394;
constexpr uint32 SwordItem = 118545;
constexpr uint32 RecoveredSwordAppearanceItem = 112011;
}

namespace
{
constexpr uint32 NewStrength = 36947;
constexpr uint32 TormmokAvatar = 174197;
constexpr uint32 MortalStrike = 177883;
constexpr uint32 Recklessness = 177884;
constexpr uint32 GetDown = 175890;
constexpr float BodyguardFollowAngle = static_cast<float>(PET_FOLLOW_ANGLE);

bool HasMasterOfArms(Player const& owner)
{
    return owner.GetQuestRewardStatus(TormmokSword::AllianceQuest) || owner.GetQuestRewardStatus(TormmokSword::HordeQuest);
}

Player* FieldTormmokOwner(Creature& actor)
{
    if (actor.GetEntry() != DraenorTormmok::FieldActor || actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != DraenorTormmok::Summon)
        return nullptr;
    auto* summon = actor.ToTempSummon();
    auto* summoner = summon ? summon->GetSummoner() : nullptr;
    auto* owner = summoner ? summoner->ToPlayer() : nullptr;
    return owner && owner->IsInWorld() && actor.IsInMap(owner) && owner->HasAura(DraenorTormmok::Maintain) ? owner : nullptr;
}

void RefreshTormmokServices(Creature& actor, Player const& owner)
{
    if (HasMasterOfArms(owner))
    {
        // The native 175311 attachment uses this NPC weapon's item appearance.
        if (actor.GetVirtualItemId(0) != TormmokSword::RecoveredSwordAppearanceItem)
            actor.SetVirtualItem(0, TormmokSword::RecoveredSwordAppearanceItem);
        actor.SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_REPAIR);
    }
    else
        actor.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_REPAIR);
}

struct TormmokBodyguardAI final : ScriptedAI
{
    explicit TormmokBodyguardAI(Creature* actor) : ScriptedAI(actor) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || FieldTormmokOwner(*me) != owner)
            return;

        me->SetReactState(REACT_DEFENSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        RefreshTormmokServices(*me, *owner);
        me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, BodyguardFollowAngle);
    }

    void MoveInLineOfSight(Unit*) override { }

    void UpdateAI(uint32) override
    {
        auto* owner = FieldTormmokOwner(*me);
        if (!owner || !me->InSamePhase(owner))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (owner->HasPendingTeleport() || owner->IsFlying() || owner->GetVehicle() || !owner->IsAlive())
        {
            if (me->isInCombat())
                me->CombatStop(true);
            return;
        }

        Unit* target = owner->getVictim();
        if (!IsNearbyEnemy(*owner, target))
            target = owner->getAttackerForHelper();
        if (!IsNearbyEnemy(*owner, target))
            target = me->getAttackerForHelper();

        if (IsNearbyEnemy(*owner, target))
        {
            if (me->getVictim() != target)
                AttackStart(target);
            if (owner->HealthBelowPct(50) && me->GetExactDist(owner) <= 30.f && CastCombatSpell(*owner, GetDown))
                return;
            if (!_usedAvatar && owner->GetQuestRewardStatus(NewStrength) && me->IsWithinMeleeRange(target) && !me->HasAura(TormmokAvatar))
                if (me->CastSpell(me, TormmokAvatar, false) == SPELL_CAST_OK)
                {
                    _usedAvatar = true;
                    return;
                }
            if (me->IsWithinMeleeRange(target))
                if (CastCombatSpell(*me, Recklessness) || CastCombatSpell(*target, MortalStrike))
                    return;
            DoMeleeAttackIfReady();
            return;
        }

        if (me->isInCombat())
            me->CombatStop(true);
        _usedAvatar = false;
        if (!me->IsWithinDistInMap(owner, 60.f) && !owner->IsFalling() && !owner->GetTransport())
            me->NearTeleportTo(owner->GetNearPosition(PET_FOLLOW_DIST, BodyguardFollowAngle));
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, BodyguardFollowAngle);
    }

    void JustDied(Unit*) override
    {
        if (auto* owner = FieldTormmokOwner(*me))
        {
            // Self-cast preserves the native one-hour aura across logout.
            owner->CastSpell(owner, DraenorTormmok::Defeated, true);
            owner->CastSpell(owner, DraenorTormmok::RemoveDefeatedSummon, true);
        }
    }

private:
    bool CastCombatSpell(Unit& target, uint32 spell)
    {
        if (me->HasCreatureSpellCooldown(spell) || me->CastSpell(&target, spell, false) != SPELL_CAST_OK)
            return false;
        me->AddCreatureSpellCooldown(spell);
        return true;
    }

    bool IsNearbyEnemy(Player const& owner, Unit const* target) const
    {
        return target && target->IsAlive() && owner.IsWithinDistInMap(target, 30.f) &&
            me->IsWithinDistInMap(&owner, 35.f) && me->IsValidAttackTarget(target);
    }

    bool _usedAvatar = false;
};

class npc_wod_tormmok_bodyguard final : public CreatureScript
{
public:
    npc_wod_tormmok_bodyguard() : CreatureScript("npc_wod_tormmok_bodyguard") { }

    CreatureAI* GetAI(Creature* actor) const override { return new TormmokBodyguardAI(actor); }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (FieldTormmokOwner(*actor) != player)
            return false;

        RefreshTormmokServices(*actor, *player);
        player->PrepareGossipMenu(actor, player->GetDefaultGossipMenuForSource(actor), true);
        if (HasMasterOfArms(*player))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::Vendor, "I need repairs.", GOSSIP_SENDER_MAIN, Repair);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Return to the barracks.", GOSSIP_SENDER_MAIN, DraenorTormmok::EndTracking);
        player->SendPreparedGossip(actor);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (FieldTormmokOwner(*actor) != player || sender != GOSSIP_SENDER_MAIN || !player->IsWithinLOSInMap(actor))
            return false;
        if (action == Repair && HasMasterOfArms(*player))
            player->GetSession()->SendListInventory(actor->GetGUID());
        else if (action == DraenorTormmok::EndTracking && !player->isInCombat() && !actor->isInCombat())
        {
            player->CLOSE_GOSSIP_MENU();
            DraenorTormmok::Dismiss(*player);
        }
        return true;
    }

private:
    static constexpr uint32 Repair = 174886;
};

class player_wod_tormmok_bodyguard final : public PlayerScript
{
public:
    player_wod_tormmok_bodyguard() : PlayerScript("player_wod_tormmok_bodyguard") { }

    void OnMapChanged(Player* player) override { UpdateService(player); }
    void OnLogin(Player* player) override { UpdateService(player); }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != TormmokSword::AllianceQuest && quest->GetQuestId() != TormmokSword::HordeQuest)
            return;
        if (auto* actor = DraenorTormmok::FindFieldActor(*player))
            RefreshTormmokServices(*actor, *player);
    }

private:
    static void UpdateService(Player* player)
    {
        if (auto* garrison = player->GetGarrison())
            garrison->UpdateTormmokService();
    }
};
}

class npc_wod_tormmok_barracks final : public CreatureScript
{
public:
    npc_wod_tormmok_barracks() : CreatureScript("npc_wod_tormmok_barracks") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        auto* garrison = player->GetGarrison();
        if (!garrison || !garrison->CanCallTormmok(*actor))
            return false;

        player->PrepareGossipMenu(actor, player->GetDefaultGossipMenuForSource(actor), true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Come with me to patrol Draenor.", GOSSIP_SENDER_MAIN, DraenorTormmok::Maintain);
        player->SendPreparedGossip(actor);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != DraenorTormmok::Maintain)
            return false;

        if (auto* garrison = player->GetGarrison())
            if (garrison->CallTormmok(*actor))
                player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

class spell_wod_tormmok_reclaim_sword final : public SpellScript
{
    PrepareSpellScript(spell_wod_tormmok_reclaim_sword);

    SpellCastResult CheckSword()
    {
        using namespace TormmokSword;
        auto* player = GetCaster()->ToPlayer();
        if (!player || !player->IsInWorld() || player->GetMapId() != BrokenPrecipice::MapId || !player->IsAlive() ||
            player->IsSpectator() || player->HasPendingTeleport())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        uint32 const quest = player->GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
        if (player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || !player->GetQuestObjectiveData(quest, Vizier) ||
            player->HasItemCount(SwordItem, 1, true) || !player->GetQuestRewardStatus(DraenorTormmok::TrackingQuest) ||
            !DraenorTormmok::FindFieldActor(*player))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        // The sword has alternate display models with different combat reach. Measure from its placement.
        auto* sword = player->GetMap()->GetCreature(GetOriginalTargetGUID());
        if (!sword || sword->GetEntry() != Sword || sword->GetDBTableGUIDLow() != SwordSpawn ||
            !sword->IsAlive() || sword->IsDespawn() || !sword->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
            !player->IsWithinDistInMap(sword, INTERACTION_DISTANCE, true, true) || !player->IsWithinLOSInMap(sword))
            return SPELL_FAILED_BAD_TARGETS;

        ItemPosCountVec destinations;
        if (auto result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, SwordItem, 1); result != EQUIP_ERR_OK)
        {
            player->SendEquipError(result, nullptr, nullptr, SwordItem);
            return SPELL_FAILED_DONT_REPORT;
        }
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_wod_tormmok_reclaim_sword::CheckSword);
    }
};

struct npc_wod_garrok_farewell : SmartAI
{
    explicit npc_wod_garrok_farewell(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* owner = summoner ? summoner->ToPlayer() : nullptr)
            if (me->GetMapId() == MapId && me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonGarrok)
                attempt = owner->GetQuestCancellationReceipt(QuestId);
        SmartAI::IsSummonedBy(summoner);
    }

    void SetData(uint32 type, uint32 value) override
    {
        SmartAI::SetData(type, value);
        if (type != WitnessCue || value != 1 || !attempt || attempt->load(std::memory_order_acquire))
            return;

        auto* summon = me->ToTempSummon();
        Unit* summoner = summon ? summon->GetSummoner() : nullptr;
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !owner->IsAlive() || owner->HasPendingTeleport() || !me->IsWithinDistInMap(owner, 30.0f) ||
            !owner->InSamePhase(me) || owner->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE ||
            owner->GetQuestCancellationReceipt(QuestId) != attempt ||
            !owner->GetQuestObjectiveData(QuestId, StartedFarewell) || owner->GetQuestObjectiveData(QuestId, WitnessCredit))
            return;

        Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        if (!quest)
            return;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.ObjectID != WitnessCredit || objective.Type != QUEST_OBJECTIVE_MONSTER ||
                objective.Amount != 1 || !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
                continue;

            if (owner->CastSpell(owner, WitnessSpell, true) != SPELL_CAST_OK)
                return;

            // The first conversation objective already completes the quest. Normal kill credit
            // only advances incomplete quests, so publish this optional receipt for its witness.
            if (!owner->GetQuestObjectiveData(QuestId, WitnessCredit))
            {
                owner->SetQuestObjectiveData(quest, &objective, 1);
                owner->SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
            }
            return;
        }
    }

private:
    static constexpr uint32 QuestId = 34941;
    static constexpr uint32 StartedFarewell = 80540;
    static constexpr uint32 SummonGarrok = 162645;
    static constexpr uint32 WitnessCue = 7;
    static constexpr uint32 WitnessCredit = 80658;
    static constexpr uint32 WitnessSpell = 162990;
    std::shared_ptr<QuestCancellationReceipt const> attempt;
};

bool HasRescuedGreblin(Player const& player)
{
    return player.GetQuestRewardStatus(Rescue) || player.GetQuestObjectiveData(Rescue, HangingGreblin) > 0;
}

bool CanRescueGreblin(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetQuestStatus(Rescue) == QUEST_STATUS_INCOMPLETE &&
        !HasRescuedGreblin(player);
}

bool CanReachGlider(Player const& player, GameObject const& glider)
{
    if (!player.InSamePhase(&glider) || !glider.IsWithinDistInMap(&player, glider.GetInteractionDistance()))
        return false;

    // The debris itself covers the end of the interaction ray.
    DynamicTreeCallback collision;
    collision.filter = [&glider](GameObject const* obstacle) { return obstacle != &glider; };
    auto const contact = glider.GetHitSpherePointFor(player.GetPosition());
    return player.GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
        contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ() + 2.0f,
        player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &collision, &player);
}

struct npc_wod_greblin_actors : ScriptedAI
{
    explicit npc_wod_greblin_actors(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const hanging = me->GetEntry() == HangingGreblin && me->GetDBTableGUIDLow() == HangingSpawn;
        bool const rescued = me->GetEntry() == RescuedGreblin && me->GetDBTableGUIDLow() == RescuedSpawn;
        if (me->GetMapId() != MapId || (!hanging && !rescued))
            return true;

        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && HasRescuedGreblin(*player) == rescued;
    }
};

struct go_wod_greblin_glider : GameObjectAI
{
    explicit go_wod_greblin_glider(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (!IsRescueGlider(go->GetMapId(), go->GetEntry(), go->GetDBTableGUIDLow()))
            return false;

        if (!player || player->GetUnitBeingMoved() != player || !CanRescueGreblin(*player) || !go->isSpawned() ||
            !CanReachGlider(*player, *go))
            return true;

        for (ObjectGuid const& guid : *player->GetSummonList(FallingGreblin))
            if (Creature* actor = player->GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return true;

        Creature* greblin = go->FindNearestCreature(HangingGreblin, 8.0f);
        if (greblin && greblin->GetDBTableGUIDLow() == HangingSpawn && greblin->InSamePhase(player))
            greblin->CastSpell(player, ForceUnhook, true);

        return true;
    }
};

struct npc_wod_greblin_fall : ScriptedAI
{
    explicit npc_wod_greblin_fall(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !CanRescueGreblin(*player) || !me->HasQuestObjectScope() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Unhook)
            return;

        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        me->GetMotionMaster()->MoveJump(RescueLanding, 5.0f, 3.0f, GreblinLanding, true);
        // A delayed DespawnOrUnsummon marks the actor despawned immediately.
        me->AddDelayedEvent(8000, [actor = me] { actor->DespawnOrUnsummon(); });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != GreblinLanding || !me->HasQuestObjectScope() ||
            me->IsQuestObjectExpired() || me->GetExactDist(&RescueLanding) > 1.0f)
            return;

        auto* summon = me->ToTempSummon();
        Unit* summoner = summon ? summon->GetSummoner() : nullptr;
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        Creature* receiver = me->FindNearestCreature(RescuedGreblin, 3.0f);
        if (player && CanRescueGreblin(*player) && me->InSamePhase(player) &&
            me->IsWithinDistInMap(player, 20.0f) && receiver && receiver->GetDBTableGUIDLow() == RescuedSpawn)
        {
            player->KilledMonsterCredit(HangingGreblin);
            player->UpdateVisibilityForPlayer();
        }

        me->DespawnOrUnsummon();
    }
};

struct npc_wod_brokyo : ScriptedAI
{
    explicit npc_wod_brokyo(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { _challenger.Clear(); }

    void Provoke(Player& player, Creature const& possession)
    {
        if (!me->IsAlive() || me->isInCombat() || _challenger || !me->InSamePhase(&player) ||
            !me->IsWithinDistInMap(&possession, 70.0f))
            return;

        if (!player.GetQuestObjectiveData(BrokyoQuest, Possession) &&
            player.CastSpell(&player, ProvokeCredit, true) != SPELL_CAST_OK)
            return;

        _challenger = player.GetGUID();
        _landing = possession.GetPosition();
        me->GetMotionMaster()->MoveJump(_landing, 18.0f, 9.0f, BrokyoLanding);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != BrokyoLanding || !_challenger)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _challenger);
        _challenger.Clear();
        if (player && player->IsAlive() && player->CanContact() && me->GetExactDist(&_landing) <= 1.0f &&
            me->IsWithinDistInMap(player, 35.0f) && me->InSamePhase(player) &&
            player->GetQuestStatus(BrokyoQuest) == QUEST_STATUS_INCOMPLETE)
            AttackStart(player);
        else
            EnterEvadeMode();
    }

private:
    ObjectGuid _challenger;
    Position _landing;
};

class npc_wod_brokyo_possession : public CreatureScript
{
public:
    npc_wod_brokyo_possession() : CreatureScript("npc_wod_brokyo_possession") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->GetMapId() != MapId || creature->GetEntry() != Possession ||
            creature->GetDBTableGUIDLow() != PossessionSpawn)
            return false;

        if (!player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(BrokyoQuest) != QUEST_STATUS_INCOMPLETE || !player->InSamePhase(creature) ||
            !player->IsWithinLOSInMap(creature) ||
            (player->GetQuestObjectiveData(BrokyoQuest, Possession) && player->HasItemCount(Ring)))
            return true;

        auto const guid = ObjectGuid::Create<HighGuid::Creature>(MapId, Brokyo, BrokyoSpawn);
        if (Creature* brokyo = creature->GetMap()->GetCreature(guid); brokyo && brokyo->IsAIEnabled)
            if (auto* ai = CAST_AI(npc_wod_brokyo, brokyo->AI()))
                ai->Provoke(*player, *creature);
        return true;
    }
};

struct npc_wod_ring_of_trials_guzrug : SmartAI
{
    explicit npc_wod_ring_of_trials_guzrug(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (me->GetDBTableGUIDLow() != 318430 || me->GetMapId() != MapId || menu != 16416 || option >= Opponents.size())
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        player->PlayerTalkClass->SendCloseGossip();
        if (_expectedOpponent || player->GetQuestStatus(34662 + option) != QUEST_STATUS_INCOMPLETE ||
            !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            !player->InSamePhase(me) || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        _expectedOpponent = Opponents[option];
        _summonTimeout = 5000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        SmartAI::sGossipSelect(player, menu, option);
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (_summonTimeout && summon->GetEntry() == _expectedOpponent)
        {
            _opponent = summon->GetGUID();
            _summonTimeout = 0;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!_expectedOpponent)
            return;

        if (_summonTimeout)
        {
            if (diff < _summonTimeout)
            {
                _summonTimeout -= diff;
                return;
            }
            SmartScriptHolder emptyList;
            GetScript()->SetScript9(emptyList, 0);
        }
        else if (Creature* opponent = me->GetMap()->GetCreature(_opponent); opponent && opponent->IsAlive() && !opponent->IsDespawn())
            return;

        _expectedOpponent = 0;
        _summonTimeout = 0;
        _opponent.Clear();
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

private:
    static constexpr std::array<uint32, 5> Opponents{76702, 82670, 86146, 79690, 79490};
    uint32 _expectedOpponent = 0;
    uint32 _summonTimeout = 0;
    ObjectGuid _opponent;
};

namespace Bazwix
{
constexpr uint32 MapId = 1116, Area = 7052, Caravan = 34598, Goods = 34514, Rescue = 34515, QuestId = 34516;
constexpr uint32 Guide = 79899, Receiver = 79897, Treasure = 230712, SummonGuide = 161280, SummonProperties = 3611;
constexpr uint32 InspectCredit = 86615, DiscoveryCredit = 79965, DiscoverySpell = 159732, ReachTreasure = 1;
Position const TreasurePosition{2594.0f, 5069.0f, 137.08f, 0.0f};

bool IsInSabermaw(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.GetAreaId() == Area;
}

bool HasCaravanAccess(Player const& player)
{
    return player.GetQuestRewardStatus(Caravan) &&
        (player.GetQuestStatus(Goods) != QUEST_STATUS_NONE || player.GetQuestStatus(Rescue) != QUEST_STATUS_NONE);
}

Creature* FindActor(Player& player, uint32 entry)
{
    for (ObjectGuid const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            !actor->IsQuestObjectExpired() && player.InSamePhase(actor) && player.IsWithinDistInMap(actor, 65.0f))
            return actor;
    return nullptr;
}

void Speak(Creature* actor, Player* player, uint8 group)
{
    sCreatureTextMgr->SendChat(actor, group, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}
}

struct npc_wod_bazwix : ScriptedAI
{
    explicit npc_wod_bazwix(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner ? summoner->ToPlayer() : nullptr)
        {
            if (player->IsActiveQuest(Bazwix::QuestId))
                player->BindQuestObject(Bazwix::QuestId, me);
            if (me->GetEntry() == Bazwix::Guide)
                me->GetMotionMaster()->MoveFollow(player, 1.8f, float(M_PI));
        }
    }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == Bazwix::QuestId && player == GetOwner())
        {
            player->BindQuestObject(Bazwix::QuestId, me);
            Bazwix::Speak(me, player, 4);
        }
    }

    void sQuestReward(Player* player, Quest const* quest, uint32 /*choice*/) override
    {
        if (quest->GetQuestId() == Bazwix::QuestId && player == GetOwner())
            Bazwix::Speak(me, player, 0);
    }

    ObjectGuid GetGUID(int32 entry) override
    {
        return entry == Bazwix::Treasure ? _treasure : ObjectGuid::Empty;
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace Bazwix;
        Player* player = GetOwner();
        if (!player || !IsInSabermaw(*player) || !player->IsAlive() || !player->InSamePhase(me) || !player->IsWithinDistInMap(me, 65.0f) ||
            player->GetQuestRewardStatus(QuestId) || IsWrongActor(*player))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (me->GetEntry() != Guide || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !me->HasQuestObjectScope())
            return;

        if (!player->GetQuestObjectiveData(QuestId, InspectCredit))
        {
            if (player->GetExactDist(&TreasurePosition) < 70.0f && !me->GetMap()->GetGameObject(_treasure))
                PublishTreasure(*player);
            return;
        }

        if (player->GetExactDist(&TreasurePosition) > 18.0f)
        {
            if (_arrivalTimer || _walkTimer)
                FollowOwner(*player);
            return;
        }

        if (_arrivalTimer)
        {
            if (diff < _arrivalTimer)
            {
                _arrivalTimer -= diff;
                return;
            }
            _arrivalTimer = 0;
            Speak(me, player, 6);
            me->CastSpell(player, DiscoverySpell, true);
            return;
        }

        if (_walkTimer)
        {
            if (diff < _walkTimer)
                _walkTimer -= diff;
            else
                FollowOwner(*player);
            return;
        }

        _walkTimer = 12000;
        me->GetMotionMaster()->MovePoint(ReachTreasure, TreasurePosition);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        using namespace Bazwix;
        if (type != POINT_MOTION_TYPE || point != ReachTreasure || !_walkTimer || me->GetExactDist(&TreasurePosition) > 2.0f)
            return;
        _walkTimer = 0;
        if (Player* player = GetOwner(); player && IsInSabermaw(*player) && player->IsAlive() &&
            player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player->GetExactDist(&TreasurePosition) <= 18.0f &&
            player->GetQuestObjectiveData(QuestId, InspectCredit) && !player->GetQuestObjectiveData(QuestId, DiscoveryCredit))
        {
            Speak(me, player, 5);
            _arrivalTimer = 1800;
        }
    }

private:
    Player* GetOwner() const
    {
        auto* summon = me->ToTempSummon();
        return summon && summon->GetSummonerGUID().IsPlayer() ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    bool IsWrongActor(Player const& player) const
    {
        auto status = player.GetQuestStatus(Bazwix::QuestId);
        if (me->GetEntry() == Bazwix::Receiver)
            return status != QUEST_STATUS_COMPLETE;
        return status == QUEST_STATUS_COMPLETE || (status == QUEST_STATUS_NONE && !Bazwix::HasCaravanAccess(player));
    }

    void FollowOwner(Player& player)
    {
        _walkTimer = 0;
        _arrivalTimer = 0;
        me->GetMotionMaster()->MoveFollow(&player, 1.8f, float(M_PI));
    }

    void PublishTreasure(Player& player)
    {
        using namespace Bazwix;
        auto treasure = std::make_unique<GameObject>();
        Map* map = me->GetMap();
        if (!treasure->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Treasure, map, me->GetPhaseMask(),
            TreasurePosition, G3D::Quat(0, 0, 0, 1), 100, GO_STATE_READY))
            return;

        treasure->SetPhaseId(me->GetPhases(), false);
        treasure->SetSummonerGUID(me->GetGUID());
        treasure->SetSpawnedByDefault(false);
        treasure->SetRespawnTime(0);
        player.BindQuestObject(QuestId, treasure.get());
        if (!treasure->EnableQuestScopedCollision() || !map->AddToMap(treasure.get()))
        {
            treasure->CleanupsBeforeDelete();
            return;
        }
        _treasure = treasure.release()->GetGUID();
    }

    ObjectGuid _treasure;
    uint32 _walkTimer = 0;
    uint32 _arrivalTimer = 0;
};

struct go_wod_bazwix_treasure : GameObjectAI
{
    explicit go_wod_bazwix_treasure(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        using namespace Bazwix;
        if (!player || !IsInSabermaw(*player) || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            !go->CanTargetQuestObject(player) || !player->canSeeOrDetect(go) || !player->IsWithinLOSInMap(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            player->GetQuestObjectiveData(QuestId, InspectCredit))
            return true;
        Creature* guide = FindActor(*player, Guide);
        return !guide || guide->AI()->GetGUID(Treasure) != go->GetGUID();
    }
};

class player_wod_bazwix : public PlayerScript
{
public:
    player_wod_bazwix() : PlayerScript("player_wod_bazwix") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace Bazwix;
        if (!IsInSabermaw(*player) || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->isInFlight())
            return;
        auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        if (!quest)
            return;
        auto const status = player->GetQuestStatus(QuestId);
        if (status == QUEST_STATUS_NONE && (!HasCaravanAccess(*player) || !player->CanTakeQuest(quest, false)))
            return;
        if (status != QUEST_STATUS_NONE && status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return;
        if (status == QUEST_STATUS_COMPLETE && (!player->GetQuestObjectiveData(QuestId, InspectCredit) || !player->GetQuestObjectiveData(QuestId, DiscoveryCredit)))
            return;

        uint32 const entry = status == QUEST_STATUS_COMPLETE ? Receiver : Guide;
        if (FindActor(*player, entry))
            return;
        {
            std::lock_guard<std::mutex> lock(_mutex);
            uint32& elapsed = _retry[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }

        Position const pos = player->GetNearPosition(2.0f, float(M_PI));
        if (auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties))
            if (auto* actor = player->GetMap()->SummonCreature(entry, pos, properties, 0, player, ObjectGuid::Empty,
                entry == Guide ? SummonGuide : 0, 0, player->GetGUID()))
                actor->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _retry.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _retry;
};

namespace Archaeology
{
using namespace StonecragArchaeology;

constexpr uint32 Gazmolf = 82463, Scanner = 82462, Engineer = 82465, RedShirt = 82416;
constexpr uint32 RelicCue = 84449;
constexpr uint32 SceneEnd = 56000;
constexpr uint32 RecoveringRelic = 1;

bool CanExcavate(Player& player)
{
    return player.GetMapId() == VaultMap && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, RelicCredit);
}

Creature* FindActor(Unit& owner, uint32 entry, uint32 spell)
{
    for (auto const& guid : *owner.GetSummonList(entry))
        if (Creature* actor = owner.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell)
            return actor;
    return nullptr;
}

struct npc_stonecrag_beacon : ScriptedAI
{
    explicit npc_stonecrag_beacon(Creature* creature) : ScriptedAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32) override
    {
        _focus = guid;
        // The native beacon's 30-second lifetime ends before the recovery line.
        me->ToTempSummon()->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
    }
    uint32 GetData(uint32 type) const override { return type == RecoveringRelic && _recoveringRelic; }

    void UpdateLifecycle(uint32 diff) override
    {
        TempSummon* beacon = me->ToTempSummon();
        if (!beacon || me->GetMapId() != VaultMap || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != PlaceBeacon)
            return;

        Unit* summoner = beacon->GetSummoner();
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !owner->IsInWorld() || owner->GetMap() != me->GetMap() || !me->HasQuestObjectScope() ||
            me->IsQuestObjectExpired() || !owner->IsAlive() || owner->HasPendingTeleport() ||
            !me->IsWithinDistInMap(owner, 40.0f) || !me->InSamePhase(owner))
        {
            Retire();
            return;
        }

        _elapsed += diff;
        if (_elapsed >= SceneEnd)
        {
            Retire();
            return;
        }

        if (!_started)
        {
            if (!CanExcavate(*owner) || !owner->GetQuestObjectiveData(QuestId, PlacementCredit) || _focus.IsEmpty())
            {
                Retire();
                return;
            }
            _started = true;
            me->CastSpell(me->GetPosition(), SummonTeam, true);
            for (std::size_t index = 0; index < Team.size(); ++index)
            {
                Creature* actor = FindActor(*me, Team[index], SummonTeam);
                auto const* text = sCreatureTextMgr->GetTextGroup(Team[index], TEXT_GROUP_TIMER);
                if (!actor || !text)
                {
                    TC_LOG_ERROR("scripts", "Stonecrag archaeology: missing away team actor or dialogue for entry %u", Team[index]);
                    Retire();
                    return;
                }
                _team[index] = actor->GetGUID();
            }
        }

        for (std::size_t index = 0; index < Team.size(); ++index)
        {
            Creature* actor = me->GetMap()->GetCreature(_team[index]);
            auto const* texts = sCreatureTextMgr->GetTextGroup(Team[index], TEXT_GROUP_TIMER);
            if (!actor || actor->IsDespawn() || !actor->IsAlive() || !texts)
            {
                Retire();
                return;
            }
            while (_nextLine[index] < texts->size() && (*texts)[_nextLine[index]].MinTimer <= _elapsed)
            {
                auto const& line = (*texts)[_nextLine[index]++];
                sCreatureTextMgr->SendText(actor, &line, owner->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                if (line.SpellID)
                    actor->CastSpell(actor, line.SpellID, true);
                if (line.BroadcastTextID == RelicCue)
                    RecoverRelic(*owner);
            }
        }
    }

private:
    void RecoverRelic(Player& owner)
    {
        GameObject* focus = me->GetMap()->GetGameObject(_focus);
        if (!CanExcavate(owner) || !focus || !focus->isSpawned() || !focus->InSamePhase(&owner) ||
            !focus->IsWithinDistInMap(&owner, 25.0f))
            return;
        _recoveringRelic = true;
        if (owner.CastSpell(&owner, SummonRelic, true) != SPELL_CAST_OK)
            TC_LOG_ERROR("scripts", "Stonecrag archaeology: the away team could not cast the relic recovery spell");
        _recoveringRelic = false;
    }

    void Retire()
    {
        for (uint32 entry : Team)
            if (Creature* actor = FindActor(*me, entry, SummonTeam))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    static constexpr std::array<uint32, 4> Team{{Gazmolf, Engineer, Scanner, RedShirt}};
    std::array<ObjectGuid, Team.size()> _team{};
    std::array<std::size_t, Team.size()> _nextLine{};
    ObjectGuid _focus;
    uint32 _elapsed = 0;
    bool _started = false;
    bool _recoveringRelic = false;
};

class spell_stonecrag_place_beacon : public SpellScript
{
    PrepareSpellScript(spell_stonecrag_place_beacon);

    SpellCastResult Check()
    {
        Player* owner = GetCaster()->ToPlayer();
        Item* item = GetCastItem();
        if (!owner || !CanExcavate(*owner) || !item || item->GetEntry() != BeaconItem ||
            item->GetOwnerGUID() != owner->GetGUID() || FindActor(*owner, Beacon, PlaceBeacon))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto attempt = owner->GetQuestCancellationReceipt(QuestId);
        if (_attempt && _attempt != attempt)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        _attempt = std::move(attempt);
        return _attempt && !_attempt->load() ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void CheckSummon(SpellEffIndex index)
    {
        auto const* focus = GetSpell()->GetFocusObject();
        _publishing = focus && focus->GetEntry() == Focus && focus->GetDBTableGUIDLow() == FocusSpawn &&
            focus->isSpawned() && focus->InSamePhase(GetCaster()) && Check() == SPELL_CAST_OK;
        if (!_publishing)
            PreventHitDefaultEffect(index);
    }

    void AcknowledgePlacement(SpellEffIndex index)
    {
        Player* owner = GetHitPlayer();
        Creature* actor = owner ? FindActor(*owner, Beacon, PlaceBeacon) : nullptr;
        auto const* focus = GetSpell()->GetFocusObject();
        if (!_publishing || !actor || !focus || !actor->IsAIEnabled)
            PreventHitDefaultEffect(index);
        else
            actor->AI()->SetGUID(focus->GetGUID(), 0);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stonecrag_place_beacon::Check);
        OnEffectHit += SpellEffectFn(spell_stonecrag_place_beacon::CheckSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_stonecrag_place_beacon::AcknowledgePlacement, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    bool _publishing = false;
};

class spell_stonecrag_recover_relic : public SpellScript
{
    PrepareSpellScript(spell_stonecrag_recover_relic);

    SpellCastResult Check()
    {
        Player* owner = GetCaster()->ToPlayer();
        Creature* beacon = owner && CanExcavate(*owner) ? FindActor(*owner, Beacon, PlaceBeacon) : nullptr;
        if (!beacon || !beacon->IsAIEnabled || !beacon->AI()->GetData(RecoveringRelic))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        _beacon = beacon->GetGUID();
        return SPELL_CAST_OK;
    }

    void AcknowledgeRelic(SpellEffIndex index)
    {
        Player* owner = GetHitPlayer();
        Creature* beacon = owner && CanExcavate(*owner) ? FindActor(*owner, Beacon, PlaceBeacon) : nullptr;
        Creature* relic = owner ? FindActor(*owner, Relic, SummonRelic) : nullptr;
        if (!beacon || beacon->GetGUID() != _beacon || !relic ||
            beacon->GetQuestObjectScope().lock() != relic->GetQuestObjectScope().lock())
        {
            TC_LOG_ERROR("scripts", "Stonecrag archaeology: missing recovery acknowledgement (owner %u, beacon %u, relic %u)",
                uint32(owner != nullptr), uint32(beacon && beacon->GetGUID() == _beacon), uint32(relic != nullptr));
            PreventHitDefaultEffect(index);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stonecrag_recover_relic::Check);
        OnEffectHitTarget += SpellEffectFn(spell_stonecrag_recover_relic::AcknowledgeRelic, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }

    ObjectGuid _beacon;
};
}
}

void AddSC_stonecrag_archaeology()
{
    using namespace Archaeology;
    RegisterCreatureAI(npc_stonecrag_beacon);
    RegisterSpellScript(spell_stonecrag_place_beacon);
    RegisterSpellScript(spell_stonecrag_recover_relic);
}

void AddSC_wod_nagrand_ring_of_trials()
{
    RegisterCreatureAI(npc_wod_ring_of_trials_guzrug);
}

void AddSC_wod_nagrand_bazwix()
{
    RegisterCreatureAI(npc_wod_bazwix);
    RegisterGameObjectAI(go_wod_bazwix_treasure);
    new player_wod_bazwix();
}

#include "nagrand_grommashar.h"
#include "nagrand_tarnished_bronze.h"
#include "nagrand_power_unleashed.h"

void AddSC_wod_nagrand()
{
    RegisterCreatureAI(npc_wod_garrok_farewell);
    RegisterCreatureAI(npc_wod_greblin_actors);
    RegisterCreatureAI(npc_wod_greblin_fall);
    RegisterGameObjectAI(go_wod_greblin_glider);
    RegisterCreatureAI(npc_wod_brokyo);
    RegisterSpellScript(spell_wod_tormmok_reclaim_sword);
    new npc_wod_tormmok_barracks();
    new npc_wod_tormmok_bodyguard();
    new player_wod_tormmok_bodyguard();
    new npc_wod_brokyo_possession();
    AddSC_wod_nagrand_ring_of_trials();
    AddSC_wod_nagrand_bazwix();
    AddSC_grommashar_quests();
    KairozdormuTrail::AddSC_nagrand_kairozdormu_crossroads();
    KairozdormuTrail::AddSC_nagrand_kairozdormu_trail();
    KairozdormuTrail::AddSC_nagrand_tarnished_bronze();
    KairozdormuTrail::AddSC_nagrand_power_unleashed();
    AddSC_stonecrag_archaeology();
}
