#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "BladefuryInfiltration.h"
#include "Garrison.h"
#include "GarrisonMgr.h"

namespace
{
namespace Route = BladefuryInfiltration;
constexpr uint32 FollowerId = 466, RecruitSpell = 180057;
Position const GaronaApproach{4162.9f, 1812.7f, 121.90f};

std::size_t RecruitedFollowers(LootPlayer& player)
{
    auto const& followers = player.GetGarrison()->GetFollowers(GARRISON_TYPE_GARRISON);
    return std::count_if(followers.begin(), followers.end(),
        [](auto const& row) { return row.second.PacketInfo.GarrFollowerID == FollowerId; });
}

void Recruit(LootPlayer& player, Creature& garona)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = garona.GetGUID();
    reward.QuestID = Route::GaronaRecruitQuest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckMyGarona()
{
    auto const* scoutUpdate = std::getenv("LEGION_BLADEFURY_SCOUT_UPDATE");
    auto const* infiltration = std::getenv("LEGION_BLADEFURY_INFILTRATION_UPDATE");
    auto const* recruitment = std::getenv("LEGION_MY_GARONA_UPDATE");
    Require(scoutUpdate && infiltration, "The released Bladefury migrations are required");
    LoadBladefury(scoutUpdate, infiltration, recruitment, true);
    sGarrisonMgr.Initialize();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);

    Map map(MapId, 338, 0, DIFFICULTY_NONE);
    map.LoadGrid(GaronaApproach.GetPositionX(), GaronaApproach.GetPositionY());
    auto* garona = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Route::GaronaRecruit, Route::GaronaRecruitSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(Route::GaronaRecruitQuest);
    auto const* spell = sSpellMgr->GetSpellInfo(RecruitSpell);
    auto const* follower = sGarrFollowerStore.LookupEntry(FollowerId);
    Require(quest && quest->RewardSpell == RecruitSpell && spell && spell->HasEffect(SPELL_EFFECT_ADD_GARRISON_FOLLOWER) &&
        follower && follower->Quality == 5 && follower->GarrTypeID == GARRISON_TYPE_GARRISON && follower->Vitality == 0,
        "The original legendary Garona follower reward and native spell are required");
    if (!recruitment)
    {
        auto spawns = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE id=90237");
        auto offers = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE id=90237 AND quest=37838");
        Require(!garona && spawns && offers && !spawns->Fetch()[0].GetUInt64() && !offers->Fetch()[0].GetUInt64(),
            "The original missing recruitment actor and offer did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native recruitment reward has neither the original offer nor a Garona spawn\n";
        return;
    }

    Require(garona && garona->hasQuest(Route::GaronaRecruitQuest) && garona->hasInvolvedQuest(Route::GaronaRecruitQuest) &&
        garona->GetAreaId() == 7391, "The original Garona must offer and receive her quest at the northern camp");
    float const floor = map.GetHeight(garona->GetPositionX(), garona->GetPositionY(), garona->GetPositionZ() + 1.0f, true, 5.0f);
    Require(floor > INVALID_HEIGHT && std::abs(floor - garona->GetPositionZ()) < 0.6f, "Garona is not standing on the verified camp terrain");

    LootPlayer human(KeepSession(map, "Alliance Garona recruitment"), map, 360420, GaronaApproach);
    LootPlayer orc(KeepSession(map, "Horde Garona recruitment"), map, 360421, GaronaApproach);
    LootPlayer unrelated(KeepSession(map, "Unqualified Garona visitor"), map, 360422, GaronaApproach);
    for (auto* player : {&human, &orc, &unrelated})
    {
        PrepareVisitor(*player, player == &orc ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        Require(!garona->AI()->CanBeVisibleFor(player) && !player->GetNPCIfCanInteractWith(garona->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "Unrewarded infiltration exposes the actual recruiter");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Recruit(*player, *garona);
        Require(!player->IsActiveQuest(Route::GaronaRecruitQuest) && !player->GetQuestRewardStatus(Route::GaronaRecruitQuest) &&
            !RecruitedFollowers(*player), "Unrewarded infiltration admitted recruitment");
    }

    for (auto* player : {&human, &orc})
    {
        player->SetRewardedQuest(Route::Quest);
        Require(garona->AI()->CanBeVisibleFor(player) && !player->CanTakeQuest(quest, false),
            "The recruiter did not appear after infiltration or offered a follower without a garrison");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Recruit(*player, *garona);
        Require(!player->IsActiveQuest(Route::GaronaRecruitQuest) && !player->GetQuestRewardStatus(Route::GaronaRecruitQuest) &&
            !RecruitedFollowers(*player), "Recruitment consumed a quest when no Draenor garrison could receive the follower");
        uint32 const site = player == &orc ? SITE_ID_GARRISON_HORDE : SITE_ID_GARRISON_ALLIANCE;
        Require(player->GetGarrison()->Create(site, true) && player->GetGarrison()->HasGarrison(GARRISON_TYPE_GARRISON),
            "The private fixture could not construct the real faction garrison");
        Require(player->GetNPCIfCanInteractWith(garona->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == garona,
            "Real Garona could not be contacted from the grounded camp approach");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Require(player->GetQuestStatus(Route::GaronaRecruitQuest) == QUEST_STATUS_COMPLETE && !RecruitedFollowers(*player),
            "The native follower was granted before the quest reward");
        Recruit(*player, *garona);
        Require(player->GetQuestRewardStatus(Route::GaronaRecruitQuest) && RecruitedFollowers(*player) == 1 &&
            !garona->AI()->CanBeVisibleFor(player), "The original reward did not recruit and retire Garona");
        Recruit(*player, *garona);
        Require(RecruitedFollowers(*player) == 1, "The real reward could be replayed");
    }
    Require(!garona->AI()->CanBeVisibleFor(&unrelated) && !RecruitedFollowers(unrelated), "The quest affected another player");
    std::cout << "PASS original My Garona recruitment and unique native follower 466 in both faction garrisons\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMyGarona, false); }
