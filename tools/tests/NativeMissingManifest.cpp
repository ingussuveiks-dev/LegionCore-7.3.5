#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "CreatureGroups.h"
#include "QuestLootChest.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 MapId = 1116, QuestId = 39278, Manifest = 127989, Shipment = 128027;
constexpr uint32 Chest = 243345, Knuckles = 83888, BagFiller = 25;
constexpr uint64 ChestSpawn = 25392780, KnucklesSpawn = 321946;

void LoadManifest(bool baseline, bool checkGuards)
{
    LoadBarrensQuests(
#include "NativeMissingManifest.inc"
        , 1);
    auto mission = WorldDatabase.Query("SELECT RewardItemID,ItemAmount FROM mission_reward WHERE MissionID=647");
    Require(mission && mission->Fetch()[0].GetUInt32() == Manifest && mission->Fetch()[1].GetUInt32() == 1,
        "Black Market Journal lost its original manifest reward");
    auto otherOffer = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest=39278");
    Require(otherOffer && !otherOffer->Fetch()[0].GetUInt32(), "The shipment quest acquired an unexpected NPC offer");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid=321946 OR (id IN(95095,95097,95098,95100) AND map=1116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=39278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=243345");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=243345");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=243345");
    if (checkGuards)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_formations AS SELECT * FROM legion_world.creature_formations WHERE memberGUID BETWEEN 25393993 AND 25393996");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(95095,95097,95098,95100) AND source_type=0");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    if (checkGuards)
    {
        sFormationMgr->LoadCreatureFormations();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sSmartScriptMgr->LoadSmartAIFromDB();
        sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    }
    auto placements = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject");
    Require(placements && placements->Fetch()[0].GetUInt32() == (baseline ? 0u : 1u), "Unexpected shipment placement count");
    if (!baseline)
        sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    sQuestDataStore->LoadGameObjectForQuests();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void CheckGuards(Map& map, bool baseline)
{
    std::array<Creature*, 4> guards{};
    std::array<uint32, 4> const entries{95095, 95097, 95098, 95100};
    std::array<uint32, 4> const spells{188713, 188732, 188747, 188773};
    for (size_t index = 0; index < entries.size(); ++index)
    {
        uint64 const guid = 25393993 + index;
        auto* spawn = sObjectMgr->GetCreatureData(guid);
        if (baseline)
        {
            Require(!spawn, "The original database already had a shipment guard");
            continue;
        }
        Require(spawn && spawn->id == entries[index], "A shipment guard placement is missing");
        map.LoadGrid(spawn->posX, spawn->posY);
        auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entries[index], guid));
        Require(guard && guard->IsAlive() && guard->getLevel() == 100 && guard->GetMaxHealth() > 10000 &&
            guard->CanSwim() && guard->IsAIEnabled, "A guard did not spawn with its level, swim capability and AI");
        float const floor = map.GetHeight(spawn->posX, spawn->posY, spawn->posZ + 3.f, true, 6.f);
        LiquidData water{};
        Require(std::abs(floor - spawn->posZ) < 0.3f &&
            map.getLiquidStatus(spawn->posX, spawn->posY, spawn->posZ + 1.f, MAP_ALL_LIQUIDS, &water) == LIQUID_MAP_UNDER_WATER,
            "A shipment guard is above water or below the terrain");
        guards[index] = guard;
    }
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: all four shipment guards are missing\n";
        return;
    }

    for (size_t index = 0; index < guards.size(); ++index)
    {
        for (auto* actor : guards)
        {
            actor->CombatStop(true);
            actor->getThreatManager().clearReferences();
            actor->ClearUnitState(UNIT_STATE_EVADE);
            actor->AI()->Reset();
        }
        auto& guard = *guards[index];
        auto const& position = guard.GetPosition();
        Position target(position.GetPositionX() + 2.5f, position.GetPositionY(), position.GetPositionZ());
        if (index == 1 || index == 3)
            target.Relocate(4882.f, 5921.f, -120.9f);
        LootPlayer diver(KeepSession(map, "Shipment guard combat"), map, 392790 + index, target);
        PrepareVisitor(diver, index % 2 ? RACE_ORC : RACE_HUMAN);
        diver.SetLevel(100);
        diver.SetMaxHealth(100000);
        diver.SetFullHealth();
        diver.SetInWater(true);
        Require(guard.IsHostileTo(&diver) && diver.IsHostileTo(&guard), "The guard was friendly to a faction");
        guard.SetInCombatWith(&diver);
        guard.AI()->AttackStart(&diver);
        Require(guard.getVictim() == &diver, "The guard did not accept the diver as a victim");
        if (index == 1 || index == 3)
        {
            auto* partner = guards[index == 1 ? 3 : 1];
            Require(guard.GetFormation() && guard.GetFormation() == partner->GetFormation(), "The combat pair did not share a formation");
            if (partner->getVictim() != &diver)
            {
                std::cout << "Formation partner zDistance=" << partner->GetDistanceZ(&diver)
                    << " LOS=" << partner->IsWithinLOSInMap(&diver) << " canStart=" << partner->canStartAttack(&diver, true)
                    << " evade=" << partner->IsInEvadeMode() << " combat=" << guard.isInCombat() << '\n';
                throw std::runtime_error("Vulf and Dollos did not assist each other when pulling entry " + std::to_string(entries[index]));
            }
        }
        bool castStarted = false;
        uint32 const expected = spells[index];
        for (uint32 elapsed = 0; elapsed < 10000 && !castStarted; elapsed += 100)
        {
            guard.Update(100);
            for (auto slot : {CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL})
                if (auto* casting = guard.GetCurrentSpell(slot); casting && casting->GetSpellInfo()->Id == expected)
                    castStarted = true;
        }
        if (!castStarted)
            throw std::runtime_error("A guard did not use its signature spell in actual combat, entry " + std::to_string(entries[index]));
        for (uint32 elapsed = 0; elapsed < 2500; elapsed += 100)
            guard.Update(100);
        if (index == 0 || index == 3)
        {
            std::list<AreaTrigger*> triggers;
            guard.GetAreaObjectList(triggers, expected);
            Require(triggers.size() == 1 && triggers.front()->IsInWorld(), "A guard's native area effect did not spawn");
            if (index == 0)
            {
                auto& ally = *guards[1];
                Position const home = ally.GetPosition();
                map.CreatureRelocation(&ally, position.GetPositionX() + 2.f, position.GetPositionY(), position.GetPositionZ(), 0.f);
                map.MoveAllCreaturesInMoveList();
                triggers.front()->Update(100);
                if (!ally.HasAura(188716))
                    std::cout << "Bodyguard receiver affected=" << triggers.front()->IsUnitAffected(ally.GetGUID())
                        << " distance=" << triggers.front()->GetExactDist(&ally) << " radius=" << triggers.front()->GetRadius()
                        << " friendly=" << guard.IsFriendlyTo(&ally) << " remaining=" << triggers.front()->GetDuration() << '\n';
                Require(ally.HasAura(188716) && !diver.HasAura(188716), "Bodyguard did not shield just friendly targets");
                triggers.front()->Remove(true);
                Require(!ally.HasAura(188716), "Bodyguard left an aura after the channel field expired");
                map.CreatureRelocation(&ally, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), home.GetOrientation());
                map.MoveAllCreaturesInMoveList();
            }
            else
            {
                auto const health = diver.GetHealth();
                for (uint32 elapsed = 0; elapsed < 1500 && triggers.front()->IsInWorld(); elapsed += 50)
                {
                    triggers.front()->Update(50);
                    map.MoveAllAreaTriggersInMoveList();
                    Tick(diver, 50);
                }
                Require(diver.GetHealth() < health, "The native underwater rocket did not hit the diver");
            }
        }
        if (index == 2)
            Require(guard.HasAura(188747), "Mad Bombs did not apply the native periodic aura");
        for (auto* actor : guards)
            if (actor->getVictim() == &diver)
            {
                actor->AI()->EnterEvadeMode();
                actor->ClearUnitState(UNIT_STATE_EVADE);
            }
        diver.GetSession()->SetPlayer(nullptr);
    }
    std::cout << "PASS all four submerged level-100 guards spawn and cast, Vulf and Dollos assist, shield expires and rocket hits\n";
}

void Open(LootPlayer& player, GameObject& chest)
{
    Move(player, chest.GetPosition());
    Require(player.CastSpell(&chest, 3365, false) == SPELL_CAST_OK, "The original chest lock rejected the normal open spell");
    Tick(player, 4000);
}

void Close(LootPlayer& player, GameObject& chest)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void Take(LootPlayer& player, GameObject& chest)
{
    Open(player, chest);
    auto* loot = player.GetPersonalLoot(chest.GetGUID());
    Require(player.GetLootGUID() == chest.GetGUID() && loot, "The eligible player did not get personal chest loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Shipment, "The chest showed the wrong shipment");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Close(player, chest);
}

void CheckManifest()
{
    bool const baseline = std::getenv("MISSING_MANIFEST_BASELINE");
    bool const guardBaseline = std::getenv("MISSING_MANIFEST_GUARD_BASELINE");
    bool const checkGuards = guardBaseline || std::getenv("MISSING_MANIFEST_GUARDS");
    LoadManifest(baseline, checkGuards && !guardBaseline);
    Map map(MapId, 39278, 0, DIFFICULTY_NONE);
    auto* placement = sObjectMgr->GetGOData(ChestSpawn);
    if (baseline)
    {
        Require(!placement && !LootTemplates_Gameobject.GetLootFor(Chest), "Original data already included the Black Market shipment");
        std::cout << "EXPECTED COUNTERFACTUAL: Black Market Journal had its start item, but the shipment chest and loot were missing\n";
        return;
    }

    Require(placement && placement->id == Chest && placement->posX == 4880.f && placement->posY == 5939.f,
        "The submerged chest did not use the native quest location");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Chest, ChestSpawn));
    Require(chest && chest->IsPersonal(), "The original personal chest did not enter the world");
    float const floor = map.GetHeight(placement->posX, placement->posY, placement->posZ + 3.f, true, 6.f);
    LiquidData water{};
    Require(std::abs(floor - placement->posZ) < 0.3f &&
        map.getLiquidStatus(placement->posX, placement->posY, placement->posZ + 1.f, MAP_ALL_LIQUIDS, &water) != LIQUID_MAP_NO_WATER,
        "The chest is not on the submerged floor next to the wreck");
    chest->Update(5000);

    auto* receiver = sObjectMgr->GetCreatureData(KnucklesSpawn);
    Require(receiver && receiver->id == Knuckles, "Mister Knuckles lost his original placement");
    map.LoadGrid(receiver->posX, receiver->posY);
    auto* knuckles = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Knuckles, KnucklesSpawn));
    Require(knuckles && knuckles->hasInvolvedQuest(QuestId) && !knuckles->hasQuest(QuestId),
        "Only the original item may start the quest at the turn-in actor");

    LootPlayer alliance(KeepSession(map, "Alliance shipment diver"), map, 392781, chest->GetPosition());
    LootPlayer horde(KeepSession(map, "Horde shipment diver"), map, 392782, chest->GetPosition());
    for (auto [player, race] : {std::pair{&alliance, RACE_HUMAN}, std::pair{&horde, RACE_ORC}})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(100);
        Require(!chest->ActivateToQuest(player), "The chest offered interaction before the manifest");
        Move(*player, chest->GetPosition());
        player->CastSpell(chest, 3365, false);
        Tick(*player, 4000);
        Require(player->GetLootGUID() != chest->GetGUID() && !player->HasItemCount(Shipment),
            "The player accessed the chest before starting the quest");
    }
    for (auto* player : {&alliance, &horde})
        Require(player->AddItem(Manifest, 1) && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            chest->ActivateToQuest(player), "The original starter did not unlock the personal chest");

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!alliance.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(alliance.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, BagFiller, 1) == EQUIP_ERR_OK &&
                alliance.StoreNewItem(position, BagFiller, true), "Could not prepare an inventory-full test");
        }
    ItemPosCountVec shipmentPosition;
    Require(alliance.CanStoreNewItem(NULL_BAG, NULL_SLOT, shipmentPosition, Shipment, 1) == EQUIP_ERR_INV_FULL,
        "The test did not exhaust shipment inventory space");
    Take(alliance, *chest);
    Require(alliance.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !alliance.HasItemCount(Shipment),
        "A full inventory completed the quest");
    alliance.DestroyItemCount(BagFiller, 1, true);

    for (auto* player : {&alliance, &horde})
    {
        Take(*player, *chest);
        Require(player->HasItemCount(Shipment, 1) && player->GetItemCount(Shipment) == 1 &&
            player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !chest->ActivateToQuest(player),
            "A valid diver did not receive exactly one shipment");
        Move(*player, knuckles->GetPosition());
        Reward(*player, *knuckles, QuestId);
        Require(player->GetQuestRewardStatus(QuestId) && !player->HasItemCount(Shipment) && !chest->ActivateToQuest(player),
            "Mister Knuckles did not take the shipment and reward the quest");
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        player->GetSession()->SetPlayer(nullptr);
    }
    std::cout << "PASS both factions looted and delivered the personal shipment, including retry after a full inventory\n";
    if (checkGuards)
        CheckGuards(map, guardBaseline);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckManifest, false);
}
