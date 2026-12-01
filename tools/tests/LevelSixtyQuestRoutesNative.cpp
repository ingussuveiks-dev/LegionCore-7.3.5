#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "SmartScriptMgr.h"
#include "SmartAI.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 CullerQuest = 11868, LaneQuest = 11892, Karen = 25803, Horn = 35293;
constexpr std::array<uint32, 5> DetaParents{11866, CullerQuest, 11872, 11879, 11884};

void ShadowSixtyTable(char const* table, std::string const& where)
{
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE %s", table, table, where.c_str()).c_str());
}

void LoadCullerQuestData()
{
    // Include one existing visual-bearing quest so the native loader has a real visual row.
    std::string const questIds = "(11864,11865,11866,11867,11868,11869,11870,11871,11872,11876,11878,11879,11884,11892,30052)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN" + questIds);
    ShadowSixtyTable("quest_objectives", "QuestID IN" + questIds);
    ShadowSixtyTable("quest_visual_effect", "ID IN (SELECT ID FROM legion_world.quest_objectives WHERE QuestID IN" + questIds + ")");
    ShadowSixtyTable("creature_queststarter", "quest IN(11868,11892)");
    ShadowSixtyTable("creature_questender", "quest IN(11868,11892)");
    ShadowSixtyTable("creature", "map=571 AND guid IN(59102,74701,74703)");
    ShadowSixtyTable("smart_scripts", "source_type=0 AND entryorguid=25803");
    ShadowSixtyTable("creature_loot_template", "Entry=25803");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Karen loot must load");
}

void CheckCuller(Races race, bool petKill, bool original)
{
    Map map(BoreanMap, 300, 0, DIFFICULTY_NONE);
    auto& zaza = PlacedCreature(map, 25811, 74703);
    auto& lathorius = PlacedCreature(map, 25809, 74701);
    auto& karen = PlacedCreature(map, Karen, 59102);
    Require(sSmartScriptMgr->GetScript(Karen, SMART_SCRIPT_TYPE_CREATURE).size() == 3, "The three original combat rows must load");
    bool const hasCombatScript = dynamic_cast<SmartAI*>(karen.AI()) != nullptr;
    if (original)
    {
        Require(!hasCombatScript, "The original template must leave Karen's existing SmartAI rows unused");
        std::cout << "EXPECTED_BROKEN 11868 Karen's three authored events did not initialize on spawn 59102\n";
    }
    else
        Require(hasCombatScript, "The restored Karen combat script must initialize");
    Group group;
    LootPlayer player(Session(), map, 11868000 + race, zaza.GetPosition());
    LootPlayer member(Session(), map, 11868100 + race, zaza.GetPosition());
    LootPlayer outsider(Session(), map, 11868200 + race, zaza.GetPosition());
    for (LootPlayer* p : {&player, &member, &outsider})
        InitializePlayer(*p, race);

    auto followUp = sQuestDataStore->GetQuestTemplate(LaneQuest);
    Require(followUp && lathorius.hasQuest(LaneQuest) && lathorius.hasInvolvedQuest(LaneQuest) &&
        followUp->prevQuests.size() == DetaParents.size(), "Harold Lane needs the loaded five-way quest chain at Lathorius");
    for (uint32 parent : DetaParents)
    {
        auto quest = sQuestDataStore->GetQuestTemplate(parent);
        Require(quest && quest->ExclusiveGroup == -11884 &&
            std::find(followUp->prevQuests.begin(), followUp->prevQuests.end(), int32(parent)) != followUp->prevQuests.end(),
            "The original negative group and forward quest edge must reach Harold Lane");
    }

    Accept(player, zaza, CullerQuest);
    Require(player.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE, "Unfit for Death must be rewarded first");
    for (LootPlayer* p : {&player, &member})
    {
        p->SetRewardedQuest(Unfit);
        Accept(*p, zaza, CullerQuest);
        Require(p->GetQuestStatus(CullerQuest) == QUEST_STATUS_INCOMPLETE &&
            !p->GetQuestObjectiveData(CullerQuest, Karen), "Culler acceptance must begin before the real kill");
    }
    for (uint32 parent : DetaParents)
        if (parent != CullerQuest)
            member.SetRewardedQuest(parent);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !member.HasItemCount(Horn),
        "Other four rewards cannot bypass the Culler reward");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 11868);
    for (LootPlayer* p : {&player, &member, &outsider})
    {
        Group::MemberSlot slot;
        slot.Guid = p->GetGUID();
        slot.Class = p->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        p->SetGroup(&group, 0);
        MovePlayer(*p, karen);
    }
    if (petKill)
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&pet)));
        Tick(player, 150);
        Tick(member, 150);
    }
    else
    {
        player.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&player)));
        Tick(player, 150);
        Tick(member, 150);
    }
    Require(!karen.IsAlive() && player.GetQuestObjectiveData(CullerQuest, Karen) == 1 &&
        member.GetQuestObjectiveData(CullerQuest, Karen) == 1 && outsider.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE,
        "One real player or pet kill must award only the eligible player and group member");
    Require(!member.CanTakeQuest(followUp, false), "A completed Culler objective cannot replace its actual reward");
    for (LootPlayer* p : {&player, &member, &outsider})
        p->SetGroup(nullptr);

    Reward(player, zaza, CullerQuest);
    Accept(player, lathorius, LaneQuest);
    Require(player.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Horn),
        "Culler alone cannot open Harold Lane");
    Reward(member, zaza, CullerQuest);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_INCOMPLETE && member.GetItemCount(Horn) == 1,
        "All five rewards must open the original Lathorius offer and provide the horn");
    std::cout << "PASS 11868 race=" << race << " pet=" << petKill
        << " native Zaza admission, group credit and reward; five-way 11892 admission and horn\n";
}

}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false;
    bool closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private level-sixty fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        closeLogin = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        closeCharacters = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{BoreanMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{BoreanMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadCullerQuestData();
        bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.CullerBaseline", false);
        CheckCuller(RACE_HUMAN, true, original);
        CheckCuller(RACE_ORC, false, original);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
