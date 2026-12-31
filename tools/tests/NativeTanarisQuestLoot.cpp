#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#include "GameEventMgr.h"

namespace
{
struct TanarisCollection
{
    uint32 Quest;
    uint32 Giver;
    uint32 Spawn;
    Material Loot;
    uint32 Next = 0;
    Material AlternateLoot{};
    bool RemoveExtra = false;
};

constexpr TanarisCollection Gazer{24931, 11811, 109616, {5420, 109523, 51793, 5}};
constexpr TanarisCollection Chicken{24933, 38706, 110098, {5427, 109521, 51778, 6}, 24951};
constexpr TanarisCollection Blood{25021, 38927, 108321, {5645, 108333, 52064, 6}, 25025, {5646, 108325, 52064, 6}};
constexpr TanarisCollection Deflector{25025, 38927, 108321, {40648, 109067, 52069, 1}, 25026};
constexpr TanarisCollection Mojo{25026, 38927, 108321, {38909, 108330, 52072, 6}, 25032};
constexpr TanarisCollection Terrapination{25063, 39059, 201149, {5431, 110115, 52282, 1}, 25065};
constexpr TanarisCollection Brute{25065, 39059, 201149, {39061, 110770, 52281, 1}, 28881};
constexpr TanarisCollection Crumbling{25068, 38922, 110695, {38916, 51, 52284, 5}};
constexpr TanarisCollection HordePockets{25541, 38703, 201148, {40632, 109689, 54829, 20}, 24950, {40635, 109693, 54829, 20}, true};
constexpr TanarisCollection AlliancePockets{26887, 38704, 260418, {40635, 109693, 54829, 20}, 25166, {40632, 109689, 54829, 20}, true};

void ApplyTanarisSql(char const* path)
{
    Require(path, "The Tanaris SQL input path is missing");
    std::ifstream input(path);
    Require(bool(input), "The Tanaris SQL input could not be opened");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadTanarisCollections(char const* migration)
{
    std::string const quests =
        "(24931,24932,24933,24949,24950,24951,25021,25025,25026,25032,25054,25063,25065,25068,25166,25541,26887,27081,28881,29193,29194,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Tanaris tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(51,108321,108325,108330,108333,109067,109521,109523,109616,109689,109693,110098,110115,"
        "110695,110770,201148,201149,260418)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=440) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(5420,5427,5431,5645,5646,38909,38916,39061,40632,40635,40648))");
    shadow("phase_definitions", "zoneId=440");
    shadow("creature_loot_template", "Entry IN(1554,5420,5427,5431,5645,5646,38909,38916,39061,40632,40635,40648)");
    ApplyTanarisSql(std::getenv("LEGION_TANARIS_DIRECT_PREREQUISITE"));
    ApplyTanarisSql(std::getenv("LEGION_TANARIS_REVERSE_PREREQUISITE"));
    auto obsoleteLink = WorldDatabase.Query("SELECT COUNT(*) FROM quest_template_addon WHERE (ID=25021 AND PrevQuestID=27081) "
        "OR (ID=27081 AND NextQuestID=25021)");
    Require(obsoleteLink && !obsoleteLink->Fetch()[0].GetUInt64(), "The fixture must match the released removal of Mazoga's retired predecessor");
    if (migration)
    {
        ApplyTanarisSql(migration);
        ApplyTanarisSql(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 32, 50242);
    LoadMulgoreActors(false);

    auto row = WorldDatabase.Query("SELECT UNIX_TIMESTAMP(start_time),UNIX_TIMESTAMP(end_time),occurence,length,holiday,description,world_event "
        "FROM game_event WHERE eventEntry=86");
    Require(bool(row), "The Tanaris conditions require the real Tavern Crawl event");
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

uint32 GatherSurplusBooty(LootPlayer& player, Map& map, Material const& source, Unit& finisher, uint32 quest)
{
    auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
    Require(placement && placement->id == source.CreatureEntry, "The original Southsea pirate placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), source.CreatureEntry, source.Spawn));
    Require(creature, "The original Southsea pirate must load");
    VisitMulgore(player, *creature);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }

    for (uint32 attempt = 0; attempt < 400 && player.GetItemCount(source.Item) <= source.Count; ++attempt)
    {
        if (player.GetItemCount(source.Item) == source.Count)
        {
            // Discard one legitimately collected item so the next native bundle can overshoot.
            player.DestroyItemCount(source.Item, 1, true);
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Discarding required booty must reopen the collection");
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
    Require(found > source.Count && found <= source.Count + 2, "Native bundle loot must produce an actual surplus");
    return found;
}

void CheckTanarisCollection(LootPlayer& player, Map& map, TanarisCollection const& route, bool fixed, Unit& finisher, uint32 previous = 0)
{
    std::cout << "SITE Tanaris quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = *Spawn(map, route.Giver, route.Spawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed && !route.RemoveExtra ? route.Loot.Count : 0u), "The native quest must have the expected drop cleanup");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");

    VisitMulgore(player, giver);
    if (previous)
    {
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original prerequisite must still block early acceptance");
        player.SetRewardedQuest(previous);
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "The original giver must admit eligible quest loot");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for the reward");
    if (route.RemoveExtra)
    {
        auto const* other = sQuestDataStore->GetQuestTemplate(route.Quest == HordePockets.Quest ? AlliancePockets.Quest : HordePockets.Quest);
        Require(quest->HasFlag(QUEST_FLAGS_REMOVE_EXTRA_GET_ITEMS) && !player.SatisfyQuestRace(other, false),
            "The original remove-extra flag and the opposite faction exclusion must still apply");
    }

    auto gather = [&](Material const& source, uint32 count)
    {
        if (route.RemoveExtra)
            return GatherSurplusBooty(player, map, source, finisher, route.Quest);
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
        "The quest counter must cap at the original requirement and end loot admission");
    VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.Loot.Item) == (fixed ? 0u : collected - route.Loot.Count),
        "Reward must match the expected removal of the required items and any surplus");
    if (route.Next)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The real turn-in must unlock the original next quest");

    std::cout << (fixed ? "PASS repaired corpse-loot abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << " collected=" << collected << std::endl;
}

void CheckTanaris()
{
    char const* migration = std::getenv("LEGION_TANARIS_COLLECTION_MIGRATION");
    LoadTanarisCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361450;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& start = *Spawn(map, Gazer.Giver, Gazer.Spawn);
        LootPlayer player(KeepSession(map, "Tanaris collection"), map, guid++, start.GetPosition());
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

    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckTanarisCollection(player, map, Gazer, fixed, finisher);
        CheckTanarisCollection(player, map, Chicken, fixed, finisher, 24932);
        CheckTanarisCollection(player, map, Crumbling, fixed, finisher);
    });
    auto checkOasis = [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckTanarisCollection(player, map, Blood, fixed, finisher);
        CheckTanarisCollection(player, map, Deflector, fixed, finisher);
        CheckTanarisCollection(player, map, Mojo, fixed, finisher);
    };
    run(RACE_ORC, true, checkOasis);
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckTanarisCollection(player, map, Terrapination, fixed, finisher);
        CheckTanarisCollection(player, map, Brute, fixed, finisher);
        CheckTanarisCollection(player, map, AlliancePockets, fixed, finisher, 25054);
    });
    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckTanarisCollection(player, map, HordePockets, fixed, finisher, 24949);
    });
    if (fixed)
        run(RACE_HUMAN, false, checkOasis);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTanaris, false); }
