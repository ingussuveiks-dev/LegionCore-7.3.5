#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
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
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=207177");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30535,30254,30255,30256)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30535,30254,30255,30256)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(59833,59985)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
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
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRanch);
}
