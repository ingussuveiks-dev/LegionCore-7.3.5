#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "InstanceScript.h"
#include "DisableMgr.h"
#include "MapInstanced.h"
#include "TemporarySummon.h"

void AddSC_magisters_terrace();
void AddSC_instance_magisters_terrace();

struct TerraceMoveQueueTag { using Type = void (Map::*)(); friend Type Access(TerraceMoveQueueTag); };
template struct FixtureAccess<TerraceMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 585, QuestId = 11490, Credit = 25042, Dragon = 24844, HumanForm = 24848, Orb = 187578;

void LoadTerrace()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11482,11488,11490,29684,29685,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(11482,11488,11490,29684,29685,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=585 AND id=24822");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=585 AND id=187578");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29684,11490,29685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29684,11490,29685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=585");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=16547");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables AS SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry=11488");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadEventScripts();
    DisableMgr::LoadDisables();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_magisters_terrace();
    AddSC_instance_magisters_terrace();
    sScriptMgr->SwapScriptContext(true);
}

void CheckTerrace(Difficulty difficulty)
{
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, 1149000 + difficulty, difficulty, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript() != nullptr, "The original Magisters' Terrace instance must load");
    auto const* placement = sObjectMgr->GetCreatureData(42632);
    Require(placement && placement->id == 24822, "Missing original questgiver placement");
    LootPlayer player(Session(), dungeon, 43 + difficulty, Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    InitializePlayer(player, difficulty == DIFFICULTY_HEROIC ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(70);
    std::list<Creature*> contacts;
    player.GetCreatureListWithEntryInGrid(contacts, 24822, 10.0f);
    Require(contacts.size() == 1 && contacts.front()->GetDBTableGUIDLow() == 42632, "The original Tyrith must enter the map");
    auto& tyrith = *contacts.front();
    Accept(player, tyrith, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Tyrith may not expose the orb quest before the active predecessor");
    player.SetRewardedQuest(11482);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(29684), nullptr);
    Require(player.CanCompleteQuest(29684), "The active alternate predecessor must be ready for the real turn-in");
    player.CompleteQuest(29684);
    Reward(player, tyrith, 29684);
    Accept(player, tyrith, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestRewardStatus(11488),
        "The active predecessor must unlock the quest without deprecated 11488");

    auto const* position = sObjectMgr->GetGOData(42718);
    Require(position && position->id == Orb, "Missing original Scrying Orb placement");
    dungeon.LoadGrid(position->posX, position->posY);
    dungeon.PlayerRelocation(&player, position->posX, position->posY, position->posZ, position->orientation);
    auto* orb = player.FindNearestGameObject(Orb, 10.0f);
    Require(orb && orb->GetDBTableGUIDLow() == 42718 && orb->GetGoType() == GAMEOBJECT_TYPE_CAMERA, "The actual camera orb must load");
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = orb->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    (dungeon.*Access(BoreanQueueTag{}))();
    auto* kalecgos = player.FindNearestCreature(Dragon, 120.0f, true);
    Require(kalecgos && kalecgos->ToTempSummon() && kalecgos->GetEntry() == Dragon, "The actual orb event must summon Kalecgos in dragon form");
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "Clicking the orb alone must not supply completion credit");
    for (uint32 elapsed = 0; elapsed < 110000 && kalecgos->GetEntry() != HumanForm; elapsed += 100)
    {
        kalecgos->Update(100);
        (dungeon.*Access(TerraceMoveQueueTag{}))();
        Tick(player, 100);
    }
    std::cout << "CASE Magisters' Terrace difficulty=" << unsigned(difficulty) << " entry=" << kalecgos->GetEntry()
              << " credit=" << player.GetQuestObjectiveData(QuestId, Credit) << '\n';
    Require(kalecgos->GetEntry() == HumanForm && player.GetQuestObjectiveData(QuestId, Credit) == 1,
        "The actual dragon arrival and transformation must award the Scryer objective");
    Reward(player, *kalecgos, QuestId);
    Accept(player, *kalecgos, 29685);
    Require(player.GetQuestStatus(29685) == QUEST_STATUS_INCOMPLETE, "The original human contact must offer Hard to Kill after turn-in");
    std::cout << "PASS 11490 difficulty=" << unsigned(difficulty) << " active predecessor, actual orb, dragon arrival and human reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    bool loginOpen = false, charOpen = false;
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Magisters' Terrace fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadTerrace();
        CheckTerrace(DIFFICULTY_NORMAL);
        CheckTerrace(DIFFICULTY_HEROIC);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
