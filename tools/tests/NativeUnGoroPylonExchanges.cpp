#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include <fstream>

void AddSC_go_scripts();

namespace
{
constexpr uint32 Watching = 24695;

struct Exchange
{
    uint32 QuestId;
    uint32 Pylon;
    uint64 Spawn;
    uint32 First;
    uint32 FirstCount;
    uint32 Second;
    uint32 SecondCount;
    uint32 RewardItem;
};

constexpr Exchange Recipes[] =
{
    {24724, 164955, 55294, 11188, 8, 11185, 6, 11562},
    {24725, 164955, 55294, 11186, 6, 11188, 8, 11566},
    {24726, 164957, 232125, 11185, 6, 11184, 8, 11563},
    {24727, 164957, 232125, 11184, 8, 11188, 6, 11567},
    {24728, 164956, 55295, 11186, 8, 11185, 6, 11564},
    {24729, 164956, 55295, 11186, 8, 11184, 6, 11565}
};

void LoadExchanges(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID=24695 OR QuestID BETWEEN 24724 AND 24729");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon "
        "WHERE ID IN(24695,24724,24725,24726,24727,24728,24729)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE entry=38263");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(164955,164956,164957,194549,206109,232526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(55294,55295,232125)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=72244");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE quest BETWEEN 24724 AND 24729");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest BETWEEN 24724 AND 24729");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 24724 AND 24729");
    for (char const* table : {"gameobject_template", "conditions", "creature_template", "gameobject", "quest_objectives",
        "quest_template_addon", "spell_target_position"})
    {
        auto definition = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(definition && definition->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The crystal exchange inputs were not isolated from the fixture snapshot");
    }
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName=CASE entry "
        "WHEN 194549 THEN 'go_single_quest_supply_chest' WHEN 206109 THEN 'go_allied_race_city_board' "
        "WHEN 232526 THEN 'go_nethergarde_claim_flag' END WHERE entry IN(194549,206109,232526)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
        "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    auto apply = [](char const* path)
    {
        Require(path, "The required fixture migration is missing");
        std::ifstream contents(path);
        Require(bool(contents), "The fixture migration could not be opened");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    };
    apply(std::getenv("LEGION_UNGORO_PYLON_MIGRATION"));
    if (!baseline)
    {
        for (int pass = 0; pass < 2; ++pass)
            apply(std::getenv("LEGION_UNGORO_EXCHANGES_MIGRATION"));
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24695,24724,24725,24726,24727,24728,24729)");
    LoadBarrensQuests(query.c_str(), 7);
    for (Exchange const& recipe : Recipes)
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", recipe.QuestId);
        Require(flags && bool(flags->Fetch()[0].GetUInt32() & QUEST_SPECIAL_FLAGS_REPEATABLE) == !baseline,
            "The exchange addon did not preserve the expected baseline or restored replay behavior");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(recipe.QuestId))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 240000);
    sObjectMgr->LoadGameobjects();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_go_scripts();
    sScriptMgr->SwapScriptContext(true);
}

GameObject& FindPylon(Map& map, Exchange const& recipe)
{
    auto const* placement = sObjectMgr->GetGOData(recipe.Spawn);
    Require(placement, "The original pylon placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* pylon = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, recipe.Pylon, recipe.Spawn));
    Require(pylon && pylon->hasQuest(recipe.QuestId) && pylon->hasInvolvedQuest(recipe.QuestId),
        "The original pylon offer or reward link did not load");
    pylon->Update(10000);
    return *pylon;
}

void ExchangeCrystals(LootPlayer& player, GameObject& pylon, Exchange const& recipe)
{
    uint32 const before = player.GetItemCount(recipe.RewardItem);
    Require(player.AddItem(recipe.First, recipe.FirstCount) && player.AddItem(recipe.Second, recipe.SecondCount - 1),
        "Could not put the original crystals in carried inventory");
    Accept(player, pylon, recipe.QuestId);
    Require(player.GetQuestStatus(recipe.QuestId) == QUEST_STATUS_INCOMPLETE, "The pylon did not open a new incomplete exchange");
    Require(player.AddItem(recipe.Second, 1) && player.GetQuestStatus(recipe.QuestId) == QUEST_STATUS_COMPLETE,
        "The last crystal did not complete the exact native combination");
    Reward(player, pylon, recipe.QuestId);
    Require(!player.IsActiveQuest(recipe.QuestId) && player.GetItemCount(recipe.RewardItem) == before + 6 &&
        !player.HasItemCount(recipe.First) && !player.HasItemCount(recipe.Second), "The pylon did not trade the exact ingredients for six charges");
}

void CheckExchanges()
{
    bool const baseline = std::getenv("LEGION_UNGORO_EXCHANGES_BASELINE") != nullptr;
    LoadExchanges(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto& north = FindPylon(map, Recipes[0]);
    LootPlayer player(KeepSession(map, "Un'Goro pylon exchanges"), map, 6601950, north.GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(54);
    if (baseline)
    {
        ExchangeCrystals(player, north, Recipes[0]);
        Require(!player.GetQuestRewardStatus(Watching), "The baseline removed the tested missing prerequisite");
        Accept(player, north, Recipes[0].QuestId);
        Require(!player.IsActiveQuest(Recipes[0].QuestId), "The baseline exchange unexpectedly allowed a second trade");
        std::cout << "EXPECTED COUNTERFACTUAL the northern pylon exchanged crystals without the observation reward and refused a repeat\n";
    }
    else
    {
        for (Exchange const& recipe : Recipes)
        {
            auto& pylon = FindPylon(map, recipe);
            Move(player, pylon.GetPosition());
            Accept(player, pylon, recipe.QuestId);
            Require(!player.IsActiveQuest(recipe.QuestId), "An original exchange opened before Ever Watching From Above");
        }
        LootPlayer legacy(KeepSession(map, "Un'Goro legacy active exchange"), map, 6601951, north.GetPosition());
        PrepareVisitor(legacy, RACE_HUMAN);
        legacy.SetLevel(54);
        Exchange const& old = Recipes[0];
        legacy.AddQuest(sQuestDataStore->GetQuestTemplate(old.QuestId), &north);
        Require(legacy.AddItem(old.First, old.FirstCount) && legacy.AddItem(old.Second, old.SecondCount),
            "Could not seed the carried crystals for the existing exchange");
        Reward(legacy, north, old.QuestId);
        Require(!legacy.IsActiveQuest(old.QuestId) && legacy.GetItemCount(old.RewardItem) == 6 && !legacy.GetQuestRewardStatus(Watching),
            "The admission condition incorrectly blocked an exchange already accepted before the repair");
        legacy.GetSession()->SetPlayer(nullptr);

        player.AddQuest(sQuestDataStore->GetQuestTemplate(Watching), nullptr);
        player.CompleteQuest(Watching);
        Move(player, north.GetPosition());
        Accept(player, north, Recipes[0].QuestId);
        Require(!player.IsActiveQuest(Recipes[0].QuestId), "Finishing objectives without claiming the Nablya reward opened an exchange");
        player.SetQuestSlot(player.FindQuestSlot(Watching), 0);
        player.RemoveActiveQuest(Watching);
        player.SetRewardedQuest(Watching);
        for (Exchange const& recipe : Recipes)
        {
            auto& pylon = FindPylon(map, recipe);
            Move(player, pylon.GetPosition());
            ExchangeCrystals(player, pylon, recipe);
            ExchangeCrystals(player, pylon, recipe);
        }
        std::cout << "PASS all six original pylon offers, reward prerequisite, exact ingredients and repeatable six-item rewards\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckExchanges, false); }
