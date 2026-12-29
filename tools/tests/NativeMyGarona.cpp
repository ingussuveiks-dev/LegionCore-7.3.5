#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "BladefuryInfiltration.h"
#include "Garrison.h"
#include "GarrisonMgr.h"

struct LoadGaronaRewards
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadGaronaRewards);
};
template struct FixtureAccess<LoadGaronaRewards, &Player::_LoadQuestStatusRewarded>;

namespace
{
namespace Route = BladefuryInfiltration;
constexpr uint32 FollowerId = Route::GaronaFollower, RecruitSpell = Route::GaronaRecruitSpell;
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

PreparedQueryResult ReadLoginRows(LootPlayer& player, CharacterDatabaseStatements id)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(id);
    if (id == CHAR_SEL_CHARACTER_QUESTSTATUSREW)
    {
        statement->setUInt32(0, player.GetSession()->GetAccountId());
        statement->setUInt64(1, player.GetGUIDLow());
    }
    else
        statement->setUInt64(0, player.GetGUIDLow());

    PreparedQueryResult result;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading My Garona character data");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void SaveGarrison(LootPlayer& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    player.GetGarrison()->SaveToDB(transaction);
    CharacterDatabase.CommitTransaction(transaction);
}

void LoadGarrison(LootPlayer& player)
{
    Require(player.GetGarrison()->LoadFromDB(ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON),
        ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_BLUEPRINTS), ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_BUILDINGS),
        ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_FOLLOWERS), ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_FOLLOWER_ABILITIES),
        ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_MISSIONS), ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS),
        ReadLoginRows(player, CHAR_SEL_CHARACTER_GARRISON_TALENTS)), "The new session could not load its existing faction garrison");
}

void CheckMyGarona()
{
    auto const* scoutUpdate = std::getenv("LEGION_BLADEFURY_SCOUT_UPDATE");
    auto const* infiltration = std::getenv("LEGION_BLADEFURY_INFILTRATION_UPDATE");
    auto const* recruitment = std::getenv("LEGION_MY_GARONA_UPDATE");
    Require(scoutUpdate && infiltration, "The released Bladefury migrations are required");
    auto database = CharacterDatabase.Query("SELECT DATABASE(),@@port");
    Require(database && database->Fetch()[0].GetString() == "fixture_char" && database->Fetch()[1].GetUInt32() != 3306,
        "Recruitment persistence tests must use an isolated character database");
    LoadBladefury(scoutUpdate, infiltration, recruitment, true);
    sGarrisonMgr.Initialize();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);

    Map map(MapId, 338, 0, DIFFICULTY_NONE);
    map.LoadGrid(GaronaApproach.GetPositionX(), GaronaApproach.GetPositionY());
    auto* garona = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Route::GaronaRecruit, Route::GaronaRecruitSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(Route::GaronaRecruitQuest);
    auto const* spell = sSpellMgr->GetSpellInfo(RecruitSpell);
    auto const* follower = sGarrFollowerStore.LookupEntry(FollowerId);
    auto const* recruitEffect = spell ? spell->GetEffect(EFFECT_0, DIFFICULTY_NONE) : nullptr;
    Require(quest && quest->RewardSpell == RecruitSpell && recruitEffect && recruitEffect->Effect == SPELL_EFFECT_ADD_GARRISON_FOLLOWER &&
        recruitEffect->MiscValue == FollowerId && recruitEffect->TargetA.GetTarget() == TARGET_UNIT_CASTER &&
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

    auto human = std::make_unique<LootPlayer>(KeepSession(map, "Alliance Garona recruitment"), map, 360420, GaronaApproach);
    auto orc = std::make_unique<LootPlayer>(KeepSession(map, "Horde Garona recruitment"), map, 360421, GaronaApproach);
    LootPlayer unrelated(KeepSession(map, "Unqualified Garona visitor"), map, 360422, GaronaApproach);
    for (auto* player : {human.get(), orc.get(), &unrelated})
    {
        PrepareVisitor(*player, player == orc.get() ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        Require(!garona->AI()->CanBeVisibleFor(player) && !player->GetNPCIfCanInteractWith(garona->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "Unrewarded infiltration exposes the actual recruiter");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Recruit(*player, *garona);
        Require(!player->IsActiveQuest(Route::GaronaRecruitQuest) && !player->GetQuestRewardStatus(Route::GaronaRecruitQuest) &&
            !RecruitedFollowers(*player), "Unrewarded infiltration admitted recruitment");
    }

    bool const persistenceBaseline = std::getenv("LEGION_MY_GARONA_PERSISTENCE_BASELINE");
    constexpr auto offer = QuestGiverStatus::Quest | QuestGiverStatus::LegendaryQuest;
    std::array<uint64, 2> followerIds{};
    std::array<std::vector<uint32>, 2> followerAbilities;
    for (auto* player : {human.get(), orc.get()})
    {
        player->SetRewardedQuest(Route::Quest);
        Require(garona->AI()->CanBeVisibleFor(player) && (player->GetQuestDialogStatus(garona) & offer) == QuestGiverStatus::None &&
            !player->CanTakeQuest(quest, false),
            "The recruiter did not appear after infiltration or offered a follower without a garrison");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Recruit(*player, *garona);
        Require(!player->IsActiveQuest(Route::GaronaRecruitQuest) && !player->GetQuestRewardStatus(Route::GaronaRecruitQuest) &&
            !RecruitedFollowers(*player), "Recruitment consumed a quest when no Draenor garrison could receive the follower");
        bool const horde = player == orc.get();
        uint32 const site = horde ? SITE_ID_GARRISON_HORDE : SITE_ID_GARRISON_ALLIANCE;
        Require(player->GetGarrison()->Create(site, true) && player->GetGarrison()->HasGarrison(GARRISON_TYPE_GARRISON),
            "The private fixture could not construct the real faction garrison");
        SaveGarrison(*player);
        Require(player->GetNPCIfCanInteractWith(garona->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == garona &&
            (player->GetQuestDialogStatus(garona) & offer) != QuestGiverStatus::None,
            "Real Garona could not be contacted from the grounded camp approach");
        Accept(*player, *garona, Route::GaronaRecruitQuest);
        Require(player->GetQuestStatus(Route::GaronaRecruitQuest) == QUEST_STATUS_COMPLETE && !RecruitedFollowers(*player),
            "The native follower was granted before the quest reward");
        Recruit(*player, *garona);
        Require(player->GetQuestRewardStatus(Route::GaronaRecruitQuest) && RecruitedFollowers(*player) == 1 &&
            !garona->AI()->CanBeVisibleFor(player), "The original reward did not recruit and retire Garona");
        auto const* recruited = player->GetGarrison()->GetFollowerByID(FollowerId);
        Require(recruited && recruited->PacketInfo.Quality == follower->Quality && !recruited->PacketInfo.AbilityID.empty(),
            "The native reward did not grant the legendary follower with abilities");
        followerIds[horde] = recruited->PacketInfo.DbID;
        followerAbilities[horde] = recruited->PacketInfo.AbilityID;

        auto rewarded = ReadLoginRows(*player, CHAR_SEL_CHARACTER_QUESTSTATUSREW);
        bool storedReward = false;
        if (rewarded)
            do { storedReward |= rewarded->Fetch()[0].GetUInt32() == Route::GaronaRecruitQuest; } while (rewarded->NextRow());
        Require(storedReward, "The original quest reward was not durable before logout");
        auto saved = ReadLoginRows(*player, CHAR_SEL_CHARACTER_GARRISON_FOLLOWERS);
        if (persistenceBaseline)
            Require(!saved, "The old reward unexpectedly saved the follower with the quest receipt");
        else
            Require(saved && saved->GetRowCount() == 1 && saved->Fetch()[0].GetUInt64() == followerIds[horde] &&
                saved->Fetch()[1].GetUInt32() == FollowerId, "The quest reward persisted before its earned follower");

        Recruit(*player, *garona);
        Require(RecruitedFollowers(*player) == 1, "The real reward could be replayed");
        sScriptMgr->OnPlayerBeforeLogout(player);
        SaveGarrison(*player);
    }
    Require(!garona->AI()->CanBeVisibleFor(&unrelated) && !RecruitedFollowers(unrelated), "The quest affected another player");
    human.reset();
    orc.reset();

    for (unsigned faction : {0u, 1u})
    {
        LootPlayer reconnected(KeepSession(map, "My Garona new session"), map, 360420 + faction, GaronaApproach);
        PrepareVisitor(reconnected, faction ? RACE_ORC : RACE_HUMAN);
        reconnected.SetLevel(100);
        (reconnected.*Access(LoadGaronaRewards{}))(ReadLoginRows(reconnected, CHAR_SEL_CHARACTER_QUESTSTATUSREW));
        LoadGarrison(reconnected);
        sScriptMgr->OnPlayerLogin(&reconnected);
        auto const* restored = reconnected.GetGarrison()->GetFollower(followerIds[faction]);
        auto const* site = sGarrisonMgr.GetGarrSiteLevelEntry(faction ? SITE_ID_GARRISON_HORDE : SITE_ID_GARRISON_ALLIANCE, 1);
        Require(reconnected.GetQuestRewardStatus(Route::Quest) && reconnected.GetQuestRewardStatus(Route::GaronaRecruitQuest) &&
            reconnected.GetGarrison()->HasGarrison(GARRISON_TYPE_GARRISON) && RecruitedFollowers(reconnected) == 1 &&
            site && reconnected.GetGarrison()->GetGarrisonMapID() == site->MapID &&
            restored && restored->PacketInfo.GarrFollowerID == FollowerId && restored->PacketInfo.Quality == follower->Quality &&
            restored->PacketInfo.AbilityID == followerAbilities[faction], "A fresh session lost the earned Garona or her saved abilities");
        Require(!garona->AI()->CanBeVisibleFor(&reconnected) && !reconnected.CanTakeQuest(quest, false),
            "The recruiter reappeared after the saved reward was reloaded");
        Recruit(reconnected, *garona);
        Require(RecruitedFollowers(reconnected) == 1, "Reloading enabled a duplicate Garona recruit");
    }
    if (persistenceBaseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the old quest reward committed without Garona until the next garrison save\n";
        return;
    }

    // Reproduce a legacy save with the real rewarded quest but no follower row.
    auto transaction = CharacterDatabase.BeginTransaction();
    for (auto id : {CHAR_DEL_CHARACTER_GARRISON_FOLLOWER_ABILITIES, CHAR_DEL_CHARACTER_GARRISON_FOLLOWER})
    {
        auto* statement = CharacterDatabase.GetPreparedStatement(id);
        statement->setUInt64(0, followerIds[0]);
        transaction->Append(statement);
    }
    CharacterDatabase.CommitTransaction(transaction);
    LootPlayer legacy(KeepSession(map, "My Garona legacy reward without follower"), map, 360420, GaronaApproach);
    PrepareVisitor(legacy, RACE_HUMAN);
    legacy.SetLevel(100);
    (legacy.*Access(LoadGaronaRewards{}))(ReadLoginRows(legacy, CHAR_SEL_CHARACTER_QUESTSTATUSREW));
    LoadGarrison(legacy);
    Require(legacy.GetQuestRewardStatus(Route::GaronaRecruitQuest) && !RecruitedFollowers(legacy),
        "The legacy save did not reproduce a reward receipt without its follower");
    sScriptMgr->OnPlayerLogin(&legacy);
    auto const* recovered = legacy.GetGarrison()->GetFollowerByID(FollowerId);
    Require(recovered && RecruitedFollowers(legacy) == 1, "A previously saved legitimate reward did not recover its missing follower");
    auto const recoveredId = recovered->PacketInfo.DbID;
    sScriptMgr->OnPlayerLogin(&legacy);
    auto persisted = ReadLoginRows(legacy, CHAR_SEL_CHARACTER_GARRISON_FOLLOWERS);
    Require(persisted && persisted->GetRowCount() == 1 && persisted->Fetch()[0].GetUInt64() == recoveredId &&
        persisted->Fetch()[1].GetUInt32() == FollowerId && RecruitedFollowers(legacy) == 1,
        "Recovering an earned Garona did not persist exactly one follower");
    std::cout << "PASS My Garona recruitment, immediate durable follower, reload for both factions and recovery of a legacy reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMyGarona, false); }
