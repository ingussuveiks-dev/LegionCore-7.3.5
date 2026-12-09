#include "BrokenPrecipice.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "DynamicTree.h"
#include "GossipDef.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SmartScript.h"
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

void AddSC_wod_nagrand()
{
    RegisterCreatureAI(npc_wod_greblin_actors);
    RegisterCreatureAI(npc_wod_greblin_fall);
    RegisterGameObjectAI(go_wod_greblin_glider);
    RegisterCreatureAI(npc_wod_brokyo);
    new npc_wod_brokyo_possession();
    AddSC_wod_nagrand_ring_of_trials();
    AddSC_wod_nagrand_bazwix();
}
