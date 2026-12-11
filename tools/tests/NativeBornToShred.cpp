#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "ConditionMgr.h"
#include "SpellPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Draenor = 1116;

void UpdateQuestPhase(DungeonPlayer& player, Map& map, WorldObject& actor)
{
    Approach(player, map, actor);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void AcceptQuest(DungeonPlayer& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestGiverGUID = giver.GetGUID();
    packet.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void Click(DungeonPlayer& player, Creature const& source)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = source.GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 t = 0; t < 6000; t += 50)
        player.Unit::Update(50);
}

void LoadShredder()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(377222,377220,378790,378801) OR (map=1116 AND areaId=6949 AND id IN(75943,75944,75945,75946,75947,75948,77066))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33729,34097,33730,34098)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33729,34097,33730,34098)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6662 AND entry IN(35,36)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(75721,75942,75968)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(75721,75942)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6662 AND SourceEntry IN(35,36)) OR (SourceTypeOrReferenceId=17 AND SourceEntry=153073) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(33729,34097))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=75942");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sQuestDataStore->LoadQuests();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 378802);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckShredder(uint8 race, bool horde)
{
    uint32 const quest = horde ? 33729 : 34097;
    constexpr uint32 Prototype = 75942, Vanguard = 75948, QuestBox = 75968;
    constexpr uint32 GarrisonResources = 824, ElectrostaticDistortion = 173000;
    Map map(Draenor, quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2790100 + race);
    Prepare(player);
    player.SetLevel(96);
    player.SetRewardedQuest(horde ? 33720 : 34091);
    auto& offer = FindEnemy(map, horde ? 377222 : 377220);
    auto& prototype = FindEnemy(map, horde ? 378790 : 378801);
    UpdateQuestPhase(player, map, prototype);
    Require(player.InSamePhase(&prototype), "The original prototype was outside the quest phase");
    Click(player, prototype);
    for (uint32 t = 0; t < 3000; t += 50)
        player.Unit::Update(50);
    Require(player.GetSummonList(Prototype)->empty(), "The original prototype boarded a player without the quest");
    UpdateQuestPhase(player, map, offer);
    player.SetRewardedQuest(horde ? 33728 : 34096);
    AcceptQuest(player, offer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original prototype quest was unavailable");
    UpdateQuestPhase(player, map, prototype);
    Click(player, prototype);
    Creature* vehicle = nullptr;
    for (uint32 t = 0; t < 5000 && !vehicle; t += 50)
    {
        player.Unit::Update(50);
        auto const summoned = *player.GetSummonList(Prototype);
        for (auto guid : summoned)
            if (auto* candidate = map.GetCreature(guid))
                candidate->Update(50);
        map.MoveAllCreaturesInMoveList();
        vehicle = player.GetVehicleCreatureBase();
    }
    Require(vehicle && vehicle->GetEntry() == Prototype && vehicle->GetVehicleKit() &&
        vehicle->GetVehicleKit()->GetPassenger(0) == &player && player.GetQuestObjectiveData(quest, Prototype) == 1,
        "Clicking the original prototype did not board the player with one credit");
    std::cout << "PASS shredder quest " << quest << " seat 0 and prototype credit\n";

    auto const vehicleGuid = vehicle->GetGUID();
    for (uint32 t = 0; t < 4000 && !vehicle->GetVehicleKit()->GetPassenger(1); t += 50)
    {
        player.Unit::Update(50);
        vehicle->Update(50);
        if (auto* boarding = vehicle->FindNearestCreature(QuestBox, 10.0f))
            boarding->Update(50);
        map.MoveAllCreaturesInMoveList();
        map.Update(50);
    }
    auto* box = vehicle->GetVehicleKit()->GetPassenger(1);
    Require(box && box->GetEntry() == QuestBox && box->GetVehicleCreatureBase() == vehicle,
        "The installed accessory did not match the questgiver");
    auto const boxGuid = box->GetGUID();
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = boxGuid;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!player.GetQuestRewardStatus(quest), "The accessory rewarded the incomplete quest");

    auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1116 AND areaId=6949 "
        "AND id IN(75943,75944,75945,75946,75947,75948,77066) ORDER BY guid");
    Require(spawns && spawns->GetRowCount() >= 100, "The original Tuurem targets are missing");
    for (uint32 used = 0; player.GetQuestObjectiveData(quest, Vanguard) < 100; ++used)
    {
        auto const spawn = spawns->Fetch()[0].GetUInt64();
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->mapid == map.GetId(), "An actual Tuurem placement was lost");
        map.LoadGrid(placement->posX, placement->posY);
        auto* soldier = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), placement->id, spawn));
        auto* current = map.GetCreature(vehicleGuid);
        Require(current && player.GetVehicleCreatureBase() == current && current->IsAlive(), "The pilot lost the original vehicle");
        if (soldier && soldier->IsAlive())
        {
            map.CreatureRelocation(current, soldier->GetPositionX() - 3.f, soldier->GetPositionY(), soldier->GetPositionZ(), 0.f);
            map.MoveAllCreaturesInMoveList();
            for (uint32 time = 0; time < 60000 && soldier->IsAlive(); time += 50)
            {
                if (time % 10000 == 0)
                    current->CastSpell(current, ElectrostaticDistortion, false);
                player.Unit::Update(50);
                current->Update(50);
                soldier->Update(50);
                map.MoveAllCreaturesInMoveList();
                map.Update(50);
                Require(player.GetVehicleCreatureBase() == current && current->IsAlive(), "The vehicle did not survive the fight");
            }
        }
        (player.*Access(BonusKillQueueTag{})).Update(100);
        auto const count = player.GetQuestObjectiveData(quest, Vanguard);
        if (used % 10 == 0 || count == 100)
            std::cout << "PROGRESS quest " << quest << " credit=" << count << " after original spawn " << spawn << std::endl;
        if (count < 100)
            Require(spawns->NextRow(), "The original targets were exhausted before 100");
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && vehicle->GetVehicleKit()->GetPassenger(1) == box,
        "The 100th kill did not preserve the same accessory for turn-in");
    auto const* definition = sQuestDataStore->GetQuestTemplate(quest);
    Require(definition && definition->RewardCurrencyId[0] == GarrisonResources && definition->RewardCurrencyCount[0],
        "The native Garrison Resources reward is missing");
    uint32 const before = player.GetCurrency(GarrisonResources);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    uint32 const resources = player.GetCurrency(GarrisonResources);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && resources == before + definition->RewardCurrencyCount[0] &&
        player.GetCurrency(GarrisonResources) == resources &&
        player.GetMoney() == money && player.GetVehicleCreatureBase() == vehicle, "The aboard turn-in did not grant one original reward");
    AcceptQuest(player, *box->ToCreature(), horde ? 33730 : 34098);
    Require(player.IsActiveQuest(horde ? 33730 : 34098), "The same vehicle accessory did not offer Engineering Her Demise");
    std::cout << "PASS 100 native credits, " << resources - before << " Garrison Resources and next quest " << quest << std::endl;
    player.ExitVehicle();
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        LoadShredder();
        std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckShredder(RACE_ORC, true);
        CheckShredder(RACE_HUMAN, false);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
