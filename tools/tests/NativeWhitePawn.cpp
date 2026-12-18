#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

void AddSC_the_white_pawn();

namespace
{
constexpr uint32 JadeForest = 870;
constexpr uint32 QuestId = 29555;
constexpr uint32 Credit = 55161;
constexpr uint32 CaptainLog = 89603;
constexpr uint32 Pages = 73410;

void LoadWhitePawnInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    constexpr char const* shadows[] = {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(19616246,230182,230124,230138,230117,230116)",
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=66148",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29553,29555,29557,31745)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(29553,29555,29557,31745)",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(29553,29555,29557,31745)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(29553,29555,29557,31745)",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(55155,55167,55168)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN(55155,55167,55168)"
    };
    for (auto statement : shadows)
        WorldDatabase.DirectExecute(statement);

    // The test snapshot predates the deployed Paw'don arrival migration (2026_12_16_17).
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,npcflag,spawntimesecs) "
        "SELECT 19616246,66292,870,5785,6516,-459.513,-1901.63,53.4028,0,3,180 WHERE NOT EXISTS (SELECT 1 FROM legion_world.creature WHERE guid=19616246)");

    char const* migration = std::getenv("LEGION_WHITE_PAWN_UPDATE");
    Require(migration, "Set the staged White Pawn migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged White Pawn migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29553,29555,29557,31745)");
    LoadBarrensQuests(query.c_str(), 4);
    auto legacyNext = WorldDatabase.Query("SELECT NextQuestID FROM quest_template_addon WHERE ID=29557");
    Require(legacyNext && legacyNext->Fetch()[0].GetUInt32() == QuestId, "The legacy admission route was lost");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->prevQuests.push_back(29557);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_white_pawn();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 10, "The original diver loot rows did not load");
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616247);
    sObjectMgr->LoadCreatures();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{JadeForest, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{JadeForest, {}}});
}

void PrepareSoldier(LootPlayer& player, uint8 race, uint32 prior)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    if (prior)
    {
        auto* prerequisite = sQuestDataStore->GetQuestTemplate(prior);
        player.AddQuest(prerequisite, nullptr);
        player.CompleteQuest(prior);
        player.RewardQuest(prerequisite, 0, nullptr, false);
    }
}

Creature* WreckActor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == JadeForest && placement->id == entry, "A real Wreck of the Vanguard placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JadeForest, entry, spawn));
}

void Inspect(LootPlayer& player, Creature const& clue, bool move = true)
{
    if (move)
        Move(player, clue.GetPosition());
    auto const* inspect = sSpellMgr->GetSpellInfo(138055);
    player.RemoveSpellCooldown(inspect->Id);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(inspect);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = clue.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 2000);
}

void LootDiver(LootPlayer& player, Creature& diver, Unit& killer)
{
    Move(player, diver.GetPosition());
    if (&killer != &player)
        killer.Relocate(player.GetPosition());
    killer.DealDamage(&diver, uint32(diver.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!diver.IsAlive() && diver.GetLootRecipient() == &player, "The real diver death did not mark the eligible owner");

    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = diver.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    auto tryTake = [&](Loot& loot)
    {
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != CaptainLog)
                continue;
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            return;
        }
    };
    if (auto* loot = player.GetPersonalLoot(diver.GetGUID()); loot && !loot->isClear)
        tryTake(*loot);
    if (!diver.loot.isClear && !player.HasItemCount(CaptainLog))
        tryTake(diver.loot);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = diver.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckWreck(uint8 race, uint32 prior, bool petKill)
{
    Map map(JadeForest, 1110 + race, 0, DIFFICULTY_NONE);
    auto* rogers = WreckActor(map, 66292, 19616246);
    auto* nodd = WreckActor(map, 54615, 230182);
    auto* diver = WreckActor(map, 66148, 230116);
    std::array<Creature*, 3> const clues{WreckActor(map, 55168, 230124), WreckActor(map, 55167, 230138), WreckActor(map, 55155, 230117)};
    Require(rogers && nodd && diver && std::all_of(clues.begin(), clues.end(), [](Creature* clue) { return clue; }), "A real wreck actor is missing");
    LootPlayer player(KeepSession(map, "Vanguard investigator"), map, 2955500 + race, rogers->GetPosition());
    LootPlayer horde(KeepSession(map, "Vanguard outsider"), map, 2955520 + race, rogers->GetPosition());
    PrepareSoldier(player, race, 0);
    auto* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto* next = sQuestDataStore->GetQuestTemplate(29553);
    Require(!player.CanTakeQuest(quest, false) && !player.CanTakeQuest(next, false), "A preceding quest gate was bypassed");
    PrepareSoldier(player, race, prior);
    PrepareSoldier(horde, RACE_ORC, prior);
    Require(!horde.CanTakeQuest(quest, false), "Horde could enter the Alliance investigation");
    Inspect(player, *clues[0]);
    Require(!player.GetQuestObjectiveData(QuestId, Credit) && !player.canSeeSpellClickOn(clues[0]), "An inactive player could investigate");
    Move(player, rogers->GetPosition());
    Accept(player, *rogers, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The real Rogers did not admit the eligible quest");
    Inspect(player, *clues[0], false);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "Investigation credited from across the zone");

    LootPet pet(player, map);
    pet.SetLevel(player.getLevel());
    pet.SetEffectiveLevel(player.GetEffectiveLevel());
    pet.setFaction(player.getFaction());
    pet.SetOwnerGUID(ObjectGuid::Empty);
    player.SetMinion(&pet, true);
    if (petKill)
    {
        LootDiver(player, *diver, pet);
        Require(player.GetItemCount(CaptainLog) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
            "The pet's actual log loot skipped the missing clues");
        Inspect(player, *clues[2]);
        Require(player.GetItemCount(Pages) == 1 && player.GetQuestObjectiveData(QuestId, Credit) == 1, "The journal did not save its clue before abandonment");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.GetItemCount(Pages) && !player.GetItemCount(CaptainLog),
            "Abandoning left the temporary pages or the Captain's Log behind");
        Move(player, rogers->GetPosition());
        Accept(player, *rogers, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Credit),
            "A new accepted attempt carried old clue progress");
        diver->Respawn(true, 0);
        diver->Respawn(false, 0);
        LootDiver(player, *diver, pet);
    }
    else
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
            Require(player.AddItem(25, 1), "Could not fill an inventory slot");
        Inspect(player, *clues[2]);
        Require(!player.GetItemCount(Pages) && !player.GetQuestObjectiveData(QuestId, Credit), "Full bags produced journal credit without the pages");
        player.DestroyItemCount(25, 200, true);
    }

    for (size_t step = 0; step < clues.size(); ++step)
    {
        auto* clue = clues[petKill ? clues.size() - 1 - step : step];
        Require(player.canSeeSpellClickOn(clue), "A real active clue did not expose its inspection interaction");
        Inspect(player, *clue);
        Require(player.GetQuestObjectiveData(QuestId, Credit) == int32(step + 1), "An actual clue did not count exactly once");
        Inspect(player, *clue);
        Require(player.GetQuestObjectiveData(QuestId, Credit) == int32(step + 1), "Inspecting the same clue twice gave progress");
    }
    Require(player.GetItemCount(Pages) == 1, "The leather journal did not supply the actual readable pages");
    if (!petKill)
    {
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Three clues bypassed the Captain's Log objective");
        LootDiver(player, *diver, player);
    }

    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetItemCount(CaptainLog) == 1,
        "The three inspected objects and log did not complete White Pawn");
    Move(player, nodd->GetPosition());
    Reward(player, *nodd, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetItemCount(Pages) == 1 && !player.GetItemCount(CaptainLog) &&
        player.CanTakeQuest(next, false), "Nodd's actual reward did not exchange the pages once and unlock The Missing Admiral");
    Reward(player, *nodd, QuestId);
    Require(player.GetItemCount(Pages) == 1, "A second turn-in duplicated the reward");
    player.GetSession()->SetPlayer(nullptr);
    horde.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE White Pawn prerequisite " << prior << " full reward, independent clues, loot via " << (petKill ? "pet" : "player") << '\n';
}

void CheckWhitePawn()
{
    LoadWhitePawnInputs();
    CheckWreck(RACE_HUMAN, 31745, false);
    CheckWreck(RACE_DWARF, 29557, true);
    std::cout << "PASS White Pawn map and normal Rogers-to-Nodd reward on both admission routes\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWhitePawn, false); }
