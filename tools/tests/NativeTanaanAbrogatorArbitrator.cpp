#define main RetainedHighmaulMain
#include "NativeHighmaulRingLoot.cpp"
#undef main
#include "SpellPackets.h"

struct LoadExchangeWeeklies
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadExchangeWeeklies);
};
template struct FixtureAccess<LoadExchangeWeeklies, &Player::_LoadWeeklyQuestStatus>;

namespace
{
constexpr uint32 Jungle = 1464, Klukkluk = 99180, Exchange = 40235, Cluster = 115981, Crystals = 823, Price = 14958;
constexpr std::array<uint64, 2> Camps{299478, 299596};

void LoadExchange(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(35998,40235)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(299478,299596)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35998,40235)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=40235");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=40235");
    if (update)
    {
        for (auto const* name : {"quest_template", "creature_queststarter", "creature_questender", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The exchange migration requires private temporary tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition)");
        ApplyHighmaulMigration(update);
        ApplyHighmaulMigration(update); // The weekly offer and conditions must remain unique.
        auto counts = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM creature_queststarter WHERE quest=40235),(SELECT COUNT(*) FROM conditions)");
        Require(counts && counts->Fetch()[0].GetUInt32() == 1 && counts->Fetch()[1].GetUInt32() == 2,
            "Applying the migration twice did not produce exactly one offer and two eligibility conditions");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35998,40235)");
    LoadBarrensQuests(sql.c_str(), 2);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,"
        "ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,"
        "RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle "
        "FROM quest_template_addon WHERE ID=40235");
    Require(bool(addon), "The original weekly add-on is missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Exchange))->LoadQuestTemplateAddon(addon->Fetch());

    Require(sObjectMgr->LoadTrinityStrings(), "The original interaction strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    if (update)
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 402352);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, Camps.back() + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402350000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Jungle,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Jungle,{}}});
}

void OpenCluster(LootPlayer& player)
{
    auto* cluster = player.GetItemByEntry(Cluster);
    Require(cluster, "The weekly reward did not reach inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = cluster->GetGUID();
    use.bagIndex = cluster->GetBagSlot();
    use.slot = cluster->GetSlot();
    use.Cast.SpellID = 170648;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 3000);
}

void ReloadWeeklyReceipt(LootPlayer& player)
{
    player.ResetWeeklyQuestStatus();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_WEEKLYQUESTSTATUS);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows)
    {
        (player.*Access(LoadExchangeWeeklies{}))(std::move(rows));
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "The weekly receipt login query did not finish");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void CheckExchange(Map& jungle, size_t index, bool fixed)
{
    uint64 const spawn = Camps[index];
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == Klukkluk && placement->mapid == Jungle && placement->areaId == 7522 + index,
        "The original Kluk'kluk camp placement is missing");
    jungle.LoadGrid(placement->posX, placement->posY);
    auto* giver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Jungle, Klukkluk, spawn));
    Require(giver && giver->IsAlive() && giver->hasInvolvedQuest(Exchange), "The original camp receiver did not publish");

    LootPlayer player(KeepSession(jungle, "Tanaan crystal exchange"), jungle, 402350 + index, giver->GetPosition());
    PrepareHighmaul(player, index == 0 ? RACE_HUMAN : RACE_ORC);
    player.ModifyCurrency(Crystals, Price - 1, false, true);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Exchange);
    auto const* legacy = sQuestDataStore->GetQuestTemplate(Legacy);
    Require(quest->IsWeekly() && quest->IsRepeatable() && !quest->HasFlag(QUEST_FLAGS_SHARABLE) &&
        quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_CURRENCY &&
        quest->GetObjectives().front().ObjectID == Crystals && quest->GetObjectives().front().Amount == Price &&
        quest->RewardItemId[0] == Cluster && quest->RewardItemCount[0] == 5,
        "The original weekly cost or guaranteed reward changed");
    Require(player.GetQuestDialogStatus(giver) == QuestGiverStatus::None, "Kluk'kluk advertised the exchange without Legacy");
    Accept(player, *giver, Exchange);
    Reward(player, *giver, Exchange);
    Require(!player.IsActiveQuest(Exchange) && player.GetCurrency(Crystals) == Price - 1 && !player.GetItemCount(Cluster),
        "A visitor without Legacy could accept or turn in the exchange");

    player.AddQuest(legacy, nullptr);
    Require(player.GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE, "Missing the active parent quest");
    Require(player.GetQuestDialogStatus(giver) == (fixed ? QuestGiverStatus::LegendaryQuest : QuestGiverStatus::None),
        "Kluk'kluk's availability marker does not reflect the original weekly offer");
    Accept(player, *giver, Exchange);
    if (!fixed)
    {
        Require(!giver->hasQuest(Exchange) && !player.IsActiveQuest(Exchange), "The missing starter was not reproduced");
        return;
    }
    Require(giver->hasQuest(Exchange) && player.GetQuestStatus(Exchange) == QUEST_STATUS_INCOMPLETE, "Kluk'kluk did not offer the weekly");
    Reward(player, *giver, Exchange);
    Require(player.GetCurrency(Crystals) == Price - 1 && !player.GetItemCount(Cluster), "An underfunded exchange altered currency or inventory");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Exchange);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(Exchange) && player.SatisfyQuestWeek(quest), "Abandoning the uncompleted exchange spent the weekly receipt");
    Accept(player, *giver, Exchange);
    player.ModifyCurrency(Crystals, 1, false, true);
    Require(player.GetQuestStatus(Exchange) == QUEST_STATUS_COMPLETE, "The real currency threshold did not complete the exchange");
    FillCoinBags(player);
    Reward(player, *giver, Exchange);
    Require(player.GetCurrency(Crystals) == Price && !player.GetItemCount(Cluster) && player.SatisfyQuestWeek(quest),
        "Trying to turn in with a full backpack consumed the crystals or lockout");
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    player.ModifyCurrency(Crystals, 17, false, true);
    Reward(player, *giver, Exchange);
    Reward(player, *giver, Exchange);
    Require(player.GetCurrency(Crystals) == 17 && player.GetItemCount(Cluster) == 5 && !player.SatisfyQuestWeek(quest),
        "A native turn-in did not exchange exactly 14,958 crystals for five clusters once");
    Accept(player, *giver, Exchange);
    Require(!player.IsActiveQuest(Exchange), "The same weekly exchange was offered twice");
    for (uint32 opened = 1; opened <= 5; ++opened)
    {
        OpenCluster(player);
        Require(player.GetItemCount(Cluster) == 5 - opened && player.GetItemCount(Stone) == 5 * opened,
            "The original cluster use did not yield five Abrogator Stones");
    }
    Require(player.AddItem(Stone, 100) && player.GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE,
        "The five original clusters did not contribute to the 125-stone requirement");

    ReloadWeeklyReceipt(player);
    if (std::getenv("LEGION_TANAAN_EXPECT_UNSAVED"))
    {
        Require(player.SatisfyQuestWeek(quest), "The old reward path unexpectedly saved its weekly receipt with the payment");
        std::cout << "EXPECTED COUNTERFACTUAL the old reward path lost the paid weekly receipt on reload\n";
        return;
    }
    Accept(player, *giver, Exchange);
    Require(!player.SatisfyQuestWeek(quest) && !player.IsActiveQuest(Exchange), "Reloading the weekly receipt reopened the already paid exchange");
    player.ResetWeeklyQuestStatus();
    Accept(player, *giver, Exchange);
    Require(player.GetQuestStatus(Exchange) == QUEST_STATUS_INCOMPLETE, "The reset did not reopen the weekly with Legacy still in the log");
    abandon.Entry = player.FindQuestSlot(Exchange);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    player.RemoveActiveQuest(Legacy);
    player.SetRewardedQuest(Legacy);
    Accept(player, *giver, Exchange);
    Require(!player.IsActiveQuest(Exchange), "A player who turned in Legacy could still start an exchange");
    std::cout << "PASS camp " << spawn << " native weekly admission, exact payment, five cluster uses, bag retry and reset\n";
}

void CheckTanaanExchange()
{
    auto const* update = std::getenv("LEGION_TANAAN_ABROGATOR_UPDATE");
    LoadExchange(update);
    Map jungle(Jungle, 324, 0, DIFFICULTY_NONE);
    for (size_t index = 0; index < Camps.size(); ++index)
        CheckExchange(jungle, index, update != nullptr);
    if (!update)
        std::cout << "EXPECTED COUNTERFACTUAL Kluk'kluk has a turn-in relation but neither camp can offer the weekly quest\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTanaanExchange, false); }
