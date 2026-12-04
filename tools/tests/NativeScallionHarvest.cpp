#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObject.h"
#include "ScriptsData.h"
#include "SpellPackets.h"
#include "SunsongRanchTutorial.h"
#include <thread>

void AddSC_valley_of_the_four_winds();
namespace GameTime { extern time_t GameTime; }
struct ScallionResetTag { using Type = time_t World::*; friend Type Access(ScallionResetTag); };
struct ScallionSaveTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(ScallionSaveTag); };
struct ScallionLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(ScallionLoadTag); };
template struct FixtureAccess<ScallionResetTag, &World::m_NextDailyQuestReset>;
template struct FixtureAccess<ScallionSaveTag, &Player::_SaveQuestStatus>;
template struct FixtureAccess<ScallionLoadTag, &Player::_LoadQuestStatusObjectives>;

namespace
{
using namespace SunsongRanch;
constexpr uint32 Gina = 58706, Merchant = 58718;
constexpr uint64 GinaSpawn = 366230, MerchantSpawn = 366228;

void LoadScallions()
{
    LoadBarrensQuests(
#include "NativeScallionHarvest.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(207177,366228,366230)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31671,31945)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(31671,31945)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor AS SELECT * FROM legion_world.npc_vendor WHERE entry=58718 AND item IN(80591,84783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(58562,63165)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(111003,111108,123375,123388,123389)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valley_of_the_four_winds();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!sConfigMgr->GetBoolDefault("NativeScallionHarvest.Baseline", false))
    {
        auto& table = LootTemplates_Spell.*Access(LootTableNameTag{});
        auto const original = table;
        table += " WHERE Entry=123375";
        auto const rows = (LootTemplates_Spell.*Access(LoadLootTableTag{}))();
        table = original;
        Require(rows == 1, "The ordinary 123375 harvest loot did not load");
    }

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "An original Halfhill actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "An original Halfhill actor did not load");
    return actor;
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void BuyFromGreenfield(LootPlayer& player, Creature const& merchant, uint32 seeds)
{
    WalkTo(player, merchant.GetPosition());
    player.SetMoney(100 * GOLD);
    auto const inventory = merchant.GetVendorItems();
    Require(inventory, "Merchant Greenfield did not retain the native vendor list");
    for (uint32 slot = 0; slot < inventory->GetItemCount(); ++slot)
        if (auto item = inventory->GetItem(slot); item && item->item == int32(seeds))
        {
            player.BuyItemFromVendorSlot(merchant.GetGUID(), slot, seeds, 1, NULL_BAG, NULL_SLOT);
            break;
        }
    Require(player.GetItemCount(seeds, false) == 1, "The original vendor sale did not place the seeds in the player's bag");
}

void Click(LootPlayer& player, Creature const& target, uint32 spell)
{
    player.RemoveSpellCooldown(spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = target.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, sSpellMgr->GetSpellInfo(spell)->CalcCastTime(&player) + 600);
}

void PlantAndWater(LootPlayer& player, uint32 item, uint32 plantingSpell)
{
    auto bed = Owned(player, ScallionCrops[ScallionSoil].Entry);
    Require(bed, "Gina's accepted quest did not publish its untilled soil");
    WalkTo(player, bed->GetPosition());
    Click(player, *bed, TillScallionBed);
    bed = Owned(player, ScallionCrops[ScallionTilled].Entry);
    Require(bed, "Clicking the native soil did not till the bed");
    auto seeds = player.GetItemByEntry(item);
    Require(seeds, "Missing the authentic seed item");
    int32 const charges = std::abs(seeds->GetSpellCharges(0));
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(plantingSpell));
    Require(player.CastSpell(bed, plantingSpell, false, seeds) == SPELL_CAST_OK, "The authentic seed item did not cast on the tilled bed");
    Advance(player, 2000);
    auto parched = Owned(player, ScallionCrops[ScallionParched].Entry);
    Require(parched && player.GetQuestObjectiveData(GinasVote, ScallionPlanted) == 1, "Planting did not produce the native parched crop and credit");
    if (item == ScallionSeeds)
        Require(!player.GetItemCount(item, false), "Planting a seed did not consume it");
    else
        Require(player.GetItemByEntry(item) && std::abs(player.GetItemByEntry(item)->GetSpellCharges(0)) == charges - 1,
            "The seed bag did not consume one native charge");
    Require(!Owned(player, ScallionCrops[ScallionRipe].Entry), "Planting advanced a crop directly to ripe");

    Position source = parched->GetPosition();
    source.m_positionX -= 2.0f;
    source.SetOrientation(0.0f);
    WalkTo(player, source);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SunsongRanch::Water));
    auto can = player.GetItemByEntry(WateringCan);
    Require(can, "The native watering can is missing from inventory");
    auto const watering = player.CastSpell(&player, SunsongRanch::Water, false, can);
    if (watering != SPELL_CAST_OK)
        throw std::runtime_error("The native watering can returned " + std::to_string(watering));
    Advance(player, 2000);
    Require(Owned(player, ScallionCrops[ScallionGrowing].Entry) && !Owned(player, ScallionCrops[ScallionRipe].Entry),
        "Watering should leave a growing bed until the next reset");
}

void ReloadBed(Player& player, uint32 expected)
{
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(ScallionSaveTag{}))(save);
    CharacterDatabase.CommitTransaction(save);
    auto stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    stmt->setUInt32(0, player.GetSession()->GetAccountId());
    stmt->setUInt64(1, player.GetGUIDLow());
    auto callback = CharacterDatabase.AsyncQuery(stmt);
    callback.WithPreparedCallback([&](PreparedQueryResult result)
    {
        Require(bool(result), "The growing bed's saved objective record is missing");
        player.getQuestStatus(GinasVote)->SavedScriptData = 0;
        (player.*Access(ScallionLoadTag{}))(result);
        Require(player.getQuestStatus(GinasVote)->SavedScriptData == expected, "Reloading lost the original reset time");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the bed's original reset time");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void CheckScallions()
{
    LoadScallions();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeScallionHarvest.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto gina = FindActor(map, Gina, GinaSpawn);
    auto merchant = FindActor(map, Merchant, MerchantSpawn);
    LootPlayer grower(KeepSession(map, "Gina's Scallion grower"), map, 721, gina->GetPosition());
    LootPlayer neighbor(KeepSession(map, "Gina's Scallion neighbor"), map, 722, gina->GetPosition());
    for (auto player : {&grower, &neighbor})
    {
        PrepareVisitor(*player, player == &grower ? RACE_HUMAN : RACE_ORC);
        player->SetLevel(89);
        player->SetPhaseId({6800}, false);
        WalkTo(*player, gina->GetPosition());
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(HalfhillMarket);
        Accept(*player, *gina, GinasVote);
        Require(player->GetQuestStatus(GinasVote) == QUEST_STATUS_INCOMPLETE, "The original Gina did not offer her vote quest");
        WalkTo(*player, Plots[0]);
        Advance(*player, 2000);
    }
    if (baseline)
    {
        Require(!Owned(grower, ScallionCrops[ScallionSoil].Entry), "The original server unexpectedly published a working Scallion bed");
        std::cout << "EXPECTED COUNTERFACTUAL: Gina's original offer had no usable farm bed\n";
        return;
    }

    time_t const originalTime = GameTime::GetGameTime();
    time_t const reset = (originalTime / MINUTE + 60) * MINUTE;
    sWorld->*Access(ScallionResetTag{}) = reset;
    BuyFromGreenfield(grower, *merchant, ScallionSeeds);
    BuyFromGreenfield(neighbor, *merchant, ScallionSeedBag);
    for (auto player : {&grower, &neighbor})
    {
        player->AddItem(WateringCan, 1); // The earlier tending quest normally leaves this tool in the bag.
        WalkTo(*player, Plots[0]);
        Advance(*player, 1000);
    }
    auto ownBed = Owned(grower, ScallionCrops[ScallionSoil].Entry);
    auto otherBed = Owned(neighbor, ScallionCrops[ScallionSoil].Entry);
    Require(ownBed && otherBed && !ownBed->CanTargetQuestObject(&neighbor), "Both players need independently owned beds");
    Click(neighbor, *ownBed, TillScallionBed);
    Require(!Owned(neighbor, ScallionCrops[ScallionTilled].Entry), "A foreign soil click tilled the neighbor's plot");

    Click(neighbor, *otherBed, TillScallionBed);
    otherBed = Owned(neighbor, ScallionCrops[ScallionTilled].Entry);
    Require(otherBed, "The neighbor could not till their own bed");
    auto const previousBed = otherBed->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = neighbor.FindQuestSlot(GinasVote);
    neighbor.GetSession()->HandleQuestLogRemoveQuest(abandon);
    WalkTo(neighbor, gina->GetPosition());
    Accept(neighbor, *gina, GinasVote);
    WalkTo(neighbor, Plots[0]);
    Advance(neighbor, 1500);
    Require(Owned(neighbor, ScallionCrops[ScallionSoil].Entry) && !map.GetCreature(previousBed) &&
        Owned(grower, ScallionCrops[ScallionSoil].Entry) == ownBed, "Abandoning left the previous tilled bed or changed another grower's plot");

    PlantAndWater(grower, ScallionSeeds, PlantScallions);
    PlantAndWater(neighbor, ScallionSeedBag, ThrowScallionSeeds);
    uint32 const expected = uint32(reset / MINUTE) + FirstGrowthMinute;
    Require(grower.getQuestStatus(GinasVote)->SavedScriptData == expected, "Watering did not remember the actual configured daily reset");
    ReloadBed(grower, expected);

    GameTime::GameTime = reset - 1;
    Advance(grower, 1500);
    Require(!Owned(grower, ScallionCrops[ScallionRipe].Entry), "The crop ripened before the daily reset");
    GameTime::GameTime = reset;
    Advance(grower, 1500);
    Advance(neighbor, 1500);
    auto ripe = Owned(grower, ScallionCrops[ScallionRipe].Entry);
    auto neighborRipe = Owned(neighbor, ScallionCrops[ScallionRipe].Entry);
    Require(ripe && neighborRipe, "The configured daily reset did not publish ripe Scallions");

    WalkTo(grower, ripe->GetPosition());
    std::vector<uint8> fillers;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!grower.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec destination = {{uint16((INVENTORY_SLOT_BAG_0 << 8) | slot), 1}};
            Require(grower.StoreNewItem(destination, 2589, true), "Could not fill a test bag slot");
            fillers.push_back(slot);
        }
    Click(grower, *ripe, HarvestScallions);
    Require(!grower.GetItemCount(Scallions) && !grower.GetQuestObjectiveData(GinasVote, ScallionHarvested) &&
        Owned(grower, ScallionCrops[ScallionRipe].Entry) == ripe, "A full bag consumed or credited the crop");
    for (uint8 slot : fillers)
        grower.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);

    neighbor.AddItem(Scallions, ScallionHarvestAmount); // Previously purchased produce must not replace the real harvest.
    Require(neighbor.GetQuestStatus(GinasVote) == QUEST_STATUS_INCOMPLETE, "Purchased Scallions skipped the harvest objective");
    for (auto player : {&grower, &neighbor})
    {
        auto crop = Owned(*player, ScallionCrops[ScallionRipe].Entry);
        uint32 const gathered = player->GetItemCount(Scallions, false);
        WalkTo(*player, crop->GetPosition());
        Click(*player, *crop, HarvestScallions);
        Require(player->GetQuestStatus(GinasVote) == QUEST_STATUS_COMPLETE &&
            player->GetItemCount(Scallions, false) == gathered + ScallionHarvestAmount &&
            !Owned(*player, ScallionCrops[ScallionRipe].Entry), "Native spell loot and actual harvest did not complete the quest once");
        WalkTo(*player, gina->GetPosition());
        Reward(*player, *gina, GinasVote);
        Require(player->GetQuestRewardStatus(GinasVote) && player->GetItemCount(Scallions, false) == gathered,
            "Gina did not accept five Scallions through the original reward packet");
    }
    GameTime::GameTime = originalTime;
    std::cout << "PASS original seed sales, separate beds, single and bulk seed casts, watering, saved reset, bag retry and Gina's reward\n";
}
}

#ifndef SCALLION_HARVEST_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckScallions);
}
#endif
