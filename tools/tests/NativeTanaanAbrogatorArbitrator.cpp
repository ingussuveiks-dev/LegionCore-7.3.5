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
constexpr uint32 Jungle = 1464, Cluster = 115981, Rune = 115510, Tablet = 115509, Might = 36013, Crystals = 823;

struct WeeklyExchange
{
    uint32 Quest;
    uint32 ParentQuest;
    uint32 Npc;
    uint32 Price;
    uint32 RewardItem;
    uint32 RewardCount;
    std::array<uint64, 2> Camps;
};

constexpr WeeklyExchange Abrogator{40235, Legacy, 99180, 14958, Cluster, 5, {299478, 299596}};
constexpr WeeklyExchange Ironworker{40237, Might, 99183, 20000, Rune, 75, {299502, 299594}};

void ApplyExchangeUpdate(WeeklyExchange const& route, char const* update)
{
    if (!update)
        return;

    ApplyHighmaulMigration(update);
    ApplyHighmaulMigration(update); // The weekly offer and conditions must remain unique.
    auto counts = WorldDatabase.PQuery("SELECT (SELECT COUNT(*) FROM creature_queststarter WHERE quest=%u),"
        "(SELECT COUNT(*) FROM conditions WHERE SourceEntry=%u)", route.Quest, route.Quest);
    Require(counts && counts->Fetch()[0].GetUInt32() == 1 && counts->Fetch()[1].GetUInt32() == 2,
        "Applying the migration twice did not produce exactly one offer and two eligibility conditions");
}

void LoadExchanges(char const* abrogatorUpdate, char const* ironworkerUpdate)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(35998,36013,40235,40237)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(299478,299596,299502,299594)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35998,36013,40235,40237)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(40235,40237)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(40235,40237)");
    if (abrogatorUpdate || ironworkerUpdate)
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
        ApplyExchangeUpdate(Abrogator, abrogatorUpdate);
        ApplyExchangeUpdate(Ironworker, ironworkerUpdate);
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry IN(115510,170470)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35998,36013,40235,40237)");
    LoadBarrensQuests(sql.c_str(), 4);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,"
        "ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,"
        "RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle "
        "FROM quest_template_addon WHERE ID IN(40235,40237)");
    Require(addon && addon->GetRowCount() == 2, "The original weekly add-ons are missing");
    do
    {
        auto* fields = addon->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->LoadQuestTemplateAddon(fields);
    } while (addon->NextRow());

    Require(sObjectMgr->LoadTrinityStrings(), "The original interaction strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    if (abrogatorUpdate || ironworkerUpdate || WorldDatabase.Query("SELECT SourceEntry FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    if (ironworkerUpdate)
    {
        LootIdSet used;
        LootTemplates_Spell.LoadAndCollectLootIds(used);
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, 402372);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, Abrogator.Camps.back() + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(ironworkerUpdate ? 402370000 : 402350000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Jungle,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Jungle,{}}});
}

void UseRewardItem(LootPlayer& player, uint32 itemId, uint32 spellId)
{
    auto* item = player.GetItemByEntry(itemId);
    Require(item, "The weekly reward did not reach inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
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

Creature& CampActor(Map& jungle, WeeklyExchange const& route, size_t index)
{
    uint64 const spawn = route.Camps[index];
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == route.Npc && placement->mapid == Jungle && placement->areaId == 7522 + index,
        "The original camp placement is missing");
    jungle.LoadGrid(placement->posX, placement->posY);
    auto* giver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Jungle, route.Npc, spawn));
    Require(giver && giver->IsAlive() && giver->hasInvolvedQuest(route.Quest), "The original camp receiver did not publish");
    return *giver;
}

void VerifyRewardProgress(LootPlayer& player, WeeklyExchange const& route)
{
    if (route.Quest == Ironworker.Quest)
    {
        Require(player.AddItem(Rune, 225), "Could not set up assembly with 75 newly received runes");
        UseRewardItem(player, Rune, 170470);
        Require(!player.GetItemCount(Rune) && player.GetItemCount(Tablet) == 1 &&
            player.GetQuestStatus(Might) == QUEST_STATUS_INCOMPLETE, "The original assembly did not consume 300 runes and award exactly one tablet");
        Require(player.AddItem(Tablet, 2), "Could not set up the remaining tablets for the parent completion check");
    }
    else
    {
        for (uint32 opened = 1; opened <= 5; ++opened)
        {
            UseRewardItem(player, Cluster, 170648);
            Require(player.GetItemCount(Cluster) == 5 - opened && player.GetItemCount(Stone) == 5 * opened,
                "The original cluster use did not yield five Abrogator Stones");
        }
        Require(player.AddItem(Stone, 100), "Could not set up the remaining stones for the parent completion check");
    }
    Require(player.GetQuestStatus(route.ParentQuest) == QUEST_STATUS_COMPLETE,
        "The weekly reward did not contribute to the matching parent quest");
}

void PayOtherWeekly(LootPlayer& player, Creature& ironworker, size_t index)
{
    auto& klukkluk = CampActor(*ironworker.GetMap(), Abrogator, index);
    Move(player, klukkluk.GetPosition());
    player.AddQuest(sQuestDataStore->GetQuestTemplate(Legacy), nullptr);
    player.ModifyCurrency(Crystals, Abrogator.Price, false, true);
    uint32 const before = player.GetCurrency(Crystals);
    Accept(player, klukkluk, Abrogator.Quest);
    Reward(player, klukkluk, Abrogator.Quest);
    Require(player.GetCurrency(Crystals) == before - Abrogator.Price && player.GetItemCount(Cluster) == Abrogator.RewardCount &&
        player.IsQuestWeekRewarded(Abrogator.Quest), "Abrogator Arbitrator did not retain an independent payment and reward");
    Move(player, ironworker.GetPosition());
}

void CheckExchange(Map& jungle, WeeklyExchange const& route, size_t index, bool fixed)
{
    auto& giver = CampActor(jungle, route, index);
    bool const isIronworker = route.Quest == Ironworker.Quest;
    uint32 const exchange = route.Quest;
    uint32 const price = route.Price;
    uint32 const item = route.RewardItem;

    LootPlayer player(KeepSession(jungle, "Tanaan crystal exchange"), jungle, exchange * 10 + index, giver.GetPosition());
    PrepareHighmaul(player, index == 0 ? RACE_HUMAN : RACE_ORC);
    player.ModifyCurrency(Crystals, price - 1, false, true);
    auto const* quest = sQuestDataStore->GetQuestTemplate(exchange);
    auto const* parent = sQuestDataStore->GetQuestTemplate(route.ParentQuest);
    Require(quest->IsWeekly() && quest->IsRepeatable() && !quest->HasFlag(QUEST_FLAGS_SHARABLE) &&
        quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_CURRENCY &&
        quest->GetObjectives().front().ObjectID == Crystals && quest->GetObjectives().front().Amount == int32(price) &&
        quest->RewardItemId[0] == item && quest->RewardItemCount[0] == route.RewardCount,
        "The original weekly cost or guaranteed reward changed");
    if (isIronworker && fixed && index == 1)
        PayOtherWeekly(player, giver, index);
    Require(player.GetQuestDialogStatus(&giver) == QuestGiverStatus::None, "The actor advertised an exchange without its matching parent quest");
    Accept(player, giver, exchange);
    Reward(player, giver, exchange);
    Require(!player.IsActiveQuest(exchange) && player.GetCurrency(Crystals) == price - 1 && !player.GetItemCount(item),
        "A visitor without the parent quest could accept or turn in the exchange");

    player.AddQuest(parent, nullptr);
    Require(player.GetQuestStatus(route.ParentQuest) == QUEST_STATUS_INCOMPLETE, "Missing the active parent quest");
    Require(player.GetQuestDialogStatus(&giver) == (fixed ? QuestGiverStatus::LegendaryQuest : QuestGiverStatus::None),
        "The availability marker does not reflect the original weekly offer");
    Accept(player, giver, exchange);
    if (!fixed)
    {
        Require(!giver.hasQuest(exchange) && !player.IsActiveQuest(exchange), "The missing starter was not reproduced");
        return;
    }
    Require(giver.hasQuest(exchange) && player.GetQuestStatus(exchange) == QUEST_STATUS_INCOMPLETE, "The camp actor did not offer the weekly");
    Reward(player, giver, exchange);
    Require(player.GetCurrency(Crystals) == price - 1 && !player.GetItemCount(item), "An underfunded exchange altered currency or inventory");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(exchange);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(exchange) && player.SatisfyQuestWeek(quest), "Abandoning the uncompleted exchange spent the weekly receipt");
    Accept(player, giver, exchange);
    player.ModifyCurrency(Crystals, 1, false, true);
    Require(player.GetQuestStatus(exchange) == QUEST_STATUS_COMPLETE, "The real currency threshold did not complete the exchange");
    FillCoinBags(player);
    Reward(player, giver, exchange);
    Require(player.GetCurrency(Crystals) == price && !player.GetItemCount(item) && player.SatisfyQuestWeek(quest),
        "Trying to turn in with a full backpack consumed the crystals or lockout");
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    player.ModifyCurrency(Crystals, 17, false, true);
    Reward(player, giver, exchange);
    Reward(player, giver, exchange);
    Require(player.GetCurrency(Crystals) == 17 && player.GetItemCount(item) == route.RewardCount && !player.SatisfyQuestWeek(quest),
        "A native turn-in did not exchange the exact crystal cost for the original reward once");
    Accept(player, giver, exchange);
    Require(!player.IsActiveQuest(exchange), "The same weekly exchange was offered twice");
    VerifyRewardProgress(player, route);

    ReloadWeeklyReceipt(player);
    if (std::getenv("LEGION_TANAAN_EXPECT_UNSAVED"))
    {
        Require(player.SatisfyQuestWeek(quest), "The old reward path unexpectedly saved its weekly receipt with the payment");
        std::cout << "EXPECTED COUNTERFACTUAL the old reward path lost the paid weekly receipt on reload\n";
        return;
    }
    Accept(player, giver, exchange);
    Require(!player.SatisfyQuestWeek(quest) && !player.IsActiveQuest(exchange), "Reloading the weekly receipt reopened the already paid exchange");
    if (isIronworker)
    {
        if (index == 0)
        {
            PayOtherWeekly(player, giver, index);
            ReloadWeeklyReceipt(player);
        }
        Require(player.IsQuestWeekRewarded(Abrogator.Quest) && player.IsQuestWeekRewarded(Ironworker.Quest),
            "The two paid Tanaan exchanges did not reload as distinct weekly receipts");
    }
    player.ResetWeeklyQuestStatus();
    Accept(player, giver, exchange);
    Require(player.GetQuestStatus(exchange) == QUEST_STATUS_INCOMPLETE, "The reset did not reopen the weekly while the completed parent was still in the log");
    abandon.Entry = player.FindQuestSlot(exchange);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    player.RemoveActiveQuest(route.ParentQuest);
    player.SetRewardedQuest(route.ParentQuest);
    Accept(player, giver, exchange);
    Require(!player.IsActiveQuest(exchange), "A player who turned in the parent quest could still start an exchange");
    std::cout << "PASS weekly " << exchange << " camp " << route.Camps[index]
              << " native offer, exact payment, reward use, bag retry and reset\n";
}

void CheckTanaanExchange()
{
    auto const* abrogatorUpdate = std::getenv("LEGION_TANAAN_ABROGATOR_UPDATE");
    auto const* ironworkerUpdate = std::getenv("LEGION_TANAAN_IRONWORKER_UPDATE");
    bool const checkIronworker = ironworkerUpdate != nullptr;
    if (checkIronworker && std::string_view(ironworkerUpdate) == "baseline")
        ironworkerUpdate = nullptr;
    auto const& route = checkIronworker ? Ironworker : Abrogator;
    bool const fixed = checkIronworker ? ironworkerUpdate != nullptr : abrogatorUpdate != nullptr;
    LoadExchanges(abrogatorUpdate, ironworkerUpdate);
    Map jungle(Jungle, 324, 0, DIFFICULTY_NONE);
    for (size_t index = 0; index < route.Camps.size(); ++index)
        CheckExchange(jungle, route, index, fixed);
    if (!fixed)
        std::cout << "EXPECTED COUNTERFACTUAL weekly " << route.Quest << " has a turn-in relation but neither camp can offer it\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTanaanExchange, false); }
