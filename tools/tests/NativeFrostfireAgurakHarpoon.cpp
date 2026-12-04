#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Item.h"
#include "TemporarySummon.h"
#include "WaypointManager.h"

void AddSC_frostfire_agurak_harpoon();

namespace
{
constexpr uint32 Draenor = 1116, Agurak = 6994, RopeQuest = 34070, TarQuest = 34072;
constexpr uint32 Scout = 77210, WarRylak = 77122, SkyRider = 77111, Harpoon = 109082, Throw = 156304;
constexpr std::array<uint64, 5> Patrols{301793, 301796, 301983, 301984, 301989};

struct SkyRiderPet : LootPet
{
    SkyRiderPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadHarpoon()
{
    LoadBarrensQuests(
#include "NativeFrostfireAgurakHarpoon.inc"
        , 6);
    for (uint32 id : {RopeQuest, TarQuest})
    {
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(addon), "The Agurak chain addon is absent");
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->LoadQuestTemplateAddon(addon->Fetch());
        // QuestDataStore derives the internal objective flags after loading the addon.
        quest->SetSpecialFlag(id == RopeQuest ? QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST : QUEST_SPECIAL_FLAGS_DELIVER);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=333405 OR (id=77122 AND MovementType=2)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT a.* FROM legion_world.creature_addon a JOIN creature c ON c.guid=a.guid");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_movement_override AS SELECT m.* FROM legion_world.creature_movement_override m JOIN creature c ON c.guid=m.SpawnId");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34070,34072)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34070,34072)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(34070,34072)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=77122");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=156304");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original quest giver text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadCreatureMovementOverrides();
    sWaypointMgr->Load();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=77111";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The Sky Rider did not load its existing corpse loot");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_frostfire_agurak_harpoon();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->areaId == Agurak, "An original Agurak actor was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, entry, spawn));
    Require(actor && actor->IsAlive(), "An original Agurak actor did not publish");
    return *actor;
}

Creature& GetPassenger(Creature& mount)
{
    auto vehicle = mount.GetVehicleKit();
    Require(vehicle && vehicle->GetVehicleInfo()->ID == 3349, "The original War Rylak vehicle was absent");
    for (uint8 tick = 0; tick < 30 && !vehicle->GetPassenger(0); ++tick)
    {
        std::list<Creature*> riders;
        mount.GetCreatureListWithEntryInGrid(riders, SkyRider, 8.0f);
        for (Creature* rider : riders)
            if (auto summon = rider->ToTempSummon(); summon && summon->GetSummonerGUID() == mount.GetGUID())
                summon->Update(100);
        mount.Update(100);
    }
    auto unit = vehicle->GetPassenger(0);
    Require(unit && unit->GetEntry() == SkyRider && unit->ToCreature(), "The original Sky Rider did not actually board seat zero");
    return *unit->ToCreature();
}

void Arrive(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    Require(area == Agurak, "The attack did not originate in actual 7.3.5 Bones of Agurak");
}

void UseHarpoon(LootPlayer& player, Creature const& target)
{
    auto item = player.GetItemByEntry(Harpoon);
    Require(item && item->IsInWorld(), "Scout Ruk'Gan did not supply the actual carried harpoon");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Throw;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 2000);
}

void CheckHarpoon()
{
    LoadHarpoon();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    Map map(Draenor, 365, 0, DIFFICULTY_NONE);
    Group group;
    Creature& scout = Actor(map, Scout, 333405);
    LootPlayer player(KeepSession(map, "Agurak Harpoon"), map, 875, scout.GetPosition());
    LootPlayer partner(KeepSession(map, "Agurak Harpoon group"), map, 876, scout.GetPosition());
    LootPlayer stranger(KeepSession(map, "Agurak Harpoon observer"), map, 877, scout.GetPosition());
    LootPlayer alliance(KeepSession(map, "Agurak Alliance visitor"), map, 878, scout.GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(91);
    alliance.SetRewardedQuest(34067);
    alliance.SetRewardedQuest(34069);
    Accept(alliance, scout, RopeQuest);
    Require(alliance.GetQuestStatus(RopeQuest) == QUEST_STATUS_NONE, "The Horde quest became available to the Alliance");
    for (auto visitor : {&player, &partner, &stranger})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(91);
        visitor->SetRewardedQuest(34067);
        visitor->SetRewardedQuest(34069);
        Accept(*visitor, scout, RopeQuest);
        Require(visitor->GetQuestStatus(RopeQuest) == QUEST_STATUS_INCOMPLETE, "Scout Ruk'Gan did not offer the original harpoon quest");
    }
    auto oldAttempt = player.GetQuestCancellationReceipt(RopeQuest);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(RopeQuest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(oldAttempt && oldAttempt->load() && player.GetQuestStatus(RopeQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Harpoon),
        "Abandoning left the old attempt or its loaned harpoon live");
    auto& testMount = Actor(map, WarRylak, Patrols.front());
    auto& testRider = GetPassenger(testMount);
    Position testApproach = testMount.GetPosition();
    testApproach.m_positionZ = player.GetHeight(testApproach.GetPositionX(), testApproach.GetPositionY(), testApproach.GetPositionZ(), true, 120.0f);
    Arrive(player, testApproach);
    Require(player.AddItem(Harpoon, 1), "Could not seed a stray harpoon for the abandoned quest check");
    UseHarpoon(player, testMount);
    Require(testRider.GetVehicleBase() == &testMount, "A stray harpoon unseated a rider after quest cancellation");
    player.DestroyItemCount(Harpoon, 1, true);
    Arrive(player, scout.GetPosition());
    Accept(player, scout, RopeQuest);
    Require(player.GetQuestStatus(RopeQuest) == QUEST_STATUS_INCOMPLETE && player.GetQuestCancellationReceipt(RopeQuest) != oldAttempt,
        "Scout Ruk'Gan did not open a new attempt after abandoning the quest");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(RopeQuest, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto detach = [&group](LootPlayer* member)
    {
        member->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
    };
    auto registration = std::unique_ptr<LootPlayer, decltype(detach)>(&player, detach);
    auto detachPartner = [](LootPlayer* member) { member->SetGroup(nullptr); };
    auto partnerRegistration = std::unique_ptr<LootPlayer, decltype(detachPartner)>(&partner, detachPartner);
    auto progress = [](LootPlayer const& visitor) { return visitor.GetQuestObjectiveData(RopeQuest, SkyRider); };
    uint16 expected = 0;
    for (uint64 spawn : Patrols)
    {
        auto& mount = Actor(map, WarRylak, spawn);
        Require(mount.GetWaypointPath() == spawn && sWaypointMgr->GetPath(spawn)->size() > 5, "A real flying patrol did not retain its path");
        Creature& rider = GetPassenger(mount);
        Position approach = mount.GetPosition();
        approach.m_positionZ = player.GetHeight(approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), true, 120.0f);
        Require(approach.GetPositionZ() > INVALID_HEIGHT, "The real War Rylak patrol lacked reachable terrain");
        Arrive(player, approach);
        Arrive(partner, approach);
        Arrive(stranger, approach);

        Require(player.CastSpell(&mount, Throw, true) != SPELL_CAST_OK, "A bare spell can throw without the real item");
        player.DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(&player)));
        Require(rider.IsAlive() && progress(player) == expected, "A still-seated rider gave credit from direct damage");
        if (!expected)
        {
            UseHarpoon(partner, rider);
            Require(rider.GetVehicleBase() == &mount, "The item accepted the passenger itself as a target");
        }
        UseHarpoon(player, mount);
        Require(mount.HasAura(Throw) && !rider.GetVehicle() && progress(player) == expected && rider.IsAlive(),
            "The native harpoon aura failed to unseat the actual rider, or gave credit on impact");
        if (!expected)
        {
            UseHarpoon(partner, mount);
            Require(!mount.GetVehicleKit()->GetPassenger(0) && !rider.GetVehicle() && !progress(partner),
                "A second throw at the empty seat created another rider or granted credit");
        }

        for (uint8 tick = 0; tick < 70 && rider.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE); ++tick)
            rider.Update(100);
        Require(!rider.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) && rider.GetExactDist(&player) < 10.0f,
            "The same rider failed to reach attackable ground near the harpooner");
        ++expected;
        Unit* killer = &player;
        std::unique_ptr<SkyRiderPet> pet;
        if (expected == 2)
        {
            pet = std::make_unique<SkyRiderPet>(player, map);
            pet->setFaction(player.getFaction());
            killer = pet.get();
        }
        if (expected == 3)
        {
            auto guardian = map.SummonCreature(SkyRider, player.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 10000, &player);
            Require(guardian && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Could not create an owner-bound guardian for the kill");
            guardian->setFaction(player.getFaction());
            killer = guardian;
        }
        killer->DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(killer)));
        Advance(player, 150);
        Advance(partner, 150);
        Advance(stranger, 150);
        std::cout << "Sky Rider " << spawn << " expected=" << expected << " player=" << progress(player)
            << " group=" << progress(partner) << " observer=" << progress(stranger) << " alive=" << rider.IsAlive() << '\n';
        Require(!rider.IsAlive() && progress(player) == expected && progress(partner) == expected && !progress(stranger),
            "A real grounded death lost owner/group credit or awarded it to an unrelated player");
        killer->DealDamage(&rider, 1);
        Advance(player, 150);
        Require(progress(player) == expected, "A repeated death advanced the counter twice");
        player.RemoveSpellCooldown(Throw);
    }
    Arrive(player, scout.GetPosition());
    Require(player.GetQuestStatus(RopeQuest) == QUEST_STATUS_COMPLETE, "Five native deaths did not complete the harpoon quest");
    Reward(player, scout, RopeQuest);
    Require(player.GetQuestRewardStatus(RopeQuest) && !player.HasItemCount(Harpoon), "Native reward did not record the quest and remove the harpoon");
    Accept(player, scout, TarQuest);
    Require(player.GetQuestStatus(TarQuest) == QUEST_STATUS_INCOMPLETE, "The original next quest did not open after the reward");
    std::cout << "PASS native At the End of Your Rope: original patrols, carried harpoon, real seat and landing, five player/pet/guardian and group kills, reward and next offer\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckHarpoon, false);
}
