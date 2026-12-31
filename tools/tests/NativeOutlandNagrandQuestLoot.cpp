#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"

namespace
{
constexpr uint32 Outland = 530;

struct NagrandActor
{
    uint32 Entry;
    uint32 Spawn;
};

struct NagrandCollection
{
    uint32 Quest;
    NagrandActor Giver;
    Material Loot;
    uint32 Next = 0;
    Material AlternateLoot{};
    uint32 ProvidedItem = 0;
};

constexpr NagrandActor Gordawg{18099, 17827}, Hemet{18180, 18737}, Shado{18200, 18750}, Harold{18218, 19233};
constexpr NagrandCollection Muck{9815, {18073, 17692}, {17154, 14245, 24469, 5}};
constexpr NagrandCollection Damnation{9821, Gordawg, {18062, 17578, 24473, 10}, 9849, {}, 24475};
constexpr NagrandCollection Clefthoof{9851, Hemet, {18259, 19302, 24496, 1}};
constexpr NagrandCollection Bloodsport{9852, Hemet, {18290, 19373, 24505, 1}};
constexpr NagrandCollection Windroc{9856, Shado, {18257, 19299, 24513, 1}};
constexpr NagrandCollection Talbuk{9859, Harold, {18258, 19301, 24523, 1}};
constexpr NagrandCollection Idolatry{9863, {18066, 17686}, {18207, 4902, 24542, 10}, 0, {18203, 18777, 24542, 10}};
constexpr NagrandCollection Leaders{9867, {18068, 17688}, {18204, 35721, 24543, 1}};
constexpr NagrandCollection Chowar{9946, {18414, 19577}, {18423, 5246, 25590, 1}};
constexpr NagrandCollection EggsIntro{10109, {19035, 22082}, {17158, 14460, 27807, 3}, 10111, {17159, 14487, 27807, 3}};

void LoadOutlandNagrandCollections(char const* migration)
{
    std::string const quests =
        "(9789,9815,9818,9819,9821,9849,9850,9851,9852,9854,9855,9856,9857,9858,9859,9863,9867,9944,9945,9946,10109,10111,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Nagrand tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(4902,5246,13595,13839,14245,14297,14460,14487,17521,17578,17661,17686,17688,17692,"
        "17827,18737,18750,18777,19233,19234,19299,19301,19302,19373,19577,22082,35721)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=3518) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(17131,17132,17154,17156,17158,17159,18037,18062,18065,18203,18204,"
        "18207,18220,18257,18258,18259,18290,18423))");
    shadow("phase_definitions", "zoneId=3518");
    shadow("creature_loot_template", "Entry IN(1554,17131,17132,17154,17156,17158,17159,18037,18062,18065,18203,18204,"
        "18207,18220,18257,18258,18259,18290,18423)");
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Nagrand migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 33, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    Require(sQuestDataStore->mExclusiveQuestGroups.count(-9851) == 3, "The original all-three hunt requirement must load");
    LoadMulgoreActors(false, Outland);
    sConditionMgr->LoadConditions();
}

Creature& FindNagrandActor(Map& map, NagrandActor const& actor)
{
    auto const* placement = sObjectMgr->GetCreatureData(actor.Spawn);
    Require(placement && placement->id == actor.Entry && placement->mapid == map.GetId(), "The original Nagrand placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), actor.Entry, actor.Spawn));
    Require(creature, "The original Nagrand actor must load");
    return *creature;
}

void KillNagrandObjective(LootPlayer& player, Map& map, Unit& finisher, uint32 quest, NagrandActor target, int32 count)
{
    auto& creature = FindNagrandActor(map, target);
    VisitMulgore(player, creature);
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
        Require(player.GetQuestObjectiveData(quest, target.Entry) == kill, "Each genuine death must count once for the real kill objective");
    }
}

void StartNagrandHunt(LootPlayer& player, Creature& giver, uint32 quest, uint32 previous)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(!player.IsActiveQuest(quest), "The original hunting prerequisite must block premature acceptance");
    player.SetRewardedQuest(previous);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original actor must offer the kill quest");
}

void FinishNagrandHunt(LootPlayer& player, Creature& giver, uint32 quest)
{
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The native kills must complete the original quest");
    VisitMulgore(player, giver);
    Reward(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The real turn-in must record the hunting prerequisite");
}

void CheckNagrandCollection(LootPlayer& player, Map& map, NagrandCollection const& route, bool fixed, Unit& finisher)
{
    std::cout << "SITE Outland Nagrand quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = FindNagrandActor(map, route.Giver);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");

    auto accept = [&]
    {
        VisitMulgore(player, giver);
        Accept(player, giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
            "The original giver must admit eligible quest loot on each attempt");
        if (route.ProvidedItem)
            Require(player.GetItemCount(route.ProvidedItem) == 1, "The original attempt must provide exactly one Gordawg item");
    };
    accept();
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for this turn-in");
    Unit* pet = &finisher == &player ? nullptr : &finisher;
    LootMaterial(player, map, route.Loot, 1, pet, 240);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : 1u) && !player.HasQuestForItem(route.Loot.Item),
        "Abandonment must match the expected bag and loot admission state");
    if (route.ProvidedItem)
        Require(!player.GetItemCount(route.ProvidedItem), "Abandoning must also clean the original provided item");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, 1, true);

    accept();
    Require(!player.GetItemCount(route.Loot.Item), "Retry must begin with a fresh loot count");
    LootMaterial(player, map, route.AlternateLoot.Item ? route.AlternateLoot : route.Loot, route.Loot.Count, pet, 240);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The original item count must complete the quest");
    VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Loot.Item), "The original receiver must consume the quest loot");
    if (route.ProvidedItem)
        Require(!player.GetItemCount(route.ProvidedItem), "Reward must also clean the original provided item");
    if (route.Next)
    {
        auto const* next = sQuestDataStore->GetQuestTemplate(route.Next);
        Require(player.GetNextQuest(giver.GetGUID(), quest) == next && player.CanTakeQuest(next, false),
            "The real reward must point to an eligible native follow-up");
    }
    std::cout << (fixed ? "PASS repaired collection abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << std::endl;
}

void CheckNagrandFollowUp(LootPlayer& player, Map& map, NagrandCollection const& route, uint32 providedItem = 0)
{
    auto& giver = FindNagrandActor(map, route.Giver);
    VisitMulgore(player, giver);
    Accept(player, giver, route.Next);
    Require(player.GetQuestStatus(route.Next) == QUEST_STATUS_INCOMPLETE, "The native follow-up must accept the player");
    if (providedItem)
        Require(player.GetItemCount(providedItem) == 1, "The native follow-up must provide its own item");
    Abandon(player, route.Next);
    if (providedItem)
        Require(!player.GetItemCount(providedItem), "Abandoning the follow-up must clean its own item");
}

void CheckOutlandNagrand()
{
    char const* migration = std::getenv("LEGION_OUTLAND_NAGRAND_COLLECTION_MIGRATION");
    LoadOutlandNagrandCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361390;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 320, 0, DIFFICULTY_NONE);
        auto& start = FindNagrandActor(map, Hemet);
        LootPlayer player(KeepSession(map, "Outland Nagrand collections"), map, guid++, start.GetPosition());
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

    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& hemet = FindNagrandActor(map, Hemet);
        auto* ultimate = sQuestDataStore->GetQuestTemplate(Bloodsport.Quest);
        VisitMulgore(player, hemet);
        Accept(player, hemet, Bloodsport.Quest);
        Require(!player.IsActiveQuest(Bloodsport.Quest), "The Ultimate Bloodsport must require the three distinct hunting rewards");
        for (auto const& [route, hunt, previous, target] : {
            std::tuple{Clefthoof, 9850u, 9789u, NagrandActor{17132, 13839}},
            std::tuple{Windroc, 9855u, 9854u, NagrandActor{18220, 19234}},
            std::tuple{Talbuk, 9858u, 9857u, NagrandActor{17131, 13595}}})
        {
            auto& giver = FindNagrandActor(map, route.Giver);
            StartNagrandHunt(player, giver, hunt, previous);
            KillNagrandObjective(player, map, finisher, hunt, target, 12);
            FinishNagrandHunt(player, giver, hunt);
            CheckNagrandCollection(player, map, route, fixed, finisher);
            Require(player.CanTakeQuest(ultimate, false) == (route.Quest == Talbuk.Quest), "Only all three real mastery rewards must unlock The Ultimate Bloodsport");
        }
        CheckNagrandCollection(player, map, Bloodsport, fixed, finisher);
    });

    auto checkGordawg = [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        CheckNagrandCollection(player, map, Muck, fixed, finisher);
        auto& giver = FindNagrandActor(map, Gordawg);
        StartNagrandHunt(player, giver, 9819, 9818);
        KillNagrandObjective(player, map, finisher, 9819, {17156, 14297}, 10);
        FinishNagrandHunt(player, giver, 9819);
        CheckNagrandCollection(player, map, Damnation, fixed, finisher);
        CheckNagrandFollowUp(player, map, Damnation, 24501);
    };
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        checkGordawg(player, map, finisher);
        CheckNagrandCollection(player, map, EggsIntro, fixed, finisher);
        CheckNagrandFollowUp(player, map, EggsIntro);
    });
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& giver = FindNagrandActor(map, Idolatry.Giver);
        VisitMulgore(player, giver);
        auto const* maghar = sFactionStore.LookupEntry(941);
        auto const* factionTemplate = sFactionTemplateStore.LookupEntry(giver.getFaction());
        Require(maghar && factionTemplate && factionTemplate->Faction == maghar->ID, "The original Garradar questgiver must represent the Mag'har");
        Accept(player, giver, Idolatry.Quest);
        Require(!player.IsActiveQuest(Idolatry.Quest), "Garradar must reject the unfriendly test character");
        player.GetReputationMgr().SetReputation(maghar, 0);
        Require(player.GetReputationMgr().GetRank(maghar) == REP_NEUTRAL, "The test character must have an eligible saved Mag'har standing");
        Accept(player, giver, Idolatry.Quest);
        Require(player.IsActiveQuest(Idolatry.Quest), "The original idol collection must admit the concurrent player");
        LootMaterial(player, map, Idolatry.Loot, 1);
        CheckNagrandCollection(player, map, Leaders, fixed, finisher);
        Require(player.IsActiveQuest(Idolatry.Quest) && player.GetItemCount(Idolatry.Loot.Item) == 1,
            "Cleaning up the leader's head must preserve the concurrently collected idol");
        Abandon(player, Idolatry.Quest);
        Require(player.GetItemCount(Idolatry.Loot.Item) == (fixed ? 0u : 1u), "Only the idol quest controls its own loot cleanup");
        if (!fixed)
            player.DestroyItemCount(Idolatry.Loot.Item, 1, true);
        CheckNagrandCollection(player, map, Idolatry, fixed, finisher);
        auto& warmaul = FindNagrandActor(map, Chowar.Giver);
        StartNagrandHunt(player, warmaul, 9945, 9944);
        KillNagrandObjective(player, map, finisher, 9945, {18037, 17521}, 8);
        KillNagrandObjective(player, map, finisher, 9945, {18065, 17661}, 8);
        FinishNagrandHunt(player, warmaul, 9945);
        CheckNagrandCollection(player, map, Chowar, fixed, finisher);
    });
    if (fixed)
        run(RACE_ORC, true, checkGordawg);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOutlandNagrand, false); }
