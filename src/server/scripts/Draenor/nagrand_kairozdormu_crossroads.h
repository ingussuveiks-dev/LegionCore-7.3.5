#ifndef LEGIONCORE_NAGRAND_KAIROZDORMU_CROSSROADS_H
#define LEGIONCORE_NAGRAND_KAIROZDORMU_CROSSROADS_H

#include "ChatTextBuilder.h"
#include "KairozdormuTrail.h"
#include "ObjectVisitors.hpp"

namespace KairozdormuTrail
{
namespace
{
constexpr uint32 ConversationProperties = 3054;
constexpr uint32 Greeting = 86978, GreetingSound = 43840;
constexpr uint32 FollowTrail = 86980, FollowTrailSound = 44967;
Position const ChromieAtCrossroads{3530.0f, 4931.0f, 99.7602f, 3.42f};

bool AtCrossroads(Creature const& actor, uint32 entry)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == entry &&
        actor.GetHomePosition().GetExactDist(&Crossroads) <= 5.0f;
}

Creature* FindActor(Player& owner, uint32 entry)
{
    for (auto const& guid : *owner.GetSummonList(entry))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && AtCrossroads(*actor, entry) &&
            !actor->IsDespawn() && actor->IsAlive())
            return actor;
    return nullptr;
}

void PlaceActor(Player& owner, uint32 entry, Position const& position)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(ConversationProperties);
    if (!properties)
        return;

    Map* map = owner.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto summon = std::make_unique<TempSummon>(properties, &owner, false);
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
        entry, 0, owner.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return;

    summon->SetHomePosition(position);
    summon->SetPhaseId(owner.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
    summon->SetReactState(REACT_PASSIVE);
    summon->InitStats(0);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
    {
        owner.GetSummonList(entry)->remove(summon->GetGUID());
        return;
    }

    summon->InitSummon();
    summon.release();
}

void Speak(Creature& speaker, Player& player, uint32 text, uint32 sound)
{
    Trinity::BroadcastTextBuilder builder(&speaker, CHAT_MSG_MONSTER_SAY, text, &player);
    Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> localized(builder);
    localized(&player);
    speaker.PlayDirectSound(sound, &player);
}

struct npc_nagrand_kairozdormu_crossroads : ScriptedAI
{
    explicit npc_nagrand_kairozdormu_crossroads(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (AtCrossroads(*me, Khadgar) && quest->GetQuestId() == DragonsTale)
            Speak(*me, *player, FollowTrail, FollowTrailSound);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || !AtCrossroads(*me, me->GetEntry()))
            return;

        auto* summoner = summon->GetSummoner();
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || player->GetMap() != me->GetMap() || !CanMeet(*player) ||
            player->GetExactDist(&Crossroads) > DepartureRange)
        {
            summon->UnSummon();
            return;
        }

        if (!_greeted && me->GetEntry() == Chromie && player->IsActiveQuest(FugitiveDragon) &&
            me->IsWithinDistInMap(player, 18.0f) && me->IsWithinLOSInMap(player))
        {
            _greeted = true;
            Speak(*me, *player, Greeting, GreetingSound);
        }
    }

private:
    bool _greeted = false;
};

class player_nagrand_kairozdormu_crossroads : public PlayerScript
{
public:
    player_nagrand_kairozdormu_crossroads() : PlayerScript("player_nagrand_kairozdormu_crossroads") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->GetMapId() != MapId || player->GetExactDist(&Crossroads) > ApproachRange || !CanMeet(*player))
            return;

        if (!FindActor(*player, Khadgar))
            PlaceActor(*player, Khadgar, Crossroads);
        if (!FindActor(*player, Chromie))
            PlaceActor(*player, Chromie, ChromieAtCrossroads);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->GetMapId() != MapId)
            return;
        for (auto entry : {Khadgar, Chromie})
            if (auto* actor = FindActor(*player, entry))
                actor->DespawnOrUnsummon();
    }
};
}

void AddSC_nagrand_kairozdormu_crossroads()
{
    RegisterCreatureAI(npc_nagrand_kairozdormu_crossroads);
    new player_nagrand_kairozdormu_crossroads();
}
}

#endif
