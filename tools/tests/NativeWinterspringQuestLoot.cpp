#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#include "GameEventMgr.h"

namespace
{
struct WinterspringCollection
{
    uint32 Quest;
    uint32 Giver;
    uint32 GiverSpawn;
    Material Loot;
    uint32 Previous = 0;
    uint32 Next = 0;
    Material AlternateLoot{};
};

constexpr WinterspringCollection Legacy{28518, 48659, 250633, {48740, 105502, 64441, 1}, 28534, 28535};
constexpr WinterspringCollection Scalding{28530, 9298, 104198, {48767, 104281, 64449, 7}, 0, 0, {48768, 104283, 64449, 7}};
constexpr WinterspringCollection Shades{28537, 10920, 104394, {48678, 105558, 64463, 1}, 28536, 28848};
constexpr WinterspringCollection Eko{28540, 10307, 104199, {48765, 104268, 64465, 1}};
constexpr WinterspringCollection Rubble{28610, 48965, 105245, {48960, 105485, 64586, 6}, 28609, 28618};
constexpr WinterspringCollection Chop{28625, 48965, 105245, {48952, 104392, 64587, 10}, 28624, 28626};
constexpr WinterspringCollection Horns{28631, 10305, 105232, {49235, 105344, 64664, 1}, 0, 28722};
constexpr WinterspringCollection HarmsWay{28701, 11079, 105061, {0, 0, 64675, 5}};
constexpr WinterspringCollection Beasts{28837, 10929, 105609, {49161, 105585, 66052, 5}, 28847};
constexpr WinterspringCollection Water{28840, 10929, 105609, {50251, 105909, 65903, 7}, 0, 0, {50250, 105809, 65903, 7}};

void LoadWinterspringCollections(char const* migration)
{
    std::string const quests =
        "(28518,28530,28534,28535,28536,28537,28540,28609,28610,28618,28624,28625,28626,28629,28631,28701,28722,"
        "28837,28838,28839,28840,28847,28848,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Winterspring tests require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(104198,104199,104268,104281,104283,104392,104394,105061,105232,105243,105245,105246,"
        "105344,105485,105502,105558,105585,105609,105809,105909,250633)");
    std::string const objects = "(207301,207421,207422,207423,207424)";
    shadow("gameobject", "map=1 AND zoneId=618 AND id IN" + objects);
    shadow("gameobject_template", "entry IN" + objects);
    shadow("gameobject_loot_template", "Entry IN" + objects);
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=618) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=4 AND SourceGroup IN" + objects + ") OR "
        "(SourceTypeOrReferenceId=1 AND SourceGroup IN(48678,48740,48765,48767,48768,48952,48960,49161,49235,50250,50251))");
    shadow("phase_definitions", "zoneId=618");
    shadow("creature_loot_template", "Entry IN(1554,48678,48740,48765,48767,48768,48952,48960,49161,49235,50250,50251)");
    if (migration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Winterspring migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 34, 50242);
    LoadMulgoreActors(false);
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    Require(used.size() == 5, "The original supply and ritual object loot templates must load");
    sQuestDataStore->LoadGameObjectForQuests();

    auto rows = WorldDatabase.Query("SELECT eventEntry,UNIX_TIMESTAMP(start_time),UNIX_TIMESTAMP(end_time),occurence,length,holiday,description,world_event "
        "FROM game_event WHERE eventEntry IN(86,824)");
    Require(rows && rows->GetRowCount() == 2, "Winterspring phase conditions require their actual world events");
    auto& events = const_cast<GameEventMgr::GameEventDataMap&>(sGameEventMgr->GetEventMap());
    events.resize(825);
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
    sConditionMgr->LoadConditions();
}

GameObject& FindWinterChest(Map& map, uint32 entry, uint32 guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == entry, "The Winterspring chest must have its real placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, guid));
    Require(chest && chest->GetGoType() == GAMEOBJECT_TYPE_CHEST, "The original chest must publish");
    chest->Update(10000);
    Require(chest->isSpawned() && chest->getLootState() == GO_READY, "The original chest must be ready");
    return *chest;
}

bool TakeWinterChest(LootPlayer& player, GameObject& chest, uint32 itemId)
{
    VisitMulgore(player, chest);
    Require(chest.GetGOInfo()->GetLockId() == 43 && player.CastSpell(&chest, 6478, false) == SPELL_CAST_OK,
        "The original chest must admit the native lock-43 opening cast");
    Advance(player, 6000);
    Require(player.GetLootGUID() == chest.GetGUID(), "The real chest must open a loot container");
    auto* loot = chest.IsPersonal() ? player.GetPersonalLoot(chest.GetGUID()) : &chest.loot;
    Require(loot, "The actual open must identify its loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [&](auto const& entry) { return entry.Loot.ItemID == itemId; });
    bool const eligibleDrop = found != response.Items.end();
    if (eligibleDrop)
    {
        uint32 const before = player.GetItemCount(itemId);
        Require(found->Quantity == 1, "The real chest must provide a one-item quest drop");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), found->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(itemId) == before + 1, "The original chest cannot provide the same item twice");
    }
    player.GetSession()->DoLootRelease(chest.GetGUID());
    return eligibleDrop;
}

void TakeRitualItem(LootPlayer& player, Map& map, uint32 entry, uint32 spawn, uint32 item)
{
    auto& chest = FindWinterChest(map, entry, spawn);
    for (uint32 attempt = 0; attempt < 5; ++attempt)
    {
        if (TakeWinterChest(player, chest, item))
            return;
        chest.Update(10000);
        chest.Respawn();
        chest.Update(10000);
        Require(chest.isSpawned() && chest.getLootState() == GO_READY, "An empty ritual chest must respawn for retry");
    }
    Require(false, "The original ritual chest did not supply its item");
}

void RewardDelivery(LootPlayer& player, Map& map, Creature& giver, uint32 quest, uint32 item, uint32 receiver, uint32 spawn)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(item) == 1,
        "The original follow-up must provide its delivery item");
    auto& end = *Spawn(map, receiver, spawn);
    VisitMulgore(player, end);
    Reward(player, end, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.GetItemCount(item), "The actual delivery receiver must consume its item");
}

void OpenWinterwaterThroughRitual(LootPlayer& player, Map& map)
{
    auto& giver = *Spawn(map, Water.Giver, Water.GiverSpawn);
    VisitMulgore(player, giver);
    Accept(player, giver, Water.Quest);
    Require(!player.IsActiveQuest(Water.Quest), "Winterwater must require the real precursor");
    Accept(player, giver, 28838);
    Require(player.IsActiveQuest(28838), "The original ritual chain must start with The Owlbeasts' Defense");
    TakeRitualItem(player, map, 207424, 6598, 65902);
    VisitMulgore(player, giver);
    Reward(player, giver, 28838);
    Require(player.GetQuestRewardStatus(28838) && player.IsActiveQuest(28839) && player.GetItemCount(65902) == 1,
        "The true tablet return must auto-accept Magic Prehistoric and provide its source item");
    TakeRitualItem(player, map, 207421, 6602, 65899);
    TakeRitualItem(player, map, 207423, 6638, 65900);
    TakeRitualItem(player, map, 207422, 6649, 65901);
    VisitMulgore(player, giver);
    Reward(player, giver, 28839);
    Require(player.GetQuestRewardStatus(28839) && !player.GetItemCount(65902) && player.IsActiveQuest(Water.Quest),
        "Only the completed prehistoric collection must auto-accept Winterwater");
}

void CheckWinterspringCollection(LootPlayer& player, Map& map, WinterspringCollection const& route, bool fixed, Unit& finisher,
    bool singleWaterSource = false)
{
    std::cout << "SITE Winterspring quest " << route.Quest << " race " << unsigned(player.getRace()) << std::endl;
    auto& giver = *Spawn(map, route.Giver, route.GiverSpawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    bool const water = route.Quest == Water.Quest;
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u)
        && quest->ItemDropQuantity[0] == (fixed && !water ? route.Loot.Count : 0u), "The native template must have the expected drop cleanup");
    bool const alreadyAccepted = player.IsActiveQuest(route.Quest);
    Require(player.HasQuestForItem(route.Loot.Item) == alreadyAccepted, "Quest-only loot must follow native admission");
    std::vector<uint32> chestSpawns;
    if (route.Quest == HarmsWay.Quest)
    {
        auto rows = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=207301 ORDER BY guid");
        Require(rows && rows->GetRowCount() >= 10, "The original sites must provide enough distinct chests for retry");
        do
            chestSpawns.push_back(rows->Fetch()[0].GetUInt32());
        while (rows->NextRow());
        Require(!FindWinterChest(map, 207301, chestSpawns.back()).ActivateToQuest(&player), "Unaccepted supplies must not activate for the player");
    }

    VisitMulgore(player, giver);
    if (route.Previous)
    {
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original prerequisite must still block early acceptance");
        player.SetRewardedQuest(route.Previous);
    }
    if (!alreadyAccepted)
        Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(route.Loot.Item),
        "The original quest must enable loot for the eligible player");
    if (route.Next)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The next quest must wait for the reward");

    auto gather = [&](Material const& source, uint32 count)
    {
        if (route.Quest != HarmsWay.Quest)
            LootMaterial(player, map, source, count, &finisher == &player ? nullptr : &finisher, 160);
        else
        {
            while (player.GetItemCount(route.Loot.Item) < count && !chestSpawns.empty())
            {
                uint32 const guid = chestSpawns.back();
                chestSpawns.pop_back();
                auto& chest = FindWinterChest(map, 207301, guid);
                Require(chest.ActivateToQuest(&player), "The native chest must activate for an eligible collector");
                TakeWinterChest(player, chest, route.Loot.Item);
            }
            Require(player.GetItemCount(route.Loot.Item) == count, "The original chests must supply the required total");
        }
    };

    auto const& first = water && singleWaterSource ? route.AlternateLoot : route.Loot;
    uint32 const initial = water && !singleWaterSource ? 8u : 1u;
    gather(first, initial);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : initial) && !player.HasQuestForItem(route.Loot.Item),
        "Abandonment must match the expected bag and loot admission state");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, initial, true);

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(route.Loot.Item),
        "Retry must begin with a fresh count");
    auto const& second = route.Quest == Scalding.Quest ? route.AlternateLoot : first;
    uint32 const collected = water && !singleWaterSource ? 8u : route.Loot.Count;
    gather(second, collected);
    Require(player.GetQuestObjectiveData(route.Quest, route.Loot.Item) == int32(route.Loot.Count)
        && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Loot.Item),
        "The objective must cap at its original requirement");
    VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.Loot.Item) == (fixed ? 0u : collected - route.Loot.Count),
        "Reward must match the expected cleanup of the required items and any surplus");
    if (route.Next)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false), "The real turn-in must unlock the original next quest");

    std::cout << (fixed ? "PASS repaired collection abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << route.Quest << " collected=" << collected << std::endl;
}

void CheckWinterspring()
{
    char const* migration = std::getenv("LEGION_WINTERSPRING_COLLECTION_MIGRATION");
    LoadWinterspringCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361433;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(1, 320, 0, DIFFICULTY_NONE);
        auto& start = *Spawn(map, Scalding.Giver, Scalding.GiverSpawn);
        LootPlayer player(KeepSession(map, "Winterspring collection"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(54);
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
        for (auto const& route : {Legacy, Scalding, Shades, Eko})
            CheckWinterspringCollection(player, map, route, fixed, finisher);
    });
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, Unit& finisher)
    {
        auto& giver = *Spawn(map, Rubble.Giver, Rubble.GiverSpawn);
        CheckWinterspringCollection(player, map, Rubble, fixed, finisher);
        RewardDelivery(player, map, giver, 28618, 64638, 11191, 105246);
        CheckWinterspringCollection(player, map, Chop, fixed, finisher);
        RewardDelivery(player, map, giver, 28626, 64661, 11192, 105243);
        CheckWinterspringCollection(player, map, Horns, fixed, finisher);
        CheckWinterspringCollection(player, map, HarmsWay, fixed, finisher);
    });
    auto checkOwlbeasts = [&](LootPlayer& player, Map& map, Unit& finisher, bool singleWaterSource)
    {
        CheckWinterspringCollection(player, map, Beasts, fixed, finisher);
        OpenWinterwaterThroughRitual(player, map);
        CheckWinterspringCollection(player, map, Water, fixed, finisher, singleWaterSource);
    };
    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, Unit& finisher) { checkOwlbeasts(player, map, finisher, false); });
    if (fixed)
        run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, Unit& finisher) { checkOwlbeasts(player, map, finisher, true); });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWinterspring, false); }
