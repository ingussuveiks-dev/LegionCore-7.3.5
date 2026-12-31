#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#include "GameEventMgr.h"

namespace
{
struct QuestActor
{
    uint32 Entry;
    uint32 Spawn;
};

struct QuestCollection
{
    uint32 Quest;
    QuestActor Giver;
    QuestActor Receiver;
    Material Loot;
    uint32 Next = 0;
    Material AlternateLoot{};
};

constexpr QuestActor Megs{38849, 109805}, Gus{40580, 108314}, Montarr{45271, 139396};
constexpr QuestActor Quentin{41392, 139497}, Thalia{41446, 139496}, Brivelthwerp{47383, 139936};
constexpr QuestCollection Centipaarty{24957, Megs, Megs, {5455, 108977, 52041, 20}, 24963, {5458, 108975, 52041, 20}};
constexpr QuestCollection Scorpid{25521, Gus, Gus, {40656, 108301, 54856, 6}, 0, {40717, 108289, 54856, 6}};
constexpr QuestCollection Gargantapid{25522, Gus, Gus, {40581, 108296, 54855, 1}};
constexpr Material TraitorHorn{41458, 139428, 56139, 1};
constexpr QuestCollection AllianceHorn{25873, Montarr, Quentin, TraitorHorn};
constexpr QuestCollection HordeHorn{25874, Montarr, Thalia, TraitorHorn};
constexpr QuestCollection Gnomegen{25934, {41664, 141416}, {41664, 141416}, {34911, 141215, 56224, 1}};
constexpr QuestCollection HungryPups{25935, {41638, 141382}, {41638, 141382}, {34898, 141217, 56223, 6}};
constexpr QuestCollection Flavor{28045, Brivelthwerp, Brivelthwerp, {47388, 139898, 62911, 8}, 0, {48177, 139927, 62911, 8}};
constexpr QuestCollection Trappers{28087, {47471, 138743}, {47471, 138743}, {47479, 138652, 62924, 8}, 28088};
constexpr QuestCollection Clothing{28125, {47580, 139164}, {47580, 139164}, {47583, 139067, 63035, 10}, 28136, {47585, 139122, 63035, 10}};

void LoadThousandNeedlesCollections(char const* migration)
{
    std::string const quests =
        "(24957,24963,25521,25522,25873,25874,25934,25935,26101,26115,28031,28042,28045,28086,28087,28088,28125,28136,29193,29194,"
        "44800,45706,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Collection tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(108289,108296,108301,108314,108975,108977,109805,138652,138743,139067,139122,139164,"
        "139396,139428,139496,139497,139898,139927,139936,140406,140413,141215,141217,141382,141416)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(400,406,440)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(5455,5458,34898,34911,40581,40656,40717,41458,47388,47479,47583,47585,48177))");
    shadow("phase_definitions", "zoneId IN(400,406,440)");
    shadow("creature_loot_template", "Entry IN(1554,5455,5458,34898,34911,40581,40656,40717,41458,47388,47479,47583,47585,48177)");
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged collection migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 33, 50242);
    LoadMulgoreActors(false);

    auto row = WorldDatabase.Query("SELECT UNIX_TIMESTAMP(start_time),UNIX_TIMESTAMP(end_time),occurence,length,holiday,description,world_event "
        "FROM game_event WHERE eventEntry=86");
    Require(bool(row), "The Tanaris phase conditions require the real Tavern Crawl event");
    auto& events = const_cast<GameEventMgr::GameEventDataMap&>(sGameEventMgr->GetEventMap());
    events.resize(87);
    auto& event = events[86];
    Field* fields = row->Fetch();
    event.start = time_t(fields[0].GetUInt64());
    event.end = time_t(fields[1].GetUInt64());
    event.occurence = fields[2].GetUInt32();
    event.length = fields[3].GetUInt32();
    event.holiday_id = HolidayIds(fields[4].GetUInt32());
    event.description = fields[5].GetString();
    event.state = GameEventState(fields[6].GetUInt8());
    sConditionMgr->LoadConditions();
}

void CompleteFlavorPrerequisite(LootPlayer& player, Map& map, bool alliance)
{
    auto& receiver = *Spawn(map, Brivelthwerp.Entry, Brivelthwerp.Spawn);
    VisitMulgore(player, receiver);
    Accept(player, receiver, Flavor.Quest);
    Require(!player.IsActiveQuest(Flavor.Quest), "The original prerequisite must keep the flavor quest closed");
    uint32 const delivery = alliance ? 28031 : 28042;
    auto& giver = *Spawn(map, alliance ? 40726 : 40727, alliance ? 140413 : 140406);
    VisitMulgore(player, giver);
    Accept(player, giver, delivery);
    Require(player.GetQuestStatus(delivery) == QUEST_STATUS_COMPLETE && player.GetItemCount(62913) == 1,
        "The faction's real delivery must provide a keg");
    VisitMulgore(player, receiver);
    Reward(player, receiver, delivery);
    Require(player.GetQuestRewardStatus(delivery) && !player.GetItemCount(62913)
        && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Flavor.Quest), false),
        "The actual keg turn-in must unlock the shared flavor quest");
}

void CheckCollection(LootPlayer& player, Map& map, QuestCollection const& route, bool fixed, Unit& finisher)
{
    std::cout << "SITE Thousand Needles/Tanaris/Stonetalon quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = *Spawn(map, route.Giver.Entry, route.Giver.Spawn);
    auto& receiver = *Spawn(map, route.Receiver.Entry, route.Receiver.Spawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    bool const centipaarty = route.Quest == Centipaarty.Quest;
    bool const horn = route.Loot.Item == TraitorHorn.Item;
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed && !centipaarty ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    if (centipaarty)
        Require(quest->HasFlag(QUEST_FLAGS_REMOVE_EXTRA_GET_ITEMS), "The original remove-extra flag must remain set");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");

    VisitMulgore(player, giver);
    if (horn)
    {
        uint32 const other = route.Quest == AllianceHorn.Quest ? HordeHorn.Quest : AllianceHorn.Quest;
        Accept(player, giver, other);
        Require(!player.IsActiveQuest(other), "Montarr must refuse the other faction's horn quest");
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "The original giver must admit eligible quest loot");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for the reward");
    auto gather = [&](Material const& source, uint32 count)
    {
        if (centipaarty)
            return LootMaterialSurplus(player, map, source, route.Quest, finisher, 2);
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
        "The original objective count must cap and end loot admission");
    if (horn)
    {
        QuestActor const wrong = route.Quest == AllianceHorn.Quest ? Thalia : Quentin;
        auto& wrongReceiver = *Spawn(map, wrong.Entry, wrong.Spawn);
        VisitMulgore(player, wrongReceiver);
        Reward(player, wrongReceiver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Loot.Item) == 1,
            "The other faction's receiver must refuse the actual horn turn-in");
    }
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.Loot.Item) == (fixed ? 0u : collected - route.Loot.Count),
        "The original receiver must perform the expected cleanup of the required items and any surplus");
    if (route.Next)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The original reward must unlock the following quest");

    std::cout << (fixed ? "PASS repaired collection abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << " collected=" << collected << std::endl;
}

void CheckFollowUp(LootPlayer& player, Map& map, QuestCollection const& route, uint32 providedItem = 0)
{
    auto& giver = *Spawn(map, route.Receiver.Entry, route.Receiver.Spawn);
    VisitMulgore(player, giver);
    Accept(player, giver, route.Next);
    Require(player.GetQuestStatus(route.Next) == QUEST_STATUS_INCOMPLETE, "The original follow-up offer must accept the player");
    if (providedItem)
        Require(player.GetItemCount(providedItem) == 1, "The first follow-up attempt must have its native item");
    Abandon(player, route.Next);
    if (providedItem)
        Require(!player.GetItemCount(providedItem), "Abandoning the follow-up must clean up only its own provided item");
}

void CheckThousandNeedlesAndNearby()
{
    char const* migration = std::getenv("LEGION_THOUSAND_NEEDLES_COLLECTION_MIGRATION");
    LoadThousandNeedlesCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361405;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& start = *Spawn(map, Montarr.Entry, Montarr.Spawn);
        LootPlayer player(KeepSession(map, "Thousand Needles and nearby collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(48);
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

    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckCollection(player, map, HordeHorn, fixed, finisher);
        CompleteFlavorPrerequisite(player, map, false);
        CheckCollection(player, map, Flavor, fixed, finisher);
        CheckCollection(player, map, Trappers, fixed, finisher);
        CheckFollowUp(player, map, Trappers);
        CheckCollection(player, map, Centipaarty, fixed, finisher);
        CheckFollowUp(player, map, Centipaarty, 52044);
    });
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckCollection(player, map, AllianceHorn, fixed, finisher);
        CheckCollection(player, map, Clothing, fixed, finisher);
        CheckFollowUp(player, map, Clothing, 63071);
        CheckCollection(player, map, Gnomegen, fixed, finisher);
        CheckCollection(player, map, HungryPups, fixed, finisher);
        CheckCollection(player, map, Scorpid, fixed, finisher);
        CheckCollection(player, map, Gargantapid, fixed, finisher);
        if (fixed)
        {
            CompleteFlavorPrerequisite(player, map, true);
            CheckCollection(player, map, Flavor, fixed, finisher);
        }
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckThousandNeedlesAndNearby, false); }
