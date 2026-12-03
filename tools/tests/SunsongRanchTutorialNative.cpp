#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObject.h"
#include "SunsongRanchTutorial.h"
#include <thread>

void AddSC_valley_of_the_four_winds();

namespace
{
using namespace SunsongRanch;

void LoadRanch()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valley_of_the_four_winds();
    sScriptMgr->SwapScriptContext(true);
    for (auto const& binding : {std::pair{Till, "spell_sunsong_ranch_till_and_plant"},
        std::pair{Plant, "spell_sunsong_ranch_till_and_plant"}, std::pair{SunsongRanch::Water, "spell_sunsong_ranch_water"},
        std::pair{Harvest, "spell_sunsong_ranch_harvest"}})
    {
        auto const scripts = sScriptDataStore->GetSpellScriptsBounds(binding.first);
        Require(std::count_if(scripts.first, scripts.second, [&](auto const& row)
        {
            return row.second.first == sObjectMgr->GetScriptId(binding.second) && row.second.second;
        }) == 1, "A Sunsong spell hook failed native validation");
    }

    LoadBarrensQuests(
#include "NativeSunsongRanch.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(207177,366230)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30535,30254,30255,30256,30257,31945)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30535,30254,30255,30256,30257,31945)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(59833,59985)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    auto& table = LootTemplates_Spell.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry=115063";
    auto const loaded = (LootTemplates_Spell.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded == 1, "Native spell loot is missing the tutorial cabbage");

    auto& soilTable = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const originalSoil = soilTable;
    soilTable += " WHERE Entry=210582";
    auto const soilRows = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    soilTable = originalSoil;
    Require(soilRows == 1, "The original Dark Soil loot is missing");
    sQuestDataStore->LoadGameObjectForQuests();
}

void ClickPlot(LootPlayer& player, ObjectGuid guid)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = guid;
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 2000);
}

void PrepareFarmer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(30535);
    Require(player.GetAreaId() == Area, "Fixture position is outside Sunsong Ranch");
}

void WaitForHarvestCooldown()
{
    auto const* info = sSpellMgr->GetSpellInfo(Harvest);
    uint32 const cooldown = std::max(info->GetRecoveryTime(), info->Cooldowns.StartRecoveryTime);
    Require(cooldown <= 10000, "Unexpected tutorial spell cooldown");
    std::this_thread::sleep_for(std::chrono::milliseconds(cooldown + 100));
    GameTime::UpdateGameTimers();
}

void WaitForSoil(GameObject& soil)
{
    for (uint8 tick = 0; tick < 30 && soil.getLootState() == GO_NOT_READY; ++tick)
        soil.Update(1000);
    Require(soil.getLootState() == GO_READY, "The native soil never became ready");
}

void CheckMarshLily(Map& map, LootPlayer& owner, LootPlayer& neighbor, Creature& yoon)
{
    auto* gina = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 58706, 366230));
    if (!gina)
    {
        auto const* placement = sObjectMgr->GetCreatureData(366230);
        Require(placement && placement->id == 58706 && placement->mapid == MapId, "The original Gina Mudclaw is missing");
        map.LoadGrid(placement->posX, placement->posY);
        gina = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 58706, 366230));
    }
    Require(gina && gina->hasInvolvedQuest(HalfhillMarket) && gina->hasQuest(31945), "Gina lost the original turn-in or next quest");

    Move(neighbor, yoon.GetPosition());
    Accept(neighbor, yoon, HalfhillMarket);
    Advance(neighbor, 2000);
    Require(!neighbor.GetGameObject(SummonMarshLily), "Dark Soil appeared before the previous quest was rewarded");

    auto* unrelated = owner.SummonGameObject(210565, yoon.GetPosition(), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 600);
    Require(unrelated, "Could not prepare an unrelated active summon slot");
    owner.m_ObjectSlot[0] = unrelated->GetGUID();
    Move(owner, yoon.GetPosition());
    Accept(owner, yoon, HalfhillMarket);
    Require(owner.GetQuestStatus(HalfhillMarket) == QUEST_STATUS_INCOMPLETE, "Yoon did not offer Halfhill Market after harvest");
    Advance(owner, 2000);
    auto* soil = owner.GetGameObject(SummonMarshLily);
    Require(soil && soil->GetEntry() == DarkSoil && soil->GetOwnerGUID() == owner.GetGUID() &&
        soil->GetExactDist(DarkSoilPosition) < 0.1f && !soil->CanTargetQuestObject(&neighbor), "Native spell did not summon private soil below the house");
    Require(owner.m_ObjectSlot[0] == unrelated->GetGUID() && unrelated->IsInWorld() &&
        soil->CanCollideWith(&owner) && !soil->CanCollideWith(&neighbor), "Private soil displaced or obstructed another object or player");
    float const ground = map.GetHeight(soil->GetPositionX(), soil->GetPositionY(), 171.0f);
    Require(std::abs(soil->GetPositionZ() - ground) < 0.1f, "Dark Soil is above the walkable terrain below the house");
    auto const soilGuid = soil->GetGUID();
    Require(owner.CastSpell(&owner, SummonMarshLily, true) == SPELL_CAST_OK, "Native repeat summon cast failed");
    Advance(owner, 2000);
    Require(owner.GetGameObject(SummonMarshLily)->GetGUID() == soilGuid, "Repeated spell replaced an active soil object");

    uint32 constexpr open = 6247;
    Require(soil->GetGOInfo()->GetLockId() == 1635 &&
        sSpellMgr->GetSpellInfo(open)->GetEffect(EFFECT_0)->MiscValue == LOCKTYPE_QUICK_OPEN, "The original quick-open lock changed");
    WaitForSoil(*soil);
    Move(neighbor, soil->GetPosition());
    neighbor.CastSpell(soil, open, false);
    Advance(neighbor, 2000);
    Require(neighbor.GetLootGUID() != soilGuid && !neighbor.GetItemCount(MarshLily), "An unaccepted neighbor opened private soil");
    owner.CastSpell(soil, open, false);
    Advance(owner, 2000);
    Require(owner.GetLootGUID() != soilGuid, "Farmer Yoon's position is too far away to open the soil");

    auto takeFlower = [&](GameObject& patch)
    {
        Move(owner, patch.GetPosition());
        Require(owner.CastSpell(&patch, open, false) == SPELL_CAST_OK, "Native quick-open spell did not start");
        Advance(owner, 4000);
        WorldPackets::Loot::LootResponse response;
        patch.loot.BuildLootResponse(response, &owner, ALL_PERMISSION);
        Require(owner.GetLootGUID() == patch.GetGUID() && response.Items.size() == 1 &&
            response.Items.front().Loot.ItemID == MarshLily, "The opened soil contained no native quest flower");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({patch.loot.GetGUID(), response.Items.front().LootListID});
        owner.GetSession()->HandleAutostoreLootItemOpcode(take);
        owner.GetSession()->HandleAutostoreLootItemOpcode(take);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = patch.GetGUID();
        owner.GetSession()->HandleLootRelease(close);
        Require(owner.GetItemCount(MarshLily) == 1 && owner.GetQuestStatus(HalfhillMarket) == QUEST_STATUS_COMPLETE,
            "Native inventory did not accept exactly one flower");
    };
    takeFlower(*soil);

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = owner.FindQuestSlot(HalfhillMarket);
    owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!owner.GetItemCount(MarshLily), "Abandoning Halfhill Market retained the quest flower");
    Advance(owner, 1000);
    Move(owner, yoon.GetPosition());
    Accept(owner, yoon, HalfhillMarket);
    Advance(owner, 2000);
    soil = owner.GetGameObject(SummonMarshLily);
    Require(soil && soil->GetGUID() != soilGuid, "Re-acceptance did not publish new soil for the new attempt");
    WaitForSoil(*soil);
    takeFlower(*soil);

    Move(owner, gina->GetPosition());
    Reward(owner, *gina, HalfhillMarket);
    Require(owner.GetQuestRewardStatus(HalfhillMarket) && !owner.GetItemCount(MarshLily) &&
        owner.CanTakeQuest(sQuestDataStore->GetQuestTemplate(31945), false), "Gina did not receive the flower or unlock Gina's Vote");
    owner.RemoveGameObject(unrelated, true);
    owner.m_ObjectSlot[0].Clear();
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS private native Dark Soil, ordinary quick-open and inventory, abandonment, Gina Mudclaw handoff\n";
}

void CheckRanch()
{
    LoadRanch();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 250000);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetCreatureData(207177);
    Require(placement && placement->id == 58646 && placement->mapid == MapId, "The original Farmer Yoon is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* yoon = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 58646, 207177));
    Require(yoon, "The original Farmer Yoon did not load");
    LootPlayer owner(KeepSession(map, "Sunsong owner"), map, 541, Plots[0]);
    LootPlayer neighbor(KeepSession(map, "Sunsong neighbor"), map, 542, Plots[0]);
    PrepareFarmer(owner, RACE_HUMAN);
    PrepareFarmer(neighbor, RACE_ORC);

    Advance(owner, 2000);
    Require(!Owned(owner, Crops[Untilled].Entry), "Ranch appeared without accepted tutorial");
    for (auto* farmer : {&owner, &neighbor})
    {
        Move(*farmer, yoon->GetPosition());
        Accept(*farmer, *yoon, Tilling);
        Require(farmer->GetQuestStatus(Tilling) == QUEST_STATUS_INCOMPLETE && farmer->GetItemByEntry(Seeds),
            "Farmer Yoon did not issue the seed item on acceptance");
        Move(*farmer, Plots[0]);
        Advance(*farmer, 2000);
    }

    auto* first = Owned(owner, Crops[Untilled].Entry);
    Require(first && Owned(neighbor, Crops[Untilled].Entry) && !first->CanTargetQuestObject(&neighbor), "Ranch plots are not personal");
    ObjectGuid used = first->GetGUID();
    ClickPlot(neighbor, used);
    Require(!neighbor.GetQuestObjectiveData(Tilling, Crops[Untilled].Entry), "Neighbor tilled another player's plot");
    ObjectGuid const abandoned = Owned(neighbor, Crops[Untilled].Entry)->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = neighbor.FindQuestSlot(Tilling);
    neighbor.GetSession()->HandleQuestLogRemoveQuest(abandon);
    ClickPlot(neighbor, abandoned);
    Move(neighbor, yoon->GetPosition());
    Accept(neighbor, *yoon, Tilling);
    Move(neighbor, Plots[0]);
    Advance(neighbor, 2000);
    auto* restarted = Owned(neighbor, Crops[Untilled].Entry);
    Require(restarted && restarted->GetGUID() != abandoned && !neighbor.GetQuestObjectiveData(Tilling, Crops[Untilled].Entry),
        "A discarded tutorial attempt survived re-acceptance");
    ClickPlot(owner, used);
    ClickPlot(owner, used);
    Require(owner.GetQuestObjectiveData(Tilling, Crops[Untilled].Entry) == 1, "A soil click did not till exactly one plot");

    for (int32 count = 1; count <= 2; ++count)
    {
        auto* tilled = Owned(owner, Crops[Tilled].Entry);
        Require(tilled, "The tilling cast did not produce tilled soil");
        Move(owner, tilled->GetPosition());
        Require(owner.CastSpell(tilled, Plant, false, owner.GetItemByEntry(Seeds)) == SPELL_CAST_OK, "The issued seeds could not be planted");
        Advance(owner, 2000);
        Require(owner.GetQuestObjectiveData(Tilling, Crops[Tilled].Entry) == count, "Planting did not affect exactly one tilled plot");
        if (count == 1)
        {
            auto* next = Owned(owner, Crops[Untilled].Entry);
            Require(next, "The second untilled plot is missing");
            Move(owner, next->GetPosition());
            ClickPlot(owner, next->GetGUID());
        }
    }
    Require(owner.GetQuestStatus(Tilling) == QUEST_STATUS_COMPLETE, "The two real casts of each action did not complete tilling");
    Move(owner, yoon->GetPosition());
    Reward(owner, *yoon, Tilling);
    Accept(owner, *yoon, Tending);
    Require(owner.GetQuestRewardStatus(Tilling) && owner.GetItemByEntry(WateringCan), "Yoon did not accept tilling and issue the watering can");

    for (int32 last = 0; last < 2;)
    {
        Move(owner, Plots[0]);
        Advance(owner, 2000);
        auto* parched = Owned(owner, Crops[Parched].Entry);
        Require(parched, "The accepted tending quest lost an unwatered cabbage");
        Position approach = parched->GetPosition();
        approach.m_positionX -= 2.0f;
        approach.SetOrientation(0.0f);
        Move(owner, approach);
        SpellCastResult const cast = owner.CastSpell(&owner, SunsongRanch::Water, false, owner.GetItemByEntry(WateringCan));
        if (cast != SPELL_CAST_OK)
            throw std::runtime_error("The issued can cast failed, result " + std::to_string(cast));
        Advance(owner, 2000);
        int32 const watered = owner.GetQuestObjectiveData(Tending, Crops[Parched].Entry);
        Require(watered > last && watered <= 2, "The real watering cone did not water a nearby crop");
        last = watered;
    }
    Require(owner.GetQuestStatus(Tending) == QUEST_STATUS_COMPLETE, "The real watered crops did not complete tending");
    Move(owner, yoon->GetPosition());
    Reward(owner, *yoon, Tending);
    Accept(owner, *yoon, Harvesting);
    Require(owner.GetQuestRewardStatus(Tending) && owner.GetQuestStatus(Harvesting) == QUEST_STATUS_INCOMPLETE,
        "Yoon did not accept tending and offer harvest");

    for (uint32 count = 1; count <= 2; ++count)
    {
        Move(owner, Plots[0]);
        Advance(owner, 2000);
        auto* ripe = Owned(owner, Crops[Ripe].Entry);
        Require(ripe, "The accepted harvest quest lost a ripe cabbage");
        Move(owner, ripe->GetPosition());
        ObjectGuid const harvest = ripe->GetGUID();
        ClickPlot(neighbor, harvest);
        if (count == 1)
        {
            std::vector<uint8> fillers;
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
                if (!owner.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    ItemPosCountVec destination = {{uint16((INVENTORY_SLOT_BAG_0 << 8) | slot), 1}};
                    Require(owner.StoreNewItem(destination, 2589, true), "Could not fill a test bag slot");
                    fillers.push_back(slot);
                }
            ClickPlot(owner, harvest);
            Require(!owner.GetItemCount(Cabbage) && Owned(owner, Crops[Ripe].Entry) == ripe,
                "A full bag consumed the ripe cabbage");
            for (uint8 slot : fillers)
                owner.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            WaitForHarvestCooldown();
        }
        ClickPlot(owner, harvest);
        ClickPlot(owner, harvest);
        Require(owner.GetItemCount(Cabbage) == count && !neighbor.GetItemCount(Cabbage), "Harvest did not store exactly one personal cabbage");
        if (count < 2)
            WaitForHarvestCooldown();
    }
    Require(owner.GetQuestStatus(Harvesting) == QUEST_STATUS_COMPLETE, "Two actual cabbages did not complete harvesting");
    Move(owner, yoon->GetPosition());
    Reward(owner, *yoon, Harvesting);
    Require(owner.GetQuestRewardStatus(Harvesting) && !owner.GetItemCount(Cabbage), "Yoon did not receive and consume the two cabbages");
    std::cout << "PASS Sunsong Ranch native spellclick, seed item, watering cone, two personal plots, native loot and Farmer Yoon turn-ins\n";
    CheckMarshLily(map, owner, neighbor, *yoon);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRanch);
}
