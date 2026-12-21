#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"
#include "Spell.h"
#include "Vehicle.h"

void AddSC_kezan_hot_rod();

namespace
{
constexpr uint32 RobbingHoods = 14121, StolenLoot = 47530, Looter = 35234;
constexpr uint32 Key = 46856, KeySpell = 66393, HotRod = 34840;

class LooterPet : public LootPet
{
public:
    LooterPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

void LoadRobbingHoods()
{
    std::string const quests = "(14071,14116,14120,14121,14125,24502,24503,24567)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 "
        "AND (guid IN(189841,190273,240080,240081,240082) OR (id=35234 AND guid BETWEEN 190276 AND 190290))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    auto const shadow = WorldDatabase.Query("SHOW CREATE TABLE creature_template");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Hot Rod rewiring requires a private creature template table");
    // Apply the creature-template row from the released Hot Rod migration to the older fixture.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_kezan_hot_rod' "
        "WHERE entry=34840 AND VehicleId=448 AND AIName='SmartAI' AND ScriptName IN('','npc_kezan_hot_rod')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=201603 LIMIT 1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=201603");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14121)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(34840,34874,34957,34958,34959,35234)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35234)");
    // Keep an ordinary native corpse-loot roll deterministic in this fixture.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=35234 AND Item=47530 AND QuestRequired=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(59087,91551) AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=67041");
    if (auto const* path = std::getenv("LEGION_KEZAN_ROBBING_HOODS_MIGRATION"))
    {
        auto const scripts = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
        Require(scripts && scripts->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The item transfer migration requires the isolated spell-script table");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        std::ifstream input(path);
        Require(bool(input), "The staged Stolen Loot binding must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                for (uint8 pass = 0; pass < 2; ++pass)
                    WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kezan_hot_rod();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{648, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{648, {}}});
}

void TickRoad(Map& map, LootPlayer& driver, Creature& rod)
{
    auto const guid = rod.GetGUID();
    for (uint32 elapsed = 0; elapsed < 250; elapsed += 50)
    {
        Tick(driver, 50);
        auto* current = map.GetCreature(guid);
        Require(current && current->IsAlive(), "The fixture lost the Hot Rod before processing a road contact");
        current->Update(50);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void AdvanceTransfer(LootPlayer& driver, Creature& corpse)
{
    Require(corpse.isDead(), "The native transfer is cast by the looter after its collision death");
    for (uint32 elapsed = 0; elapsed < 1500; elapsed += 50)
    {
        Tick(driver, 50);
        corpse.Update(50);
    }
}

void PositionRide(Map& map, Creature& vehicle, Creature const& looter, bool facingLooter, float distance)
{
    auto const p = looter.GetPosition();
    map.LoadGrid(p.GetPositionX(), p.GetPositionY());
    map.CreatureRelocation(&vehicle, p.GetPositionX()-distance, p.GetPositionY(), p.GetPositionZ(),
        facingLooter ? 0.0f : float(M_PI));
    map.MoveAllCreaturesInMoveList();
    Require(vehicle.InSamePhase(&looter) && vehicle.IsWithinLOSInMap(&looter),
        "The road encounter must use two real visible units in the same Kezan phase");
}

void PrepareQuestPlayer(LootPlayer& player, Creature& megs)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 completed : {14071, 14116, 14120})
        player.SetRewardedQuest(completed);
    VisitMulgore(player, megs);
    Require(player.InSamePhase(&megs) && player.HasAura(59087) && megs.hasQuest(RobbingHoods),
        "The native Kezan phase must show the correct Megs offer");
    Accept(player, megs, RobbingHoods);
    Require(player.GetQuestStatus(RobbingHoods) == QUEST_STATUS_INCOMPLETE, "Megs must offer the real quest after A Bazillion Macaroons");
}

Creature& MountHotRod(Map& map, LootPlayer& driver, Creature& firstLooter)
{
    VisitMulgore(driver, firstLooter);
    auto const p = firstLooter.GetPosition();
    map.PlayerRelocation(&driver, p.GetPositionX()-2.0f, p.GetPositionY(), p.GetPositionZ(), 0.0f);
    Require(driver.canSeeOrDetect(&firstLooter), "The current Kezan phase must show the actual Hired Looter");
    if (!driver.GetItemCount(Key))
        Require(driver.AddItem(Key, 1), "Could not represent the key kept after Rolling with my Homies");
    auto const* info = sSpellMgr->GetSpellInfo(KeySpell);
    auto keyReady = [&] { return !driver.HasSpellCooldown(KeySpell) && !driver.GetGlobalCooldownMgr().HasGlobalCooldown(info); };
    for (uint32 step = 0; step < 1000 && !keyReady(); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(keyReady(), "The retained key must finish its normal cooldown");
    Require(driver.CastSpell(&driver, KeySpell, false, driver.GetItemByEntry(Key)) == SPELL_CAST_OK, "The retained key must summon the Hot Rod");
    Tick(driver, 2500);
    auto* rod = driver.GetVehicleCreatureBase();
    Require(rod && rod->GetEntry() == HotRod && rod->GetVehicleKit()->GetPassenger(0) == &driver && driver.GetUnitBeingMoved() == rod,
        "The original key and native boarding must seat the actual owner in the Hot Rod");
    return *rod;
}

void CheckRobbingHoods()
{
    LoadRobbingHoods();
    Map map(648, 396, 0, DIFFICULTY_NONE);
    auto& megs = *Spawn(map, 34874, 189841);
    auto& first = *Spawn(map, Looter, 190273);

    LootPlayer driver(KeepSession(map, "Robbing Hoods driver"), map, 361410, megs.GetPosition());
    PrepareQuestPlayer(driver, megs);
    auto& rod = MountHotRod(map, driver, first);
    PositionRide(map, rod, first, true, 2.0f);
    Require(first.CastSpell(&driver, 67041, true) != SPELL_CAST_OK && !driver.GetItemCount(StolenLoot),
        "The item transfer must reject a seated target before an actual road hit");
    TickRoad(map, driver, rod);
    Require(first.IsAlive() && !driver.GetItemCount(StolenLoot), "An idle car cannot rob a looter");
    rod.AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    PositionRide(map, rod, first, true, 9.0f);
    TickRoad(map, driver, rod);
    Require(first.IsAlive() && !driver.GetItemCount(StolenLoot), "The full native cone is larger than actual contact");
    PositionRide(map, rod, first, false, 2.0f);
    TickRoad(map, driver, rod);
    Require(first.IsAlive() && !driver.GetItemCount(StolenLoot), "Contact behind the moving car cannot count");

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < driver.GetInventoryEndSlot(); ++slot)
    {
        if (driver.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            continue;
        ItemPosCountVec destinations;
        Require(driver.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destinations, 2589, 200) == EQUIP_ERR_OK &&
            driver.StoreNewItem(destinations, 2589, true), "The fixture must really fill each empty inventory slot");
    }
    ItemPosCountVec destinations;
    Require(driver.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, StolenLoot, 1) == EQUIP_ERR_INV_FULL,
        "The next stolen item must actually lack storage");
    PositionRide(map, rod, first, true, 2.0f);
    TickRoad(map, driver, rod);
    Require(first.IsAlive() && !driver.GetItemCount(StolenLoot), "Full bags must leave a live looter so the driver can retry");
    driver.DestroyItemCount(2589, driver.GetItemCount(2589), true);

    PositionRide(map, rod, first, true, 2.0f);
    TickRoad(map, driver, rod);
    AdvanceTransfer(driver, first);
    std::cout << "POINT first contact alive=" << first.IsAlive() << " items=" << driver.GetItemCount(StolenLoot) << std::endl;
    Require(!first.IsAlive() && driver.GetItemCount(StolenLoot) == 1 && !first.hasLootRecipient(),
        "Real contact must kill the placed looter and put exactly one stolen item in the driver's bags");
    TickRoad(map, driver, rod);
    Require(driver.GetItemCount(StolenLoot) == 1, "The same dead looter cannot be counted twice");
    auto const rodGuid = rod.GetGUID();
    driver.ExitVehicle();
    Tick(driver, 250);
    if (auto* stillPresent = map.GetCreature(rodGuid))
        TickRoad(map, driver, *stillPresent);
    VisitMulgore(driver, megs);
    Abandon(driver, RobbingHoods);
    Require(!driver.GetItemCount(StolenLoot) && driver.GetItemCount(Key) == 1,
        "Abandonment must remove the stolen item while keeping the key for all of Kezan");
    Accept(driver, megs, RobbingHoods);
    Require(driver.GetQuestStatus(RobbingHoods) == QUEST_STATUS_INCOMPLETE, "Megs must allow a fresh attempt");

    auto& interrupted = *Spawn(map, Looter, 190290);
    auto& interruptedRide = MountHotRod(map, driver, interrupted);
    PositionRide(map, interruptedRide, interrupted, true, 2.0f);
    interruptedRide.AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    TickRoad(map, driver, interruptedRide);
    Require(!interrupted.IsAlive() && !driver.GetItemCount(StolenLoot), "The native transfer must still be in flight");
    driver.ExitVehicle();
    VisitMulgore(driver, megs);
    Abandon(driver, RobbingHoods);
    Accept(driver, megs, RobbingHoods);
    VisitMulgore(driver, interrupted);
    Require(!driver.isInCombat(), "The driver must be out of combat before the old item transfer arrives");
    AdvanceTransfer(driver, interrupted);
    Require(!driver.GetItemCount(StolenLoot), "A shot earned under the abandoned log cannot advance a new acceptance");
    Require(!driver.isInCombat(), "The item delivery must leave the driver out of combat");

    LootPlayer bystander(KeepSession(map, "Ordinary looter"), map, 361411, megs.GetPosition());
    PrepareQuestPlayer(bystander, megs);
    auto& tapped = *Spawn(map, Looter, 190276);
    VisitMulgore(bystander, tapped);
    bystander.DealDamage(&tapped, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(tapped.hasLootRecipient() && tapped.isTappedBy(&bystander), "The other player must really own the combat tap");
    auto& retry = MountHotRod(map, driver, tapped);
    PositionRide(map, retry, tapped, true, 2.0f);
    retry.AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    TickRoad(map, driver, retry);
    Require(tapped.IsAlive() && !driver.GetItemCount(StolenLoot) && !bystander.GetItemCount(StolenLoot),
        "A road hit cannot take another player's ordinary combat target");
    LooterPet pet(bystander, map);
    auto const damage = uint32(std::ceil(double(tapped.GetHealth(&pet)) * std::max(1.0f, tapped.GetHealthMultiplierForTarget(&pet)))) + 1;
    pet.DealDamage(&tapped, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!tapped.IsAlive() && tapped.GetLootRecipient() == &bystander && std::any_of(tapped.loot.quest_items.begin(), tapped.loot.quest_items.end(),
        [](LootItem const& item) { return item.item.ItemID == StolenLoot; }),
        "A pet's killing blow must retain the owner's tap and the ordinary quest item on the corpse");

    for (uint32 id = 190277; id <= 190288; ++id)
    {
        auto& next = *Spawn(map, Looter, id);
        PositionRide(map, retry, next, true, 2.0f);
        retry.AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
        TickRoad(map, driver, retry);
        AdvanceTransfer(driver, next);
        Require(!next.IsAlive() && driver.GetItemCount(StolenLoot) == id - 190276,
            "Each new front contact must store one native quest item");
    }
    Require(driver.GetQuestStatus(RobbingHoods) == QUEST_STATUS_COMPLETE, "Twelve actual contacts must finish Robbing Hoods");
    auto& excess = *Spawn(map, Looter, 190289);
    PositionRide(map, retry, excess, true, 2.0f);
    retry.AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    TickRoad(map, driver, retry);
    Require(excess.IsAlive() && driver.GetItemCount(StolenLoot) == 12, "A complete log must leave further looters alone");

    driver.ExitVehicle();
    VisitMulgore(driver, megs);
    Reward(driver, megs, RobbingHoods);
    Require(driver.GetQuestRewardStatus(RobbingHoods) && !driver.GetItemCount(StolenLoot) && driver.GetItemCount(Key) == 1,
        "Megs must consume the twelve stolen items and keep the player's key");
    std::cout << "PASS Robbing Hoods twelve native contacts, full bags, abandonment, ordinary tapped loot and Megs reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRobbingHoods, false); }
