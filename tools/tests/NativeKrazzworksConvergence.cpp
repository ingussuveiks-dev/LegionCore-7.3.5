#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"

namespace
{
constexpr uint32 KitchenSink = 28589, Reprisal = 28590, OffTheWall = 28591, KrazzWorks = 28595;
constexpr uint32 Samophlange = 64584;
constexpr uint32 KrazzAssignments[] = {28588, 28584, 28586};
constexpr uint32 HighbankAssignments[] = {28592, 28593, 28594};

void LoadConvergence(char const* migration)
{
    std::string const quests = "(28584,28586,28588,28589,28590,28591,28592,28593,28594,28595,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Krazzworks needs isolated data");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(153270,153905,153906)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry IN(28589,28590,28595))");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Krazzworks migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }

    auto const gates = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(28589,28595)");
    Require(gates && gates->Fetch()[0].GetUInt32() == (migration ? 5 : 0), "All five additional prerequisites must load exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 21, 50242);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

void PrepareHorde(LootPlayer& player, uint8 race = RACE_ORC)
{
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckKrazzworks()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadConvergence(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& captain = *Spawn(map, 48993, 153270);
    auto& patch = *Spawn(map, 49378, 153905);
    auto& patchAtShore = *Spawn(map, 49000, 153906);
    auto const* kitchenSink = sQuestDataStore->GetQuestTemplate(KitchenSink);
    auto const* reprisal = sQuestDataStore->GetQuestTemplate(Reprisal);
    auto const* offTheWall = sQuestDataStore->GetQuestTemplate(OffTheWall);
    auto const* krazzWorks = sQuestDataStore->GetQuestTemplate(KrazzWorks);
    Require(kitchenSink && reprisal && offTheWall && krazzWorks, "The original Krazzworks quest templates must load");
    LootPlayer horde(KeepSession(map, "Krazzworks visitor"), map, 361463, captain.GetPosition());
    PrepareHorde(horde);

    if (!migration)
    {
        horde.SetRewardedQuest(28588);
        horde.SetRewardedQuest(28593);
        Require(horde.CanTakeQuest(kitchenSink, false) && horde.CanTakeQuest(reprisal, false) && horde.CanTakeQuest(krazzWorks, false),
            "The original data must allow all three premature offers");
        std::cout << "PASS expected counterfactual: Krazzworks offers ignored missing prerequisite quests" << std::endl;
        return;
    }

    for (uint8 mask = 0; mask < 8; ++mask)
    {
        LootPlayer visitor(KeepSession(map, "Krazzworks predecessor check"), map, 361464 + mask, captain.GetPosition());
        PrepareHorde(visitor);
        for (uint8 bit = 0; bit < 3; ++bit)
            if (mask & (1 << bit))
            {
                visitor.SetRewardedQuest(KrazzAssignments[bit]);
                visitor.SetRewardedQuest(HighbankAssignments[bit]);
            }
        Require(visitor.CanTakeQuest(kitchenSink, false) == (mask == 7) && visitor.CanTakeQuest(krazzWorks, false) == (mask == 7),
            "Both convergence points must require every faction assignment");
        Require(!visitor.CanTakeQuest(reprisal, false) && !visitor.CanTakeQuest(offTheWall, false), "The airship offers must retain their chain order");
    }

    for (uint32 id : KrazzAssignments)
        horde.SetRewardedQuest(id);
    VisitMulgore(horde, captain);
    Accept(horde, captain, KitchenSink);
    Require(horde.IsActiveQuest(KitchenSink) && !horde.CanTakeQuest(reprisal, false), "An accepted cannon quest must not open Reprisal");
    horde.SetRewardedQuest(KitchenSink);
    Require(horde.CanTakeQuest(reprisal, false) && !horde.CanTakeQuest(offTheWall, false) && kitchenSink->NextQuestIdChain == Reprisal,
        "The native reward must hand off to Reprisal before the turret assignment");
    Accept(horde, captain, Reprisal);
    Require(horde.IsActiveQuest(Reprisal), "Captain Krazz must offer Reprisal after the cannon quest");
    horde.SetRewardedQuest(Reprisal);
    VisitMulgore(horde, patch);
    Accept(horde, patch, OffTheWall);
    Require(horde.IsActiveQuest(OffTheWall), "Patch retains the turret offer once Reprisal has been rewarded");

    for (uint32 id : HighbankAssignments)
        horde.SetRewardedQuest(id);
    VisitMulgore(horde, patchAtShore);
    Accept(horde, patchAtShore, KrazzWorks);
    Require(horde.IsActiveQuest(KrazzWorks) && horde.GetItemCount(Samophlange) == 1, "Patch must give the real delivery item");
    Abandon(horde, KrazzWorks);
    Require(!horde.GetItemCount(Samophlange), "Abandonment must collect the delivery item");
    Accept(horde, patchAtShore, KrazzWorks);
    VisitMulgore(horde, captain);
    Reward(horde, captain, KrazzWorks);
    Require(horde.GetQuestRewardStatus(KrazzWorks) && !horde.GetItemCount(Samophlange), "The original delivery must reward and collect the item");

    LootPlayer alliance(KeepSession(map, "Highbank Alliance witness"), map, 361472, captain.GetPosition());
    PrepareHorde(alliance, RACE_HUMAN);
    for (uint32 id : KrazzAssignments)
        alliance.SetRewardedQuest(id);
    for (uint32 id : HighbankAssignments)
        alliance.SetRewardedQuest(id);
    Require(!alliance.CanTakeQuest(kitchenSink, false) && !alliance.CanTakeQuest(krazzWorks, false), "The Horde requirements must preserve faction admission");
    std::cout << "PASS repaired native eight-way prerequisite checks, Reprisal order, Off The Wall offer, and Samophlange retry and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKrazzworks, false); }
