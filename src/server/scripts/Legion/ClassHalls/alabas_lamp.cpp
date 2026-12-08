#include "AlabasCoins.h"
#include "AlabasLamp.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include <algorithm>

namespace AlabasLamp
{
constexpr uint32 ShiningQuest = 47592, ShiningCredit = 123557, PolishedLamp = 151197;
constexpr uint32 Introduction = 47603, LandOfMagic = 47604, CoinsOfAir = 47605;
constexpr uint32 Loyalty = 47606, Lamp = 151131, ShiningLamp = 151143;
constexpr uint32 PersonalSummonProperties = 161;
constexpr float FollowDistance = 2.5f;

bool Eligible(Player& player)
{
    return player.getClass() == CLASS_ROGUE && player.getLevel() >= 100 && player.IsAlive() &&
        player.IsInWorld() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetAreaId() == HallOfShadows;
}

bool HasPolishedLamp(Player& player)
{
    return player.HasItemCount(PolishedLamp, 1, false) &&
        (player.GetQuestRewardStatus(ShiningQuest) || player.GetQuestObjectiveData(ShiningQuest, ShiningCredit));
}

bool ShouldMeetGenie(Player& player)
{
    if (!Eligible(player))
        return false;
    if (!player.GetQuestRewardStatus(CoinsOfAir))
        return HasPolishedLamp(player) || (player.GetQuestRewardStatus(ShiningQuest) && player.GetQuestRewardStatus(Introduction));
    if (player.GetQuestRewardStatus(AlabasCoins::TreasureQuest))
        return false;

    bool const shining = player.GetQuestRewardStatus(Loyalty);
    if (!player.HasItemCount(shining ? ShiningLamp : Lamp, 1, false))
        return false;

    auto const quest = shining ? AlabasCoins::TreasureQuest : Loyalty;
    auto const offers = sQuestDataStore->GetCreatureQuestRelationBounds(Genie);
    return std::any_of(offers.first, offers.second, [quest](auto const& offer) { return offer.second == quest; });
}

bool OwnsGenie(Player& player, Creature& genie)
{
    auto* summon = genie.ToTempSummon();
    return summon && summon->GetSummonerGUID() == player.GetGUID() &&
        summon->IsInPersonnalVisibilityList(player.GetGUID()) && !summon->IsDespawn();
}

struct GenieAI : ScriptedAI
{
    explicit GenieAI(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon)
            return;
        auto* summoner = summon->GetSummoner();
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !ShouldMeetGenie(*player) || player->GetMap() != me->GetMap() ||
            !player->IsWithinDistInMap(me, 35.f))
            summon->UnSummon();
    }
};

class GenieGossip : public CreatureScript
{
public:
    GenieGossip() : CreatureScript("npc_alabas_lamp_genie") { }

    CreatureAI* GetAI(Creature* actor) const override { return new GenieAI(actor); }

    bool OnGossipHello(Player* player, Creature* genie) override
    {
        if (ShouldMeetGenie(*player) && OwnsGenie(*player, *genie) && player->InSamePhase(genie) &&
            player->IsWithinLOSInMap(genie))
            if ((player->GetQuestStatus(Introduction) == QUEST_STATUS_INCOMPLETE && HasPolishedLamp(*player)) ||
                player->GetQuestStatus(LandOfMagic) == QUEST_STATUS_INCOMPLETE)
                player->TalkedToCreature(Genie, genie->GetGUID());
        return false;
    }
};

class LampVisit : public PlayerScript
{
public:
    LampVisit() : PlayerScript("player_alabas_lamp_visit") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (!ShouldMeetGenie(*player) || player->GetVehicle() || player->isInFlight())
            return;
        for (auto const& guid : *player->GetSummonList(Genie))
            if (auto* genie = player->GetMap()->GetCreature(guid); genie && OwnsGenie(*player, *genie))
                return;

        auto const* properties = sSummonPropertiesStore.LookupEntry(PersonalSummonProperties);
        if (!properties)
            return;
        Position location = player->GetPosition();
        player->MovePositionToFirstCollision(location, FollowDistance, 1.57f);
        if (auto* genie = player->GetMap()->SummonCreature(Genie, location, properties, 15 * MINUTE * IN_MILLISECONDS,
            player, ObjectGuid::Empty, 0, 0, player->GetGUID()))
        {
            genie->SetReactState(REACT_PASSIVE);
            genie->GetMotionMaster()->MoveFollow(player, FollowDistance, 1.57f);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!player->IsInWorld() || player->GetMapId() != MapId)
            return;
        GuidList const actors = *player->GetSummonList(Genie);
        for (auto const& guid : actors)
            if (auto* genie = player->GetMap()->GetCreature(guid); genie && OwnsGenie(*player, *genie))
                genie->DespawnOrUnsummon();
    }
};
}

void AddSC_alabas_lamp()
{
    new AlabasLamp::GenieGossip();
    new AlabasLamp::LampVisit();
}
