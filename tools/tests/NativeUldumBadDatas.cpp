#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include <fstream>

void AddSC_uldum_bad_datas();

namespace
{
constexpr uint32 QuestId = 28403, Escort = 48547, Speaker = 48554, Starter = 48528, Receiver = 48558;
constexpr uint64 StarterSpawn = 190937, ReceiverSpawn = 202612182;

void LoadBadDatas()
{
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=190937",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(36741,36744,36751,36763)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(207130,207151,207166)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=90430",
        "ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28402,28403,28404)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28402,28403,28404)",
        "CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=48528",
        "CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=48528",
        "ALTER TABLE npc_text ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=48528",
        "ALTER TABLE gossip_menu ADD PRIMARY KEY(MenuID,TextID)",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=48528",
        "ALTER TABLE gossip_menu_option ADD PRIMARY KEY(MenuID,OptionID)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=48528",
        "ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)"})
        WorldDatabase.DirectExecute(statement);

    auto* path = std::getenv("LEGION_ULDUM_BAD_DATAS_UPDATE");
    Require(path, "Missing staged Bad Datas migration");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Bad Datas migration");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28402,28403,28404)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_uldum_bad_datas();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{1, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ReceiverSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
}

void SelectReady(LootPlayer& player, Creature& starter, int32 option = 0)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = starter.GetGUID();
    select.GossipID = Starter;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

bool OpenReadyMenu(LootPlayer& player, Creature& starter)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = starter.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    return player.PlayerTalkClass->GetGossipMenu().GetItem(0);
}

void Tick(LootPlayer& player)
{
    player.Unit::Update(100);
    for (uint32 entry : {Escort, Speaker})
        if (auto* actor = Owned(player, entry))
            actor->Update(100);
    player.GetMap()->MoveAllCreaturesInMoveList();
    player.GetMap()->RemoveAllObjectsInRemoveList();
}

void Route(uint8 race, bool restart)
{
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* starter = Spawn(map, Starter, StarterSpawn);
    auto* receiver = Spawn(map, Receiver, ReceiverSpawn);
    Require(starter && receiver, "The original start or finish actor did not load");
    LootPlayer traveler(KeepSession(map, "Bad Datas traveler"), map, 2840300 + race, starter->GetPosition());
    LootPlayer visitor(KeepSession(map, "Bad Datas visitor"), map, 2840310 + race, starter->GetPosition());
    for (auto* player : {&traveler, &visitor})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(85);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
        player->SetRewardedQuest(28402);
    }
    Require(!OpenReadyMenu(traveler, *starter), "An unaccepted quest offered the ready option");
    SelectReady(traveler, *starter);
    Require(!Owned(traveler, Escort), "A pre-acceptance selection started the escort");
    Accept(traveler, *starter, QuestId);
    Require(OpenReadyMenu(traveler, *starter), "The recorded ready dialogue did not appear after acceptance");
    SelectReady(traveler, *starter, 7);
    Require(!Owned(traveler, Escort), "An unrelated selection started Harrison");
    SelectReady(traveler, *starter);
    auto* harrison = Owned(traveler, Escort);
    Require(harrison && harrison->HasQuestObjectScope() && !visitor.canSeeOrDetect(harrison), "Harrison was not privately tied to the accepted attempt");
    if (OpenReadyMenu(traveler, *starter))
        SelectReady(traveler, *starter);
    Require(traveler.GetSummonList(Escort)->size() == 1, "Repeated gossip duplicated Harrison");
    harrison->CastSpell(&traveler, 90430, true);
    Require(!traveler.GetQuestObjectiveData(QuestId, Escort) && !receiver->AI()->CanBeVisibleFor(&traveler),
        "The upload credited or exposed the turn-in before the console");

    if (restart)
    {
        Tick(traveler);
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(QuestId);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Tick(traveler);
        Require(!Owned(traveler, Escort), "Harrison outlived the abandoned attempt");
        Accept(traveler, *starter, QuestId);
        Require(OpenReadyMenu(traveler, *starter), "The quest retry could not open Harrison's menu");
        SelectReady(traveler, *starter);
    }

    bool heardConsole = false;
    for (uint32 elapsed = 0; elapsed < 210000 && traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        auto* current = Owned(traveler, Escort);
        Require(current, "The escort stopped before the turn-in");
        if (traveler.GetExactDist(current) > 6.f)
        {
            Move(traveler, current->GetPosition());
            traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
        }
        if (auto* speaker = Owned(traveler, Speaker); speaker && !heardConsole)
        {
            Require(speaker->GetExactDist2d(-9001.04f, 196.299f) < 1.f && !visitor.canSeeOrDetect(speaker) &&
                !traveler.GetQuestObjectiveData(QuestId, Escort), "Wrong console, quest scope, or premature credit");
            heardConsole = true;
        }
        Tick(traveler);
    }
    Require(heardConsole && traveler.GetQuestObjectiveData(QuestId, Escort) == 1 &&
        receiver->AI()->CanBeVisibleFor(&traveler) && !receiver->AI()->CanBeVisibleFor(&visitor),
        "The real console and escort arrival did not complete the quest exactly once");
    Move(traveler, receiver->GetPosition());
    auto const money = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetMoney() > money, "Harrison did not award Bad Datas");
    auto const paid = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetMoney() == paid, "Bad Datas paid twice");
    Accept(traveler, *receiver, 28404);
    Require(traveler.GetQuestStatus(28404) == QUEST_STATUS_INCOMPLETE, "The real receiver lost the next original quest");
    Tick(traveler);
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " ready gossip, private Harrison, southern console, following, credit and reward\n";
}

void TestBadDatas()
{
    LoadBadDatas();
    Route(RACE_HUMAN, false);
    Route(RACE_ORC, true);
    std::cout << "PASS Bad Datas validated in both faction routes\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestBadDatas, false); }
