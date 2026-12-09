#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"

namespace
{
constexpr uint32 Lunarfall = 1158, Shadowmoon = 1116, QianaQuest = 34646;
constexpr uint32 Maraad = 79457, QianaField = 79446, QianaHome = 81948, Thorn = 79953;
constexpr uint64 MaraadSpawn = 351768, QianaFieldSpawn = 351955, QianaHomeSpawn = 351963, ThornSpawn = 351755;

void LoadQiana()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34587,34646,34692,37451)");
    LoadBarrensQuests(query.c_str(), 4);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QianaQuest));
    Require(quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_TALKTO,
        "Qiana's original objective is not a conversation");
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_SPEAKTO);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(351768,351955,351963,351755)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34646,34692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34646,34692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(79446,81948)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE (zoneId=6719 AND entry=9) OR (zoneId=7078 AND entry IN(10,11))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=155071");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND (SourceGroup=6719 AND SourceEntry=9 OR SourceGroup=7078 AND SourceEntry IN(10,11))) "
        "OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(79446,81948))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34587,34646,34692,37451)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Shadowmoon, {}}, {Lunarfall, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckQiana()
{
    LoadQiana();
    constexpr uint32 playerId = 346460;
    Map field(Shadowmoon, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Lunarfall, 0);
    GarrisonMap home(Lunarfall, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Qiana's commander"), home, playerId, SpawnPoint(MaraadSpawn));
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
    auto& maraad = FindActor(player, Maraad, MaraadSpawn);
    Accept(player, maraad, QianaQuest);
    Require(player.GetQuestStatus(QianaQuest) == QUEST_STATUS_NONE, "Qiana's offer ignored the Barracks prerequisite");
    player.SetRewardedQuest(34587);
    Accept(player, maraad, QianaQuest);
    Require(player.GetQuestStatus(QianaQuest) == QUEST_STATUS_INCOMPLETE, "Maraad did not give the original Qiana quest");
    EnterQuestMap(player, field, SpawnPoint(QianaFieldSpawn));
    auto& qiana = FindActor(player, QianaField, QianaFieldSpawn);
    Require(player.InSamePhase(&qiana) && player.canSeeSpellClickOn(&qiana), "The original encounter with Qiana is unavailable");
    WorldPackets::Spells::SpellClick talk{WorldPacket(CMSG_SPELL_CLICK)};
    talk.SpellClickUnitGuid = qiana.GetGUID();
    player.GetSession()->HandleSpellClick(talk);
    Advance(player, 1500);
    Require(player.GetQuestStatus(QianaQuest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QianaQuest, QianaField) == 1,
        "The original Qiana interaction did not credit the objective");
    bool const baseline = std::getenv("QIANA_RECRUITMENT_BASELINE") != nullptr;
    Require(player.canSeeSpellClickOn(&qiana) == baseline, "The completed field interaction displays an unexpected click option");
    EnterQuestMap(player, home, SpawnPoint(QianaHomeSpawn));
    auto& receiver = FindActor(player, QianaHome, QianaHomeSpawn);
    Require(player.InSamePhase(&receiver) && player.CanInteractWithQuestGiver(&receiver), "The original Lunarfall turn-in is unavailable");
    Require(player.canSeeSpellClickOn(&receiver) == baseline, "The receiver displays an unexpected separate spell-click option");
    Reward(player, receiver, QianaQuest);
    Advance(player, 1000);
    auto const& followers = estate.GetFollowers(GARRISON_TYPE_GARRISON);
    Require(player.GetQuestRewardStatus(QianaQuest) && followers.size() == 1 && followers.begin()->second.PacketInfo.GarrFollowerID == 34,
        "The Qiana quest did not reward Qiana's actual follower record");
    Move(player, SpawnPoint(ThornSpawn));
    auto& thorn = FindActor(player, Thorn, ThornSpawn);
    Accept(player, thorn, 34692);
    Require(player.GetQuestStatus(34692) == QUEST_STATUS_INCOMPLETE, "Lieutenant Thorn did not offer Delegating on Draenor");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL both Qiana variants retain a redundant spell-click option\n";
    else
        std::cout << "PASS Qiana field interaction, Lunarfall turn-in and first mission offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckQiana, false); }
