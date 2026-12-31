#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"

namespace
{
constexpr uint32 Outland = 530;

struct Actor
{
    uint32 Entry;
    uint32 Spawn;
};

struct Collection
{
    uint32 Quest;
    Actor Giver;
    Material Loot;
    Material Alternate{};
    uint32 Next = 0;
    uint32 NextItem = 0;
};

constexpr Collection Tails{10016, {18387, 19563}, {18476, 20253, 25807, 12}, {18477, 20295, 25807, 12}, 10022};
constexpr Collection Vestments{10018, {18384, 19560}, {18476, 20253, 25812, 12}, {18477, 20295, 25812, 12}, 10023};
constexpr Collection Wolves{10456, {21066, 27663}, {20748, 26788, 30184, 4}, {}, 10457, 29952};
constexpr Collection Drakes{10487, {21117, 27780}, {20713, 26691, 30174, 4}, {}, 10488, 30175};
constexpr Collection Cocoons{10617, {21895, 30212}, {20747, 26760, 30791, 8}};
constexpr Collection Wings{10618, {21896, 30213}, {21839, 4956, 30792, 12}};
constexpr Collection Teeth{10632, {21118, 27781}, {20751, 26829, 30798, 5}};
constexpr Collection Flesh{10671, {21824, 30014}, {20668, 26536, 30840, 5}};
constexpr Collection Nets{10717, {21983, 30370}, {21809, 29774, 31119, 5}, {}, 10747, 31129};
constexpr Collection Totems{10851, {22312, 32048}, {20765, 26871, 31651, 5}, {20766, 26881, 31651, 5}, 10853, 31663};

void LoadCollections(char const* migration)
{
    std::string const quests = "(10016,10018,10022,10023,10455,10456,10457,10486,10487,10488,10584,10617,10618,10620,10632,10671,"
        "10682,10717,10747,10846,10851,10853,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,18476,18477,20668,20713,20714,20747,20748,20751,20765,20766,21022,21033,21809,21839)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The test requires private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(4956,19560,19563,20253,20295,26536,26691,26760,26788,26829,26871,26881,27426,27451,"
        "27663,27780,27781,29774,30014,30212,30213,30370,32048,35643)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("phase_definitions", "zoneId IN(3518,3519,3522)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(3518,3519,3522)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ")");
    shadow("creature_loot_template", "Entry IN" + loot);
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged quest loot migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 33, 50242);
    LoadMulgoreActors(false, Outland);
    sConditionMgr->LoadConditions();
}

Creature& FindActor(Map& map, Actor const& actor)
{
    auto const* placement = sObjectMgr->GetCreatureData(actor.Spawn);
    Require(placement && placement->id == actor.Entry && placement->mapid == map.GetId(), "The original Outland placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), actor.Entry, actor.Spawn));
    Require(creature, "The original Outland actor must load");
    return *creature;
}

void LootCollection(LootPlayer& player, Map& map, Material const& material, uint32 count, Unit* pet)
{
    auto& creature = FindActor(map, {material.CreatureEntry, material.Spawn});
    VisitMulgore(player, creature);
    Require(player.InSamePhase(&creature), "The original corpse loot source must be in the player's phase");
    LootMaterial(player, map, material, count, pet, 280);
}

void AcceptAt(LootPlayer& player, Creature& giver, uint32 quest)
{
    VisitMulgore(player, giver);
    Require(player.InSamePhase(&giver), "The original questgiver must be in the player's phase");
    Accept(player, giver, quest);
}

void VerifyLocked(LootPlayer& player, Creature& giver, uint32 quest)
{
    AcceptAt(player, giver, quest);
    Require(!player.IsActiveQuest(quest), "The original faction or prerequisite must block premature acceptance");
}

void VerifyHunt(LootPlayer& player, Map& map, Unit& finisher, Collection const& route, uint32 hunt, Actor target, int32 count)
{
    auto& giver = FindActor(map, route.Giver);
    VerifyLocked(player, giver, route.Quest);
    AcceptAt(player, giver, hunt);
    Require(player.GetQuestStatus(hunt) == QUEST_STATUS_INCOMPLETE, "The native actor must offer the prerequisite hunt");

    auto& creature = FindActor(map, target);
    VisitMulgore(player, creature);
    Require(player.InSamePhase(&creature), "The hunt target must be in the player's phase");
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    for (int32 kill = 1; kill <= count; ++kill)
    {
        if (!creature.IsAlive())
        {
            creature.Respawn(true, 0);
            creature.Respawn();
            creature.Update(2000);
        }
        KillQuestLootSource(player, creature, finisher);
        Require(player.GetQuestObjectiveData(hunt, target.Entry) == kill, "Each native death must count once for the prerequisite hunt");
    }
    Require(player.GetQuestStatus(hunt) == QUEST_STATUS_COMPLETE, "The original hunt must complete after its required kills");
    VerifyLocked(player, giver, route.Quest);
    Reward(player, giver, hunt);
    Require(player.GetQuestRewardStatus(hunt), "The original receiver must record the prerequisite hunt reward");
    std::cout << "PASS prerequisite kills and reward " << hunt << std::endl;
}

void VerifyCollection(LootPlayer& player, Map& map, Unit& finisher, Collection const& route, bool fixed)
{
    std::cout << "SITE Blade's Edge and Terokkar quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = FindActor(map, route.Giver);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");
    if (route.Next)
        VerifyLocked(player, giver, route.Next);

    auto accept = [&]
    {
        AcceptAt(player, giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
            "The native actor must admit eligible quest loot on each attempt");
    };
    accept();
    Unit* pet = &finisher == &player ? nullptr : &finisher;
    LootCollection(player, map, route.Loot, 1, pet);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : 1u) && !player.HasQuestForItem(route.Loot.Item),
        "The abandon packet must produce the expected bag and loot admission state");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, 1, true);

    accept();
    Require(!player.GetItemCount(route.Loot.Item), "Retry must begin with a fresh loot count");
    LootCollection(player, map, route.Alternate.Item ? route.Alternate : route.Loot, route.Loot.Count, pet);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The original item count must complete the quest");
    if (route.Next)
        VerifyLocked(player, giver, route.Next);
    else
        VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Loot.Item),
        "The original receiver must consume the quest loot");

    if (route.Next)
    {
        auto const* next = sQuestDataStore->GetQuestTemplate(route.Next);
        Require(player.GetNextQuest(giver.GetGUID(), quest) == next, "The turn-in must point to the original follow-up");
        AcceptAt(player, giver, route.Next);
        Require(player.GetQuestStatus(route.Next) == QUEST_STATUS_INCOMPLETE, "The original actor must admit the follow-up after turn-in");
        if (route.NextItem)
            Require(player.GetItemCount(route.NextItem) == 1, "The real follow-up must provide its own source item");
        Abandon(player, route.Next);
        if (route.NextItem)
            Require(!player.GetItemCount(route.NextItem), "Follow-up abandonment must clean its own source item");
        std::cout << "PASS follow-up acceptance and abandon " << route.Next << std::endl;
    }
    std::cout << (fixed ? "PASS repaired collection abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << std::endl;
}

void CheckOutlandCollections()
{
    char const* migration = std::getenv("LEGION_BLADES_EDGE_TEROKKAR_MIGRATION");
    LoadCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = fixed ? 361375 : 361369;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 321, 0, DIFFICULTY_NONE);
        auto& start = FindActor(map, race == RACE_ORC ? Vestments.Giver : Tails.Giver);
        LootPlayer player(KeepSession(map, "Blade's Edge and Terokkar collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(65);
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

    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        VerifyLocked(player, FindActor(map, Vestments.Giver), Vestments.Quest);
        VerifyCollection(player, map, finisher, Tails, fixed);
        VerifyHunt(player, map, finisher, Wolves, 10455, {21022, 27426}, 12);
        VerifyCollection(player, map, finisher, Wolves, fixed);
        VerifyLocked(player, FindActor(map, Teeth.Giver), Teeth.Quest);
        VerifyLocked(player, FindActor(map, Flesh.Giver), 10620);
        player.SetRewardedQuest(10584);
        VerifyCollection(player, map, finisher, Teeth, fixed);
        VerifyHunt(player, map, finisher, Flesh, 10620, {20714, 35643}, 10);
        VerifyCollection(player, map, finisher, Flesh, fixed);
    });
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        VerifyLocked(player, FindActor(map, Tails.Giver), Tails.Quest);
        VerifyCollection(player, map, finisher, Vestments, fixed);
        VerifyHunt(player, map, finisher, Drakes, 10486, {21033, 27451}, 12);
        VerifyCollection(player, map, finisher, Drakes, fixed);
        VerifyLocked(player, FindActor(map, Totems.Giver), Totems.Quest);
        player.SetRewardedQuest(10846);
        VerifyCollection(player, map, finisher, Totems, fixed);
    });
    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& giver = FindActor(map, Cocoons.Giver);
        AcceptAt(player, giver, Cocoons.Quest);
        Require(player.IsActiveQuest(Cocoons.Quest), "The two silk quests must be independently available");
        LootCollection(player, map, Cocoons.Loot, 1, &finisher);
        VerifyCollection(player, map, finisher, Wings, fixed);
        Require(player.IsActiveQuest(Cocoons.Quest) && player.GetItemCount(Cocoons.Loot.Item) == 1,
            "Wing cleanup must preserve the concurrently collected cocoon");
        Abandon(player, Cocoons.Quest);
        Require(player.GetItemCount(Cocoons.Loot.Item) == (fixed ? 0u : 1u), "Only the cocoon quest controls its own loot cleanup");
        if (!fixed)
            player.DestroyItemCount(Cocoons.Loot.Item, 1, true);
        VerifyCollection(player, map, finisher, Cocoons, fixed);
        VerifyLocked(player, FindActor(map, Nets.Giver), Nets.Quest);
        player.SetRewardedQuest(10682);
        VerifyCollection(player, map, finisher, Nets, fixed);
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOutlandCollections, false); }
