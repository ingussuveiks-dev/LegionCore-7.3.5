#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "SpellPackets.h"
#include <fstream>

void AddSC_cragplume_cauldron();

namespace
{
constexpr uint32 MapId = 1116, GiantCauldron = 34337, Feast = 34339, Collected = 78289;
constexpr uint32 Stomach = 110278, Choluna = 89179;
constexpr uint64 CholunaSpawn = 19616927;

void LoadFeast()
{
    sWorld->setRate(RATE_DROP_ITEM_POOR, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Poor", 1.0f));
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Normal", 1.0f));
    sWorld->setRate(RATE_DROP_ZONE_LOOT, sConfigMgr->GetFloatDefault("Rate.Drop.Zone.Loot", 1.0f));
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1116 "
        "AND (guid=19616927 OR id IN(78255,78256,78269))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon "
        "WHERE ID BETWEEN 34337 AND 34340");
    auto const* updatePath = std::getenv("LEGION_CRAGPLUME_CAULDRON_UPDATE");
    Require(updatePath, "The fixture requires the deployed 34337 migration");
    std::ifstream update(updatePath);
    Require(bool(update), "The deployed 34337 migration could not be opened");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34337,34339)");
    LoadBarrensQuests(sql.c_str(), 2);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Feast);
    Require(quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ID == 272593 &&
        quest->GetObjectives()[0].ObjectID == Collected && quest->GetObjectives()[0].Amount == 8,
        "Missing original eight-stomach objective");

    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(78255,78256,78269) AND Item=110278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE item_loot_template SELECT * FROM legion_world.item_loot_template WHERE Entry=110278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=34339");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=34339");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cragplume_cauldron();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();

    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    LootTemplates_Item.LoadAndCollectLootIds(lootIds);
    Require(LootTemplates_Creature.HaveLootFor(78255) && LootTemplates_Creature.HaveLootFor(78256) &&
        LootTemplates_Creature.HaveLootFor(78269) && LootTemplates_Item.HaveLootFor(Stomach), "Missing three native source rows or stomach contents");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616930);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660399000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {MapId, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& FeastActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original Cragplume spawn");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor, "The original Cragplume actor did not load");
    return *actor;
}

void OpenStomach(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Stomach);
    Require(item && (item->GetTemplate()->GetFlags() & ITEM_FLAG_HAS_LOOT), "An actual openable stomach is required");
    ObjectGuid const source = item->GetGUID();
    WorldPacket raw(CMSG_OPEN_ITEM);
    raw << item->GetBagSlot() << item->GetSlot();
    WorldPackets::Spells::OpenItem packet{std::move(raw)};
    packet.Read();
    auto const previous = player.GetQuestObjectiveData(Feast, Collected);
    player.GetSession()->HandleOpenItem(packet);
    Require(player.GetLootGUID() == source, "The open request did not reach the native item loot window");
    WorldPackets::Loot::LootResponse response;
    item->loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
    for (auto const& slot : response.Items)
    {
        Require(slot.Loot.ItemID >= 110283 && slot.Loot.ItemID <= 110287, "Unexpected original stomach contents");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(source, slot.LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    if (player.GetLootGUID() == source)
        player.GetSession()->DoLootRelease(source);
    Require(!player.GetItemByGuid(source) && player.GetQuestObjectiveData(Feast, Collected) == previous,
        "Opening a real stomach must consume the container and leave the collection receipt alone");
}

bool TakeStomach(LootPlayer& player, Creature& enemy, bool petFinisher, bool needsCredit, bool fullBag = false)
{
    auto const before = player.GetQuestObjectiveData(Feast, Collected);
    Move(player, enemy.GetPosition());
    if (!enemy.IsAlive())
    {
        enemy.RemoveCorpse(false);
        enemy.Respawn(false);
    }
    Require(enemy.IsAlive(), "The real goren did not respawn");
    enemy.LowerPlayerDamageReq(enemy.GetHealth());
    enemy.SetLootRecipient(&player);
    if (petFinisher)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&enemy, false);
    }
    else
        player.Kill(&enemy, false);
    Require(enemy.getDeathState() == CORPSE, "The real goren did not leave an ordinary corpse");
    Require(player.GetQuestObjectiveData(Feast, Collected) == before, "A goren death without an actual pickup advanced collection");
    auto const items = player.GetItemCount(Stomach);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    Require(player.GetQuestObjectiveData(Feast, Collected) == before, "Opening corpse loot must not progress the quest");
    auto* loot = player.GetPersonalLoot(enemy.GetGUID());
    if (!loot || loot->isLooted())
        loot = &enemy.loot;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, loot->personal ? OWNER_PERMISSION : ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Stomach; });
    bool const available = slot != response.Items.end();
    if (available)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
        if (fullBag)
        {
            FillCoinBags(player);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(Stomach) == items && player.GetQuestObjectiveData(Feast, Collected) == before,
                "A failed bag insertion must leave both the item and its objective unclaimed");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    player.RemoveLoot(enemy.GetGUID());
    Require(player.GetItemCount(Stomach) == items + available, "The generated stomach must store in a real bag exactly once");
    Require(player.GetQuestObjectiveData(Feast, Collected) == before + (available && needsCredit),
        "Progress must record a successfully stored stomach just once");
    return available;
}

void CheckFeastFaction(Map& map, Creature& giver, std::array<Creature*, 2> const& goren, uint8 race, bool baseline)
{
    LootPlayer traveler(KeepSession(map, "Cragplume visitor"), map, 3433900 + race, giver.GetPosition());
    PrepareVisitor(traveler, race);
    traveler.SetLevel(100);
    traveler.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    traveler.SetClientControl(&traveler, true);
    Accept(traveler, giver, Feast);
    Require(!traveler.IsActiveQuest(Feast), "Choluna offered A Goren's Feast before the flight");
    traveler.SetRewardedQuest(GiantCauldron);
    Require(traveler.canSeeOrDetect(&giver) && giver.hasQuest(Feast) && giver.hasInvolvedQuest(Feast), "Missing original Choluna relations");
    Accept(traveler, giver, Feast);
    Require(traveler.IsActiveQuest(Feast), "The original landing actor did not accept the quest");
    traveler.AddItem(Stomach, 1);
    Require(traveler.GetQuestObjectiveData(Feast, Collected) == 0, "A stomach without a looted corpse receipt advanced collection");
    traveler.DestroyItemCount(Stomach, 1, true);
    for (unsigned index = 0; index < (baseline ? 1u : 8u); ++index)
    {
        bool const pet = index % 2;
        bool gathered = false;
        for (unsigned attempt = 0; attempt < 36 && !gathered; ++attempt)
            gathered = TakeStomach(traveler, *goren[pet], pet, !baseline, !baseline && index == 0);
        Require(gathered, "Native world loot never yielded the stomach from the original goren");
        if (index < 7)
            Require(traveler.GetQuestStatus(Feast) == QUEST_STATUS_INCOMPLETE, "The quest completed with fewer than eight stomachs");
        if (!baseline && index == 0)
            OpenStomach(traveler);
    }
    Move(traveler, giver.GetPosition());
    Reward(traveler, giver, Feast);
    if (baseline)
    {
        Require(!traveler.GetQuestRewardStatus(Feast), "The counterfactual should still be stuck with a genuinely looted stomach");
        std::cout << "EXPECTED COUNTERFACTUAL original corpse item enters inventory with no 78289 credit for race " << unsigned(race) << '\n';
        return;
    }
    Require(traveler.GetQuestRewardStatus(Feast), "The ordinary Choluna turn-in did not reward eight successful stomach pickups");
    std::cout << "PASS 34339 race=" << unsigned(race) << " genuine goren corpses, player and pet, one receipt per stomach, separate container and Choluna reward\n";
}

void CheckFeast()
{
    LoadFeast();
    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    auto& giver = FeastActor(map, Choluna, CholunaSpawn);
    std::array goren{&FeastActor(map, 78255, 305735), &FeastActor(map, 78256, 305745)};
    bool const baseline = std::getenv("LEGION_GOREN_FEAST_BASELINE") != nullptr;
    CheckFeastFaction(map, giver, goren, RACE_HUMAN, baseline);
    CheckFeastFaction(map, giver, goren, RACE_ORC, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFeast, false); }
