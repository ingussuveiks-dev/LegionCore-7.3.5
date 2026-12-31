#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"

namespace
{
struct Actor
{
    uint32 Entry;
    uint32 Spawn;
};

struct Route
{
    uint32 Quest;
    Actor Giver;
    Actor Receiver;
    Material Loot;
    Material AlternateLoot{};
    Actor Kill{};
    int32 KillCount = 0;
    uint32 Previous = 0;
    uint32 Next = 0;
};

constexpr Route EyeForAnEye{24513, {37136, 89555}, {37136, 89555}, {37157, 89551, 49771, 2}};
constexpr Route Scraps{24514, {37138, 89634}, {37138, 89634}, {37083, 89617, 49772, 8}, {37084, 89599, 49772, 8}};
constexpr Route Boss{24551, {3433, 90533}, {37679, 90535}, {37585, 89947, 49850, 10}};
constexpr Route Seeds{24571, {38314, 90263}, {38314, 90263}, {37093, 89708, 49876, 4}};
constexpr Route Chaos{24574, {37570, 90266}, {37570, 90266}, {37092, 89777, 49883, 1}, {}, {37092, 89777}, 5, 24565, 24601};
constexpr Route Hearts{24620, {37908, 90813}, {37908, 90813}, {37556, 90680, 49946, 1}, {}, {}, 0, 24619, 24621};
constexpr Route Smarts{24621, {37908, 90813}, {37908, 90813}, {37926, 90591, 49947, 1}, {}, {}, 0, 24620};
constexpr Route Intelligence{24634, {37837, 250558}, {37837, 250558}, {37924, 90711, 50054, 1}, {38033, 90814, 50054, 1}, {}, 0, 0, 24637};
constexpr Route Silencing{24956, {38804, 92641}, {38804, 92641}, {38663, 87469, 52036, 1}, {}, {38659, 87420}, 4, 24944};
constexpr Route Teegan{25000, {38621, 92655}, {38873, 90242}, {37084, 89599, 49772, 8}, {37083, 89617, 49772, 8}};

void LoadSouthernBarrens(char const* migration)
{
    std::string const quests =
        "(24513,24514,24551,24565,24571,24574,24601,24619,24620,24621,24634,24637,24944,24956,25000,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Southern Barrens tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(87420,87469,89551,89555,89599,89617,89634,89708,89777,89947,90242,90263,90266,"
        "90533,90535,90591,90680,90711,90813,90814,92641,92655,250558)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4709) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(37083,37084,37092,37093,37157,37556,37585,37924,37926,38033,38663))");
    shadow("phase_definitions", "zoneId=4709");
    shadow("creature_loot_template", "Entry IN(1554,37083,37084,37092,37093,37157,37556,37585,37924,37926,38033,38659,38663)");
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Southern Barrens migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 26, 50242);
    LoadMulgoreActors(false);
    sConditionMgr->LoadConditions();
}

void FinishKills(LootPlayer& player, Map& map, Route const& route, Unit& finisher)
{
    if (!route.KillCount)
        return;

    auto const* placement = sObjectMgr->GetCreatureData(route.Kill.Spawn);
    Require(placement && placement->id == route.Kill.Entry, "The original kill placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), route.Kill.Entry, route.Kill.Spawn));
    Require(creature, "The original kill target did not load");
    VisitMulgore(player, *creature);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    for (int32 attempt = 0; attempt < route.KillCount && player.GetQuestObjectiveData(route.Quest, route.Kill.Entry) < route.KillCount; ++attempt)
    {
        int32 const killsBefore = player.GetQuestObjectiveData(route.Quest, route.Kill.Entry);
        if (!creature->IsAlive())
        {
            creature->Respawn(true, 0);
            creature->Respawn();
            creature->Update(2000);
        }
        double const health = double(creature->GetHealth(&finisher));
        uint32 const damage = uint32(std::ceil(health * std::max(1.0f, creature->GetHealthMultiplierForTarget(&finisher)))) + 1;
        finisher.DealDamage(creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!creature->IsAlive(), "The original kill target must die from native damage");
        Advance(player, 200);
        Require(player.GetQuestObjectiveData(route.Quest, route.Kill.Entry) == killsBefore + 1, "Each native death must award exactly one kill");
    }
    Require(player.GetQuestObjectiveData(route.Quest, route.Kill.Entry) == route.KillCount, "The player must get the original kill count");
}

void CheckRoute(LootPlayer& player, Map& map, Route const& route, bool fixed, Unit* pet, bool previousAlreadyRewarded = false)
{
    std::cout << "SITE Southern Barrens quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = *Spawn(map, route.Giver.Entry, route.Giver.Spawn);
    auto& receiver = *Spawn(map, route.Receiver.Entry, route.Receiver.Spawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed ? route.Loot.Count : 0u), "The loaded quest must have the expected drop cleanup");

    VisitMulgore(player, giver);
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive players must be ineligible for quest-only loot");
    if (route.Previous && !previousAlreadyRewarded)
    {
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original prerequisite must prevent early acceptance");
        player.SetRewardedQuest(route.Previous);
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "An eligible player must accept the original quest and unlock its quest-only loot");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for this turn-in");

    uint32 const initialCount = route.Quest == EyeForAnEye.Quest ? 2 : 1;
    LootMaterial(player, map, route.Loot, initialCount, pet, 120);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : initialCount) && !player.HasQuestForItem(route.Loot.Item),
        "Abandonment must match the expected bag and loot eligibility state");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, initialCount, true);

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(route.Loot.Item),
        "Retry must begin with a fresh count");
    if (route.KillCount)
    {
        Require(player.GetQuestObjectiveData(route.Quest, route.Kill.Entry) == 0, "Retry must clear prior kill progress");
        FinishKills(player, map, route, pet ? *pet : static_cast<Unit&>(player));
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Kills alone must not finish the collection objective");
    }
    LootMaterial(player, map, route.AlternateLoot.Item ? route.AlternateLoot : route.Loot, route.Loot.Count, pet, 160);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The original objectives must complete and cap quest-only loot");
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Loot.Item), "The original receiver must consume the items");
    if (route.Next)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The real turn-in must unlock the original next quest");

    std::cout << (fixed ? "PASS repaired corpse-loot abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << std::endl;
}

void CheckSouthernBarrens()
{
    char const* migration = std::getenv("LEGION_SOUTHERN_BARRENS_MIGRATION");
    LoadSouthernBarrens(migration);
    uint32 guid = 361480;
    auto check = [&](Route const& route, uint8 race, bool petFinisher = false)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& giver = *Spawn(map, route.Giver.Entry, route.Giver.Spawn);
        LootPlayer player(KeepSession(map, "Southern Barrens collection"), map, guid++, giver.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(40);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (petFinisher)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            CheckRoute(player, map, route, migration != nullptr, &pet);
            player.SetMinion(&pet, false);
        }
        else
            CheckRoute(player, map, route, migration != nullptr, nullptr);
        if (route.Quest == Hearts.Quest)
            CheckRoute(player, map, Smarts, migration != nullptr, nullptr, true);
    };

    check(EyeForAnEye, RACE_ORC);
    check(Scraps, RACE_ORC, true);
    check(Boss, RACE_ORC);
    check(Seeds, RACE_ORC);
    check(Chaos, RACE_ORC, true);
    check(Hearts, RACE_ORC);
    check(Intelligence, RACE_ORC);
    check(Silencing, RACE_HUMAN, true);
    check(Teegan, RACE_HUMAN);
    if (migration)
    {
        check(Seeds, RACE_HUMAN);
        check(Chaos, RACE_HUMAN);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSouthernBarrens, false); }
