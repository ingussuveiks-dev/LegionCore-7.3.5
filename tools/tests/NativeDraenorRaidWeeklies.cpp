#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "AchievementMgr.h"
#include "DisableMgr.h"
#include "../../src/server/scripts/World/garrison/DraenorRaidWeeklies.h"
#include "QuestPackets.h"

void AddSC_garrison_general();

namespace
{
constexpr uint32 TestReset = 2000 * WEEK;
constexpr std::array<uint32, 7> Bosses{78491, 79015, 77428, 76806, 77692, 77557, 77325};
constexpr std::array<uint32, 5> Encounters{1787, 1783, 1784, 1795, 1799};

struct GarrisonRoute
{
    uint32 MapId;
    uint8 Race;
    uint64 Visitor;
    uint64 Receiver;
};

void LoadWeeklies()
{
    auto isolated = CharacterDatabase.Query("SELECT DATABASE()");
    Require(isolated && isolated->Fetch()[0].GetString() == "fixture_char", "An isolated character schema is required");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");

    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(25300920,261202,261386,261387)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(89763,91195)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(78487,81492)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE ScriptName='condition_draenor_raid_weekly'");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::unordered_map<uint32, std::vector<uint32>> const maps{{1153,{}},{1159,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sConditionMgr->LoadConditions();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
}

Creature& LoadActor(Player& player, Map& map, uint64 spawn)
{
    CreatureData const* data = sObjectMgr->GetCreatureData(spawn);
    Require(data != nullptr, "The required garrison placement is missing");
    map.LoadGrid(data->posX, data->posY);
    Creature* actor = player.FindNearestCreature(data->id, 100.f, true);
    Require(actor && actor->GetDBTableGUIDLow() == spawn, "The required garrison actor did not publish");
    return *actor;
}

void CheckFaction(GarrisonRoute const& garrison)
{
    bool tierThree = false;
    for (auto const* site : sGarrSiteLevelStore)
        tierThree |= site->MapID == garrison.MapId && site->GarrLevel == 3;
    Require(tierThree, "The visitor map is not a native tier-three garrison");

    MapInstanced parent(garrison.MapId, 300);
    InstanceMap map(garrison.MapId, 300, garrison.MapId, DIFFICULTY_NORMAL, &parent);
    auto placement = sObjectMgr->GetCreatureData(garrison.Visitor);
    Require(placement, "The weekly visitor has no placement");
    Position start{placement->posX, placement->posY, placement->posZ, placement->orientation};
    WorldSession session(0, "Isolated Draenor weeklies", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 110, start);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, garrison.Race);
    player.setFactionForRace(garrison.Race);
    player.SetLevel(100);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1; // The fixture omits character login.
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    session.SetMap(&map);
    Creature& giver = LoadActor(player, map, garrison.Visitor);
    Creature& receiver = LoadActor(player, map, garrison.Receiver);
    float floor = map.GetHeight(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ() + 1.0f, true, 4.f);
    Require(std::abs(floor - start.GetPositionZ()) < 2.f, "The visitor is outside the walkable hall surface");

    auto const questFor = [&](DraenorRaidWeeklies::QuestPair const& pair)
    {
        return garrison.Race == RACE_ORC ? pair.Horde : pair.Alliance;
    };
    for (size_t step = 0; step < DraenorRaidWeeklies::Rotation.size(); ++step)
    {
        uint32 const reset = TestReset + (12 - (2000 % 12) + step) * WEEK;
        sWorld->setWorldState(WS_WEEKLY_RESET_TIME, reset);
        auto const& pair = DraenorRaidWeeklies::Rotation[step];
        uint32 const questId = questFor(pair);
        for (auto const& candidate : DraenorRaidWeeklies::Rotation)
        {
            auto quest = sQuestDataStore->GetQuestTemplate(questFor(candidate));
            auto opposite = sQuestDataStore->GetQuestTemplate(garrison.Race == RACE_ORC ? candidate.Alliance : candidate.Horde);
            Require(quest && opposite && giver.hasQuest(quest->GetQuestId()) && receiver.hasInvolvedQuest(quest->GetQuestId()),
                "The weekly start or turn-in relation is missing");
            Require(player.CanTakeQuest(quest, false) == (quest->GetQuestId() == questId),
                "Week selection did not offer exactly the intended quest");
            Require(!player.CanTakeQuest(opposite, false), "The visitor admitted the opposite faction quest");
        }

        map.PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
        Quest const* quest = sQuestDataStore->GetQuestTemplate(questId);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = giver.GetGUID();
        accept.QuestID = questId;
        session.HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false),
            "The native offer did not start an incomplete weekly");

        uint32 const previousCurrency = player.GetCurrency(823);
        uint32 const previousLoot = player.GetItemCount(123975);
        if (step < Bosses.size())
        {
            player.KilledMonsterCredit(299);
            Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "An unrelated creature completed the weekly");
            player.KilledMonsterCredit(Bosses[step]);
        }
        else
        {
            player.UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_DUNGEON_ENCOUNTER, 1814);
            player.Unit::Update(150);
            Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "An unrelated encounter completed the weekly");
            player.UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_DUNGEON_ENCOUNTER, Encounters[step - Bosses.size()]);
            player.Unit::Update(150); // The criteria tree reports progress to the quest.
            player.Unit::Update(1100); // Quest completion has its own delay.
        }
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Native raid credit did not complete the weekly");
        sWorld->setWorldState(WS_WEEKLY_RESET_TIME, reset + WEEK);
        Position const end = receiver.GetPosition();
        map.PlayerRelocation(&player, end.GetPositionX(), end.GetPositionY(), end.GetPositionZ(), end.GetOrientation());
        Require(receiver.hasInvolvedQuest(questId) && player.CanRewardQuest(quest, false), "Rotated weekly lost its turn-in");
        player.RewardQuest(quest, 0, &receiver, false);
        Require(!player.SatisfyQuestWeek(quest), "Weekly reward did not record its lockout");
        if (step < Bosses.size())
        {
            Require(player.GetItemCount(123975) == previousLoot + 1, "The original raid cache was not granted");
            player.DestroyItemCount(123975, 1, true);
        }
        else
            Require(player.GetCurrency(823) == previousCurrency + 1000, "The original Apexis reward was not granted");
        player.ResetWeeklyQuestStatus();
        std::cout << "PASS weekly " << questId << " accepted, completed and rewarded after rotation\n";
    }

    session.SetPlayer(nullptr);
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        LoadWeeklies();
        CheckFaction({1153, RACE_ORC, 25300920, 261202});
        CheckFaction({1159, RACE_HUMAN, 261386, 261387});
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
