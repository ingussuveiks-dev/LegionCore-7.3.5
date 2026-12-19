#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "MiscPackets.h"

void AddSC_SmartScripts();
void AddSC_vashjir_rescue_balloon();

namespace
{
constexpr uint32 FlareItem = 56188;
constexpr uint32 FlareSpell = 77741;
constexpr uint32 FlareTarget = 41572;
constexpr uint32 SurfaceBalloon = 42627;

void LoadHonorInputs(char const* migration)
{
    char const* admission = std::getenv("LEGION_DESPERATE_ADMISSION_MIGRATION");
    Require(admission && *admission, "The rescue probe requires the deployed preparation conditions");
    LoadRescueQuests(admission, nullptr, "(41572,42627)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(75804,75805)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(203403,203410)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(5984,5985)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=2 AND entryorguid IN(5984,5985)) OR (source_type=0 AND entryorguid=41572)");
    if (migration && *migration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text AS original "
            "WHERE original.CreatureID IN(40645,40921)");
        for (char const* table : {"areatrigger_scripts", "creature_template", "creature", "creature_text"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The balloon probe only writes to connection-local fixture tables");
        }
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    if (migration && *migration)
    {
        sObjectMgr->LoadCreatureTemplates();
        sObjectMgr->LoadCreatures();
        sCreatureTextMgr->LoadCreatureTexts();
        Require(sCreatureTextMgr->TextExist(40645, 0) && sCreatureTextMgr->TextExist(40921, 0), "Both native surface speeches must load");
    }
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sObjectMgr->LoadGameobjects();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto const* spell = sSpellMgr->GetSpellInfo(FlareSpell);
    Require(spell && spell->Effects[EFFECT_0]->ImplicitTargetConditions, "The native flare target condition did not load");

    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(203403) && loaded.count(203410), "The original flare chest loot tables did not load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration && *migration)
        AddSC_vashjir_rescue_balloon();
    sScriptMgr->SwapScriptContext(true);
}

void Trigger(Player& player, uint32 id)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = id;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

void LootFlare(LootPlayer& player, Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "A native Survival Kit Remnants chest is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(chest && chest->isSpawned() && chest->GetGOInfo()->GetLockId() == 1691, "A native flare chest or lock is missing");
    for (uint32 elapsed = 0; chest->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        chest->Update(1000);
    Move(player, chest->GetPosition());
    Require(chest->getLootState() == GO_READY && player.CastSpell(chest, 3365, false) == SPELL_CAST_OK,
        "The original flare chest did not admit its native open cast");
    Advance(player, 9000);
    auto loot = chest->IsPersonal() ? player.GetPersonalLoot(chest->GetGUID()) : &chest->loot;
    Require(loot && player.GetLootGUID() == chest->GetGUID(), "The original flare chest did not open a loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const match = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& reward) { return reward.Loot.ItemID == FlareItem; });
    Require(match != response.Items.end(), "The native quest chest did not roll its flare");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), match->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(chest->GetGUID());
    Require(player.GetItemCount(FlareItem) == 1, "The genuine flare did not enter the player's carried inventory");
}

void FireFlare(LootPlayer& player)
{
    Item* flare = player.GetItemByEntry(FlareItem);
    Require(flare && flare->IsInWorld(), "The player must use the actual looted flare");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = flare->GetGUID();
    use.bagIndex = flare->GetBagSlot();
    use.slot = flare->GetSlot();
    use.Cast.SpellID = FlareSpell;
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 15000);
}

void CheckHonorAndPrivilege()
{
    char const* migration = std::getenv("LEGION_VASHJIR_HONOR_MIGRATION");
    bool const fixed = migration && *migration;
    LoadHonorInputs(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const& route = horde ? Horde : Alliance;
    uint32 const quest = route.HonorAndPrivilege, trigger = horde ? 5984 : 5985, otherTrigger = horde ? 5985 : 5984;
    uint32 const welcome = horde ? 25973 : 25911;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = Actor(map, route.Officer, route.OfficerSpawn);
    Creature& engineer = Actor(map, route.Engineer, route.EngineerSpawn);
    Creature& scout = Actor(map, route.Scout, route.ScoutSpawn);
    Creature& target = Actor(map, FlareTarget, horde ? 201928 : 201929);
    LootPlayer player(KeepSession(map, "Vashj'ir surface rescue"), map, 6601996, engineer.GetPosition());
    LootPlayer observer(KeepSession(map, "Vashj'ir rescue observer"), map, 6601997, engineer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    PrepareVisitor(observer, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    observer.SetLevel(82);
    for (uint32 prep : route.Preparations)
        player.SetRewardedQuest(prep);
    Accept(player, engineer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The completed preparation rewards did not admit the rescue quest");

    auto const* nativeTrigger = sAreaTriggerStore.LookupEntry(trigger);
    Require(nativeTrigger, "The matching faction client trigger is missing");
    auto const* wrongTrigger = sAreaTriggerStore.LookupEntry(otherTrigger);
    Require(wrongTrigger, "The other faction client trigger is missing");
    Move(player, {wrongTrigger->Pos.X, wrongTrigger->Pos.Y, wrongTrigger->Pos.Z});
    Trigger(player, otherTrigger);
    Require(!player.GetQuestObjectiveData(quest, route.Scout), "The other faction's surface buoy gave attendance credit");
    Move(player, {nativeTrigger->Pos.X, nativeTrigger->Pos.Y, nativeTrigger->Pos.Z});
    Require(player.IsInAreaTriggerRadius(nativeTrigger), "The player did not reach the native surface trigger volume");
    Trigger(player, trigger);
    int32 arrival = player.GetQuestObjectiveData(quest, route.Scout);
    std::cout << "POINT reached faction trigger " << trigger << " arrival=" << arrival
        << " flare-target=" << target.GetDisplayId() << " target distance=" << player.GetExactDist(&target) << '\n';
    Require(arrival == 1 && !player.GetQuestObjectiveData(quest, FlareTarget), "The native arrival and flare milestones collapsed or arrival did not work");
    Trigger(player, trigger);
    Require(player.GetQuestObjectiveData(quest, route.Scout) == 1, "A second surface entry counted twice");

    auto* balloon = Owned(player, SurfaceBalloon);
    if (!fixed)
    {
        Require(!balloon && !sCreatureTextMgr->TextExist(route.Scout, 0), "The missing surface presentation did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL original world processes both objectives without the personal balloon or arrival dialogue\n";
    }
    else
    {
        Require(balloon && balloon->IsAlive() && balloon->GetDisplayId() == 32786 && balloon->HasAura(77706) &&
            player.GetSummonList(SurfaceBalloon)->size() == 1 && player.canSeeOrDetect(balloon) && !observer.canSeeOrDetect(balloon) &&
            balloon->GetExactDist(&scout) < 4.f && target.GetDisplayId() == 11686, "The original visible balloon or the separate flare target was not published correctly");
        LiquidData water;
        map.getLiquidStatus(balloon->GetPositionX(), balloon->GetPositionY(), balloon->GetPositionZ(), MAP_ALL_LIQUIDS, &water);
        Require((water.type_flags & MAP_ALL_LIQUIDS) && std::abs(water.level - balloon->GetPositionZ()) < 2.f,
            "The personal balloon is not at the native waterline");
        ObjectGuid const first = balloon->GetGUID();
        Move(observer, player.GetPosition());
        Trigger(observer, trigger);
        Require(!Owned(observer, SurfaceBalloon) && !observer.canSeeOrDetect(balloon), "A nearby player without the quest saw the balloon");

        Move(player, engineer.GetPosition());
        for (uint32 elapsed = 0; elapsed < 3000 && map.GetCreature(first); elapsed += 100)
        {
            map.GetCreature(first)->Update(100);
            map.RemoveAllObjectsInRemoveList();
        }
        Require(!map.GetCreature(first), "Leaving the surface retained the first personal balloon");
        Move(player, {nativeTrigger->Pos.X, nativeTrigger->Pos.Y, nativeTrigger->Pos.Z});
        Trigger(player, trigger);
        balloon = Owned(player, SurfaceBalloon);
        Require(balloon && balloon->GetGUID() != first && player.GetQuestObjectiveData(quest, route.Scout) == 1,
            "Returning to the surface did not restore the balloon without repeating arrival credit");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Advance(player, 200);
        Require(!player.IsActiveQuest(quest) && !Owned(player, SurfaceBalloon), "Abandoning left the prior attempt's balloon in the world");
        Move(player, engineer.GetPosition());
        Accept(player, engineer, quest);
        Move(player, {nativeTrigger->Pos.X, nativeTrigger->Pos.Y, nativeTrigger->Pos.Z});
        Trigger(player, trigger);
        Require(Owned(player, SurfaceBalloon) && player.GetQuestObjectiveData(quest, route.Scout) == 1 &&
            !player.GetQuestObjectiveData(quest, FlareTarget), "The fresh attempt did not restart from its own genuine arrival");
    }

    LootFlare(player, map, horde ? 203410 : 203403, horde ? 75804 : 75805);
    Require(!player.GetQuestObjectiveData(quest, FlareTarget) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
        "Looting alone completed the flare objective");
    std::cout << "POINT chest-to-target distance=" << player.GetExactDist(&target) << " line=" << player.IsWithinLOSInMap(&target)
        << " spell range=" << sSpellMgr->GetSpellInfo(FlareSpell)->GetMaxRange(false, &player) << '\n';
    FireFlare(player);
    auto const fired = player.GetQuestObjectiveData(quest, FlareTarget);
    std::cout << "POINT actual inventory flare after native cast=" << fired << " carried=" << player.GetItemCount(FlareItem) << '\n';
    Require(fired == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The genuine flare failed to complete its distinct objective");

    Move(player, scout.GetPosition());
    Reward(player, scout, quest);
    Require(player.GetQuestRewardStatus(quest), "The original surface actor did not reward the completed rescue");
    if (fixed)
    {
        Advance(player, 200);
        Require(!Owned(player, SurfaceBalloon), "The actual rescue reward did not clear the personal balloon");
    }
    Accept(player, scout, welcome);
    Require(player.IsActiveQuest(welcome), "The real surface actor did not offer Welcome News");
    Move(player, officer.GetPosition());
    Reward(player, officer, welcome);
    Require(player.GetQuestRewardStatus(welcome), "The original cave officer did not accept the report");
    player.GetSession()->SetPlayer(nullptr);
    observer.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS native rescue arrival, flare loot and use, surface reward, and cave Welcome News handoff\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHonorAndPrivilege, false); }
