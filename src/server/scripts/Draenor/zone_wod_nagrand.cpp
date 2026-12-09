#include "BrokenPrecipice.h"
#include "DynamicTree.h"
#include "GossipDef.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SmartScript.h"
#include <array>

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
}

void AddSC_wod_nagrand_ring_of_trials()
{
    RegisterCreatureAI(npc_wod_ring_of_trials_guzrug);
}

void AddSC_wod_nagrand()
{
    RegisterCreatureAI(npc_wod_greblin_actors);
    RegisterCreatureAI(npc_wod_greblin_fall);
    RegisterGameObjectAI(go_wod_greblin_glider);
    RegisterCreatureAI(npc_wod_brokyo);
    new npc_wod_brokyo_possession();
    AddSC_wod_nagrand_ring_of_trials();
}
