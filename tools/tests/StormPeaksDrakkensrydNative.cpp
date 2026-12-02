#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "MoveSpline.h"
#include "CellImpl.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "GridNotifiersImpl.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "PoolMgr.h"
#include "ScriptsData.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointManager.h"

void AddSC_storm_peaks();
void AddSC_quest_spell_scripts();
void AddSC_terokkar_forest();
void AddSC_nagrand();
struct DrakkensrydMoveQueueTag { using Type = void (Map::*)(); friend Type Access(DrakkensrydMoveQueueTag); };
template struct FixtureAccess<DrakkensrydMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;
struct SarthisScriptQueueTag { using Type = void (Map::*)(); friend Type Access(SarthisScriptQueueTag); };
template struct FixtureAccess<SarthisScriptQueueTag, &Map::ScriptsProcess>;
struct DrakkensrydGroupGuidTag { using Type = ObjectGuid Group::*; friend Type Access(DrakkensrydGroupGuidTag); };
template struct FixtureAccess<DrakkensrydGroupGuidTag, &Group::m_guid>;

namespace
{
constexpr uint32 StormPeaksMap = 571;
constexpr uint32 Drakkensryd = 12886, Gretta = 29796, TrialDrake = 29679, Harpoon = 41058;
constexpr uint32 Disguise = 55012, Appearance = 72914, CroneBargain = 12841;
constexpr uint32 HyldsmeetDrake = 29625, Rider = 29694, HarpoonCast = 54933, RiderCredit = 29800;
constexpr uint32 Ornament = 29754, Thorim = 29445, SiblingRivalry = 13064;

void LoadKingOfTheMountain()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13280,13283,13293,13296,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13280,13283,13293,13296,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(64506,64579,64668,64816,67916)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid=27110");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13280,13283)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13280,13283)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(4338,59643) OR SourceTypeOrReferenceId=16 AND SourceEntry IN(31784,31785) "
        "OR SourceTypeOrReferenceId=18 AND SourceGroup IN(31736,31770,31784,31785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(31736,31770,31784,31785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(31784,31785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(31784,31785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(4336,4338,59643)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0,PrevQuestID=0 WHERE ID IN(13293,13296)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (WorldDatabase.Query("SELECT 1 FROM vehicle_template_accessory LIMIT 1"))
        sObjectMgr->LoadVehicleTemplateAccessories();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_quest_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
}

void PrintJumpbotSpells()
{
    for (uint32 id : {4336,4338,4339,4340,4341,4342,59592,59593,59642,59643,59654,59656})
    {
        auto* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell != nullptr, "Missing a native Jumpbot spell");
        std::cout << "CASE spell=" << id << " focus=" << spell->CastingReq.RequiresSpellFocus << " duration=" << spell->GetDuration()
            << " cast=" << spell->CalcCastTime() << " range=" << spell->GetMaxRange(spell->IsPositive()) << '\n';
        for (auto effect : spell->Effects)
            if (effect && effect->IsEffect())
                std::cout << "CASE effect=" << uint32(effect->EffectIndex) << " type=" << effect->Effect << " aura=" << effect->ApplyAuraName
                    << " targets=" << effect->TargetA.GetTarget() << "," << effect->TargetB.GetTarget()
                    << " misc=" << effect->MiscValue << "," << effect->MiscValueB << " trigger=" << effect->TriggerSpell << '\n';
    }
}

void CheckKingOfTheMountain(bool original, bool horde)
{
    uint32 const quest = horde ? 13283 : 13280;
    uint32 const plant = horde ? 59643 : 4338;
    uint32 const standard = horde ? 59642 : 4339;
    uint32 const jumpbot = horde ? 31785 : 31784;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? PlacedCreature(map, 31781, 64816) : PlacedCreature(map, 31776, 64668);
    Creature& source = horde ? PlacedCreature(map, 31770, 64506) : PlacedCreature(map, 31736, 67916);
    GameObject& summit = PlacedObject(map, 27110);
    Creature& marker = PlacedCreature(map, 23837, 64579);
    LootPlayer player(Session(), map, quest * 1000 + 1, giver.GetPosition());
    InitializePlayer(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(77);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The original Jumpbot offer requires its quest prerequisite");
    if (!original)
    {
        MovePlayer(player, source);
        Require(!source.HandleSpellClick(&player), "A Jumpbot source must require the active faction quest");
    }
    player.SetRewardedQuest(horde ? 13293 : 13296);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction giver must admit the original quest");
    MovePlayer(player, source);
    Require(source.HandleSpellClick(&player), "The original Jumpbot must offer the native click action");
    for (uint32 elapsed = 0; elapsed < 1800 && !player.GetVehicle(); elapsed += 50)
        Tick(player, 50);
    Creature* bot = player.GetVehicleCreatureBase();
    std::cout << "CASE Jumpbot quest=" << quest << " seat=" << bool(bot) << " phase=" << source.GetPhaseMask() << std::endl;
    if (original && horde)
    {
        Require(!bot, "The original Horde click must fail to provide the driver's seat");
        std::cout << "EXPECTED_BROKEN 13283 the placed source cannot board the Horde player\n";
        return;
    }
    Require(bot && bot->GetEntry() == jumpbot && bot->GetVehicleKit()->GetPassenger(0) == &player,
        "The original click must summon and board the faction Jumpbot in seat 0");
    Require(summit.GetEntry() == 193565 && marker.GetDistance(&summit) < 3.0f, "The summit's native skulls and marker must be present");
    SpellCastResult const atBase = bot->CastSpell(bot, plant, false);
    int32 const creditAtBase = player.GetQuestObjectiveData(quest, 31766);
    if (original)
    {
        Require(!bot->GetVehicleKit()->GetPassenger(1), "The original data must lack the rocket accessory");
        std::cout << "EXPECTED_BROKEN " << quest << " original Jumpbot lacks its rocket accessory, base cast=" << atBase
            << " credit=" << creditAtBase << '\n';
        if (creditAtBase)
        {
            player.ExitVehicle();
            return;
        }
    }
    else
    {
        Require(!creditAtBase && atBase != SPELL_CAST_OK, "The standard must require the real summit");
        if (Creature* accessory = bot->FindNearestCreature(31801, 10.0f))
            for (uint32 elapsed = 0; elapsed < 500 && !bot->GetVehicleKit()->GetPassenger(1); elapsed += 50)
                accessory->Update(50);
        Unit* rocket = bot->GetVehicleKit()->GetPassenger(1);
        Require(rocket && rocket->GetEntry() == 31801 && bot->HasAura(4341), "The original rocket and attack aura must be on the vehicle");
        Require(bot->CastSpell(bot, 4336, false) == SPELL_CAST_OK, "The Jumpbot must use its native jump");
        for (uint32 elapsed = 0; elapsed < 500 && !rocket->HasAura(4340); elapsed += 50)
            bot->Update(50);
        Require(rocket->HasAura(4340) && !player.GetQuestObjectiveData(quest, 31766), "A native jump must fire the rocket without planting a standard");
        bot->StopMoving();
    }
    map.CreatureRelocation(bot, summit.GetPositionX(), summit.GetPositionY(), summit.GetPositionZ(), summit.GetOrientation());
    (map.*Access(DrakkensrydMoveQueueTag{}))();
    bot->GetVehicleKit()->RelocatePassengers();
    SpellCastResult const onSummit = bot->CastSpell(bot, plant, false);
    for (uint32 elapsed = 0; elapsed < 1500; elapsed += 50)
        bot->Update(50);
    if (original)
    {
        Require(!marker.HasAura(standard), "The original planting script lacks its standard state");
        std::cout << "EXPECTED_BROKEN " << quest << " original summit cast=" << onSummit << " credit="
            << player.GetQuestObjectiveData(quest, 31766) << " without a planted flag\n";
    }
    else
    {
        Require(onSummit == SPELL_CAST_OK && marker.HasAura(standard) && player.GetQuestObjectiveData(quest, 31766) == 1 &&
            player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "Only the real summit cast must plant the flag and complete the quest");
        Require(bot->CastSpell(bot, plant, false) != SPELL_CAST_OK && player.GetQuestObjectiveData(quest, 31766) == 1,
            "A repeat standard spell cannot award a second objective");
    }
    player.ExitVehicle();
    if (!original)
    {
        ChooseReward(player, giver, quest);
        Require(player.IsQuestDailyRewarded(quest) && player.GetQuestStatus(quest) == QUEST_STATUS_REWARDED,
            "The original faction NPC must record the daily reward");
        MovePlayer(player, source);
        Require(!source.HandleSpellClick(&player), "A daily reward must close the original Jumpbot source");
        std::cout << "PASS " << quest << " native summon, driver seat, summit restriction, planted standard and turn-in\n";
    }
}

void LoadHodirMaterials()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12924,12975,12976,13001,13009,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12924,12975,12976,13001,13009,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND "
        "(guid IN(136324,136330,136331) OR id=30260)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND "
        "(id IN(192081,192082) OR id BETWEEN 192187 AND 192192)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12975,13001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12975,13001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=55858 AND area IN(4437,4438,4440,4455)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(25677,25695)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=30260 AND Item=42542");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=42542");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=13009");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=13009");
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
    if (WorldDatabase.Query("SELECT 1 FROM gameobject LIMIT 1"))
        sObjectMgr->LoadGameobjects();
    if (WorldDatabase.Query("SELECT 1 FROM spell_area LIMIT 1"))
        sSpellMgr->LoadSpellAreas();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 2 &&
        (LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "Original Hodir quest loot did not load");
}

bool TakeHodirLoot(LootPlayer& player, Loot& loot, uint32 itemId)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto item = std::find_if(response.Items.begin(), response.Items.end(), [itemId](auto const& slot) { return slot.Loot.ItemID == itemId; });
    if (item == response.Items.end())
        return false;
    auto count = player.GetItemCount(itemId);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), item->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(itemId) == count + 1, "Native Hodir loot storage did not award the actual quest item");
    return true;
}

void CheckHodirMaterials(bool baseline)
{
    constexpr uint32 ForgingAnAlliance = 12924, FrostGiants = 55858, Memoriam = 12975, Raising = 13001;
    constexpr uint32 Fragment = 42162, Shard = 42541, Hide = 42542, HodirFaction = 1119;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    Creature& king = PlacedCreature(map, 30105, 136331);
    Creature& lorekeeper = PlacedCreature(map, 30252, 136324);
    Creature& njormeld = PlacedCreature(map, 30127, 136330);
    LootPlayer player(Session(), map, 75, king.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(HodirFaction), 9000);
    auto visit = [&](uint32 area)
    {
        player.UpdateZone(67, area);
        player.GetPhaseMgr().Update();
    };
    visit(4438);
    Require(!player.HasAura(FrostGiants) && king.InSamePhase(&player) && !lorekeeper.InSamePhase(&player),
        "Dun Niffelem's Frost Giants phase must remain gated on Forging an Alliance");
    player.AddQuest(sQuestDataStore->GetQuestTemplate(ForgingAnAlliance), nullptr);
    visit(4438);
    if (baseline)
    {
        Require(!player.HasAura(FrostGiants) && !njormeld.InSamePhase(&player) && !sObjectMgr->GetGOData(480250) &&
            !sObjectMgr->GetGOData(480267) && !sObjectMgr->GetCreatureData(480280),
            "Expected pre-repair failure: the absent phase gates both the turn-in and the three missing collection sources");
        std::cout << "PASS counterfactual: native Frost Giants phase and three material sources are absent\n";
        return;
    }
    Require(player.HasAura(FrostGiants) && player.GetPhaseMask() == 4 && njormeld.InSamePhase(&player) &&
        king.InSamePhase(&player) && lorekeeper.InSamePhase(&player), "An active Forging an Alliance must reach both the original turn-in and questgivers");
    Abandon(player, ForgingAnAlliance);
    visit(4438);
    Require(!player.HasAura(FrostGiants) && !njormeld.InSamePhase(&player) && king.InSamePhase(&player),
        "Abandoning the prerequisite must remove the phase without hiding the king");
    player.SetRewardedQuest(ForgingAnAlliance);
    visit(4438);
    Accept(player, king, Memoriam);
    Accept(player, lorekeeper, Raising);
    Require(player.GetQuestStatus(Memoriam) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Raising) == QUEST_STATUS_INCOMPLETE,
        "Both original material quests must be accepted in Dun Niffelem");

    auto collect = [&](uint32 start, uint32 end, uint32 area, uint32 itemId, uint32 count)
    {
        for (auto spawn = start; spawn < end && player.GetItemCount(itemId) < count; ++spawn)
        {
            auto& chest = PlacedObject(map, spawn);
            map.PlayerRelocation(&player, chest.GetPositionX(), chest.GetPositionY(), chest.GetPositionZ(), chest.GetOrientation());
            visit(area);
            Require(player.HasAura(FrostGiants) && chest.InSamePhase(&player), "The real material node must be reachable in the Frost Giants phase");
            for (uint32 elapsed = 0; chest.getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
                chest.Update(500);
            Require(player.CastSpell(&chest, 3365, false) == SPELL_CAST_OK, "The original material node must accept Opening");
            Tick(player, 6000);
            Require(player.GetLootGUID() == chest.GetGUID() && chest.getLootState() == GO_ACTIVATED, "The material node must be actually opened");
            TakeHodirLoot(player, chest.loot, itemId);
            player.GetSession()->DoLootRelease(chest.GetGUID());
        }
        Require(player.GetItemCount(itemId) == count, "The original material nodes did not fill the quest objective");
    };
    collect(480250, 480267, 4440, Fragment, 8);
    collect(480267, 480273, 4455, Shard, 3);
    Require(player.GetQuestStatus(Memoriam) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(Raising) == QUEST_STATUS_INCOMPLETE,
        "Fragments finish In Memoriam and shards alone cannot finish Raising Hodir's Spear");
    for (uint32 i = 0; i < 3; ++i)
    {
        auto& mammoth = PlacedCreature(map, 30260, 480280 + i);
        map.PlayerRelocation(&player, mammoth.GetPositionX(), mammoth.GetPositionY(), mammoth.GetPositionZ(), mammoth.GetOrientation());
        visit(mammoth.GetCreatureData()->areaId);
        Require(mammoth.InSamePhase(&player), "The real Stoic Mammoth must share the Frost Giants phase");
        if (i == 1)
        {
            player.DealDamage(&mammoth, 1);
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.SetPhaseMask(player.GetPhaseMask(), true);
            pet.DealDamage(&mammoth, std::max(mammoth.GetHealth(), mammoth.GetHealth(&pet)));
        }
        else
            player.DealDamage(&mammoth, std::max(mammoth.GetHealth(), mammoth.GetHealth(&player)));
        Require(!mammoth.IsAlive() && mammoth.GetLootRecipient() == &player,
            Trinity::StringFormat("Mammoth %u did not die with the original owner tap (health %llu, tap %u)", i,
                static_cast<unsigned long long>(mammoth.GetHealth()), unsigned(mammoth.hasLootRecipient())).c_str());
        player.SendLoot(mammoth.GetGUID(), LOOT_CORPSE);
        Require(TakeHodirLoot(player, mammoth.loot, Hide), "The real Stoic Mammoth corpse must yield its quest hide");
        player.GetSession()->DoLootRelease(mammoth.GetGUID());
    }
    visit(4438);
    Reward(player, king, Memoriam);
    Reward(player, lorekeeper, Raising);
    visit(4430);
    Require(!player.HasAura(FrostGiants), "Leaving the three collection and questgiver areas must remove their Frost Giants aura");
    std::cout << "PASS 12975/13001 native Forging an Alliance phasing, eight horn fragments, three cave shards, player/pet hides and both rewards\n";
}

void LoadIcecrownOpportunity()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13258,13259,13262,13263,13282,13386,13387,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(13263,13282,13387)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0,PrevQuestID=IF(ID IN(13282,13386),0,PrevQuestID) "
        "WHERE ID IN(13263,13282,13386,13387)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=13387 WHERE ID=13386");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13258,13259,13262,13263,13282,13386,13387,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND areaId=4522 "
        "AND id IN(31411,31413,31440,31444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid=27348");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13259,13262,13387)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13258,13259,13386,13387)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=13263");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=13262");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=59087 AND area=4522");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=31413 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE entry=31413");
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
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    if (WorldDatabase.Query("SELECT 1 FROM spell_area LIMIT 1"))
    {
        sSpellMgr->LoadSpellAreas();
        sSmartScriptMgr->LoadSmartAIFromDB();
    }
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 16, "Original Hulking Horror loot must load");
}

void CheckIcecrownOpportunity(bool baseline)
{
    constexpr uint32 Opportunity = 13258, Superiority = 13259, BlowItUp = 13262, ReturnToSurface = 13282;
    constexpr uint32 HordePhase = 59087, Kregga = 31440, HordeHorror = 31413, AllianceHorror = 31411;
    Position const site{5907.3f, 1998.58f, 517.166f, 2.79253f};
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& allianceGiver = PlacedCreature(map, 31444, 67371);
    auto& bombs = PlacedObject(map, 27348);
    auto visit = [](LootPlayer& player, uint32 area)
    {
        player.UpdateZone(210, area);
        player.GetPhaseMgr().Update();
    };
    LootPlayer horde(Session(), map, 81, site);
    InitializePlayer(horde, RACE_ORC);
    horde.SetLevel(70);
    visit(horde, 4522);
    Require(!horde.HasAura(HordePhase) && allianceGiver.InSamePhase(&horde), "The work site must retain its base phase before Opportunity");
    auto* entry = sQuestDataStore->GetQuestTemplate(Opportunity);
    horde.AddQuest(entry, nullptr); // The actual shipboard offer is the test's starting prerequisite.
    Require(horde.CanCompleteQuest(Opportunity), "The original Opportunity quest has no intermediate counter");
    horde.CompleteQuest(Opportunity);
    visit(horde, 4522);
    if (baseline)
    {
        Require(!horde.HasAura(HordePhase) && !sObjectMgr->GetCreatureData(480360) && !sObjectMgr->GetCreatureData(480361),
            "Expected pre-repair failure: the Icecrown field is missing the Horde phase, receiver and enemies");
        std::cout << "PASS counterfactual: native Opportunity can enter but its original receiver and enemy phase are absent\n";
        return;
    }
    auto& receiver = PlacedCreature(map, Kregga, 480360);
    Require(horde.HasAura(HordePhase) && horde.GetPhaseMask() == 8 && receiver.InSamePhase(&horde) &&
        !allianceGiver.InSamePhase(&horde) && bombs.InSamePhase(&horde), "The authored Horde phase must expose the correct receiver and shared bomb stack");
    Accept(horde, receiver, Superiority);
    Require(horde.GetQuestStatus(Superiority) == QUEST_STATUS_NONE, "Kregga must gate the next quest on Opportunity's actual reward");
    Reward(horde, receiver, Opportunity);
    Accept(horde, receiver, Superiority);
    Require(horde.GetQuestStatus(Superiority) == QUEST_STATUS_INCOMPLETE, "Kregga must offer Establishing Superiority after Opportunity");

    LootPlayer alliance(Session(), map, 82, allianceGiver.GetPosition());
    InitializePlayer(alliance, RACE_HUMAN);
    alliance.SetLevel(70);
    alliance.SetRewardedQuest(13386);
    visit(alliance, 4522);
    Accept(alliance, allianceGiver, 13387);
    Require(alliance.GetQuestStatus(13387) == QUEST_STATUS_INCOMPLETE && !alliance.HasAura(HordePhase) &&
        !receiver.InSamePhase(&alliance) && bombs.InSamePhase(&alliance), "The original Alliance offer and shared bomb stack must stay in the base phase");
    for (uint32 count = 0; count < 10; ++count)
    {
        auto& horror = PlacedCreature(map, HordeHorror, 480361 + count);
        map.PlayerRelocation(&horde, horror.GetPositionX(), horror.GetPositionY(), horror.GetPositionZ(), horror.GetOrientation());
        visit(horde, 4522);
        Require(horror.InSamePhase(&horde) && !horror.InSamePhase(&alliance), "The Horde Horror must be visible only in its original phase");
        if (count == 1)
        {
            horde.DealDamage(&horror, 1);
            ResearchPet pet(horde, map);
            pet.setFaction(horde.getFaction());
            pet.SetPhaseMask(horde.GetPhaseMask(), true);
            pet.DealDamage(&horror, std::max(horror.GetHealth(), horror.GetHealth(&pet)));
        }
        else
            horde.DealDamage(&horror, std::max(horror.GetHealth(), horror.GetHealth(&horde)));
        Tick(horde, 100);
        Tick(alliance, 100);
        Require(!horror.IsAlive() && horde.GetQuestObjectiveData(Superiority, HordeHorror) == int32(count + 1) &&
            alliance.GetQuestObjectiveData(13387, AllianceHorror) == 0,
            Trinity::StringFormat("Horror %u did not award native Horde credit (dead %u, Horde objective %d, Alliance objective %d)",
                count, unsigned(!horror.IsAlive()), horde.GetQuestObjectiveData(Superiority, HordeHorror),
                alliance.GetQuestObjectiveData(13387, AllianceHorror)).c_str());
    }
    Reward(horde, receiver, Superiority);
    Accept(horde, receiver, BlowItUp);
    Require(horde.GetQuestStatus(BlowItUp) == QUEST_STATUS_COMPLETE && bombs.hasInvolvedQuest(BlowItUp),
        "Kregga must direct the player to the exact original Saronite Bomb Stack");
    MovePlayer(horde, bombs);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = BlowItUp;
    reward.QuestGiverGUID = bombs.GetGUID();
    horde.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(horde.GetQuestRewardStatus(BlowItUp) && bombs.hasQuest(13263), "The native bomb stack must reward Blow It Up and retain the next offer");
    visit(horde, 4521);
    Require(!horde.HasAura(HordePhase), "Leaving area 4522 must clear its Horde phase");
    visit(horde, 4522);
    Require(horde.HasAura(HordePhase), "A legitimate return before the chain endpoint must restore the Horde phase");
    horde.SetRewardedQuest(ReturnToSurface);
    visit(horde, 4522);
    Require(!horde.HasAura(HordePhase), "Rewarding Return to the Surface must retire the Horde work-site phase");
    std::cout << "PASS 13258/13259/13262 native Horde arrival phase, Kregga, ten real deaths, bomb-stack reward and Alliance control\n";
}

void LoadFjornsAnvil()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12924,12966,12967,13009,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=13009");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=13009");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(12924,12966,12967,13009,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND "
        "(guid IN(136330,136331) OR (areaId=4495 AND id IN(30099,30120,30123)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND areaId=4495 AND id=192075");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12966,12967)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12924,12966,12967)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(30099,30120,30123,30124)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=30124");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=30123");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE (spell=55858 AND area=4438) OR "
        "(spell IN(55858,61209,55952) AND area=4495)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(30120,30124) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=19 AND SourceEntry=12966) OR (SourceTypeOrReferenceId=18 AND SourceGroup=30123) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry=30120)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger IN(56752,56753)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    if (WorldDatabase.Query("SELECT 1 FROM gameobject LIMIT 1"))
        sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void CheckFjornsAnvil(bool baseline)
{
    constexpr uint32 Forging = 12924, Travel = 12966, Battle = 12967;
    constexpr uint32 FrostGiants = 55858, DetectAnvil = 61209, Snorri = 30123, Mount = 30124, Revenant = 30120;
    constexpr uint32 Credit = 30125, AnvilCredit = 30126, GatherSnow = 56750, ThrowSnowball = 56753;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    Creature& king = PlacedCreature(map, 30105, 136331);
    Creature& townNjormeld = PlacedCreature(map, 30127, 136330);
    LootPlayer player(Session(), map, 77, king.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1119), 9000);
    auto visit = [&](uint32 area)
    {
        player.UpdateZone(67, area);
        player.GetPhaseMgr().Update();
    };
    if (!baseline)
    {
        Accept(player, king, Travel);
        Require(player.GetQuestStatus(Travel) == QUEST_STATUS_NONE, "Jokkum must hold back the anvil dispatch before the alliance quest");
    }
    player.AddQuest(sQuestDataStore->GetQuestTemplate(Forging), nullptr); // Start with Thorim's actual active quest record.
    visit(4438);
    Accept(player, king, Travel);
    Require(player.GetQuestStatus(Travel) == QUEST_STATUS_COMPLETE, "Jokkum must offer the original trip to Njormeld");
    visit(4495);
    if (baseline)
    {
        Require(!player.HasAura(DetectAnvil) && !sObjectMgr->GetCreatureData(480390),
            "Expected pre-repair failure: the anvil receiver and native visibility are absent");
        std::cout << "PASS counterfactual: native You Can't Miss Him has no receiver at Fjorn's Anvil\n";
        return;
    }
    Creature& njormeld = PlacedCreature(map, 30099, 480390);
    Creature& snorri = PlacedCreature(map, Snorri, 480391);
    auto& snow = PlacedObject(map, 480415);
    Require(player.HasAura(FrostGiants) && player.HasAura(DetectAnvil) && njormeld.InSamePhase(&player) && snorri.InSamePhase(&player),
        "The active alliance quest must reveal the original field actors");
    MovePlayer(player, snorri);
    Require(!snorri.HandleSpellClick(&player), "Snorri must reject boarding before Battling the Elements");
    Reward(player, njormeld, Travel);
    Accept(player, njormeld, Battle);
    Require(player.GetQuestStatus(Battle) == QUEST_STATUS_INCOMPLETE, "The field receiver must offer the original battle");

    auto& first = PlacedCreature(map, Revenant, 480392);
    MovePlayer(player, first);
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.SetPhaseMask(player.GetPhaseMask(), true);
        pet.DealDamage(&first, std::max(first.GetHealth(), first.GetHealth(&pet)));
    }
    Tick(player, 200);
    Require(!first.IsAlive() && player.GetQuestObjectiveData(Battle, Credit) == 0, "An unmounted pet kill must not imply a Snorri kill");
    first.Respawn(true, 0);
    first.Respawn();
    Require(first.IsAlive(), "The original revenant must repopulate after the unrelated death");
    MovePlayer(player, snorri);
    Require(snorri.HandleSpellClick(&player), "The accepted player must be able to use the native 55957 spellclick");
    Tick(player, 2500);
    Creature* mount = player.GetVehicleCreatureBase();
    Require(mount && mount->GetEntry() == Mount && mount->ToTempSummon() && mount->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
        mount->GetVehicleKit()->GetPassenger(0) == &player, "The actual Snorri vehicle must board its own rider in seat zero");

    auto moveMount = [&](WorldObject& target)
    {
        map.CreatureRelocation(mount, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        mount->GetVehicleKit()->RelocatePassengers();
    };
    moveMount(snow);
    Require(mount->CastSpell(mount, GatherSnow, false) == SPELL_CAST_OK, "Snorri must gather snow at the original 1575 world focus");
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 10)
        mount->Unit::Update(10);
    Require(mount->HasAura(GatherSnow), "The native spell focus must supply actual snow to Snorri");
    moveMount(first);
    auto const snowball = mount->CastSpell(&first, ThrowSnowball, false);
    Require(snowball == SPELL_CAST_OK, Trinity::StringFormat("Snorri's native snowball must reach a real revenant (result %u)", unsigned(snowball)).c_str());
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 10)
        mount->Unit::Update(10);
    Require(!mount->HasAura(GatherSnow), "The original snowball must consume the gathered snow");

    for (uint32 count = 0; count < 10; ++count)
    {
        auto& revenant = PlacedCreature(map, Revenant, 480392 + count % 5);
        if (count >= 5)
        {
            revenant.Respawn(true, 0);
            revenant.Respawn();
        }
        moveMount(revenant);
        if (revenant.IsAlive())
            mount->DealDamage(&revenant, std::max(revenant.GetHealth(), revenant.GetHealth(mount)));
        Tick(player, 200);
        Require(!revenant.IsAlive() && player.GetQuestObjectiveData(Battle, Credit) == int32(count + 1),
            Trinity::StringFormat("Native Snorri kill %u did not award its real rider one credit (current %d)",
                count + 1, player.GetQuestObjectiveData(Battle, Credit)).c_str());
    }
    player.ExitVehicle();
    Tick(player, 500);
    Reward(player, njormeld, Battle);
    Require(player.GetQuestStatus(Forging) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Forging, AnvilCredit) == 1,
        "The original 55960 reward cast must complete the anvil objective exactly once");
    Reward(player, townNjormeld, Forging);
    visit(4495);
    Require(player.HasAura(55952) && !player.HasAura(DetectAnvil), "The alliance award must leave the field in its native Fjorn's Anvil phase");
    std::cout << "PASS 12966/12967/12924 original anvil receiver, native Snorri and real credit spell chain to Dun Niffelem\n";
}

void LoadKrolmir(bool baseline, bool terrace)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13010,13051,13057,30052%s)",
            table, table, terrace ? ",13005,13035,13047,29861" : "").c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=13051");
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13010,13051,13057,30052%s)", terrace ? ",13005,13035,13047,29861" : "").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=571 AND guid IN(42783,136331%s)", terrace ? ",480397" : "").c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(13010,13057%s)", terrace ? ",13005,13035,13047" : "").c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(13010%s)", terrace ? ",13057,13005,13035,13047" : "").c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu "
        "WHERE MenuID IN(9899,9900%s)", terrace ? ",10109" : "").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(9899,9900)");
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text "
        "WHERE ID IN(13747,13749%s)", terrace ? ",14034" : "").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=30105 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup IN(9899,9900)");
    if (baseline)
    {
        // Pin the original gossip so the expected failure stays reproducible
        // after the matching SQL has been installed in the fixture database.
        WorldDatabase.DirectExecute("DELETE FROM conditions");
        WorldDatabase.DirectExecute("UPDATE smart_scripts SET link=2 WHERE id=1 AND action_type=11 AND action_param1=61319");
        WorldDatabase.DirectExecute("DELETE FROM smart_scripts WHERE id=2");
        WorldDatabase.DirectExecute("INSERT INTO smart_scripts "
            "(entryorguid,source_type,id,link,event_type,event_chance,action_type,action_param1,target_type,comment) "
            "VALUES (30105,0,2,0,61,100,85,56545,7,'Original linked direct Krolmir credit')");
    }
    else
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(61319,56650)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=56649");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=30393");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=30393");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id IN(3033100,3033101,3039300)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(30331,30390)");
    }
    if (terrace)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=30295");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=54502 AND area=4446");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    if (terrace)
        sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    if (terrace)
        sSpellMgr->LoadSpellAreas();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    if (!baseline)
    {
        sObjectMgr->LoadGameObjectTemplate();
        sObjectMgr->LoadNPCSpellClickSpells();
        sObjectMgr->LoadVehicleTemplateAccessories();
        sSpellMgr->LoadSpellTargetPositions();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sCreatureTextMgr->LoadCreatureTexts();
        sWaypointMgr->Load();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_storm_peaks();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void SelectKrolmirStory(LootPlayer& player, Creature& king)
{
    MovePlayer(player, king);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = king.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    for (uint32 menu : {9900, 9899})
    {
        Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == menu && !player.PlayerTalkClass->GetGossipMenu().Empty(),
            "The original Krolmir gossip must present both selections");
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = king.GetGUID();
        select.GossipID = menu;
        select.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(select);
    }
}

Creature* KrolmirSummon(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = ObjectAccessor::GetCreature(player, guid))
            return creature;
    return nullptr;
}

void CheckKrolmir(bool baseline, bool terrace)
{
    constexpr uint32 Quest = 13010, Previous = 13051, Credit = 30327, StoryJokkum = 30331;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& thorim = PlacedCreature(map, Thorim, 42783);
    auto& king = PlacedCreature(map, 30105, 136331);
    LootPlayer player(Session(), map, 81, thorim.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1119), 9000);
    player.SetRewardedQuest(Previous);
    Accept(player, thorim, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Quest, Credit),
        "The original Thorim offer must start the Krolmir objective empty");
    SelectKrolmirStory(player, king);
    for (uint32 elapsed = 0; elapsed < 3000; elapsed += 10)
    {
        king.Unit::Update(10);
        Tick(player, 10);
    }
    if (baseline)
    {
        Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Quest, Credit) == 1 &&
            !player.GetVehicle() && !player.FindNearestCreature(StoryJokkum, 100.0f),
            "Expected pre-repair failure: native gossip gives credit with no actor, ride or Thunderfall event");
        std::cout << "PASS counterfactual: Krolmir receives direct credit in Dun Niffelem and no original story vehicle\n";
        return;
    }

    Creature* ride = KrolmirSummon(player, StoryJokkum);
    std::cout << "CASE Krolmir after selection: aura=" << player.HasAura(61319) << " ride=" << bool(ride)
        << " boarded=" << bool(player.GetVehicle()) << " distance=" << player.GetDistance(&king)
        << " credit=" << player.GetQuestObjectiveData(Quest, Credit) << std::endl;
    Require(ride && ride->GetVehicleKit() && player.GetVehicleBase() == ride && ride->GetVehicleKit()->GetPassenger(0) == &player &&
        ride->HasQuestObjectScope() && !player.GetQuestObjectiveData(Quest, Credit),
        "Native gossip and summon spell must board the private ride with no early credit");
    LootPlayer visitor(Session(), map, 82, king.GetPosition());
    InitializePlayer(visitor, RACE_ORC);
    visitor.SetLevel(70);
    visitor.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1119), 9000);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = king.GetGUID();
    visitor.GetSession()->HandleGossipHelloOpcode(hello);
    Require(visitor.PlayerTalkClass->GetGossipMenu().Empty() && !ride->IsInPersonnalVisibilityList(visitor.GetGUID()),
        "The unqualified visitor must receive neither the native option nor the private ride");

    ObjectGuid const initialRide = ride->GetGUID();
    ride->Update(100);
    player.ExitVehicle();
    ride->Update(100);
    Tick(player, 200);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "CASE Krolmir after exit: old ride=" << bool(ObjectAccessor::GetCreature(player, initialRide))
        << " old vehicle=" << bool(player.GetVehicle()) << std::endl;
    Require(!player.HasAura(61319) && !player.GetQuestObjectiveData(Quest, Credit),
        "Leaving the vehicle must cancel only this ride and retain an empty quest objective");
    SelectKrolmirStory(player, king);
    for (uint32 elapsed = 0; elapsed < 3000; elapsed += 10)
    {
        king.Unit::Update(10);
        Tick(player, 10);
    }
    ride = player.GetVehicleCreatureBase();
    std::cout << "CASE Krolmir after reselection: aura=" << player.HasAura(61319)
        << " summoned=" << bool(KrolmirSummon(player, StoryJokkum)) << " boarded=" << bool(ride) << std::endl;
    Require(ride && ride->GetGUID() != initialRide && ride->GetEntry() == StoryJokkum,
        "A fresh selection must establish a new ride after exiting");

    ObjectGuid arrival;
    bool boardedThorim = false;
    for (uint32 elapsed = 0; elapsed < 240000 && player.GetVehicleBase() == ride; elapsed += 100)
    {
        ride->Update(100);
        if (Creature* veranus = KrolmirSummon(player, 30393))
        {
            if (Unit* rider = veranus->GetVehicleKit()->GetPassenger(0))
            {
                arrival = rider->GetGUID();
                boardedThorim = rider->GetEntry() == 30390;
                Require(!player.GetQuestObjectiveData(Quest, Credit), "Thorim still in flight cannot award the quest objective");
            }
            veranus->Update(100);
        }
        if (arrival)
            if (Creature* actor = ObjectAccessor::GetCreature(player, arrival))
                actor->Update(100);
        if (!arrival)
            if (Creature* veranus = KrolmirSummon(player, 30393))
                if (Creature* actor = ObjectAccessor::GetCreature(player, veranus->AI()->GetGUID(0)))
                    actor->Update(100);
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        Tick(player, 100);
    }
    Creature* storyThorim = arrival ? ObjectAccessor::GetCreature(player, arrival) : nullptr;
    std::cout << "CASE Krolmir final: boardedThorim=" << boardedThorim << " Thorim=" << bool(storyThorim)
        << " landed=" << (storyThorim && storyThorim->AI()->GetData(1)) << " onJokkum=" << bool(player.GetVehicle())
        << " credit=" << player.GetQuestObjectiveData(Quest, Credit) << " rider position="
        << player.GetPositionX() << ',' << player.GetPositionY() << ',' << player.GetPositionZ() << std::endl;
    Require(boardedThorim && storyThorim && storyThorim->AI()->GetData(1) && !player.GetVehicle() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Quest, Credit) == 1 &&
        !visitor.GetQuestObjectiveData(Quest, Credit) && !storyThorim->AI()->CanBeVisibleFor(&visitor),
        "Native flight and Thorim landing must lead to exactly one personal credit and normal dismount");
    MovePlayer(visitor, *storyThorim);
    Require(!visitor.CanInteractWithQuestGiver(storyThorim), "Another player must be unable to interact with this Thorim");
    MovePlayer(player, *storyThorim);
    Reward(player, *storyThorim, Quest);
    auto const* nextQuest = sQuestDataStore->GetQuestTemplate(13057);
    Require(nextQuest && player.CanInteractWithQuestGiver(storyThorim) && player.CanTakeQuest(nextQuest, false),
        "Rewarding Krolmir must retain its genuine Thorim for the next offer");
    Accept(player, *storyThorim, 13057);
    auto const next = player.GetQuestStatus(13057);
    std::cout << "CASE Krolmir turn-in: rewarded=" << player.GetQuestRewardStatus(Quest)
        << " status=" << player.GetQuestStatus(Quest) << " next status=" << next
        << " next slot=" << player.FindQuestSlot(13057) << std::endl;
    Require(player.GetQuestRewardStatus(Quest) && (next == QUEST_STATUS_INCOMPLETE || next == QUEST_STATUS_COMPLETE) &&
        player.FindQuestSlot(13057) < MAX_QUEST_LOG_SIZE,
        "The original story Thorim must provide the real reward and next offer");
    std::cout << "PASS 13010 native gossip, private Jokkum flight, Veranus and Thorim landing, retry, reward and 13057 offer\n";

    if (!terrace)
        return;
    auto& receiver = PlacedCreature(map, 30295, 480397);
    uint32 zone = 0, area = 0;
    map.GetZoneAndAreaId(zone, area, receiver.GetPositionX(), receiver.GetPositionY(), receiver.GetPositionZ());
    Require(zone == 67 && area == 4446 && receiver.HasAura(54500), "The original Terrace coordinates and invisibility must load");
    MovePlayer(visitor, receiver);
    visitor.UpdateZone(zone, area);
    Require(!visitor.HasAura(54502) && !visitor.canSeeOrDetect(&receiver) && !visitor.CanInteractWithQuestGiver(&receiver),
        "A visitor with no introduction cannot see or interact with the Terrace Thorim");
    MovePlayer(player, receiver);
    player.UpdateZone(zone, area);
    Require(player.HasAura(54502) && player.canSeeOrDetect(&receiver) && player.CanInteractWithQuestGiver(&receiver) &&
        player.GetQuestStatus(13057) == QUEST_STATUS_COMPLETE,
        "The genuine follow-up must reveal the native Terrace quest receiver");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(13005), false) &&
        !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(13035), false), "Both assignments must wait for the Terrace turn-in");
    Reward(player, receiver, 13057);
    player.UpdateZone(zone, area);
    Require(player.HasAura(54502) && player.CanInteractWithQuestGiver(&receiver), "The rewarded introduction must retain the real Thorim");
    Accept(player, receiver, 13005);
    Accept(player, receiver, 13035);
    auto const* reckoning = sQuestDataStore->GetQuestTemplate(13047);
    Require(player.GetQuestStatus(13005) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(13035) == QUEST_STATUS_INCOMPLETE &&
        !player.CanTakeQuest(reckoning, false), "Both assignments must be available before The Reckoning");
    player.SetRewardedQuest(13035);
    Require(!player.CanTakeQuest(reckoning, false), "One rewarded assignment must not open The Reckoning");
    player.SetRewardedQuest(13005);
    Require(player.CanTakeQuest(reckoning, false), "The two completed assignments must open The Reckoning");
    std::cout << "PASS 13057 native zone, invisibility, turn-in and subsequent Terrace assignment admission\n";
}

void LoadBrothersBronzebeard(bool baseline)
{
    constexpr char ids[] = "12879,12880,12973,13417,30052";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, ids).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(%s)", ids).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=12879");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=12879");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(260655,260656,260657)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12880,12973,13417)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12880,12973,13417)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(30107,30134,30382,3038200,3013400,30401,30405,3040500,30408,30411)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=30134");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=30134");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(56558,56675,56676,56697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=30134");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(30107,30382,30401,30405,30408,30411)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(30107,30134,30382,30401)");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN(54504,55782,56582)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=56742");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=30134");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=30134");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=1");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=30134");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (!baseline)
    {
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenu();
        sGossipDataStore->LoadGossipMenuItems();
        sSpellMgr->LoadSpellAreas();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_storm_peaks();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
        sConditionMgr->LoadConditions();
    }
}

void ObserveBrothersBronzebeard()
{
    constexpr uint32 Quest = 12973, Previous = 12880, Brann = 30382, Captain = 30401, Machine = 30134;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& brann = PlacedCreature(map, Brann, 260656);
    auto& captain = PlacedCreature(map, Captain, 260657);
    LootPlayer player(Session(), map, 83, brann.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    std::cout << "CASE Brothers prerequisite admitted=" << player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Quest), false) << std::endl;
    player.SetRewardedQuest(Previous);
    Accept(player, brann, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Original placed Brann must admit the flight with no early credit");
    ObjectGuid aircraftGuid;
    for (uint32 elapsed = 0; elapsed < 1800 && !aircraftGuid; elapsed += 25)
    {
        brann.Update(25);
        for (auto const& guid : *brann.GetSummonList(Machine))
            if (ObjectAccessor::GetCreature(brann, guid))
            {
                aircraftGuid = guid;
                break;
            }
        Tick(player, 25);
    }
    Creature* aircraft = ObjectAccessor::GetCreature(player, aircraftGuid);
    Require(aircraft && aircraft->GetVehicleKit(), "The real acceptance event must summon the original flying machine");
    auto advance = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            if (auto* plane = ObjectAccessor::GetCreature(player, aircraftGuid))
            {
                if (auto* pilot = plane->FindNearestCreature(30107, 15.0f))
                    pilot->Update(100);
                plane->Update(100);
            }
            if (brann.IsInWorld())
                brann.Update(100);
            (map.*Access(DrakkensrydMoveQueueTag{}))();
            Tick(player, 100);
        }
    };
    advance(500);
    bool const boardable = aircraft->HandleSpellClick(&player);
    advance(1400);
    std::cout << "CASE Brothers clicked=" << boardable << " boarded=" << bool(player.GetVehicle())
        << " pilot=" << bool(aircraft->GetVehicleKit()->GetPassenger(0))
        << " giver=" << brann.IsInWorld() << " phase=" << player.GetPhaseMask() << '/' << aircraft->GetPhaseMask() << std::endl;
    bool const startedFlight = player.GetVehicleBase() == aircraft;
    advance(180000);
    bool const completed = player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE;
    std::cout << "CASE Brothers final: boarded=" << startedFlight << " still aboard=" << bool(player.GetVehicle())
        << " complete=" << completed << " receiver distance=" << player.GetDistance(&captain) << std::endl;
    Require(!startedFlight || !completed || player.GetDistance(&captain) > 160.0f,
        "The original Bronzebeard flight completed and reached Frosthold, so the baseline must be narrowed");
    if (player.GetVehicle())
        player.ExitVehicle();
    std::cout << "PASS counterfactual: native Bronzebeard path fails boarding or arrival\n";
}

void CheckBrothersBronzebeard()
{
    constexpr uint32 Quest = 12973, Previous = 12880, Brann = 30382, Captain = 30401, Machine = 30134;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& brann = PlacedCreature(map, Brann, 260656);
    auto& captain = PlacedCreature(map, Captain, 260657);
    LootPlayer player(Session(), map, 83, brann.GetPosition());
    LootPlayer visitor(Session(), map, 84, brann.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(visitor, RACE_HUMAN);
    player.SetLevel(70);
    visitor.SetLevel(70);
    uint32 zone = 0, area = 0;
    map.GetZoneAndAreaId(zone, area, brann.GetPositionX(), brann.GetPositionY(), brann.GetPositionZ());
    Require(zone == 67 && area == 4431, "The original Brann launch must be in the actual native area");
    player.UpdateZone(zone, area);
    visitor.UpdateZone(zone, area);
    Require(!player.CanInteractWithQuestGiver(&brann), "The launch Brann must require the original preparation");
    player.SetRewardedQuest(Previous);
    player.UpdateZone(zone, area);
    Require(player.HasAura(56582) && player.CanInteractWithQuestGiver(&brann), "The Master Explorer must reveal the authentic departure");
    Accept(player, brann, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Native acceptance must retain the real flight and reunion gates");

    auto aircraft = [&]() -> Creature*
    {
        for (auto const& guid : *player.GetSummonList(Machine))
            if (auto* plane = ObjectAccessor::GetCreature(player, guid); plane && !plane->IsDespawn())
                return plane;
        return nullptr;
    };
    auto actors = [&](Creature& plane)
    {
        std::list<Creature*> pilots;
        plane.GetCreatureListWithEntryInGrid(pilots, 30107, 30.0f);
        for (Creature* pilot : pilots)
            if (pilot->ToTempSummon() && pilot->ToTempSummon()->GetSummonerGUID() == plane.GetGUID())
                pilot->Update(100);
        plane.Update(100);
    };
    auto tick = [&]
    {
        if (auto* plane = aircraft())
            actors(*plane);
        brann.Update(100);
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        Tick(player, 100);
        Tick(visitor, 100);
    };
    auto board = [&](Creature& plane, LootPlayer& rider)
    {
        MovePlayer(rider, plane);
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = plane.GetGUID();
        rider.GetSession()->HandleSpellClick(click);
        tick();
    };
    for (uint32 cycle = 0; cycle < 30 && (!aircraft() || !aircraft()->GetVehicleKit()->GetPassenger(0)); ++cycle)
        tick();
    Creature* plane = aircraft();
    Require(plane && plane->HasQuestObjectScope() && plane->GetVehicleKit() && plane->GetVehicleKit()->GetPassenger(0) &&
        plane->GetVehicleKit()->GetPassenger(0)->GetEntry() == 30107, "The private actual aircraft must have the original Brann pilot in seat 0");
    board(*plane, visitor);
    Require(!visitor.GetVehicle() && !plane->IsInPersonnalVisibilityList(visitor.GetGUID()), "A foreign player cannot board the private flight");
    board(*plane, player);
    Require(player.GetVehicleBase() == plane && plane->GetVehicleKit()->GetPassenger(1) == &player, "Native spellclick must board the real accepted owner in seat 1");
    auto const first = plane->GetGUID();
    player.ExitVehicle();
    tick();
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.GetVehicle() && !aircraft(),
        "Early exit must remove the old aircraft without completing the quest");

    MovePlayer(player, brann);
    player.UpdateZone(zone, area);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = brann.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == 30134 && !player.PlayerTalkClass->GetGossipMenu().Empty(),
        "The original departure Brann must have a retry choice");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = brann.GetGUID();
    select.GossipID = 30134;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 cycle = 0; cycle < 30 && (!aircraft() || !aircraft()->GetVehicleKit()->GetPassenger(0)); ++cycle)
        tick();
    plane = aircraft();
    Require(plane && plane->GetGUID() != first && plane->GetVehicleKit()->GetPassenger(0), "Native retry must establish a new genuine flight");
    board(*plane, player);
    Require(player.GetVehicleBase() == plane, "Native retry seat must be boarded");

    Creature* reunion = nullptr;
    for (uint32 elapsed = 0; elapsed < 250000 && !reunion; elapsed += 100)
    {
        tick();
        map.GetZoneAndAreaId(zone, area, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ());
        if (player.GetAreaId() != area)
            player.UpdateZone(zone, area);
        reunion = KrolmirSummon(player, 30405);
    }
    std::cout << "CASE Bronzebeard flight: reunion=" << bool(reunion) << " aboard=" << bool(player.GetVehicle())
        << " status=" << player.GetQuestStatus(Quest) << " ground=" << player.GetPositionZ()
        << " pose=" << player.GetPositionX() << ',' << player.GetPositionY() << std::endl;
    Require(reunion && reunion->HasQuestObjectScope() && !player.GetVehicle() && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "Actual Frosthold landing must summon private Brann without advancing the quest early");
    auto const reunionGuid = reunion->GetGUID();
    reunion->CastSpell(&player, 56742, true);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The original spell cannot complete the quest before the brothers arrive");
    bool yorg = false, magni = false;
    for (uint32 elapsed = 0; elapsed < 230000 && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        reunion = ObjectAccessor::GetCreature(player, reunionGuid);
        Require(reunion && !reunion->IsDespawn(), "The real reunion must remain present while the quest waits");
        if (!player.IsWithinDistInMap(reunion, 30.0f))
            MovePlayer(player, *reunion);
        reunion->Update(100);
        for (uint32 entry : {30408u, 30411u})
            for (auto const& guid : *reunion->GetSummonList(entry))
                if (auto* relative = ObjectAccessor::GetCreature(player, guid))
                {
                    if (entry == 30408)
                        yorg = true;
                    else
                        magni = true;
                    Require(!relative->IsInPersonnalVisibilityList(visitor.GetGUID()), "Other players must not inherit private reunion actors");
                    relative->Update(100);
                }
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        Tick(player, 100);
    }
    Require(yorg && magni && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && visitor.GetQuestStatus(Quest) == QUEST_STATUS_NONE,
        "Only the original reunion spell with both summoned brothers must complete the native quest");
    MovePlayer(player, captain);
    map.GetZoneAndAreaId(zone, area, captain.GetPositionX(), captain.GetPositionY(), captain.GetPositionZ());
    player.UpdateZone(zone, area);
    Require(player.HasAura(54504) && player.CanInteractWithQuestGiver(&captain), "The real Frosthold receiver must be visible to the eligible player");
    Reward(player, captain, Quest);
    std::cout << "PASS 12973 native private retry, Brann pilot, flight, Frosthold reunion and turn-in\n";
}

void LoadFrenzyheartDailies()
{
    constexpr char ids[] = "12581,12582,12692,12703,12759,12760,30052";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, ids).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(%s)", ids).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(12581,12582,12692)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(12581,12582,12692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(60689,480398,59484,59485,59660)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid IN(26175,42662)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12703,12759,12760)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12703,12759,12760)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(28106,28111,28112,28116,29146)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=52217 AND area=4287");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(28111,28112) AND Item=39265");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=25064");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=39265");
    WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Entry=25064 AND Item IN(39695,39696,39697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_template AS SELECT * FROM legion_world.pool_template WHERE entry=32700");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_quest AS SELECT * FROM legion_world.pool_quest WHERE pool_entry=32700");
    for (char const* table : {"pool_creature", "pool_gameobject", "pool_pool", "game_event_pool"})
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE 0", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(12703,12759,12760) OR SourceTypeOrReferenceId=17 AND SourceEntry=52276 "
        "OR SourceTypeOrReferenceId=1 AND SourceEntry=39265 OR SourceTypeOrReferenceId=4 AND SourceGroup=25064");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=28116");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(28111,28112,28116,29146) AND source_type=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 2 &&
        (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 3, "The original daily supply sources must load");
    sConditionMgr->LoadConditions();
    sPoolMgr->LoadFromDB();
}

void UseFrenzyheartSupply(LootPlayer& player, uint32 itemId, uint32 spell, WorldObject* target = nullptr)
{
    Item* item = player.GetItemByEntry(itemId);
    Require(item && item->IsInWorld(), "The real Frenzyheart item must be in carried inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell, 1, SPELL_CAST_TYPE_NORMAL);
    if (target)
    {
        use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
        use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{{},
            {target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()}};
    }
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 2000);
}

void CheckFrenzyheartDaily(uint32 quest, Races race)
{
    constexpr uint32 Tribe = 1104, Return = 12692, Camp = 4287;
    constexpr uint32 Kartak = 12703, Tools = 12759, Strength = 12760;
    constexpr uint32 ShamanSpawn = 480398;
    for (unsigned attempt = 0; attempt < 48 && !sPoolMgr->IsSpawnedObject<Quest>(quest); ++attempt)
        sPoolMgr->ChangeDailyQuests();
    Require(sPoolMgr->IsSpawnedObject<Quest>(quest), "The native daily pool must select this Vekgar assignment");
    unsigned offered = 0;
    for (uint32 candidate : {Kartak, Tools, Strength})
        offered += sPoolMgr->IsSpawnedObject<Quest>(candidate);
    Require(offered == 1, "The original rotation must offer one Frenzyheart assignment");

    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& vekgar = PlacedCreature(map, 29146, 60689);
    auto& shaman = PlacedCreature(map, 28106, ShamanSpawn);
    auto& warrior = PlacedCreature(map, 28111, 59484);
    auto& oracle = PlacedCreature(map, 28112, 59660);
    auto& altar = PlacedObject(map, 42662);
    auto& stash = PlacedObject(map, 26175);
    LootPlayer player(Session(), map, 14 + quest % 7, vekgar.GetPosition());
    InitializePlayer(player, race);
    player.SetLevel(70);
    uint32 zone = 0, area = 0;
    map.GetZoneAndAreaId(zone, area, shaman.GetPositionX(), shaman.GetPositionY(), shaman.GetPositionZ());
    Require(zone == 3711 && area == Camp && shaman.HasAura(52215), "The original Kartak's Hold receiver must be present in Legion");
    auto const* tribe = sFactionStore.LookupEntry(Tribe);
    player.GetReputationMgr().SetReputation(tribe, 9000);
    Accept(player, vekgar, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Friendly reputation alone must not replace Return of the Lich Hunter");
    player.SetRewardedQuest(Return);
    player.GetReputationMgr().SetReputation(tribe, -3000);
    Accept(player, vekgar, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The rewarded branch alone must not admit a player who left the tribe");
    player.GetReputationMgr().SetReputation(tribe, 9000);
    Accept(player, vekgar, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Vekgar must offer the chosen original daily to a qualified player");

    MovePlayer(player, shaman);
    player.UpdateZone(zone, area);
    Require(player.HasAura(52217) && player.CanInteractWithQuestGiver(&shaman), "The actual Frenzyheart member must see Jakjek in range");
    player.GetReputationMgr().SetReputation(tribe, -3000);
    Require(!player.HasAura(52217) && !player.CanInteractWithQuestGiver(&shaman), "Switching the tribe must remove Jakjek admission immediately");
    player.GetReputationMgr().SetReputation(tribe, 9000);
    Require(player.HasAura(52217) && player.CanInteractWithQuestGiver(&shaman), "Restoring tribal friendship must expose the same Jakjek");

    auto fight = [&](Creature& foe, bool petKill)
    {
        if (!foe.IsAlive())
        {
            foe.Respawn(true, 0);
            foe.Respawn();
        }
        Require(foe.IsAlive(), "The real repeat kill requires a living Sparktouched spawn");
        MovePlayer(player, foe);
        if (petKill)
        {
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final hit must belong to the eligible pet owner");
            pet.DealDamage(&foe, std::max(foe.GetHealth(), foe.GetHealth(&pet)));
            Tick(player, 200);
        }
        else
        {
            player.DealDamage(&foe, std::max(foe.GetHealth(), foe.GetHealth(&player)));
            Tick(player, 200);
        }
        Require(!foe.IsAlive(), "The scaled Sparktouched foe must actually die");
    };

    uint32 count = 0;
    if (quest == Kartak)
    {
        fight(oracle, false);
        ++count;
        player.SendLoot(oracle.GetGUID(), LOOT_CORPSE);
        Loot& blood = oracle.IsPersonal() ? player.personalLoot[oracle.GetGUID()] : oracle.loot;
        std::cout << "CASE Oracle Blood: lootRecipient=" << (oracle.GetLootRecipient() == &player)
            << " opened=" << (player.GetLootGUID() == oracle.GetGUID()) << " personal=" << oracle.IsPersonal()
            << " regular=" << blood.items.size() << " quest=" << blood.quest_items.size()
            << " active=" << player.GetQuestStatus(quest) << std::endl;
        for (auto const& item : blood.items)
            std::cout << "CASE Oracle Blood loot slot item=" << item.item.ItemID << " allowed=" << item.AllowedForPlayer(&player)
                << " conditions=" << item.conditions.size() << std::endl;
        Require(TakeHodirLoot(player, blood, 39265), "A real Sparktouched Oracle must offer blood to the active quest");
        player.GetSession()->DoLootRelease(oracle.GetGUID());
        MovePlayer(player, altar);
        player.UpdateZone(zone, area);
        UseFrenzyheartSupply(player, 39265, 52276);
        Creature* kartak = KrolmirSummon(player, 28116);
        for (unsigned elapsed = 0; kartak && elapsed < 400 && !player.GetVehicle(); elapsed += 10)
        {
            kartak->Update(10);
            Tick(player, 10);
        }
        Creature* vehicle = player.GetVehicleCreatureBase();
        std::cout << "CASE Kartak altar area=" << player.GetAreaId() << " focus=" << altar.GetGOInfo()->spellFocus.spellFocusType
            << " summoned=" << bool(kartak) << " vehicle=" << (vehicle ? vehicle->GetEntry() : 0)
            << " kit=" << (kartak && kartak->GetVehicleKit() ? kartak->GetVehicleKit()->Seats.size() : 0)
            << " usable=" << (kartak && kartak->GetVehicleKit() ? unsigned(kartak->GetVehicleKit()->GetAvailableSeatCount()) : 0)
            << " controlAura=" << (kartak && kartak->HasAuraTypeWithCaster(SPELL_AURA_CONTROL_VEHICLE, player.GetGUID()))
            << " alive=" << player.IsAlive() << " wait=" << player.waitOnSeat << " kartakInWorld=" << (kartak && kartak->IsInWorld()) << std::endl;
        Require(vehicle && vehicle->GetEntry() == 28116 && vehicle->GetVehicleKit()->GetPassenger(0) == &player &&
            !player.HasItemCount(39265), "Oracle Blood at the original altar must summon and board the real Kartak");
        player.ExitVehicle();
        Tick(player, 300);
    }
    else if (quest == Tools)
    {
        MovePlayer(player, stash);
        for (unsigned elapsed = 0; elapsed < 5000 && stash.getLootState() == GO_NOT_READY; elapsed += 100)
            stash.Update(100);
        Require(stash.getLootState() == GO_READY, "The original chest must finish its native spawn update before the opening spell");
        auto const* lock = sLockStore.LookupEntry(stash.GetGOInfo()->GetLockId());
        uint32 open = 0;
        if (lock)
            for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
                if (lock->Type[index] == LOCK_KEY_SKILL && (lock->Index[index] == LOCKTYPE_OPEN || lock->Index[index] == LOCKTYPE_OPEN_KNEELING))
                    open = lock->Index[index] == LOCKTYPE_OPEN ? 3365 : 6478;
        Require(open && player.CastSpell(&stash, open, false) == SPELL_CAST_OK, "Zepik's Stash must accept its actual lock-opening spell");
        Tick(player, sSpellMgr->GetSpellInfo(open)->CalcCastTime(&player) + 600);
        Loot& traps = stash.IsPersonal() ? player.personalLoot[stash.GetGUID()] : stash.loot;
        std::cout << "CASE Zepik's Stash spell=" << open << " state=" << stash.getLootState() << " lootId=" << stash.GetGOInfo()->GetLootId()
            << " distance=" << player.GetExactDist(&stash) << " opened=" << (player.GetLootGUID() == stash.GetGUID())
            << " regular=" << traps.items.size() << " quest=" << traps.quest_items.size() << " personal=" << stash.IsPersonal() << std::endl;
        Require(TakeHodirLoot(player, traps, 39695), "The real stash must offer its optional trap to Tools of War");
        player.GetSession()->DoLootRelease(stash.GetGUID());
        UseFrenzyheartSupply(player, 39695, 53078, &stash);
        Require(player.FindNearestGameObject(191146, 12.0f), "The original Ensnaring Trap use must place a real trap");
    }
    else
    {
        Require(player.HasItemCount(39737), "Vekgar must provide the original Frenzyheart drink");
        UseFrenzyheartSupply(player, 39737, 53355);
        Require(player.HasAura(53355), "Using the real drink must apply its native buff");
    }

    uint32 const required = quest == Strength ? 30 : 50;
    while (count < required)
    {
        fight(count % 3 == 0 ? oracle : warrior, count == 2);
        ++count;
        Require(player.GetQuestObjectiveData(quest, 28111) == int32(count), "Each native eligible Warrior or Oracle death must count once");
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The actual deaths must fill the native daily objective");
    MovePlayer(player, shaman);
    player.UpdateZone(zone, area);
    ChooseReward(player, shaman, quest);
    Require(player.IsQuestDailyRewarded(quest), "The living Jakjek must record the native daily reward");
    Accept(player, vekgar, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_REWARDED, "The same daily must not be accepted twice");
    std::cout << "PASS " << quest << " active rotation, original supplies, real kills with pet credit, reputation switch and Jakjek reward\n";
}

void LoadSarthisRitual()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11013,11084,11089,11090,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(11013,11084,11090)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(11013,11084,11090)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(11013,11084,11089,11090,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 "
        "AND guid IN(7611,42349,42350,42351,42352,42353,5800,5808,5809,5810,480399)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11089,11090)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(11089,11090)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(23093,23094,23100,23102,23427)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(23093,23100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=8725 "
        "OR SourceTypeOrReferenceId=13 AND SourceEntry IN(40156,40187,40189,40190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=23094 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=8725");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=8725");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=11030");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=23093");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id BETWEEN 14856 AND 14860");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=40164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=40214 AND area=3966");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=40214");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=23100 AND Item=32822");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=32822");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadEventScripts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The genuine Flawless Arcane Essence loot must load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_terokkar_forest();
    sScriptMgr->SwapScriptContext(true);
}

void CheckSarthisRitual()
{
    constexpr uint32 Quest = 11089, Essence = 32822;
    Map map(530, 300, 0, DIFFICULTY_NONE);
    auto& balthas = PlacedCreature(map, 23427, 7611);
    auto& sarthis = PlacedCreature(map, 23093, 42349);
    for (uint32 trigger : {5800u, 5808u, 5809u, 5810u, 480399u})
        PlacedCreature(map, 23102, trigger);
    std::array<Creature*, 4> minions{};
    for (unsigned index = 0; index < minions.size(); ++index)
        minions[index] = &PlacedCreature(map, 23094, 42350 + index);
    LootPlayer player(Session(), map, 110, sarthis.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(70);

    auto offer = [&]()
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = sarthis.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
        return player.PlayerTalkClass->GetGossipMenu().GetItem(0) != nullptr;
    };
    Require(!offer(), "Sar'this must hide the ritual before genuine Balthas acceptance");
    player.SetRewardedQuest(11013);
    player.SetRewardedQuest(11084);
    MovePlayer(player, balthas);
    Require(player.HasAura(40214) && player.HasAura(40216) && player.CanInteractWithQuestGiver(&balthas),
        "The existing Netherwing Ledge disguise must allow interaction with the original Dragonmaw contact");
    Accept(player, balthas, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Balthas must retain the original Netherwing reputation requirement");
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1015), 9000);
    Accept(player, balthas, Quest);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Quest);
    auto const* faction = sFactionTemplateStore.LookupEntry(balthas.getFaction());
    std::cout << "CASE Balthas interaction=" << player.CanInteractWithQuestGiver(&balthas) << " hostile=" << balthas.IsHostileTo(&player)
        << " faction=" << (faction ? unsigned(faction->Faction) : 0) << " rep=" << player.GetReputationMgr().GetReputation(1015)
        << " take=" << player.CanTakeQuest(quest, false) << " add=" << player.CanAddQuest(quest, false) << std::endl;
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The actual Balthas offer must admit a player who finished the previous quest");
    for (auto const& [item, count] : {std::pair{23448u, 2u}, std::pair{23784u, 1u}, std::pair{23786u, 1u}})
        Require(player.AddItem(item, count), "The fixture must hold the real crafted materials");

    auto select = [&]()
    {
        MovePlayer(player, sarthis);
        Require(offer(), "The accepted player must see Sar'this's native menu option");
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = sarthis.GetGUID();
        packet.GossipID = 8725;
        packet.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(packet);
        Require(!sarthis.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "The shared ritual must close while a participant is leading it");
    };

    auto step = [&]()
    {
        GameTime::UpdateGameTimers();
        (map.*Access(SarthisScriptQueueTag{}))();
        sarthis.Update(100);
        for (Creature* minion : minions)
            minion->Update(100);
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        if (player.GetExactDist(&sarthis) > 10.0f)
            MovePlayer(player, sarthis);
        Tick(player, 100);
        map.RemoveAllObjectsInRemoveList();
    };

    select();
    Abandon(player, Quest);
    for (unsigned attempt = 0; attempt < 400 && !sarthis.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP); ++attempt)
        step();
    Require(sarthis.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "Abandoning the accepted attempt must restore the original shared actor");
    Accept(player, balthas, Quest);
    select();

    bool fetish = false;
    for (uint32 entry : {23096u, 23097u, 23098u, 23099u, 23100u})
    {
        Creature* target = nullptr;
        for (unsigned attempt = 0; attempt < 1200 && !target; ++attempt)
        {
            step();
            if (GameObject* object = sarthis.FindNearestGameObject(185856, 30.0f))
                fetish |= object->GetSpellId() == 40164 && object->GetSummonerGUID() == sarthis.GetGUID();
            for (ObjectGuid const& guid : *sarthis.GetSummonList(entry))
                if (Creature* published = map.GetCreature(guid); published && published->IsAlive())
                    target = published;
            if (!target)
                target = sarthis.FindNearestCreature(entry, 55.0f, true);
            if (target && entry == 23100 && target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
                target = nullptr;
            if (!target)
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        std::cout << "CASE Sar'this wave " << entry << " present=" << bool(target) << " position=" << sarthis.GetPositionX()
            << ',' << sarthis.GetPositionY() << ',' << sarthis.GetPositionZ() << " fetish=" << fetish << std::endl;
        Require(target && target->ToTempSummon() && target->ToTempSummon()->GetSummonerGUID() == sarthis.GetGUID() && fetish && !player.HasItemCount(Essence),
            "The authored wave must come from Sar'this and cannot award any unlooted essence");
        MovePlayer(player, *target);
        if (entry == 23097 || entry == 23100)
        {
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.DealDamage(target, std::max(target->GetHealth(), target->GetHealth(&pet)));
        }
        else
            player.DealDamage(target, std::max(target->GetHealth(), target->GetHealth(&player)));
        Tick(player, 100);
        Require(!target->IsAlive(), "Every real scaled ritual elemental must die before the next stage");
        if (entry != 23100)
        {
            Creature* minion = minions[entry - 23096];
            uint32 const essenceSpell[] = {40156, 40187, 40189, 40190};
            SpellInfo const* essence = sSpellMgr->GetSpellInfo(essenceSpell[entry - 23096]);
            for (unsigned elapsed = 0; elapsed < 10000 && minion->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE; elapsed += 100)
            {
                target->Update(100);
                minion->Update(100);
                (map.*Access(DrakkensrydMoveQueueTag{}))();
            }
            std::cout << "CASE Sar'this minion " << minion->GetDBTableGUIDLow() << " distance=" << target->GetExactDist(minion)
                << " range=" << essence->GetMaxRange(essence->IsPositive()) << " aura=" << minion->HasAura(essence->Id)
                << " motion=" << int(minion->GetMotionMaster()->GetCurrentMovementGeneratorType()) << std::endl;
            Require(minion->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE,
                "A dead acolyte must send the original essence spell to its matching Sar'this minion");
        }
        if (entry == 23100)
        {
            player.SendLoot(target->GetGUID(), LOOT_CORPSE);
            Loot& loot = target->IsPersonal() ? player.personalLoot[target->GetGUID()] : target->loot;
            Require(TakeHodirLoot(player, loot, Essence), "The actual Flawless Arcane Elemental corpse must hold the quest essence");
            player.GetSession()->DoLootRelease(target->GetGUID());
        }
    }
    Reward(player, balthas, Quest);
    Require(!player.HasItemCount(Essence) && balthas.hasQuest(11090), "Balthas must consume the actual essence and retain the original next quest");
    std::cout << "PASS Sar'this acceptance, abandonment/retry, fetish, four player/pet wave deaths, real boss loot and Balthas reward\n";
}

void LoadRethhedron()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11013,11089,11090,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(11013,11090)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(11013,11089,11090) AND ID<>11090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(11013,11089,11090,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND guid IN(7611,480400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=11090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=11090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(22357,23416,23427)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid=480400");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=22357");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=22357 "
        "OR SourceTypeOrReferenceId=13 AND SourceEntry=41284");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(22357,23416)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id=4804000");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=40214 AND area=3966");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=40214");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(41291,41340)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadInstanceTemplate();
    sCreatureTextMgr->LoadCreatureTexts();
    sWaypointMgr->Load();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_nagrand();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void CheckRethhedron()
{
    constexpr uint32 Quest = 11090, Cannon = 32825, Beam = 41291;
    Map map(530, 300, 0, DIFFICULTY_NONE);
    auto& reth = PlacedCreature(map, 22357, 480400);
    auto& balthas = PlacedCreature(map, 23427, 7611);
    LootPlayer player(Session(), map, 116, reth.GetPosition());
    LootPlayer visitor(Session(), map, 117, reth.GetPosition());
    LootPlayer member(Session(), map, 118, reth.GetPosition());
    Group party;
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(visitor, RACE_ORC);
    InitializePlayer(member, RACE_DWARF);
    player.SetLevel(70);
    visitor.SetLevel(70);
    member.SetLevel(70);
    for (LootPlayer* participant : {&player, &visitor, &member})
    {
        participant->SetRewardedQuest(11013);
        participant->GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1015), 9000);
        Accept(*participant, balthas, Quest);
        Require(participant->GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Balthas must retain the real prerequisite quest");
        participant->SetRewardedQuest(11089);
        Accept(*participant, balthas, Quest);
        Require(participant->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && participant->HasItemCount(Cannon),
            "Balthas must hand out the actual cannon without completing the encounter on acceptance");
        MovePlayer(*participant, reth);
    }
    party.*Access(DrakkensrydGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, Quest);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
    }

    auto fire = [&](LootPlayer& player)
    {
        Item* item = player.GetItemByEntry(Cannon);
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = item->GetGUID();
        use.bagIndex = item->GetBagSlot();
        use.slot = item->GetSlot();
        use.Cast.SpellID = Beam;
        use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Beam, 1, SPELL_CAST_TYPE_NORMAL);
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = reth.GetGUID();
        player.GetSession()->HandleUseItemOpcode(use);
        Tick(player, 200);
    };

    fire(player);
    Require(!reth.HasAura(Beam, player.GetGUID()), "The actual cannon item must refuse a grounded player");
    player.SetSkill(SKILL_RIDING, 1, 300, 300);
    SpellCastResult const mountResult = player.CastSpell(&player, 59567, true);
    Tick(player, 500);
    player.SetCanFly(true);
    player.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    std::cout << "CASE Reth'hedron mount result=" << int(mountResult) << " mounted=" << player.IsMounted()
        << " flight=" << player.IsFlying() << " riding=" << player.GetSkillValue(SKILL_RIDING) << std::endl;
    Require(player.IsMounted() && player.IsFlying(), "The cannon user must have a real mounted flight state");
    fire(player);
    Require(reth.HasAura(Beam, player.GetGUID()), "The genuine item-use packet must apply the native cannon to the original boss");
    fire(visitor);
    Require(!reth.HasAura(Beam, visitor.GetGUID()), "An unrelated grounded contender must not apply the cannon");
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&reth, std::max(reth.GetHealth(), reth.GetHealth(&pet)));
    }
    Require(reth.IsAlive() && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "A scaled pet one-shot must preserve the live boss without granting an unearned surrender");
    uint64 const before = reth.GetHealth();
    player.DealDamage(&reth, reth.GetHealth(&player), nullptr, DOT, SPELL_SCHOOL_MASK_SHADOW, sSpellMgr->GetSpellInfo(589), false);
    std::cout << "CASE Reth'hedron other periodic damage before=" << before << " after=" << reth.GetHealth()
        << " maximum=" << reth.GetMaxHealth() << " quest=" << player.GetQuestStatus(Quest) << std::endl;
    Require(reth.IsAlive() && reth.GetHealth() + 1 >= std::min(before, reth.CountPctFromMaxHealth(10)) && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "Another periodic spell from the cannon user cannot trigger the retreat");

    for (unsigned elapsed = 0; elapsed < 90000 && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        reth.Update(100);
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        if (player.GetExactDist(&reth) > 18.0f)
            MovePlayer(player, reth);
        if (visitor.GetExactDist(&reth) > 18.0f)
            MovePlayer(visitor, reth);
        if (member.GetExactDist(&reth) > 18.0f)
            MovePlayer(member, reth);
        Tick(player, 100);
        Tick(visitor, 100);
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE &&
        visitor.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && reth.IsAlive() && reth.GetExactDist(-1557.93f, 9834.34f, 200.949f) < 3.0f,
        "The cannon must cause the actual two-point retreat and credit the user and eligible party member only");
    member.SetGroup(nullptr);
    player.SetGroup(nullptr);
    player.Dismount();
    player.SetCanFly(false);
    Reward(player, balthas, Quest);
    Require(!player.HasItemCount(Cannon), "Balthas must consume the actual cannon on native reward");
    std::cout << "PASS Reth'hedron original patrol actor, native flight cannon, pet damage floor, two retreats, credit and Balthas reward\n";
}

void LoadHodirsHelm()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12924,12985,12987,13009,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12924,12985,12987,13009,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid=136330");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid=42649");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=12987");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=12987");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=56278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=55858 AND area=4438");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=13009");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=13009");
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
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_quest_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void CheckHodirsHelm()
{
    constexpr uint32 Quest = 12987, Prior = 12985, Njormeld = 30127, Tablets = 42442;
    constexpr uint32 Read = 56278, HelmCredit = 30210, SonsOfHodir = 1119;
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, Njormeld, 136330);
    GameObject& spike = PlacedObject(map, 42649);
    auto* spell = sSpellMgr->GetSpellInfo(Read);
    Require(spike.GetEntry() == 300230 && spike.GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS &&
        spell && spell->CastingReq.RequiresSpellFocus == 1572 && spike.GetGOInfo()->spellFocus.spellFocusType == 1572,
        "The original tablets must require the placed Northern Ice Spike focus");
    LootPlayer player(Session(), map, 12987001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(67);
    player.SetRewardedQuest(12924);
    player.UpdateZone(67, 4438);
    player.GetPhaseMgr().Update();
    Require(player.HasAura(55858) && giver.InSamePhase(&player) && spike.InSamePhase(&player),
        "The active Frost Giants phase must reach the original helmet path");
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(SonsOfHodir), 9000);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "The original offer requires Forging a Head first");
    player.SetRewardedQuest(Prior);
    Accept(player, giver, Quest);
    Item* tablets = player.GetItemByEntry(Tablets);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && tablets, "Njormeld must issue the actual tablets");
    Require(player.CastSpell(&player, Read, false, tablets) == SPELL_FAILED_REQUIRES_SPELL_FOCUS &&
        player.GetQuestObjectiveData(Quest, HelmCredit) == 0, "The tablets cannot award credit away from the northern spike");
    map.PlayerRelocation(&player, spike.GetPositionX(), spike.GetPositionY(), spike.GetPositionZ(), spike.GetOrientation());
    player.UpdateZone(67, 4438);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = tablets->GetGUID();
    use.bagIndex = tablets->GetBagSlot();
    use.slot = tablets->GetSlot();
    use.Cast.SpellID = Read;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Read, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 600);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Quest, HelmCredit) == 1,
        "The genuine spell focus and item cast must complete the helmet objective exactly once");
    Reward(player, giver, Quest);
    std::cout << "PASS 12987 actual Njormeld offer, wrong-location rejection, original spike focus, tablet credit and turn-in\n";
}

void LoadStormPeaksDrakkensryd(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12841,12886,12924,13062,13064,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12886,13062,13064,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND (guid IN(50072,42783) OR id IN(29625,29754))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12886,13064)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12886,13064)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(54933,54952) OR SourceTypeOrReferenceId IN(19,20) AND SourceEntry=12886 "
        "OR SourceTypeOrReferenceId=15 AND SourceGroup IN(9989,9924)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(29625,29679,29694,29796,29445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=55012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=-55012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(29625,29679,29754)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=54952");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(9989,9924)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(9989,9924)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(13799,13843)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=29625");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id=29679");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(29625,29694)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(12841,12924,13062,13064)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(12841,12924,13062,13064)");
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
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sWaypointMgr->Load();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (!original)
        AddSC_storm_peaks();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void UpdateFlight(Map& map, Creature& vehicle, LootPlayer& player, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        vehicle.Update(100);
        (map.*Access(DrakkensrydMoveQueueTag{}))();
        Tick(player, 100);
    }
}

void OpenDrakkensrydGossip(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void RequestAnotherRide(LootPlayer& player, Creature& gretta)
{
    MovePlayer(player, gretta);
    OpenDrakkensrydGossip(player, gretta);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 9989 && !menu.Empty(), "Gretta must offer a new flight for the accepted quest");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = gretta.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Tick(player, 2000);
}

Unit& FindRider(Creature& vehicle)
{
    std::list<Creature*> accessories;
    Trinity::AllCreaturesOfEntryInRange riderCheck(&vehicle, Rider, 20.0f);
    Trinity::CreatureListSearcher<Trinity::AllCreaturesOfEntryInRange> riderSearch(&vehicle, accessories, riderCheck);
    vehicle.VisitNearbyObject(20.0f, riderSearch);
    for (Creature* accessory : accessories)
        if (accessory->ToTempSummon() && accessory->ToTempSummon()->GetSummonerGUID() == vehicle.GetGUID())
            for (uint32 elapsed = 0; elapsed < 1000 && !vehicle.GetVehicleKit()->GetPassenger(1); elapsed += 10)
                accessory->Unit::Update(10);
    auto* rider = vehicle.GetVehicleKit()->GetPassenger(1);
    Require(rider && rider->GetEntry() == Rider && rider->IsAlive(), "The target vehicle must carry its living rider in seat 1");
    return *rider;
}

Creature* FindHarpoonTarget(LootPlayer& player, uint32 entry, std::set<ObjectGuid> const& used)
{
    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, entry, 100.0f);
    targets.sort(Trinity::ObjectDistanceOrderPred(&player));
    auto* spell = sSpellMgr->GetSpellInfo(HarpoonCast);
    for (Creature* target : targets)
        if (!used.count(target->GetGUID()) && target->IsAlive() && target->GetVehicleKit() &&
            target->GetVehicleKit()->HasEmptySeat(0) && player.IsWithinDistInMap(target, spell->GetMaxRange(true, &player)) &&
            player.IsWithinLOSInMap(target))
            return target;
    return nullptr;
}

void CheckStormPeaksDrakkensryd(bool original)
{
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& gretta = PlacedCreature(map, Gretta, 50072);
    Group party;
    LootPlayer player(Session(), map, 12886001, gretta.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(67);
    player.UpdateZone(67, 4422);
    Require(!player.HasAura(Disguise), "The village must not disguise a player who has not completed The Crone's Bargain");
    player.SetRewardedQuest(CroneBargain);
    player.UpdateZone(67, 4422);
    if (original)
        Require(!player.HasAura(Disguise) && player.CastSpell(&player, Disguise, true) == SPELL_CAST_OK,
            "The baseline needs a manual disguise before the missing ride can be reproduced");
    Tick(player, 200);
    Require(player.HasAura(Disguise) && player.HasAura(Appearance) && !gretta.IsHostileTo(&player),
        "Gretta's genuine disguise and appearance must apply in Brunnhildar Village");
    OpenDrakkensrydGossip(player, gretta);
    Require(player.PlayerTalkClass->GetGossipMenu().Empty(), "Gretta must not offer a flight before quest acceptance");
    Accept(player, gretta, Drakkensryd);
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_NONE, "Gretta must require the previous Hyldsmeet quest first");
    player.SetRewardedQuest(13062);
    Accept(player, gretta, Drakkensryd);
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Harpoon),
        Trinity::StringFormat("Gretta: status=%u harpoon=%u hostile=%u eligible=%u", player.GetQuestStatus(Drakkensryd),
            unsigned(player.HasItemCount(Harpoon)), unsigned(gretta.IsHostileTo(&player)),
            unsigned(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Drakkensryd), false))).c_str());
    Tick(player, 2000);
    Creature* drake = gretta.FindNearestCreature(TrialDrake, 85.0f);
    if (original)
    {
        Require(!drake && !player.GetVehicle(), "The original acceptance must reproduce the missing ride");
        std::cout << "EXPECTED_BROKEN 12886 accepting from Gretta grants the native harpoon without the starting trial drake\n";
        return;
    }
    Require(drake && drake->ToTempSummon() && drake->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The original quest acceptance must produce the player-owned drake");
    UpdateFlight(map, *drake, player, 700);
    Require(player.GetVehicleBase() == drake && drake->GetVehicleKit()->GetPassenger(0) == &player && !drake->movespline->Finalized(),
        "The native spell must board the player in seat 0 and launch the route");
    auto* route = sWaypointMgr->GetPath(TrialDrake);
    Require(route && route->size() == 33, "The restored Temple route must contain 33 waypoints");
    Require(player.CastSpell(&player, 54952, false) != SPELL_CAST_OK, "The starter cannot relaunch with a current ride");
    bool reachedTemple = false;
    for (uint32 elapsed = 0; elapsed < 350000 && player.GetVehicleBase() == drake; elapsed += 100)
    {
        UpdateFlight(map, *drake, player, 100);
        reachedTemple |= drake->GetPositionZ() > 1880.0f;
    }
    auto const& landing = route->back();
    Require(reachedTemple && drake->GetExactDist(landing.x, landing.y, landing.z) < 5.0f &&
        drake->IsDespawn() && !player.GetVehicle(), "Remaining aboard must fly the loop and land at the original village endpoint");
    map.RemoveAllObjectsInRemoveList();
    RequestAnotherRide(player, gretta);
    drake = player.GetVehicleCreatureBase();
    Require(drake && drake->GetEntry() == TrialDrake, "Gretta's repeat option must board a fresh owned trial drake");
    WorldPackets::Quest::QuestLogRemoveQuest cancel{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    cancel.Entry = player.FindQuestSlot(Drakkensryd);
    player.GetSession()->HandleQuestLogRemoveQuest(cancel);
    drake->Update(100);
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_NONE && !player.GetVehicle() && drake->IsDespawn(),
        "Abandoning must release the owner and remove only the canceled trial vehicle");
    map.RemoveAllObjectsInRemoveList();
    Accept(player, gretta, Drakkensryd);
    Tick(player, 2000);
    drake = player.GetVehicleCreatureBase();
    Require(drake && drake->GetEntry() == TrialDrake, "A new acceptance must board a new trial vehicle");
    Creature* reachable = nullptr;
    std::set<ObjectGuid> used;
    for (uint32 elapsed = 0; elapsed < 200000 && player.GetVehicleBase() == drake; elapsed += 100)
    {
        UpdateFlight(map, *drake, player, 100);
        if (drake->GetPositionZ() < 1800.0f)
            continue;
        if ((reachable = FindHarpoonTarget(player, HyldsmeetDrake, used)))
            break;
    }
    Require(reachable, "The moving trial vehicle must pass within harpoon reach of the native target drakes");

    LootPlayer member(Session(), map, 12886002, gretta.GetPosition());
    InitializePlayer(member, RACE_ORC);
    member.SetLevel(67);
    member.SetRewardedQuest(CroneBargain);
    member.SetRewardedQuest(13062);
    Accept(member, gretta, Drakkensryd);
    Tick(member, 2000);
    Creature* memberDrake = member.GetVehicleCreatureBase();
    Require(memberDrake && memberDrake != drake && memberDrake->GetEntry() == TrialDrake,
        "A second quest player must receive a separate trial vehicle");
    member.ExitVehicle();
    UpdateFlight(map, *memberDrake, member, 1000);
    Require(memberDrake->IsDespawn(), "Dismount before takeoff must retire the unused trial ride");
    party.*Access(DrakkensrydGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, Drakkensryd);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
    }

    for (int32 count = 0; count < 10; ++count)
    {
        WaitForItem(player, HarpoonCast);
        Require(reachable, Trinity::StringFormat("No unused Hyldsmeet drake in reach after %d real deaths", count).c_str());
        Unit& rider = FindRider(*reachable);
        UseToTransform(player, *reachable, Harpoon, HarpoonCast);
        Require(player.GetVehicleBase() == reachable && reachable->GetVehicleKit()->GetPassenger(0) == &player &&
            reachable->GetVehicleKit()->GetPassenger(1) == &rider, "The harpoon must change the player seat without unseating the rider");
        if (!count)
        {
            UpdateFlight(map, *drake, player, 500);
            Require(drake->IsDespawn(), "A native harpoon transfer must retire the starter after the owner has left it");
        }
        // The second participant is flying nearby. The ordinary ground interaction
        // helper snaps this placement to the valley floor below the drakes.
        map.PlayerRelocation(&member, reachable->GetPositionX(), reachable->GetPositionY(),
            reachable->GetPositionZ(), reachable->GetOrientation());
        member.UpdateZone(67, 4430);
        Require(player.GetQuestObjectiveData(Drakkensryd, RiderCredit) == count, "A transfer alone must not award rider credit");
        if (count == 1)
        {
            ResearchPet pet(member, map);
            pet.setFaction(member.getFaction());
            pet.DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(&pet)));
        }
        else
            player.DealDamage(&rider, std::max(rider.GetHealth(), rider.GetHealth(&player)));
        Tick(player, 500);
        Tick(member, 500);
        Require(!rider.IsAlive() && player.GetQuestObjectiveData(Drakkensryd, RiderCredit) == count + 1 &&
            member.GetQuestObjectiveData(Drakkensryd, RiderCredit) == count + 1,
            Trinity::StringFormat("Rider %d death=%u credit player=%d member=%d range=%u/%u distances=%.1f/%.1f",
                count + 1, unsigned(!rider.IsAlive()), player.GetQuestObjectiveData(Drakkensryd, RiderCredit),
                member.GetQuestObjectiveData(Drakkensryd, RiderCredit), unsigned(player.IsAtGroupRewardDistance(&rider)),
                unsigned(member.IsAtGroupRewardDistance(&rider)), player.GetExactDist(&rider), member.GetExactDist(&rider)).c_str());
        used.insert(reachable->GetGUID());
        reachable = FindHarpoonTarget(player, HyldsmeetDrake, used);
    }
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(Drakkensryd) == QUEST_STATUS_COMPLETE,
        "The quest must complete at ten rider deaths for both eligible participants");
    WaitForItem(player, HarpoonCast);
    auto* ornament = FindHarpoonTarget(player, Ornament, {});
    Require(ornament, "A native column ornament must be reachable for dismount after completion");
    UseToTransform(player, *ornament, Harpoon, HarpoonCast);
    Require(player.GetVehicleBase() == ornament, "The completed quest may still use the harpoon to one of the Temple ornaments");
    player.ExitVehicle();
    Tick(player, 500);
    auto& thorim = PlacedCreature(map, Thorim, 42783);
    Reward(player, thorim, Drakkensryd);
    Reward(member, thorim, Drakkensryd);
    Accept(player, thorim, SiblingRivalry);
    Require(player.GetQuestStatus(SiblingRivalry) == QUEST_STATUS_INCOMPLETE, "Thorim must offer the original follow-up after the turn-in");
    player.UpdateZone(67, 4430);
    Require(!player.HasAura(Disguise) && !player.HasAura(Appearance), "The Temple disguise and its appearance must end when Sibling Rivalry starts");
    member.SetGroup(nullptr);
    player.SetGroup(nullptr);
    std::cout << "CASE disguise, 33-point flight, retry, abandonment, ten real rider deaths, pet/group credit, ornament and turn-in passed\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private StormPeaksDrakkensryd fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        bool const sarthis = sConfigMgr->GetBoolDefault("NativeSarthisRitual.Enabled", false);
        bool const rethhedron = sConfigMgr->GetBoolDefault("NativeRethhedron.Enabled", false);
        uint32 const mapId = sarthis || rethhedron ? 530 : StormPeaksMap;
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{mapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{mapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();

        if (sConfigMgr->GetBoolDefault("NativeKingOfMountain.Test", false))
        {
            bool const original = sConfigMgr->GetBoolDefault("NativeKingOfMountain.Original", false);
            PrintJumpbotSpells();
            LoadKingOfTheMountain();
            CheckKingOfTheMountain(original, false);
            CheckKingOfTheMountain(original, true);
        }
        else if (sConfigMgr->GetBoolDefault("NativeStormPeaksHodir.Helm", false))
        {
            LoadHodirsHelm();
            CheckHodirsHelm();
        }
        else if (sConfigMgr->GetBoolDefault("NativeStormPeaksHodir.Materials", false))
        {
            LoadHodirMaterials();
            CheckHodirMaterials(sConfigMgr->GetBoolDefault("NativeStormPeaksHodir.MaterialsBaseline", false));
        }
        else if (sConfigMgr->GetBoolDefault("NativeIcecrownOpportunity.Test", false))
        {
            LoadIcecrownOpportunity();
            CheckIcecrownOpportunity(sConfigMgr->GetBoolDefault("NativeIcecrownOpportunity.Baseline", false));
        }
        else if (sConfigMgr->GetBoolDefault("NativeFjornsAnvil.Test", false))
        {
            LoadFjornsAnvil();
            CheckFjornsAnvil(sConfigMgr->GetBoolDefault("NativeFjornsAnvil.Baseline", false));
        }
        else if (rethhedron)
        {
            LoadRethhedron();
            CheckRethhedron();
        }
        else if (sarthis)
        {
            LoadSarthisRitual();
            CheckSarthisRitual();
        }
        else if (sConfigMgr->GetBoolDefault("NativeFrenzyheartDailies.Enabled", false))
        {
            LoadFrenzyheartDailies();
            CheckFrenzyheartDaily(12703, RACE_HUMAN);
            CheckFrenzyheartDaily(12759, RACE_ORC);
            CheckFrenzyheartDaily(12760, RACE_HUMAN);
        }
        else if (sConfigMgr->GetBoolDefault("NativeBrothersBronzebeard.Baseline", false) ||
            sConfigMgr->GetBoolDefault("NativeBrothersBronzebeard.Enabled", false))
        {
            bool const baseline = sConfigMgr->GetBoolDefault("NativeBrothersBronzebeard.Baseline", false);
            LoadBrothersBronzebeard(baseline);
            if (baseline)
                ObserveBrothersBronzebeard();
            else
                CheckBrothersBronzebeard();
        }
        else if (sConfigMgr->GetBoolDefault("NativeKrolmir.Enabled", false) || sConfigMgr->GetBoolDefault("NativeKrolmir.Baseline", false) ||
            sConfigMgr->GetBoolDefault("NativeKrolmir.Terrace", false))
        {
            bool const baseline = sConfigMgr->GetBoolDefault("NativeKrolmir.Baseline", false);
            bool const terrace = sConfigMgr->GetBoolDefault("NativeKrolmir.Terrace", false);
            LoadKrolmir(baseline, terrace);
            CheckKrolmir(baseline, terrace);
        }
        else
        {
            bool const original = sConfigMgr->GetBoolDefault("NativeStormPeaksDrakkensryd.Original", false);
            LoadStormPeaksDrakkensryd(original);
            CheckStormPeaksDrakkensryd(original);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
