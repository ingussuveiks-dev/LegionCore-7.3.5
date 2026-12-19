#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY

void AddSC_SmartScripts();
void AddSC_vashjir_oil_pump();

namespace
{
constexpr uint32 Pump = 56821;
constexpr uint32 Extract = 78547;
constexpr std::array<uint32, 3> Wildlife{42108, 42112, 42113};
constexpr std::array<uint32, 3> Oils{56818, 56819, 56820};

void LoadOilPump(char const* migration)
{
    std::string const quests = "(26103,26106,26122,26126)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(159236,159239) OR (map=0 AND zoneId=5145 AND areaId IN(4977,5134) AND id IN(42108,42112,42113))");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=78547");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(42108,42112,42113)");
    if (migration && *migration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=78547");
        for (auto const* table : {"creature_template", "spell_script_names", "smart_scripts"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The oil pump probe must only write to its connection-local tables");
        }
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    if (migration && *migration)
    {
        sObjectMgr->LoadCreatureTemplates();
        sScriptDataStore->LoadSpellScriptNames();
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration && *migration)
        AddSC_vashjir_oil_pump();
    sScriptMgr->SwapScriptContext(true);
}

void ExtractOil(LootPlayer& player, Creature& target, bool finish = true)
{
    auto* pump = player.GetItemByEntry(Pump);
    Require(pump && pump->IsInWorld(), "The real Oil Extrusion Pump is missing from inventory");
    Move(player, target.GetPosition());
    // The fixture advances cast events without waiting for the real-time global cooldown.
    player.RemoveSpellCooldown(Extract);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Extract));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = pump->GetGUID();
    use.bagIndex = pump->GetBagSlot();
    use.slot = pump->GetSlot();
    use.Cast.SpellID = Extract;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    if (finish)
        Advance(player, 9000);
}

void KillWildlife(LootPlayer& player, Unit& killer, Creature& target)
{
    Move(player, target.GetPosition());
    double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A Vashj'ir wildlife spawn has invalid scaling");
    killer.DealDamage(&target, uint32(damage));
    player.Unit::Update(200);
    Require(target.getDeathState() == CORPSE, "A genuine kill did not leave the original wildlife corpse");
}

void CheckOilPump()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_OIL_PUMP_MIGRATION");
    bool const fixed = migration && *migration;
    LoadOilPump(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const quest = horde ? 26122 : 26103;
    auto const area = horde ? 5134 : 4977;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? Actor(map, 41669, 159239) : Actor(map, 41666, 159236);
    LootPlayer player(KeepSession(map, "Vashj'ir oil collection"), map, 6601996, giver.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    LootPlayer visitor(KeepSession(map, "Vashj'ir inactive pump owner"), map, 6601997, giver.GetPosition());
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(82);
    LootPlayer bystander(KeepSession(map, "Vashj'ir visitor without the extraction quest"), map, 6601998, giver.GetPosition());
    PrepareVisitor(bystander, horde ? RACE_ORC : RACE_HUMAN);
    bystander.SetLevel(82);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Pump) == 1,
        "The original engineer did not start the faction quest and provide the pump");
    bool sawEarlyHide = false;
    bool lootedCorpse = false;
    for (size_t type = 0; type < Wildlife.size(); ++type)
    {
        auto rows = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=%u AND id=%u ORDER BY guid LIMIT 4", area, Wildlife[type]);
        Require(rows && rows->GetRowCount() == 4, "The original region lacks four distinct wildlife spawns");
        uint32 count = 0;
        do
        {
            Creature& creature = Actor(map, Wildlife[type], rows->Fetch()[0].GetUInt64());
            if (count == 0)
            {
                ExtractOil(player, creature);
                Require(creature.IsAlive() && !player.HasItemCount(Oils[type]), "The pump admitted a living target");
            }
            if (count % 2)
            {
                CollectionPet pet(player, map);
                pet.Relocate(creature.GetPosition());
                KillWildlife(player, pet, creature);
            }
            else
                KillWildlife(player, player, creature);

            if (fixed && type == 0 && count == 0)
            {
                Require(bystander.AddItem(Pump, 1), "Could not give the inactive tester its own pump");
                ExtractOil(bystander, creature);
                Require(!bystander.HasItemCount(Oils[type]) && creature.IsVisible(), "An inactive quest could consume a real corpse");
                for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
                    if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        ItemPosCountVec position;
                        Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 200) == EQUIP_ERR_OK &&
                            player.StoreNewItem(position, 2589, true), "The native fixture could not fill its backpack");
                    }
                ExtractOil(player, creature);
                Require(!player.HasItemCount(Oils[type]) && creature.IsVisible() && creature.getDeathState() == CORPSE,
                    "A full backpack lost the oil or consumed the original corpse");
                player.DestroyItemCount(2589, player.GetItemCount(2589), true);
            }
            ExtractOil(player, creature);
            ++count;
            std::cout << "POINT creature=" << Wildlife[type] << " oil=" << Oils[type] << " count=" << player.GetItemCount(Oils[type])
                << " corpse-visible=" << creature.IsVisible() << '\n';
            Require(player.GetItemCount(Oils[type]) == count, "The actual pump use did not obtain the selected corpse's correct oil");
            sawEarlyHide |= !creature.IsVisible();
            if (fixed && count == 1)
            {
                ExtractOil(player, creature);
                Require(player.GetItemCount(Oils[type]) == count && creature.IsVisible() && player.canSeeOrDetect(&creature),
                    "A repeated extraction granted more oil or hid the already used corpse");
            }
            if (fixed && !lootedCorpse && creature.GetLootRecipient() == &player)
            {
                WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
                open.Unit = creature.GetGUID();
                player.GetSession()->HandleLootUnit(open);
                if (player.GetLootGUID() == creature.GetGUID())
                {
                    lootedCorpse = true;
                    player.GetSession()->DoLootRelease(creature.GetGUID());
                }
            }
            if (fixed && type == 0 && count == 1)
            {
                creature.Respawn(true, 0);
                creature.Respawn(false, 0);
                creature.Update(200);
                Require(creature.IsAlive(), "The drained wildlife did not respawn normally");
                Move(visitor, giver.GetPosition());
                Accept(visitor, giver, quest);
                Require(visitor.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The second player could not join the normal faction quest");
                KillWildlife(visitor, visitor, creature);
                ExtractOil(visitor, creature, false);
                Require(visitor.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The respawned wildlife did not admit the real pump cast");
                WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
                abandon.Entry = visitor.FindQuestSlot(quest);
                visitor.GetSession()->HandleQuestLogRemoveQuest(abandon);
                Advance(visitor, 9000);
                Require(!visitor.IsActiveQuest(quest) && !visitor.HasItemCount(Oils[type]) && creature.IsVisible(),
                    "A cancelled cast granted oil or consumed the respawned wildlife");
                Move(visitor, giver.GetPosition());
                Accept(visitor, giver, quest);
                std::cout << "POINT retry status=" << uint32(visitor.GetQuestStatus(quest)) << " pump=" << visitor.GetItemCount(Pump)
                    << " corpse-zone=" << creature.GetZoneId() << " corpse-state=" << uint32(creature.getDeathState())
                    << " living=" << visitor.IsAlive() << " visible=" << creature.IsVisible() << '\n';
                ExtractOil(visitor, creature, false);
                std::cout << "POINT retry active cast=" << bool(visitor.GetCurrentSpell(CURRENT_GENERIC_SPELL)) << '\n';
                Advance(visitor, 9000);
                std::cout << "POINT retry visitor-oil=" << visitor.GetItemCount(Oils[type]) << " owner-oil=" << player.GetItemCount(Oils[type]) << '\n';
                Require(visitor.GetItemCount(Oils[type]) == 1 && player.GetItemCount(Oils[type]) == 1,
                    "An actual new death or a newly accepted attempt could not extract oil normally");
            }
        } while (rows->NextRow());
    }
    if (fixed)
        Require(!sawEarlyHide && lootedCorpse, "Successful extraction harmed the ordinary corpse loot path");
    else
        Require(sawEarlyHide, "The original premature wildlife hide did not reproduce");
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "Four actual samples of each oil did not complete the first quest");
    Move(player, giver.GetPosition());
    Reward(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Pump) &&
        std::none_of(Oils.begin(), Oils.end(), [&player](uint32 entry) { return player.HasItemCount(entry); }),
        "The real engineer did not take the pump and all of the collected oils");
    player.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    bystander.GetSession()->SetPlayer(nullptr);
    std::cout << (fixed ? "PASS real pump, full-bag retry, player and pet kills, one extraction per corpse, loot and quest reward\n" :
        "EXPECTED COUNTERFACTUAL the native pump grants the correct oils but hides the corpse before normal loot\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOilPump, false); }
