#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Lunarfall = 1158, Shadowmoon = 1116, Welcome = 33075, Mission = 34692;
constexpr uint32 Yrel = 80568, Samaara = 75005, Arrival = 80718, Village = 6923;
constexpr uint64 YrelSpawn = 1000003, VillageSpawn = 352229, LaterVillageSpawn = 314149, OutsideSpawn = 352508;

void LoadEmbaari(bool escort = false)
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(33075,34692,33765,33905,34019,34054)");
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(1000003,352508,352229,314149)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33075,33765)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=33075");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry IN(17,35,36,37)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry IN(17,35,36,37)) OR (SourceTypeOrReferenceId=22 AND SourceEntry=75005)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=75005");
    WorldDatabase.DirectExecute(escort
        ? "CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(75005,76054)"
        : "CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=75005");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(33075,34692)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Shadowmoon, {}}, {Lunarfall, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& FindSamaara(Map& field, uint64 spawn)
{
    auto const pos = SpawnPoint(spawn);
    field.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
    auto* actor = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Shadowmoon, Samaara, spawn));
    Require(actor && actor->IsAlive(), "The original Samaara did not load");
    return *actor;
}

void TriggerArrival(LootPlayer& player, Creature& samaara)
{
    samaara.AI()->MoveInLineOfSight_Safe(&player);
    samaara.AI()->UpdateAI(1300);
    Advance(player, 1500);
}

void CheckEmbaari()
{
    bool const baseline = std::getenv("EMBAARI_ARRIVAL_BASELINE") != nullptr;
    LoadEmbaari();
    constexpr uint32 playerId = 330750;
    Map field(Shadowmoon, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Lunarfall, 0);
    GarrisonMap home(Lunarfall, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Embaari visitor"), home, playerId, SpawnPoint(YrelSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(SITE_ID_GARRISON_ALLIANCE, true), "The player's Lunarfall could not be established");
    auto& yrel = FindActor(player, Yrel, YrelSpawn);
    Accept(player, yrel, Welcome);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_NONE, "Yrel skipped the first mission prerequisite");
    player.SetRewardedQuest(Mission);
    Accept(player, yrel, Welcome);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_INCOMPLETE, "Yrel did not offer A Hero's Welcome after the first mission");

    EnterQuestMap(player, field, SpawnPoint(OutsideSpawn));
    auto& outside = FindSamaara(field, OutsideSpawn);
    player.SetPhaseId({4344}, false);
    Require(player.InSamePhase(&outside) && outside.GetAreaId() != Village, "The original outside Samaara is not available for comparison");
    TriggerArrival(player, outside);
    if (baseline)
    {
        Require(player.GetQuestObjectiveData(Welcome, Arrival) == 1,
            "The old timer did not grant village arrival at the outside actor");
        std::cout << "EXPECTED COUNTERFACTUAL the outside Samaara's timer credits village arrival\n";
        return;
    }
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Welcome, Arrival),
        "Samaara outside Embaari granted arrival");

    auto& village = FindSamaara(field, VillageSpawn);
    player.SetPhaseId({4996}, false);
    Position distant = village.GetPosition();
    distant.m_positionX += 35.0f;
    Move(player, distant);
    TriggerArrival(player, village);
    Require(!player.GetQuestObjectiveData(Welcome, Arrival), "Samaara granted arrival outside her range");
    player.SetPhaseId({4344}, false);
    Move(player, village.GetPosition());
    Require(!player.InSamePhase(&village), "Samaara unexpectedly shares the outside phase");
    TriggerArrival(player, village);
    Require(!player.GetQuestObjectiveData(Welcome, Arrival), "Samaara granted arrival while out of phase");
    player.SetPhaseId({4996}, false);
    Require(player.InSamePhase(&village) && village.GetAreaId() == Village, "Samaara's original Embaari phase did not load");
    TriggerArrival(player, village);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Welcome, Arrival) == 1,
        "Arrival at the original village actor did not complete the quest");
    for (uint32 credit = 80663; credit <= 80670; ++credit)
        Require(!player.GetQuestObjectiveData(Welcome, credit), "Samaara awarded a hidden Yrel route milestone");

    auto const slot = player.FindQuestSlot(Welcome);
    Require(slot < MAX_QUEST_LOG_SIZE, "The arrival lost its quest slot before turn-in");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = slot;
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    EnterQuestMap(player, home, SpawnPoint(YrelSpawn));
    Accept(player, yrel, Welcome);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(34054), nullptr);
    EnterQuestMap(player, field, SpawnPoint(LaterVillageSpawn));
    auto& later = FindSamaara(field, LaterVillageSpawn);
    player.SetPhaseId({4998}, false);
    Require(player.InSamePhase(&later) && !player.InSamePhase(&village), "The existing alternate Samaara phase did not activate");
    TriggerArrival(player, later);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_COMPLETE, "The original alternate phase could not receive arrival");
    // Completing this quest requests phase regeneration. The probe selects the original phase explicitly.
    player.SetPhaseId({4998}, false);
    Require(later.hasInvolvedQuest(Welcome) && player.CanInteractWithQuestGiver(&later), "The original village reward interaction is unavailable");
    Require(player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(Welcome), false), "The completed objective does not admit the reward");
    Reward(player, later, Welcome);
    Require(player.GetQuestRewardStatus(Welcome), "The quest could not be turned in at the original village actor");
    Accept(player, later, 33765);
    Require(player.GetQuestStatus(33765) == QUEST_STATUS_INCOMPLETE, "The village actor did not offer Dark Enemies");
    std::cout << "PASS Embaari arrival range and phase checks, retry, original turn-in and Dark Enemies handoff\n";
}
}

#ifndef EMBAARI_ARRIVAL_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEmbaari, false); }
#endif
