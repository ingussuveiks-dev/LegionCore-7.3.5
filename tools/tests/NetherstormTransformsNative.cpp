#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_netherstorm();
void AddSC_SmartScripts();
struct ManaforgeMoveQueueTag { using Type = void (Map::*)(); friend Type Access(ManaforgeMoveQueueTag); };
template struct FixtureAccess<ManaforgeMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 530, BatteryQuest = 10190, Battery = 28369, ChargeSpell = 34219, Hunter = 18879, Drained = 19595;
constexpr uint32 FloraQuest = 10426, Modulator = 29818, ModulateSpell = 35772, Lasher = 20774, Mutated = 20983;

void LoadNetherstorm()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10190,10426,10427,30052)",
            table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10190,10426,10427,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND "
        "(guid IN(23686,27207) OR guid BETWEEN 21348 AND 21382 OR guid BETWEEN 26933 AND 26943)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10190,10426,10427)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10190,10426)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(18879,20774)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(18879,20774)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId = 17 AND SourceEntry IN(34219,35772)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=20774");
    // The scenario ends when the already linked follow-up becomes available.
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=10427");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10427");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_netherstorm();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Netherstorm creature loot must load");
    sConditionMgr->LoadConditions();
}

void WaitForItem(LootPlayer& player, uint32 spellId)
{
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(info, "The original item use spell must be available");
    auto coolingDown = [&] { return player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(spellId); };
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(70);
    while (coolingDown() && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Require(!coolingDown(), "Wait for the original item cooldown before retrying");
}

void UseToTransform(LootPlayer& player, Creature& target, uint32 itemId, uint32 spellId)
{
    Item* item = player.GetItemByEntry(itemId);
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && info, "The original item and use spell must be available");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    target.Update(1000);
    GameTime::UpdateGameTimers();
}

void CheckBatteries(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19578, 23686);
    LootPlayer player(Session(), map, 10190001, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(68);
    Accept(player, giver, BatteryQuest);
    Require(player.GetQuestStatus(BatteryQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Battery) == 1,
        "Bot-Specialist Alley must supply the original battery");

    uint32 count = 0;
    for (uint32 guid = 21348; guid <= 21382 && count < 10; ++guid)
    {
        WaitForItem(player, ChargeSpell);
        auto& hunter = PlacedCreature(map, Hunter, guid);
        MovePlayer(player, hunter);
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        if (!hunter.canCreatureAttack(&pet))
        {
            std::cout << "CASE battery guid=" << guid << " pet cannot be attacked from the fixture position\n";
            continue;
        }
        hunter.AI()->AttackStart(&pet);
        Require(hunter.getVictim() == &pet && hunter.isInCombat(), "The original phase hunter must enter combat with the pet");
        hunter.SetHealth(std::max<uint64>(1, hunter.GetMaxHealth() / 5));
        hunter.Update(1000);
        UseToTransform(player, hunter, Battery, ChargeSpell);
        std::cout << "CASE battery guid=" << guid << " entry=" << hunter.GetEntry() << " aura=" << hunter.HasAura(ChargeSpell)
            << " health=" << hunter.GetHealthPct() << " combat=" << hunter.isInCombat() << std::endl;
        if (original)
        {
            Require(hunter.HasAura(ChargeSpell) && hunter.GetEntry() == Hunter,
                "The original pet pull must apply the charge aura but never advance the phase hunter");
            std::cout << "EXPECTED_BROKEN 10190 the real battery aura could not drain a pet-pulled phase hunter\n";
            return;
        }
        Require(hunter.GetEntry() == Drained && hunter.IsAlive() && hunter.isInCombat() && hunter.getVictim() == &pet &&
            player.GetQuestObjectiveData(BatteryQuest, Drained) == count,
            "The battery must drain the actual weak hunter, keep the fight active and wait for its death");
        pet.DealDamage(&hunter, std::max(hunter.GetHealth(), hunter.GetHealth(&pet)));
        Tick(player, 150);
        Require(!hunter.IsAlive() && player.GetQuestObjectiveData(BatteryQuest, Drained) == ++count && player.GetItemCount(Battery) == 1,
            "The pet's last hit must count one actual drained hunter");
        player.CombatStop(true);
    }
    Require(player.GetQuestStatus(BatteryQuest) == QUEST_STATUS_COMPLETE, "Ten drains must complete the original battery");
    Reward(player, giver, BatteryQuest);
    Require(!player.HasItemCount(Battery), "The original turn-in must take back the battery");
    std::cout << "PASS 10190 ten item casts, pet-started combat, pet kills and native turn-in\n";
}

void CheckFlora()
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 20871, 27207);
    LootPlayer player(Session(), map, 10426001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(68);
    Accept(player, giver, FloraQuest);
    Require(player.GetQuestStatus(FloraQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Modulator) == 1,
        "Aurine must issue the actual energy modulator");
    uint32 count = 0;
    for (uint32 guid = 26933; guid <= 26942; ++guid)
    {
        WaitForItem(player, ModulateSpell);
        auto& lasher = PlacedCreature(map, Lasher, guid);
        Require(dynamic_cast<SmartAI*>(lasher.AI()) != nullptr, "The original lasher SmartAI must run");
        MovePlayer(player, lasher);
        UseToTransform(player, lasher, Modulator, ModulateSpell);
        std::cout << "CASE flora guid=" << guid << " entry=" << lasher.GetEntry() << std::endl;
        Require(lasher.GetEntry() == Mutated && lasher.IsAlive() &&
            player.GetQuestObjectiveData(FloraQuest, Mutated) == count, "The native modulator must transform its exact target before death");
        player.DealDamage(&lasher, std::max(lasher.GetHealth(), lasher.GetHealth(&player)));
        Tick(player, 150);
        Require(!lasher.IsAlive() && player.GetQuestObjectiveData(FloraQuest, Mutated) == ++count && player.GetItemCount(Modulator) == 1,
            "One actual transformed lasher must count one test");
        player.CombatStop(true);
    }
    auto next = sQuestDataStore->GetQuestTemplate(10427);
    Require(player.GetQuestStatus(FloraQuest) == QUEST_STATUS_COMPLETE && !player.CanTakeQuest(next, false),
        "The ten tests and reward must gate the follow-up");
    Reward(player, giver, FloraQuest);
    Require(!player.HasItemCount(Modulator) && player.CanTakeQuest(next, false), "The reward must open Creatures of the Eco-Domes");
    std::cout << "PASS 10426 ten original modulator casts, deaths, reward and follow-up\n";
}
}

namespace
{
void ApplyQuestLootMigration(char const* migration)
{
    for (int repeat = 0; repeat < 2; ++repeat)
    {
        std::ifstream sql(migration);
        Require(bool(sql), "Cannot read the quest loot migration");
        for (std::string statement; std::getline(sql, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void Defeat(Creature& creature, LootPlayer& player, Unit& finisher)
{
    if (!finisher.IsValidAttackTarget(&creature))
        std::cerr << "Attack admission: creature faction " << creature.getFaction()
                  << ", finisher faction " << finisher.getFaction()
                  << ", creature flags " << creature.GetUInt32Value(UNIT_FIELD_FLAGS)
                  << ", reactions " << int(creature.GetReactionTo(&finisher)) << "/" << int(finisher.GetReactionTo(&creature))
                  << ", phase masks " << creature.GetPhaseMask() << "/" << finisher.GetPhaseMask()
                  << ", visible " << finisher.canSeeOrDetect(&creature) << ", alive " << creature.IsAlive() << '\n';
    Require(finisher.IsValidAttackTarget(&creature), "The original creature must be attackable by the quest player or pet");
    auto const damage = uint32(std::ceil(double(creature.GetHealth(&finisher)) *
        std::max(1.0f, creature.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!creature.IsAlive(), "The real final blow must kill the creature");
}

void Respawn(Creature& creature)
{
    creature.RemoveCorpse(false);
    creature.Respawn();
    creature.Update(500);
    Require(creature.IsAlive(), "The original creature must respawn for the next eligible kill");
}

bool LootQuestItem(LootPlayer& player, Creature& creature, uint32 itemId)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = creature.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&creature.loot, player.GetPersonalLoot(creature.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [itemId](auto const& item) { return item.Loot.ItemID == itemId; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                found = true;
                break;
            }
        }
    player.GetSession()->DoLootRelease(creature.GetGUID());
    return found;
}
}

#ifndef NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
namespace
{
struct ManaforgeRoute
{
    uint32 Quest, Prior, Console, Spawn, Controller, Crystal, Giver, GiverSpawn, Faction, Overseer, OverseerSpawn;
};

constexpr ManaforgeRoute ManaforgeRoutes[] =
{
    {10299,10245,183770,9991,20209,29366,19467,23401,932,20416,26017},
    {10329,10193,183770,9991,20209,29366,19468,23403,934,20416,26017},
    {10321,10299,183956,10190,20417,29396,19467,23401,932,20397,25993},
    {10330,10198,183956,10190,20417,29396,19840,24615,934,20397,25993},
    {10322,10321,184311,10440,20418,29397,19467,23401,932,20435,26029},
    {10338,10200,184311,10440,20418,29397,19468,23403,934,20435,26029},
    {10323,10322,184312,10441,20440,29411,19467,23401,932,20685,26604},
    {10365,10338,184312,10441,20440,29411,19468,23403,934,20685,26604}
};

enum class CrystalLootMode { InventoryOnly, Baseline, Repaired };

void LoadManaforgeCrystalLoot(CrystalLootMode mode)
{
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Item IN(29366,29396,29397,29411)");
    if (mode == CrystalLootMode::Repaired)
    {
        auto const* migration = std::getenv("LEGION_MANAFORGE_CRYSTALS_MIGRATION");
        Require(migration, "The repaired crystal loot test requires its migration");
        ApplyQuestLootMigration(migration);
    }
    for (auto const& route : ManaforgeRoutes)
    {
        auto const loot = WorldDatabase.Query(Trinity::StringFormat(
            "SELECT Chance,QuestRequired,MinCount,MaxCount FROM creature_loot_template WHERE Entry=%u AND Item=%u",
            route.Overseer, route.Crystal).c_str());
        Require(loot && loot->GetRowCount() == 1 && loot->Fetch()[1].GetBool() && loot->Fetch()[2].GetUInt32() == 1 &&
            loot->Fetch()[3].GetUInt32() == 1, "The original overseer must have exactly one quest-only crystal");
        Require((loot->Fetch()[0].GetFloat() == 100.0f) == (mode == CrystalLootMode::Repaired),
            "Only repaired overseer loot must guarantee a crystal");
    }
    if (mode == CrystalLootMode::Baseline)
        // Make the original abandonment case deterministic without changing the cleanup data.
        WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry IN(20397,20416,20435,20685)");
}

void LoadManaforges(CrystalLootMode mode)
{
    for (uint32 id : {35016,35176,35031})
    {
        auto* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell != nullptr, "Missing a native Manaforge spell");
        std::cout << "CASE repair spell=" << id << " duration=" << spell->GetDuration() << " channel=" << spell->IsChanneled()
            << " cast=" << spell->CalcCastTime() << " range=" << spell->GetMaxRange(spell->IsPositive()) << std::endl;
        for (auto effect : spell->Effects)
            if (effect && effect->IsEffect())
                std::cout << "CASE repair effect=" << uint32(effect->EffectIndex) << " type=" << effect->Effect << " aura=" << effect->ApplyAuraName
                    << " period=" << effect->Amplitude << " targets=" << effect->TargetA.GetTarget() << "," << effect->TargetB.GetTarget()
                    << " trigger=" << effect->TriggerSpell << std::endl;
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN"
            "(10193,10194,10198,10200,10245,10299,10321,10322,10323,10328,10329,10330,10338,10365,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10299,10321,10322,10323,10329,10330,10338,10365,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 "
        "AND guid IN(23401,23403,24615,25552,25553,25554,25555,25556,25993,26017,26029,26604)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=530 AND guid IN(9991,10190,10440,10441)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN"
        "(10299,10321,10322,10323,10329,10330,10338,10365)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN"
        "(10299,10321,10322,10323,10329,10330,10338,10365)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(8036,8113,8115,8116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(8036,8113,8115,8116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(9922,10045)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(8036,8113,8115,8116) OR SourceTypeOrReferenceId IN(19,20) "
        "AND SourceEntry IN(10299,10321,10322,10323,10329,10330,10338,10365) OR SourceTypeOrReferenceId=13 AND SourceEntry IN(35016,35176)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(20209,20417,20418,20440)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(35016,35176)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0,ExclusiveGroup=0 WHERE ID IN(10193,10194,10198,10200,10245,10328)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(10193,10194,10198,10200,10245,10328)");
    if (mode != CrystalLootMode::InventoryOnly)
        LoadManaforgeCrystalLoot(mode);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    if (WorldDatabase.Query("SELECT 1 FROM creature_text LIMIT 1"))
        sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    bool const repairScripts = bool(WorldDatabase.Query("SELECT 1 FROM spell_script_names LIMIT 1"));
    if (repairScripts)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_netherstorm();
    sScriptMgr->SwapScriptContext(true);
    if (repairScripts)
        sScriptDataStore->ValidateSpellScripts();
    if (mode != CrystalLootMode::InventoryOnly)
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The overseers' real loot tables must load");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void ClickManaforge(LootPlayer& player, GameObject& console)
{
    MovePlayer(player, console);
    WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
    click.Guid = console.GetGUID();
    player.GetSession()->HandleGameObjectUse(click);
}

void SelectManaforge(LootPlayer& player, GameObject& console)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = console.GetGUID();
    select.GossipID = console.GetGOInfo()->questgiver.gossipID;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

bool AdvanceManaforge(LootPlayer& player, Creature& controller, Creature& repairTarget, uint32 quest, bool defend)
{
    bool channeled = false;
    bool petInterrupted = false;
    uint32 const technicianEntry = controller.GetEntry() == 20440 ? 20438 : 20218;
    uint32 const spell = technicianEntry == 20438 ? 35176 : 35016;
    for (uint32 elapsed = 0; elapsed < 125000 && !controller.IsDespawn() &&
        player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        controller.Update(100);
        std::list<Creature*> technicians;
        controller.GetCreatureListWithEntryInGrid(technicians, technicianEntry, 75.0f);
        for (Creature* technician : technicians)
        {
            TempSummon* summon = technician->ToTempSummon();
            if (!summon || summon->GetSummonerGUID() != controller.GetGUID() || !technician->IsAlive() || technician->IsDespawn())
                continue;
            technician->Update(100);
            if (!repairTarget.HasAura(spell, technician->GetGUID()))
                continue;
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, controller.GetEntry()),
                "Starting an actual repair channel must not fail the quest or award credit");
            if (!channeled)
            {
                std::cout << "CASE first active repair t=" << elapsed << " quest=" << quest << " spell=" << spell
                    << " pos=" << technician->GetPositionX() << ',' << technician->GetPositionY() << " defended=" << defend << '\n';
                Require(elapsed < (technicianEntry == 20438 ? 18000u : 22000u),
                    "At least one technician from the first wave must begin the real channel");
            }
            channeled = true;
            if (!defend)
                continue;
            if (!petInterrupted)
            {
                ResearchPet pet(player, *player.GetMap());
                pet.setFaction(player.getFaction());
                Require(technician->GetHealth() > 1, "The technician must survive the initial interruption");
                pet.DealDamage(technician, 1);
                Require(technician->IsAlive() && !repairTarget.HasAura(spell, technician->GetGUID()),
                    "Real pet damage must interrupt an active channel before a lethal hit");
                pet.DealDamage(technician, std::max(technician->GetHealth(), technician->GetHealth(&pet)));
                petInterrupted = true;
            }
            else
                player.DealDamage(technician, std::max(technician->GetHealth(), technician->GetHealth(&player)));
            Require(!technician->IsAlive() && !repairTarget.HasAura(spell, technician->GetGUID()),
                "A technician's real death cannot leave a completed repair channel");
        }
        (player.GetMap()->*Access(ManaforgeMoveQueueTag{}))();
        repairTarget.Update(100);
        Tick(player, 100);
    }
    return channeled;
}

void LootManaforgeCrystal(LootPlayer& player, ManaforgeRoute const& route, bool eligible, bool petFinisher)
{
    auto& overseer = PlacedCreature(*player.GetMap(), route.Overseer, route.OverseerSpawn);
    if (!overseer.IsAlive())
        Respawn(overseer);
    MovePlayer(player, overseer);
    if (petFinisher)
    {
        ResearchPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        Defeat(overseer, player, pet);
    }
    else
        Defeat(overseer, player, player);
    Require(!player.HasItemCount(route.Crystal), "The real killing blow must leave the crystal on the corpse");
    Require(LootQuestItem(player, overseer, route.Crystal) == eligible && player.GetItemCount(route.Crystal) == uint32(eligible),
        "Only an eligible player should loot one crystal from the original overseer");
    if (eligible)
        Require(!LootQuestItem(player, overseer, route.Crystal), "Repeated looting cannot duplicate a crystal");
}

void CheckManaforge(ManaforgeRoute const& route, bool original, CrystalLootMode mode)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    GameObject& console = PlacedObject(map, route.Spawn);
    Creature& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    uint32 const repairSpawn = route.Controller == 20209 ? 25552 : route.Controller == 20417 ? 25553 :
        route.Controller == 20418 ? 25554 : 25555;
    Creature& repairTarget = PlacedCreature(map, 20226, repairSpawn);
    Creature* upperTarget = route.Controller == 20440 ? &PlacedCreature(map, 20226, 25556) : nullptr;
    Require(console.GetEntry() == route.Console, "The route must use its original shutdown console");
    LootPlayer player(Session(), map, 10321000 + route.Quest, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(route.Faction), 9000);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original Manaforge offer must check its prerequisite");
    if (mode != CrystalLootMode::InventoryOnly)
        LootManaforgeCrystal(player, route, false, false);
    player.SetRewardedQuest(route.Prior);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original Manaforge giver did not accept the route");
    if (!original)
    {
        ClickManaforge(player, console);
        Require(player.PlayerTalkClass->GetGossipMenu().Empty(), "The console must withhold the shutdown option without its crystal");
        SelectManaforge(player, console);
        Require(!console.FindNearestCreature(route.Controller, 35.0f), "A missing crystal cannot be bypassed by selecting a hidden option");
    }
    auto obtainCrystal = [&](bool petFinisher)
    {
        if (mode == CrystalLootMode::InventoryOnly)
            player.AddItem(route.Crystal, 1);
        else
            LootManaforgeCrystal(player, route, true, petFinisher);
    };
    obtainCrystal(true);
    if (mode != CrystalLootMode::InventoryOnly)
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestObjectiveData(route.Quest, route.Controller) == 0, "Picking up the crystal must not shut down the forge");
        Abandon(player, route.Quest);
        if (mode == CrystalLootMode::Baseline)
        {
            Require(player.GetItemCount(route.Crystal) == 1, "The original quest must leave its looted crystal after abandonment");
            std::cout << "COUNTERFACTUAL original Manaforge " << route.Quest << " leaves the looted crystal after abandonment\n";
            return;
        }
        Require(!player.HasItemCount(route.Crystal, 1, true), "Abandonment must remove the looted crystal");
        Accept(player, giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "A new acceptance must start without the previous crystal");
        obtainCrystal(false);
    }
    ClickManaforge(player, console);
    auto* controller = console.FindNearestCreature(route.Controller, 35.0f);
    if (original)
    {
        Require(controller, "The raw click must reproduce the old start before any emergency shutdown selection");
        std::cout << "EXPECTED_BROKEN " << route.Quest << " the original console starts the shutdown on menu opening\n";
        return;
    }
    Require(!controller, "Opening the genuine gossip may not start a shutdown");
    Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "The genuine shutdown option must be prepared for an eligible player");
    SelectManaforge(player, console);
    controller = console.FindNearestCreature(route.Controller, 35.0f);
    Require(controller && controller->ToTempSummon() && controller->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
        console.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE), "Only the selected option may publish and lock the real controller");
    ClickManaforge(player, console);
    SelectManaforge(player, console);
    std::list<Creature*> controllers;
    console.GetCreatureListWithEntryInGrid(controllers, route.Controller, 35.0f);
    Require(controllers.size() == 1, "A second click or repeated selection may not create a second controller");

    if (route.Quest == 10299)
    {
        WorldPackets::Quest::QuestLogRemoveQuest cancel{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        cancel.Entry = player.FindQuestSlot(route.Quest);
        player.GetSession()->HandleQuestLogRemoveQuest(cancel);
        controller->Update(500);
        console.Update(500);
        Require(controller->IsDespawn() && !console.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE),
            "Abandoning the accepted attempt must release its controller and unlock the same console");
        map.RemoveAllObjectsInRemoveList();
        Accept(player, giver, route.Quest);
        if (!player.HasItemCount(route.Crystal))
            obtainCrystal(true);
        ClickManaforge(player, console);
        SelectManaforge(player, console);
        controller = console.FindNearestCreature(route.Controller, 35.0f);
        Require(controller && !controller->IsDespawn(), "A new acceptance must permit a new shutdown attempt");
    }

    if (route.Faction == 932)
    {
        Require(AdvanceManaforge(player, *controller, repairTarget, route.Quest, false),
            "An unopposed technician must reach the native repair target and start its channel");
        std::cout << "CASE repair result quest=" << route.Quest << " status=" << unsigned(player.GetQuestStatus(route.Quest))
            << " credit=" << player.GetQuestObjectiveData(route.Quest, route.Controller) << " despawn=" << controller->IsDespawn()
            << " busy=" << console.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) << std::endl;
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_FAILED && !player.GetQuestObjectiveData(route.Quest, route.Controller) &&
            !player.HasItemCount(route.Crystal) && !console.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && controller->IsDespawn() &&
            !repairTarget.FindNearestGameObject(184954, 3.0f),
            "Only the completed unopposed repair should fail the original quest and free the console");
        map.RemoveAllObjectsInRemoveList();
        Abandon(player, route.Quest);
        Accept(player, giver, route.Quest);
        if (!player.HasItemCount(route.Crystal))
            obtainCrystal(false);
        ClickManaforge(player, console);
        SelectManaforge(player, console);
        controller = console.FindNearestCreature(route.Controller, 35.0f);
        Require(controller && !controller->IsDespawn(), "A failed repair encounter must admit a new attempt");
    }

    bool const channeled = AdvanceManaforge(player, *controller, repairTarget, route.Quest, true);
    Require(channeled && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(route.Quest, route.Controller) == 1 && player.HasItemCount(route.Crystal) &&
        !console.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE), "Defending the actual repair channel must allow one terminal shutdown and release the console");
    GameObject* smoke = repairTarget.FindNearestGameObject(184954, 3.0f);
    Require(smoke && smoke->isSpawned() && smoke->GetSummonerGUID() == repairTarget.GetGUID(),
        "A successful shutdown must publish smoke from its placed forge marker");
    if (upperTarget)
    {
        GameObject* upperSmoke = upperTarget->FindNearestGameObject(184954, 3.0f);
        Require(upperSmoke && upperSmoke->isSpawned() && upperSmoke->GetSummonerGUID() == upperTarget->GetGUID(),
            "Manaforge Ara must also publish smoke from the original upper marker");
    }
    Reward(player, giver, route.Quest);
    if (mode == CrystalLootMode::Repaired)
        Require(!player.HasItemCount(route.Crystal, 1, true), "The native reward must consume the one looted crystal");
    std::cout << "PASS Manaforge " << route.Quest << " crystal-gated gossip, actual channel, pet interruption, shutdown and turn-in\n";
}

void CheckManaforgeReputationSwitch()
{
    auto const& aldor = ManaforgeRoutes[0];
    auto const& scryers = ManaforgeRoutes[1];
    Map map(MapId, 301, 0, DIFFICULTY_NONE);
    auto& karja = PlacedCreature(map, aldor.Giver, aldor.GiverSpawn);
    auto& thalodien = PlacedCreature(map, scryers.Giver, scryers.GiverSpawn);
    LootPlayer player(Session(), map, 10332029, karja.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    auto& reputation = player.GetReputationMgr();
    auto const* aldorFaction = sFactionStore.LookupEntry(aldor.Faction);
    auto const* scryerFaction = sFactionStore.LookupEntry(scryers.Faction);
    reputation.SetReputation(aldorFaction, 9000);
    player.SetRewardedQuest(aldor.Prior);
    Accept(player, karja, aldor.Quest);
    Require(player.GetQuestStatus(aldor.Quest) == QUEST_STATUS_INCOMPLETE, "The original Aldor route must be accepted");
    LootManaforgeCrystal(player, aldor, true, true);

    reputation.SetReputation(aldorFaction, -6000);
    reputation.SetReputation(scryerFaction, 9000);
    player.SetRewardedQuest(scryers.Prior);
    Accept(player, thalodien, scryers.Quest);
    Require(player.GetQuestStatus(aldor.Quest) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestStatus(scryers.Quest) == QUEST_STATUS_INCOMPLETE, "A reputation switch may retain the older accepted route");
    Abandon(player, aldor.Quest);
    Require(!player.HasItemCount(aldor.Crystal, 1, true) && player.GetQuestStatus(scryers.Quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(scryers.Quest, scryers.Controller), "Abandonment removes the crystal while preserving the other assignment");
    LootManaforgeCrystal(player, scryers, true, false);
    Abandon(player, scryers.Quest);
    Require(!player.HasItemCount(scryers.Crystal, 1, true), "The remaining branch removes the replenished crystal on abandonment");
    std::cout << "PASS Manaforge reputation switch preserves the other accepted assignment and its crystal loot eligibility\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false, closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Netherstorm fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        closeLogin = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        closeCharacters = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        sWorld->setRate(RATE_CREATURE_AGGRO, sConfigMgr->GetFloatDefault("Rate.Creature.Aggro", 1.0f));
        sWorld->setFloatConfig(CONFIG_THREAT_RADIUS, sConfigMgr->GetFloatDefault("ThreatRadius", 60.0f));
        GameTime::UpdateGameTimers();
        if (sConfigMgr->GetBoolDefault("NativeManaforges.Test", false))
        {
            LoadGameObjectModelList(argv[2]);
            HashMapHolder<GameObject>::SetSize(1024);
            auto const* crystalMode = std::getenv("LEGION_MANAFORGE_CRYSTALS_MODE");
            auto const mode = !crystalMode ? CrystalLootMode::InventoryOnly :
                std::string_view(crystalMode) == "baseline" ? CrystalLootMode::Baseline : CrystalLootMode::Repaired;
            bool const original = sConfigMgr->GetBoolDefault("NativeManaforges.Original", false);
            Require(!original || mode == CrystalLootMode::InventoryOnly, "The legacy gossip baseline is separate from crystal loot");
            LoadManaforges(mode);
            if (original)
                CheckManaforge(ManaforgeRoutes[0], true, mode);
            else
                for (auto const& route : ManaforgeRoutes)
                    CheckManaforge(route, false, mode);
            if (mode == CrystalLootMode::Repaired)
                CheckManaforgeReputationSwitch();
        }
        else
        {
            LoadNetherstorm();
            bool const original = sConfigMgr->GetBoolDefault("NativeNetherstormTransforms.Original", false);
            CheckBatteries(original);
            if (!original)
                CheckFlora();
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
#endif
