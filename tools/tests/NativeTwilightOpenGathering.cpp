#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#undef TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "SpellPackets.h"

namespace
{
constexpr uint32 Key = 62926, Stone = 62927, OpenCaravan = 88553;

struct KillRoute
{
    uint32 Quest, Giver, GiverSpawn, Receiver, ReceiverSpawn, Previous, Next;
    uint8 Race;
    Material Source;
};

constexpr KillRoute Shores[] = {
    {26784, 44024, 152933, 44024, 152933, 26786, 26798, RACE_ORC, {44011, 154296, 60333, 5}},
    {27537, 45167, 153766, 45173, 152960, 27516, 0, RACE_HUMAN, {44011, 154296, 60333, 5}},
    {27433, 45168, 152840, 45168, 152840, 0, 27468, RACE_HUMAN, {45185, 153692, 61048, 5}}
};

void LoadOpenGathering(char const* migration)
{
    std::string const quests =
        "(26538,26540,26784,26786,26798,27301,27302,27303,27433,27468,27516,27537,27583,27584,27622,28090,28097,28104,28108,"
        "28583,28588,28593,28594,28595,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The gathering check requires private table shadows");
    };

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(152933,153766,152960,152840,154296,153692,153684,153369,154289,154290,153245,153663,154161,"
        "154499,153781,153182,153176,153905,153906,153270,153433,152659,153027,152589,152349,152856,152787,152898,152909)");
    shadow("gameobject", "map=0 AND zoneId=4922 AND id IN(205422,206674,206675,207259)");
    shadow("gameobject_template", "entry IN(205422,206674,206675,207259)");
    shadow("gameobject_loot_template", "Entry IN(205422,35565,36086)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ")");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry IN(44011,45185,46098,45358,45359,47458,47490,45984,45985,49628,49023)");
    // Keep the native corpse loot paths deterministic without changing the deployed creature odds.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item IN(60333,60981,60982,61048,62926) "
        "AND QuestRequired=1 AND Reference=0 AND Currency=0 AND Chance>0");

    if (migration)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Twilight gathering migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto barrelCount = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id=205422");
    Require(barrelCount && barrelCount->Fetch()[0].GetUInt64() == (migration ? 20u : 0u), "The expected barrel placement state changed");
    auto fixedOdds = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject_loot_template WHERE Chance=100 AND Item IN(60982,64584)");
    Require(fixedOdds && fixedOdds->Fetch()[0].GetUInt64() == (migration ? 2u : 0u), "The original object drop odds must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 35, 50242);
    LoadMulgoreActors();
    HashMapHolder<GameObject>::SetSize(349100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    Require(used.size() == 3, "The original barrel, caravan and samophlange loot templates must load");
    if (!migration)
        for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
            sWorld->setRate(rate, 3.0f);
}

void PrepareQuestTester(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void BeginQuest(LootPlayer& player, Creature& giver, uint32 quest)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.IsActiveQuest(quest), "The original giver must accept the player");
}

void FinishQuest(LootPlayer& player, Creature& receiver, uint32 quest)
{
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The native objectives must complete the original quest");
    VisitMulgore(player, receiver);
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original NPC must accept the completed quest");
}

class GatheringPet : public LootPet
{
public:
    GatheringPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void CheckKillGathering(KillRoute const& route, bool fixed, uint32 playerGuid)
{
    std::cout << "SITE native kill gathering " << route.Quest << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, route.Giver, route.GiverSpawn);
    auto* receiver = route.GiverSpawn == route.ReceiverSpawn ? giver : Spawn(map, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Twilight creature drops"), map, playerGuid, giver->GetPosition());
    PrepareQuestTester(player, route.Race);
    if (route.Previous)
    {
        VisitMulgore(player, *giver);
        Accept(player, *giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original predecessor must still gate acceptance");
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(route.Previous);
    }
    BeginQuest(player, *giver, route.Quest);
    {
        GatheringPet pet(player, map);
        LootMaterial(player, map, route.Source, 1, &pet);
    }
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Source.Item) == (fixed ? 0u : 1u), "Pet-earned items must match the expected abandonment behavior");
    BeginQuest(player, *giver, route.Quest);
    if (route.Quest == 27433)
        LootMaterial(player, map, {46098, 153684, 61048, 2}, 2);
    LootMaterial(player, map, route.Source, route.Source.Count);
    FinishQuest(player, *receiver, route.Quest);
    Require(!player.GetItemCount(route.Source.Item), "Real delivery must consume the required items");
    if (route.Next)
        BeginQuest(player, *receiver, route.Next);
    std::cout << (fixed ? "PASS repaired " : "PASS expected counterfactual ") << route.Quest << std::endl;
}

void CheckDrakgor(bool fixed, uint8 race, uint32 playerGuid)
{
    std::cout << "SITE Drakgor " << uint32(race) << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* start = Spawn(map, 45391, 153369);
    auto* yevaa = Spawn(map, 45362, 154289);
    auto* earthcaller = Spawn(map, 45386, 154290);
    auto* goldmine = Spawn(map, 45432, 153663);
    LootPlayer player(KeepSession(map, "Drakgor"), map, playerGuid, start->GetPosition());
    PrepareQuestTester(player, race);
    VisitMulgore(player, *yevaa);
    Accept(player, *yevaa, 27303);
    Require(!player.IsActiveQuest(27303), "Mercy for the Bound must wait for Unbroken");
    BeginQuest(player, *start, 27301);
    FinishQuest(player, *yevaa, 27301);
    BeginQuest(player, *yevaa, 27303);
    constexpr Material heart{45358, 153245, 60981, 5};
    {
        GatheringPet pet(player, map);
        LootMaterial(player, map, heart, 1, &pet);
    }
    Abandon(player, 27303);
    Require(player.GetItemCount(heart.Item) == (fixed ? 0u : 1u), "The Fleshburner Heart item must match the abandonment variant");
    BeginQuest(player, *yevaa, 27303);
    LootMaterial(player, map, heart, heart.Count);
    FinishQuest(player, *earthcaller, 27303);
    Require(!player.GetItemCount(heart.Item), "The real Fleshburner Hearts must be delivered");

    constexpr Collection oil{27302, 60982, 10, 0, 45432, 153663, 45432, 153663, 0, 3365, "(205422)"};
    constexpr Material captivator{45359, 154161, 60982, 10};
    if (fixed)
    {
        for (uint32 guid = 348980; guid <= 348999; ++guid)
        {
            auto& barrel = CollectionSource(map, guid);
            Require(barrel.GetAreaId() == 5439 && !OpenCollection(player, barrel, oil) && barrel.getLootState() == GO_READY,
                "The archive barrel must load in Drakgor and reject inactive collection");
        }
    }
    BeginQuest(player, *goldmine, 27302);
    if (fixed)
        TakeCollection(player, CollectionSource(map, 348980), oil);
    else
        LootMaterial(player, map, captivator, 1);
    Abandon(player, 27302);
    Require(player.GetItemCount(oil.Item) == (fixed ? 0u : 1u), "Oil must match the expected abandonment behavior");
    BeginQuest(player, *goldmine, 27302);
    if (fixed)
    {
        for (uint32 guid = 348981; guid < 348990; ++guid)
            TakeCollection(player, CollectionSource(map, guid), oil);
        LootMaterial(player, map, captivator, 10);
    }
    else
        LootMaterial(player, map, captivator, 10);
    FinishQuest(player, *goldmine, 27302);
    Require(!player.GetItemCount(oil.Item), "Goldmine must receive the ten real oil items");
    std::cout << (fixed ? "PASS repaired Drakgor " : "PASS expected counterfactual Drakgor ") << uint32(race) << std::endl;
}

void OpenWithKey(LootPlayer& player, GameObject& source)
{
    auto* key = player.GetItemByEntry(Key);
    Require(key, "A genuine carried key is required");
    VisitMulgore(player, source);
    player.RemoveSpellCooldown(OpenCaravan);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(OpenCaravan));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = key->GetGUID();
    use.bagIndex = key->GetBagSlot();
    use.slot = key->GetSlot();
    use.Cast.SpellID = OpenCaravan;
    use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    use.Cast.Target.Unit = source.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 4000);
    Require(player.GetLootGUID() == source.GetGUID(), "The real key must open the original chest");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "The caravan chest must open a real loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == Stone; });
    Require(found != response.Items.end() && found->Quantity == 1, "The caravan chest must hold exactly one gatestone");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), found->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Key) == 1 && player.GetItemCount(Stone) == 1,
        "The original key must remain for delivery and the repeated packet must not duplicate the stone");
    player.GetSession()->DoLootRelease(source.GetGUID());
    source.Update(10000);
}

void CheckCaravan(bool fixed, uint8 race, uint32 playerGuid)
{
    uint32 const quest = race == RACE_ORC ? 28090 : 28104;
    std::cout << "SITE caravan " << quest << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = race == RACE_ORC ? Spawn(map, 47492, 154499) : Spawn(map, 47592, 153781);
    LootPlayer player(KeepSession(map, "Twilight caravan"), map, playerGuid, giver->GetPosition());
    PrepareQuestTester(player, race);
    auto& first = CollectionSource(map, 301001);
    auto& second = CollectionSource(map, 301002);
    Require(QuestLootChest::IsUnavailable(first, &player) == fixed, "Inactive caravan eligibility must match the test variant");
    BeginQuest(player, *giver, quest);
    VisitMulgore(player, first);
    Require(player.CastSpell(&first, OpenCaravan, false) != SPELL_CAST_OK && first.getLootState() == GO_READY,
        "A cast without the actual key must not open the original lock");
    Material const source = race == RACE_ORC ? Material{47458, 153182, Key, 1} : Material{47490, 153176, Key, 1};
    LootMaterial(player, map, source, 1);
    OpenWithKey(player, first);
    Abandon(player, quest);
    Require(player.GetItemCount(Key) == (fixed ? 0u : 1u) && player.GetItemCount(Stone) == (fixed ? 0u : 1u),
        "Both items must match the expected abandonment behavior");
    if (!fixed)
    {
        player.DestroyItemCount(Key, 1, true);
        player.DestroyItemCount(Stone, 1, true);
    }
    BeginQuest(player, *giver, quest);
    LootMaterial(player, map, source, 1);
    OpenWithKey(player, second);
    FinishQuest(player, *giver, quest);
    Require(!player.GetItemCount(Key) && !player.GetItemCount(Stone), "The original reward must consume the key and gatestone");
    BeginQuest(player, *giver, race == RACE_ORC ? 28097 : 28108);
    std::cout << (fixed ? "PASS repaired caravan " : "PASS expected counterfactual caravan ") << quest << std::endl;
}

void CheckSamophlange(bool fixed)
{
    std::cout << "SITE samophlange 28593 and 28595" << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* patch = Spawn(map, 49378, 153905);
    auto* newt = Spawn(map, 49000, 153906);
    auto* captain = Spawn(map, 48993, 153270);
    LootPlayer player(KeepSession(map, "Twilight samophlange"), map, 361444, patch->GetPosition());
    PrepareQuestTester(player, RACE_ORC);
    constexpr Collection device{28593, 64584, 1, 0, 49378, 153905, 49000, 153906, RACE_ORC, 6478, "(207259)"};
    auto& chest = CollectionSource(map, 103599);
    Require(QuestLootChest::IsUnavailable(chest, &player) == fixed, "Inactive Highbank chest admission must match the variant");
    BeginQuest(player, *patch, 28593);
    TakeCollection(player, chest, device);
    Abandon(player, 28593);
    Require(player.GetItemCount(device.Item) == (fixed ? 0u : 1u), "The abandoned samophlange must match the variant");
    BeginQuest(player, *patch, 28593);
    if (fixed)
    {
        chest.Respawn();
        TakeCollection(player, CollectionSource(map, 103599), device);
    }
    FinishQuest(player, *newt, 28593);
    Require(!player.GetItemCount(device.Item), "Newt must receive the recovered device before offering delivery");
    BeginQuest(player, *newt, 28595);
    Require(player.GetItemCount(device.Item) == 1, "Newt must transfer one delivery item");
    Abandon(player, 28595);
    Require(!player.GetItemCount(device.Item), "The native delivery item must clear on abandonment");
    BeginQuest(player, *newt, 28595);
    FinishQuest(player, *captain, 28595);
    Require(!player.GetItemCount(device.Item), "Captain Krazz must take the delivered device");
    std::cout << (fixed ? "PASS repaired samophlange and native delivery" : "PASS expected counterfactual samophlange and native delivery") << std::endl;
}

void CheckProvidedDelivery(uint32 quest, uint32 previous, uint32 item, uint32 giverEntry, uint32 giverSpawn,
    uint32 receiverEntry, uint32 receiverSpawn, uint32 playerGuid)
{
    std::cout << "SITE provided item " << quest << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, giverEntry, giverSpawn);
    auto* receiver = Spawn(map, receiverEntry, receiverSpawn);
    LootPlayer player(KeepSession(map, "Twilight delivery"), map, playerGuid, giver->GetPosition());
    PrepareQuestTester(player, RACE_ORC);
    VisitMulgore(player, *giver);
    Accept(player, *giver, quest);
    Require(!player.IsActiveQuest(quest), "The original preceding reward must still gate the delivery");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(previous);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
    {
        ItemPosCountVec position;
        Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 200) == EQUIP_ERR_OK &&
            player.StoreNewItem(position, 2589, true), "The fixture must fill each bag slot");
    }
    Accept(player, *giver, quest);
    Require(!player.IsActiveQuest(quest) && !player.GetItemCount(item), "Full bags must leave the quest available for retry");
    player.DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    BeginQuest(player, *giver, quest);
    Require(player.GetItemCount(item) == 1, "The original giver must provide one quest item");
    Abandon(player, quest);
    Require(!player.GetItemCount(item), "The native quest source item must clear on abandon");
    BeginQuest(player, *giver, quest);
    player.DestroyItemCount(2589, player.GetItemCount(2589), true);
    FinishQuest(player, *receiver, quest);
    Require(!player.GetItemCount(item), "The native delivery must consume the source item");
    if (quest == 28583)
        BeginQuest(player, *receiver, 28588);
    std::cout << "PASS normal item delivery, bag-full rejection and retry " << quest << std::endl;
}

void KillSite(LootPlayer& player, Map& map, uint32 entry, uint32 guid, uint8 count)
{
    auto* enemy = Spawn(map, entry, guid);
    VisitMulgore(player, *enemy);
    GatheringPet pet(player, map);
    pet.SetPhaseMask(player.GetPhaseMask(), false);
    pet.NearTeleportTo(player.GetPosition());
    for (uint8 index = 0; index < count; ++index)
    {
        if (!enemy->IsAlive())
        {
            enemy->Respawn(true, 0);
            enemy->Respawn();
            enemy->Update(2000);
        }
        Unit& attacker = index % 2 ? static_cast<Unit&>(player) : static_cast<Unit&>(pet);
        uint32 const damage = uint32(std::ceil(double(enemy->GetHealth(&attacker)) *
            std::max(1.0f, enemy->GetHealthMultiplierForTarget(&attacker)))) + 1;
        attacker.DealDamage(enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!enemy->IsAlive(), "The real local actor must die before kill credit");
        Advance(player, 200);
    }
}

void CheckNativeKills()
{
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* zaela = Spawn(map, 44169, 152856);
    auto* gralok = Spawn(map, 45982, 152787);
    LootPlayer player(KeepSession(map, "Twilight kill credit"), map, 361449, zaela->GetPosition());
    PrepareQuestTester(player, RACE_ORC);
    BeginQuest(player, *zaela, 27583);
    FinishQuest(player, *gralok, 27583);
    BeginQuest(player, *gralok, 27584);
    KillSite(player, map, 45984, 152898, 8);
    Require(player.GetQuestObjectiveData(27584, 45998) == 8, "Blackscale Raiders must credit the original combined objective");
    KillSite(player, map, 45985, 152909, 7);
    FinishQuest(player, *gralok, 27584);
    std::cout << "PASS Northern Flank relay and native player/pet credit from both Blackscale actors" << std::endl;

    auto* captain = Spawn(map, 48993, 153270);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(28583);
    BeginQuest(player, *captain, 28588);
    KillSite(player, map, 49628, 152589, 10);
    FinishQuest(player, *captain, 28588);
    auto* patch = Spawn(map, 49378, 153905);
    auto* newt = Spawn(map, 49000, 153906);
    BeginQuest(player, *patch, 28594);
    KillSite(player, map, 49023, 152349, 10);
    FinishQuest(player, *newt, 28594);
    std::cout << "PASS native player/pet credit and original receivers for 28588 and 28594" << std::endl;
}

void CheckOpenGathering()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadOpenGathering(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361435;
    for (auto const& route : Shores)
        CheckKillGathering(route, fixed, guid++);
    CheckDrakgor(fixed, RACE_ORC, guid++);
    if (fixed)
        CheckDrakgor(true, RACE_HUMAN, guid++);
    else
        ++guid;
    CheckCaravan(fixed, RACE_ORC, guid++);
    CheckCaravan(fixed, RACE_HUMAN, guid++);
    CheckSamophlange(fixed);
    if (fixed)
    {
        CheckProvidedDelivery(26540, 26538, 58932, 43191, 153433, 43193, 152659, 361445);
        CheckProvidedDelivery(28583, 27622, 65613, 46090, 153027, 48993, 153270, 361446);
        CheckNativeKills();
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOpenGathering, false); }
