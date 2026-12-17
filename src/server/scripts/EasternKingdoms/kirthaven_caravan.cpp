#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "GossipDef.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "TemporarySummon.h"
#include <array>

namespace
{
constexpr uint32 SomethingBrewed = 28409;
constexpr uint32 BeerRun = 28864;
constexpr uint32 Menu = 12459;
constexpr uint32 Lookout = 48760;
constexpr uint32 Cart = 48909;
constexpr uint32 Courier = 48759;
constexpr uint32 Scout = 41080;
constexpr uint32 Credit = 48762;
constexpr uint32 StoryProperties = 719;
constexpr uint32 Lifetime = 360000;
constexpr uint64 HammelhandSpawn = 388461;

// Positions along the road and at the approach to Kirthaven, checked against the Legion navmesh.
std::array<Position, 4> const Route{{
    {-2947.04f, -5744.87f, 160.955f},
    {-2944.46f, -5648.91f, 168.670f},
    {-2904.86f, -5557.83f, 168.826f},
    {-2866.20f, -5389.17f, 169.213f}
}};

uint32 EscortQuest(Player& player)
{
    if (player.GetTeam() != ALLIANCE || !player.IsAlive() || !player.CanContact() || player.IsSpectator() ||
        player.HasPendingTeleport() || player.GetMapId() != 0 || player.GetZoneId() != 4922)
        return 0;
    for (uint32 id : {SomethingBrewed, BeerRun})
        if (player.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE)
            return id;
    return 0;
}

void Speak(Creature& speaker, Player const& player, uint32 text)
{
    CreatureTextEntry message{};
    message.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&speaker, &message, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

TempSummon* PublishActor(Player& player, uint32 quest, uint32 entry, Position const& position)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(StoryProperties);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    auto* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
        entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    player.BindQuestObject(quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(entry == Scout ? REACT_AGGRESSIVE : REACT_PASSIVE);
    if (entry == Cart || entry == Courier)
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    actor->setActive(true);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

bool Placement(Player& player, Position& position, Creature const& origin, float distance, float angle)
{
    float orientation = origin.GetOrientation() + angle;
    float x = origin.GetPositionX() + std::cos(orientation) * distance;
    float y = origin.GetPositionY() + std::sin(orientation) * distance;
    float z = origin.GetMap()->GetHeight(player.GetPhases(), x, y, origin.GetPositionZ() + 4.0f, true, 12.0f, nullptr, &player);
    if (z <= INVALID_HEIGHT || std::abs(z - origin.GetPositionZ()) > 4.0f)
        return false;
    position.Relocate(x, y, z + 0.1f, origin.GetOrientation());
    return origin.GetMap()->isInLineOfSight(origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ() + 0.7f,
        x, y, z + 0.7f, player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, nullptr, &player);
}

struct npc_kirthaven_caravan_lookout : ScriptedAI
{
    explicit npc_kirthaven_caravan_lookout(Creature* actor) : ScriptedAI(actor) { }

    bool Start(Player& player, uint32 quest)
    {
        _owner = player.GetGUID();
        _quest = quest;
        _aura = quest == SomethingBrewed ? 91281 : 91282;
        std::array<uint32, 4> const entries{{Cart, Cart, Courier, Courier}};
        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            Position pos;
            float side = i % 2 == 0 ? 1.f : -1.f;
            if (!Placement(player, pos, *me, i < 2 ? 3.2f : 4.8f, side * 2.8f))
                pos = me->GetPosition();
            auto* follower = PublishActor(player, quest, entries[i], pos);
            if (!follower)
            {
                Finish(&player);
                return false;
            }
            _followers[i] = follower->GetGUID();
            follower->SetWalk(true);
            follower->GetMotionMaster()->MoveFollow(me, i < 2 ? 3.5f : 5.2f, float(M_PI) + side * 0.45f);
        }
        auto* aura = me->AddAura(_aura, &player);
        if (!aura)
        {
            Finish(&player);
            return false;
        }
        aura->SetMaxDuration(Lifetime);
        aura->SetDuration(Lifetime);
        me->SetWalk(true);
        MoveNext();
        return true;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && _travelling && point == _point + 1 &&
            me->GetExactDist(Route[_point]) < 3.0f)
        {
            _travelling = false;
            _arrived = true;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_owner || _finished)
            return;
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || EscortQuest(*player) != _quest || me->IsQuestObjectExpired() ||
            !player->HasAura(_aura, me->GetGUID()) || !me->IsWithinDistInMap(player, 65.0f))
        {
            Finish(player);
            return;
        }
        if (diff >= _deadline)
        {
            Finish(player);
            return;
        }
        _deadline -= diff;

        if (_scout)
        {
            auto* scout = me->GetMap()->GetCreature(_scout);
            if (!scout || scout->IsQuestObjectExpired())
            {
                Finish(player);
                return;
            }
            if (scout->IsAlive())
            {
                if (UpdateVictim())
                    DoMeleeAttackIfReady();
                return;
            }
            scout->DespawnOrUnsummon(2000);
            _scout.Clear();
            me->CombatStop();
            ++_point;
            MoveNext();
            return;
        }

        if (!_arrived || !me->IsWithinDistInMap(player, 25.0f) || !me->IsWithinLOSInMap(player))
            return;
        if (_point + 1 == Route.size())
        {
            for (auto const& guid : _followers)
            {
                auto* follower = me->GetMap()->GetCreature(guid);
                if (!follower || !follower->IsAlive() || follower->IsQuestObjectExpired())
                {
                    Finish(player);
                    return;
                }
                if (!me->IsWithinDistInMap(follower, 15.0f))
                    return;
            }
            player->KilledMonsterCredit(Credit);
            Finish(player, 3000);
            return;
        }

        Position pos;
        if (!Placement(*player, pos, *me, 7.0f, _point == 1 ? -1.7f : 1.7f) &&
            !Placement(*player, pos, *me, 4.0f, 0.0f))
        {
            Finish(player);
            return;
        }
        auto* scout = PublishActor(*player, _quest, Scout, pos);
        if (!scout)
        {
            Finish(player);
            return;
        }
        _scout = scout->GetGUID();
        _deadline = 90000;
        scout->AI()->AttackStart(player);
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(scout);
    }

    void JustDied(Unit*) override { Finish(ObjectAccessor::GetPlayer(*me, _owner)); }

private:
    void MoveNext()
    {
        _arrived = false;
        _travelling = true;
        _deadline = 100000;
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MovePoint(uint32(_point + 1), Route[_point]);
    }

    void Finish(Player* player, uint32 delay = 0)
    {
        _finished = true;
        if (player)
            player->RemoveAura(_aura, me->GetGUID());
        for (auto const& guid : _followers)
            if (auto* follower = me->GetMap()->GetCreature(guid))
                follower->DespawnOrUnsummon(delay);
        if (auto* scout = me->GetMap()->GetCreature(_scout))
            scout->DespawnOrUnsummon();
        me->DespawnOrUnsummon(delay);
    }

    ObjectGuid _owner;
    ObjectGuid _scout;
    std::array<ObjectGuid, 4> _followers{};
    uint32 _quest = 0;
    uint32 _aura = 0;
    uint32 _deadline = 0;
    std::size_t _point = 0;
    bool _arrived = false;
    bool _travelling = false;
    bool _finished = false;
};

struct npc_kirthaven_hammelhand : ScriptedAI
{
    explicit npc_kirthaven_hammelhand(Creature* actor) : ScriptedAI(actor) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& shownMenu = player->PlayerTalkClass->GetGossipMenu();
        if (me->GetDBTableGUIDLow() != HammelhandSpawn || menu != Menu || option != 0 || shownMenu.GetMenuId() != menu ||
            !shownMenu.GetItem(option) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;
        uint32 quest = EscortQuest(*player);
        if (!quest)
            return;
        for (auto const& guid : *player->GetSummonList(Lookout))
            if (auto* lookout = ObjectAccessor::GetCreature(*player, guid); lookout && lookout->IsAlive() &&
                !lookout->IsDespawn() && lookout->HasQuestObjectScope() && !lookout->IsQuestObjectExpired())
                return;

        auto* lookout = PublishActor(*player, quest, Lookout, me->GetPosition());
        auto* ai = lookout ? dynamic_cast<npc_kirthaven_caravan_lookout*>(lookout->AI()) : nullptr;
        if (!ai)
        {
            if (lookout)
                lookout->UnSummon();
            return;
        }
        if (ai->Start(*player, quest))
        {
            Speak(*me, *player, 49051);
            Speak(*lookout, *player, 49052);
            player->PlayerTalkClass->SendCloseGossip();
        }
    }
};
}

void AddSC_kirthaven_caravan()
{
    RegisterCreatureAI(npc_kirthaven_hammelhand);
    RegisterCreatureAI(npc_kirthaven_caravan_lookout);
}
