#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();

namespace
{
constexpr uint32 IcecrownMap = 571;

void LoadRiders()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(67443,67681,67682,67696)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(30953,30954,30956)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(30953,30954,30956)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=13143");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=13143");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_icecrown();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Rider loot must load");
}

void CheckRiders(bool original)
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& vereth = PlacedCreature(map, 30944, 67443);
    Group party;
    LootPlayer player(Session(), map, 13161001, vereth.GetPosition());
    LootPlayer member(Session(), map, 13161002, vereth.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(member, RACE_HUMAN);
    player.SetLevel(75);
    member.SetLevel(75);
    struct Route { uint32 Quest, Entry, Spawn, Credit; };
    std::array<Route, 3> const routes{{
        {13161,30954,67682,31160}, {13162,30956,67696,31161}, {13163,30953,67681,31159}
    }};

    for (LootPlayer* participant : {&player, &member})
    {
        for (auto const& route : routes)
        {
            Accept(*participant, vereth, route.Quest);
            Require(participant->GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original prerequisites must block an unqualified rider offer");
        }
        participant->SetRewardedQuest(13146);
        participant->SetRewardedQuest(13147);
        Accept(*participant, vereth, routes.front().Quest);
        Require(participant->GetQuestStatus(routes.front().Quest) == QUEST_STATUS_NONE, "Two prerequisite rewards are insufficient");
        participant->SetRewardedQuest(13160);
        for (auto const& route : routes)
        {
            Accept(*participant, vereth, route.Quest);
            Require(participant->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Vereth must offer each Rider quest after all three prerequisites");
        }
    }

    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 13161);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
    }

    Accept(player, vereth, 13164);
    Require(player.GetQuestStatus(13164) == QUEST_STATUS_NONE, "The finale must require all three actual rider turn-ins");
    for (auto const& route : routes)
    {
        auto& rider = PlacedCreature(map, route.Entry, route.Spawn);
        MovePlayer(player, rider);
        MovePlayer(member, rider);
        if (route.Quest == 13161)
        {
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(&pet)));
        }
        else
            player.DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(&player)));
        Tick(player, 150);
        Tick(member, 150);
        Require(!rider.IsAlive(), "The original placed Rider must actually die");
        for (LootPlayer* participant : {&player, &member})
        {
            Require(participant->GetQuestStatus(route.Quest) == (original ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_COMPLETE) &&
                participant->GetQuestObjectiveData(route.Quest, route.Credit) == (original ? 0 : 1),
                Trinity::StringFormat("Rider %u must follow the expected death-credit path", route.Entry).c_str());
            for (auto const& other : routes)
                if (other.Quest > route.Quest)
                    Require(participant->GetQuestObjectiveData(other.Quest, other.Credit) == 0, "A Rider must never grant another Rider's credit");
        }
    }
    player.SetGroup(nullptr);
    member.SetGroup(nullptr);
    if (original)
    {
        std::cout << "EXPECTED_BROKEN 13161-13163 three real Rider deaths lacked their native objective aliases\n";
        return;
    }

    for (LootPlayer* participant : {&player, &member})
    {
        for (auto const& route : routes)
            Reward(*participant, vereth, route.Quest);
        Accept(*participant, vereth, 13164);
        Require(participant->GetQuestStatus(13164) == QUEST_STATUS_INCOMPLETE, "Only the three real turn-ins must open the Bloodbane finale");
    }
    std::cout << "PASS 13161-13163 real Rider deaths, pet and group credit, all turn-ins and 13164 admission\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Rider fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{IcecrownMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{IcecrownMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadRiders();
        CheckRiders(sConfigMgr->GetBoolDefault("NativeIcecrownRiders.Original", false));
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
