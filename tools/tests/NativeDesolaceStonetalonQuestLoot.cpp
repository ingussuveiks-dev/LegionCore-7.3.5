#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"

namespace
{
struct QuestCollection
{
    uint32 Quest;
    uint32 Giver;
    uint32 GiverSpawn;
    Material Loot;
    uint32 Previous = 0;
    uint32 Next = 0;
    Material AlternateLoot{};
};

constexpr QuestCollection Beginnings{14251, 35757, 173419, {4696, 173591, 49026, 15}};
constexpr QuestCollection BadTail{14252, 35757, 173419, {4728, 173822, 49030, 15}};
constexpr QuestCollection Plumage{14253, 35757, 173419, {4692, 173202, 49032, 25}};
constexpr QuestCollection Food{14325, 36163, 176244, {35409, 173365, 49170, 5}, 14318, 14327};
constexpr QuestCollection Device{14339, 4498, 173263, {4701, 175177, 49195, 3}, 14338, 14343};
constexpr QuestCollection Brendol{14378, 36329, 173392, {36353, 174740, 49221, 1}, 0, 14380};
constexpr QuestCollection Lobstrock{14379, 36378, 173391, {11562, 173312, 49222, 7}, 0, 0, {11563, 173313, 49222, 7}};
constexpr QuestCollection Preparations{25741, 40898, 142520, {4005, 142316, 55280, 10}, 0, 0, {4006, 142358, 55280, 10}};
constexpr QuestCollection Stormer{26060, 3995, 143398, {4008, 142678, 56796, 1}, 26059, 26061};
constexpr QuestCollection Horns{26061, 3995, 143398, {34894, 141372, 56797, 6}, 0, 26062};

void LoadDesolaceStonetalonCollections(char const* migration)
{
    std::string const quests =
        "(14251,14252,14253,14318,14325,14327,14338,14339,14343,14346,14378,14379,14380,14381,25741,26059,26060,26061,"
        "26062,26101,26115,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Desolace and Stonetalon tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(141372,142316,142358,142520,142678,143398,173202,173263,173312,173313,173365,"
        "173391,173392,173419,173511,173591,173822,174740,175177,176244)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(405,406)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(4005,4006,4008,4692,4696,4701,4728,11562,11563,34894,35409,36353))");
    shadow("phase_definitions", "zoneId IN(405,406)");
    shadow("creature_loot_template", "Entry IN(1554,4005,4006,4008,4692,4696,4701,4728,11562,11563,34894,35409,36353)");
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Desolace and Stonetalon migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 32, 50242);
    LoadMulgoreActors();
}

uint32 GatherExtraPlumage(LootPlayer& player, Map& map, Unit& finisher)
{
    auto const& source = Plumage.Loot;
    auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
    Require(placement && placement->id == source.CreatureEntry, "The original Dread Swoop placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), source.CreatureEntry, source.Spawn));
    Require(creature, "The original Dread Swoop must load");
    VisitMulgore(player, *creature);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    for (uint32 attempt = 0; attempt < 160 && player.GetItemCount(source.Item) <= source.Count; ++attempt)
    {
        if (player.GetItemCount(source.Item) == source.Count)
        {
            // A player can discard one feather and then pick up another native bundle.
            player.DestroyItemCount(source.Item, 1, true);
            Require(player.GetQuestStatus(Plumage.Quest) == QUEST_STATUS_INCOMPLETE, "Discarding required feathers must reopen the collection");
        }
        if (!creature->IsAlive())
        {
            creature->Respawn(true, 0);
            creature->Respawn();
            creature->Update(2000);
        }
        KillQuestLootSource(player, *creature, finisher);
        TakeQuestCorpseLoot(player, *creature, source.Item);
    }
    uint32 const found = player.GetItemCount(source.Item);
    Require(found > source.Count && found <= source.Count + 5, "Native bundle loot must produce an actual feather surplus");
    return found;
}

void CheckCollection(LootPlayer& player, Map& map, QuestCollection const& route, bool fixed, Unit& finisher)
{
    std::cout << "SITE Desolace/Stonetalon quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = *Spawn(map, route.Giver, route.GiverSpawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    bool const plumage = route.Quest == Plumage.Quest;
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed && !plumage ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    if (plumage)
        Require(quest->HasFlag(QUEST_FLAGS_REMOVE_EXTRA_GET_ITEMS), "The original remove-extra flag must remain set");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");

    VisitMulgore(player, giver);
    if (route.Previous)
    {
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original prerequisite must still block early acceptance");
        player.SetRewardedQuest(route.Previous);
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "The original giver must admit eligible quest loot");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for the reward");
    auto gather = [&](Material const& source, uint32 count)
    {
        if (plumage)
            return GatherExtraPlumage(player, map, finisher);
        LootMaterial(player, map, source, count, &finisher == &player ? nullptr : &finisher, 160);
        return count;
    };
    uint32 const initial = gather(route.Loot, 1);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : initial) && !player.HasQuestForItem(route.Loot.Item),
        "Abandonment must match the expected bag and loot admission state");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, initial, true);

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(route.Loot.Item),
        "Retry must begin with a fresh count");
    uint32 const collected = gather(route.AlternateLoot.Item ? route.AlternateLoot : route.Loot, route.Loot.Count);
    Require(player.GetQuestObjectiveData(route.Quest, route.Loot.Item) == int32(route.Loot.Count)
        && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The original count must complete the quest and end loot admission");
    VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.Loot.Item) == (fixed ? 0u : collected - route.Loot.Count),
        "Reward must match the expected removal of the required items and any surplus");
    if (route.Next)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The real turn-in must unlock the original next quest");

    std::cout << (fixed ? "PASS repaired collection abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << " collected=" << collected << std::endl;
}

void CheckDelivery(LootPlayer& player, Map& map, QuestCollection const& route, uint32 item, uint32 next)
{
    auto& giver = *Spawn(map, route.Giver, route.GiverSpawn);
    auto const* collection = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(player.GetNextQuest(giver.GetGUID(), collection) == sQuestDataStore->GetQuestTemplate(route.Next),
        "The original reward packet must point to the faction's actual delivery");
    VisitMulgore(player, giver);
    Accept(player, giver, route.Next);
    Require(player.IsActiveQuest(route.Next) && player.GetItemCount(item) == 1, "The original delivery must provide exactly one item");
    auto& receiver = *Spawn(map, 36034, 173511);
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.Next);
    Require(player.GetQuestRewardStatus(route.Next) && !player.GetItemCount(item)
        && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false), "Karnum must accept the delivery and open the correct faction follow-up");
}

void CheckDesolaceStonetalon()
{
    char const* migration = std::getenv("LEGION_DESOLACE_STONETALON_MIGRATION");
    LoadDesolaceStonetalonCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361418;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& start = *Spawn(map, Beginnings.Giver, Beginnings.GiverSpawn);
        LootPlayer player(KeepSession(map, "Desolace and Stonetalon collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(35);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (petFinisher)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            checks(player, map, pet);
            player.SetMinion(&pet, false);
        }
        else
            checks(player, map, player);
    };

    auto checkBizby = [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& giver = *Spawn(map, BadTail.Giver, BadTail.GiverSpawn);
        VisitMulgore(player, giver);
        Accept(player, giver, BadTail.Quest);
        Require(player.IsActiveQuest(BadTail.Quest), "Bizby must offer the concurrent tail collection");
        LootMaterial(player, map, BadTail.Loot, 1, &finisher == &player ? nullptr : &finisher);
        CheckCollection(player, map, Beginnings, fixed, finisher);
        CheckCollection(player, map, Plumage, fixed, finisher);
        Require(player.IsActiveQuest(BadTail.Quest) && player.GetItemCount(BadTail.Loot.Item) == 1,
            "Abandoning and rewarding Bizby's other quests must keep the active tail collection");
        Abandon(player, BadTail.Quest);
        Require(player.GetItemCount(BadTail.Loot.Item) == (fixed ? 0u : 1u), "The tail must follow its own abandonment behavior");
        if (!fixed)
            player.DestroyItemCount(BadTail.Loot.Item, 1, true);
        CheckCollection(player, map, BadTail, fixed, finisher);
    };
    run(RACE_ORC, true, checkBizby);
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckCollection(player, map, Food, fixed, finisher);
        CheckCollection(player, map, Device, fixed, finisher);
        CheckDelivery(player, map, Device, 49197, 14346);
        CheckCollection(player, map, Stormer, fixed, finisher);
        CheckCollection(player, map, Horns, fixed, finisher);
    });
    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckCollection(player, map, Lobstrock, fixed, finisher);
        auto& giver = *Spawn(map, Lobstrock.Giver, Lobstrock.GiverSpawn);
        Require(!player.GetNextQuest(giver.GetGUID(), sQuestDataStore->GetQuestTemplate(Lobstrock.Quest))
            && !player.SatisfyQuestRace(sQuestDataStore->GetQuestTemplate(14346), false),
            "The Horde-only quest must not be offered after the Alliance side quest");
        CheckCollection(player, map, Brendol, fixed, finisher);
        CheckDelivery(player, map, Brendol, 49226, 14381);
        CheckCollection(player, map, Preparations, fixed, finisher);
    });
    if (fixed)
        run(RACE_HUMAN, false, checkBizby);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDesolaceStonetalon, false); }
