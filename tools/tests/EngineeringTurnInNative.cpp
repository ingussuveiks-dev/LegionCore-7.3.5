#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"

namespace
{
void LoadInputs()
{
    auto quests = WorldDatabase.Query(
#include "NativeEngineeringTurnIn.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both existing specializations are required");
    auto& questStore = sQuestDataStore->*Access(QuestVectorTag{});
    questStore.resize(29478);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(questStore.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        questStore[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (quests->NextRow());

    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(29475,29477) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 6, "Both original three-material turn-in lists are required");
    do
    {
        auto fields = objectives->Fetch();
        Require(fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM, "An engineering objective is no longer a material");
        questStore[fields[1].GetUInt32()]->LoadQuestObjective(fields);
    } while (objectives->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(135576,11527,36547,78364)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29475,29477)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(29475,29477)");
    Require(addons && addons->GetRowCount() == 2, "Both existing engineering gates are required");
    do
    {
        auto quest = questStore[addons->Fetch()[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(addons->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        Require(quest->RequiredSkillId == SKILL_ENGINEERING && quest->RequiredSkillPoints == 190 && quest->ExclusiveGroup == 3639,
            "Skill requirements and specialization exclusion must remain intact");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->Id);
    } while (addons->NextRow());
}

void Check(uint32 trainerId, uint64 spawnId, Races race, uint32 questId, bool baseline)
{
    auto spawn = sObjectMgr->GetCreatureData(spawnId);
    Require(spawn && spawn->id == trainerId, "Could not find the original capital-city trainer");
    Map map(spawn->mapid, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    auto npc = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(spawn->mapid, trainerId, spawnId));
    Require(npc && npc->IsAlive() && npc->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_TRAINER) &&
        npc->hasInvolvedQuest(29475) && npc->hasInvolvedQuest(29477), "A trainer lost its service or authored quest relations");

    auto session = new WorldSession(0, "Engineering native turn-in probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, spawnId + questId, npc->GetNearPosition(1.0f, 0.0f));
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(30);
    player.SetSkill(SKILL_ENGINEERING, 3, 189, 225);
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(!player.CanTakeQuest(quest, false), "Engineering below 190 can accept the specialization");
    player.SetSkill(SKILL_ENGINEERING, 3, 190, 225);
    Require(player.CanTakeQuest(quest, false), "Engineering 190 was rejected");
    player.AddQuestAndCheckCompletion(quest, nullptr);
    for (auto const& objective : quest->GetObjectives())
        Require(player.AddItem(objective.ObjectID, objective.Amount), "Could not supply the crafted fixture materials");
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The ordinary material objectives did not complete");

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = npc->GetGUID();
    reward.ItemChoiceID = 0;
    session->HandleQuestGiverChooseReward(reward);
    if (baseline)
    {
        Require(!player.GetQuestRewardStatus(questId) && !npc->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
            "The old trainer must reject an otherwise ready reward for lack of the questgiver flag");
        return;
    }
    Require(player.GetQuestRewardStatus(questId), "The actual trainer rejected the native reward packet");
    Tick(player, 1000);
    Require(player.HasSpell(questId == 29475 ? 20222 : 20219) && !player.HasSpell(questId == 29475 ? 20219 : 20222),
        "Reward did not teach exactly the chosen specialization");
    for (auto const& objective : quest->GetObjectives())
        Require(!player.GetItemCount(objective.ObjectID), "Reward left a required crafted material behind");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(questId == 29475 ? 29477 : 29475), false),
        "The original mutually exclusive specialization became eligible");
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Reward requires private test databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadInputs();
        bool baseline = sConfigMgr->GetBoolDefault("NativeEngineeringTurnIn.Baseline", false);
        Check(11031, 135576, RACE_UNDEAD_PLAYER, 29475, baseline);
        Check(16667, 11527, RACE_BLOODELF, 29477, baseline);
        Check(16726, 36547, RACE_DRAENEI, 29475, baseline);
        Check(52636, 78364, RACE_NIGHTELF, 29477, baseline);
        std::cout << (baseline ? "EXPECTED_BROKEN four existing trainers reject valid specialization turn-in packets\n" :
            "PASS both engineering specialization rewards, four capital-city trainers, native materials, skill 190 and exclusion\n");
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
