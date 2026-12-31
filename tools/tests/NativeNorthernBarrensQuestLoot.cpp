#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#include "GameEventMgr.h"
#include "SmartScriptMgr.h"

namespace
{
struct QuestGiver
{
    uint32 Entry;
    uint32 Spawn;
};

struct Collection
{
    uint32 Quest;
    QuestGiver Giver;
    Material Loot;
    QuestGiver AlternateGiver{};
    Material AlternateLoot{};
    uint32 Next = 0;
};

constexpr QuestGiver Sergra{3338, 87124}, Halga{34258, 85428};
constexpr QuestGiver Regthar{3389, 86858}, Telar{34841, 86728}, Shoe{34638, 87544};
constexpr QuestGiver Swiftdagger{3449, 86549};
constexpr Collection Plainstriders{844, Sergra, {3244, 81760, 5087, 7}, Halga, {3246, 81763, 5087, 7}, 845};
constexpr Collection Zhevra{845, Sergra, {3242, 85503, 5086, 4}, {}, {}, 903};
constexpr Collection Huntress{903, Sergra, {3415, 86193, 5096, 5}, {}, {}, 881};
constexpr Collection Barak{850, Regthar, {3394, 86574, 5022, 1}, Telar, {}, 851};
constexpr Collection VerogHead{851, Shoe, {3395, 0, 5023, 1}, Regthar, {}, 852};
constexpr Collection Hezrul{852, Regthar, {3396, 86964, 5025, 1}};
constexpr Collection Bracers{855, Regthar, {3275, 86889, 5030, 10}, {}, {44170, 86965, 5030, 10}};
constexpr Collection Horn{865, {3446, 87315}, {34829, 85606, 46850, 1}};
constexpr Collection Raiders{867, Swiftdagger, {3276, 86324, 5064, 6}, {}, {3277, 86325, 5064, 6}, 876};
constexpr Collection Serena{876, Swiftdagger, {3452, 86522, 5067, 1}, {}, {}, 29095};

void ApplyNorthernBarrensSql(char const* path)
{
    Require(path, "The Northern Barrens SQL input path is missing");
    std::ifstream input(path);
    Require(bool(input), "The Northern Barrens SQL input could not be opened");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadNorthernBarrensPhaseEvents()
{
    auto rows = WorldDatabase.Query("SELECT eventEntry,UNIX_TIMESTAMP(start_time),UNIX_TIMESTAMP(end_time),occurence,length,"
        "holiday,description,world_event FROM game_event WHERE eventEntry IN(86,811)");
    Require(rows && rows->GetRowCount() == 2, "The Northern Barrens phase conditions require the actual holiday and invasion events");
    auto& events = const_cast<GameEventMgr::GameEventDataMap&>(sGameEventMgr->GetEventMap());
    events.resize(812);
    do
    {
        Field* fields = rows->Fetch();
        auto& event = events.at(fields[0].GetUInt16());
        event.start = time_t(fields[1].GetUInt64());
        event.end = time_t(fields[2].GetUInt64());
        event.occurence = fields[3].GetUInt32();
        event.length = fields[4].GetUInt32();
        event.holiday_id = HolidayIds(fields[5].GetUInt32());
        event.description = fields[6].GetString();
        event.state = GameEventState(fields[7].GetUInt8());
    } while (rows->NextRow());
}

void LoadNorthernBarrens(char const* migration)
{
    std::string const quests =
        "(844,845,850,851,852,855,860,861,865,867,875,876,881,903,14072,14073,28877,29094,29095,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242,60021)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Northern Barrens tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(81760,81763,85428,85503,85606,86193,86324,86325,86466,86522,86549,86574,86728,86858,"
        "86889,86964,86965,87124,87315,87544,260742)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=17) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(3242,3244,3246,3275,3276,3277,3278,3394,3395,3396,3415,3452,34829,34846,44170))");
    shadow("phase_definitions", "zoneId=17");
    shadow("creature_loot_template", "Entry IN(1554,3242,3244,3246,3275,3276,3277,3278,3394,3395,3396,3415,3452,34829,34846,44170)");
    shadow("smart_scripts", "source_type=0 AND entryorguid IN(3274,3275,3397,3395,34846)");
    ApplyNorthernBarrensSql(std::getenv("LEGION_VEROG_SOURCE_MIGRATION"));
    if (char const* wynethRepair = std::getenv("LEGION_WYNETH_RESPAWN_MIGRATION"))
    {
        ApplyNorthernBarrensSql(wynethRepair);
        ApplyNorthernBarrensSql(wynethRepair);
    }
    if (migration)
    {
        ApplyNorthernBarrensSql(migration);
        ApplyNorthernBarrensSql(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 31, 60021);
    LoadMulgoreActors(false);
    sSmartScriptMgr->LoadSmartAIFromDB();
    LoadNorthernBarrensPhaseEvents();
    sConditionMgr->LoadConditions();
}

void VisitWithFinisher(LootPlayer& player, Creature& creature, Unit& finisher)
{
    VisitMulgore(player, creature);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
}

void RespawnQuestLootSource(Creature& creature)
{
    if (creature.IsAlive())
        return;
    creature.Respawn(true, 0);
    creature.Respawn();
    creature.Update(2000);
}

void LootVerogHead(LootPlayer& player, Map& map, Unit& finisher)
{
    auto const* placement = sObjectMgr->GetCreatureData(260742);
    Require(placement && placement->id == 34846, "The original Wyneth placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* wyneth = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), 34846, 260742));
    Require(wyneth, "Wyneth must publish at the original placement");
    Position const summon{-1207.03f, -2753.84f, 100.44f, 0.f};
    map.LoadGrid(summon.GetPositionX(), summon.GetPositionY());
    for (uint32 attempt = 0; attempt < 12 && !player.GetItemCount(VerogHead.Loot.Item); ++attempt)
    {
        RespawnQuestLootSource(*wyneth);
        VisitWithFinisher(player, *wyneth, finisher);
        KillQuestLootSource(player, *wyneth, finisher);
        auto* verog = wyneth->FindNearestCreature(VerogHead.Loot.CreatureEntry, 45.f, true);
        Require(verog && verog->ToTempSummon() && verog->ToTempSummon()->GetSummonerGUID() == wyneth->GetGUID()
            && verog->GetExactDist(&summon) < 1.f, "Wyneth's original death action must summon Verog at the native position");
        VisitWithFinisher(player, *verog, finisher);
        KillQuestLootSource(player, *verog, finisher);
        TakeQuestCorpseLoot(player, *verog, VerogHead.Loot.Item);
        verog->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
    }
    Require(player.GetItemCount(VerogHead.Loot.Item) == 1, "The original Verog corpse must supply its real quest item");
}

void CheckCollection(LootPlayer& player, Map& map, Collection const& route, bool fixed, Unit& finisher,
    uint32 seedPrevious = 0, bool useAlternate = false)
{
    std::cout << "SITE Northern Barrens quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    QuestGiver const giver = useAlternate && route.AlternateGiver.Entry ? route.AlternateGiver : route.Giver;
    auto& actor = *Spawn(map, giver.Entry, giver.Spawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    bool const alreadyAccepted = player.IsActiveQuest(route.Quest);
    Require(player.HasQuestForItem(route.Loot.Item) == alreadyAccepted, "Quest-only loot must follow native admission");

    VisitMulgore(player, actor);
    if (seedPrevious)
    {
        Accept(player, actor, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original admission prerequisite must gate acceptance");
        player.SetRewardedQuest(seedPrevious);
    }
    if (!alreadyAccepted)
        Accept(player, actor, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "The original NPC must admit the quest and enable its loot");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for the reward");

    auto loot = [&](Material const& source, uint32 count)
    {
        if (route.Quest == VerogHead.Quest)
            LootVerogHead(player, map, finisher);
        else
            LootMaterial(player, map, source, count, &finisher == &player ? nullptr : &finisher, 160);
    };
    loot(route.Loot, 1);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : 1u) && !player.HasQuestForItem(route.Loot.Item),
        "The bag and loot admission must match the expected abandonment behavior");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, 1, true);

    VisitMulgore(player, actor);
    Accept(player, actor, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(route.Loot.Item),
        "Retry must begin with a fresh count");
    loot(route.AlternateLoot.Item ? route.AlternateLoot : route.Loot, route.Loot.Count);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The original quantity must complete the quest and cap further loot");
    VisitMulgore(player, actor);
    Reward(player, actor, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Loot.Item), "The original receiver must consume the quest items");
    if (route.Next)
    {
        auto const* next = sQuestDataStore->GetQuestTemplate(route.Next);
        Require(next->IsAutoAccept() ? player.IsActiveQuest(route.Next) : player.CanTakeQuest(next, false),
            "The original reward must offer or auto-accept the next quest according to its flags");
    }

    std::cout << (fixed ? "PASS repaired corpse-loot abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << std::endl;
}

void CheckHarpyLieutenants(LootPlayer& player, Map& map, Unit& finisher)
{
    auto& actor = *Spawn(map, Swiftdagger.Entry, Swiftdagger.Spawn);
    VisitMulgore(player, actor);
    Require(player.GetQuestStatus(Serena.Quest) == QUEST_STATUS_INCOMPLETE,
        "The original Harpy Raiders turn-in must auto-accept Serena Bloodfeather");
    Abandon(player, Serena.Quest);
    Accept(player, actor, 875);
    Require(player.GetQuestStatus(875) == QUEST_STATUS_INCOMPLETE, "The existing Harpy Lieutenants offer must also open after Harpy Raiders");
    auto& slayer = *Spawn(map, 3278, 86466);
    VisitWithFinisher(player, slayer, finisher);
    for (int32 kills = 1; kills <= 6; ++kills)
    {
        RespawnQuestLootSource(slayer);
        KillQuestLootSource(player, slayer, finisher);
        Require(player.GetQuestObjectiveData(875, 3278) == kills, "Each actual Witchwing Slayer death must count once");
    }
    VisitMulgore(player, actor);
    Reward(player, actor, 875);
    Require(player.GetQuestRewardStatus(875), "The original Harpy Lieutenants reward must remain available");
    Require(player.GetQuestStatus(Serena.Quest) == QUEST_STATUS_INCOMPLETE,
        "The Harpy Lieutenants turn-in must also auto-accept Serena Bloodfeather");
}

void CheckNorthernBarrens()
{
    char const* migration = std::getenv("LEGION_NORTHERN_BARRENS_MIGRATION");
    LoadNorthernBarrens(migration);
    uint32 guid = 361467;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& start = *Spawn(map, Sergra.Entry, Sergra.Spawn);
        LootPlayer player(KeepSession(map, "Northern Barrens collection"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(30);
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
        CheckCollection(player, map, Plainstriders, migration != nullptr, finisher, 860);
        CheckCollection(player, map, Zhevra, migration != nullptr, finisher);
        CheckCollection(player, map, Huntress, migration != nullptr, finisher);
    });
    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& actor = *Spawn(map, Regthar.Entry, Regthar.Spawn);
        VisitMulgore(player, actor);
        Accept(player, actor, Bracers.Quest);
        Require(player.IsActiveQuest(Bracers.Quest), "The shared NPC must also offer Centaur Bracers");
        LootMaterial(player, map, Bracers.Loot, 1, &finisher, 160);
        CheckCollection(player, map, Barak, migration != nullptr, finisher);
        CheckCollection(player, map, VerogHead, migration != nullptr, finisher);
        CheckCollection(player, map, Hezrul, migration != nullptr, finisher);
        Require(player.IsActiveQuest(Bracers.Quest) && player.GetItemCount(Bracers.Loot.Item) == 1,
            "Abandonment and turn-ins for the other Kolkar quests must preserve the active bracer stack");
        Abandon(player, Bracers.Quest);
        Require(player.GetItemCount(Bracers.Loot.Item) == (migration ? 0u : 1u), "Only abandoning Centaur Bracers removes its stack after repair");
        if (!migration)
            player.DestroyItemCount(Bracers.Loot.Item, 1, true);
        CheckCollection(player, map, Bracers, migration != nullptr, finisher);
    });
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckCollection(player, map, Raiders, migration != nullptr, finisher, 28877);
        CheckHarpyLieutenants(player, map, finisher);
        CheckCollection(player, map, Serena, migration != nullptr, finisher);
        CheckCollection(player, map, Horn, migration != nullptr, finisher);
    });
    if (migration)
    {
        run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
        {
            CheckCollection(player, map, Plainstriders, true, finisher, 860, true);
            CheckCollection(player, map, Zhevra, true, finisher);
        });
        run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
        {
            CheckCollection(player, map, Barak, true, finisher, 0, true);
            CheckCollection(player, map, VerogHead, true, finisher, 0, true);
        });
        run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, Unit& finisher)
        {
            CheckCollection(player, map, Horn, true, finisher);
        });
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNorthernBarrens, false); }
