#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NPCPackets.h"
#include "VashjirFuelStation.h"

void AddSC_vashjir_disguise();
void AddSC_vashjir_fuel_station();

namespace
{
using namespace VashjirFuelStation;
constexpr uint32 Station = 203461;
constexpr uint32 ReviewMenu = 25987;

void LoadFuelStation(char const* migration)
{
    std::string const quests = "(26103,26106,26122,26126)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(159236,159239)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=203461 OR guid=75800");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID BETWEEN 11586 AND 11594");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID BETWEEN 11586 AND 11594");
    for (auto const* table : {"creature_template", "gameobject", "gameobject_template", "quest_template_addon"})
    {
        auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The fuel migration needs connection-local creature, quest and gameobject tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_vashjir_disguise_engineer' WHERE entry IN(41666,41669)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_vashjir_disguise_avatar' WHERE entry=41814");
    if (migration && *migration)
        ApplyRescueMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 4);
    if (auto rows = WorldDatabase.Query("SELECT ID,SpecialFlags FROM quest_template_addon WHERE ID IN(26106,26126)"))
        do
        {
            auto const row = rows->Fetch();
            if (row[1].GetUInt32() & QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT)
                const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
        } while (rows->NextRow());
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_vashjir_disguise();
    if (migration && *migration)
        AddSC_vashjir_fuel_station();
    sScriptMgr->SwapScriptContext(true);
}

GameObject& FuelStation(Map& map, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Station && placement->mapid == 0, "The authored station placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* station = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Station, spawn));
    Require(station && station->isSpawned(), "The real gossip gameobject was absent");
    uint32 zone, area;
    station->GetZoneAndAreaId(zone, area);
    auto const floor = map.GetHeight(placement->posX, placement->posY, placement->posZ + 3.f, true, 10.f);
    std::cout << "POINT fuel station " << spawn << " zone=" << zone << " area=" << area << " z=" << placement->posZ << " floor=" << floor << '\n';
    Require(zone == 5145 && area == (spawn == 240192 ? 4976 : 4975) && std::abs(floor - placement->posZ) < 3.f,
        "The fuel station is outside its original cavern or off its floor");
    return *station;
}

uint32 Menu(LootPlayer& player) { return player.PlayerTalkClass->GetGossipMenu().GetMenuId(); }

void Select(LootPlayer& player, WorldObject& source, uint32 menu, uint32 index)
{
    WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    packet.GossipUnit = source.GetGUID();
    packet.GossipID = menu;
    packet.GossipIndex = index;
    player.GetSession()->HandleGossipSelectOption(packet);
}

void Talk(LootPlayer& player, Creature& engineer)
{
    WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    packet.Unit = engineer.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(packet);
}

void Abandon(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    packet.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(packet);
}

void FillBags(LootPlayer& player)
{
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 200) == EQUIP_ERR_OK &&
                player.StoreNewItem(position, 2589, true), "The native fixture could not fill its backpack");
        }
}

void CheckFuel()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_FUEL_STATION_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LoadFuelStation(migration);
    uint32 const quest = horde ? VashjirFuelStation::HordeQuest : VashjirFuelStation::AllianceQuest;
    auto const* info = sQuestDataStore->GetQuestTemplate(quest);
    Require(info, "The faction fuel quest template is missing");
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& engineer = horde ? Actor(map, 41669, 159239) : Actor(map, 41666, 159236);
    auto& otherEngineer = horde ? Actor(map, 41666, 159236) : Actor(map, 41669, 159239);
    LootPlayer player(KeepSession(map, "Vashj'ir fuel engineer visitor"), map, 6601996, engineer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    Accept(player, engineer, quest);
    Require(!player.IsActiveQuest(quest), "The sample quest was available before the native oil quest reward");
    player.SetRewardedQuest(horde ? 26122 : 26103);
    std::cout << "POINT native fuel admission: previous=" << player.GetQuestRewardStatus(horde ? 26122 : 26103)
        << " take=" << player.CanTakeQuest(info, false) << " add=" << player.CanAddQuest(info, false)
        << " starts=" << engineer.hasQuest(quest) << " ends=" << engineer.hasInvolvedQuest(quest) << '\n';
    Accept(player, engineer, quest);
    std::cout << "POINT native fuel status=" << uint32(player.GetQuestStatus(quest))
        << " objectives=" << info->GetObjectives().size() << " event=" << info->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT)
        << " station rows=" << bool(WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203461")) << '\n';

    if (!migration || !*migration)
    {
        Require(!WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203461") && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
            "The original missing station and automatic completion did not reproduce");
        Reward(player, engineer, quest);
        Require(player.GetQuestRewardStatus(quest), "The original empty quest did not grant an early real reward");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL original station absent and native quest rewards itself on acceptance\n";
        return;
    }

    auto& station = FuelStation(map, horde ? 240193 : 240192);
    auto& otherStation = FuelStation(map, horde ? 240192 : 240193);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(info, false),
        "A freshly accepted fuel quest could be rewarded without sampling");
    player.CompleteQuest(quest);
    Reward(player, engineer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The native reward packet could cash in an old automatic completion");

    Move(player, otherStation.GetPosition());
    otherStation.Use(&player);
    Require(Menu(player) != 11586, "The opposing station offered sampling");
    Move(player, station.GetPosition());
    station.Use(&player);
    Select(player, station, 11586, 0);
    Require(Menu(player) == 11593, "The original Get Started selection did not offer five doses");
    Select(player, station, 11588, 1);
    Require(!player.HasItemCount(Doses[1]), "A selection for another stage granted a dose");
    FillBags(player);
    Select(player, station, 11593, 1);
    Require(Menu(player) == 11593 && !player.HasItemCount(Doses[1]), "A full backpack advanced the dose step");
    player.DestroyItemCount(2589, player.GetItemCount(2589), true);
    Select(player, station, 11593, 1);
    Select(player, station, 11588, 1);
    Require(player.GetItemCount(Doses[1]) == 2 && Menu(player) == 11589, "Two actual doses did not enter the carried stack");
    Select(player, station, 11589, 3);
    Require(!player.HasItemCount(Doses[1]) && Menu(player) == 11593, "Starting over retained collected doses");
    Select(player, station, 11593, 2);
    Abandon(player, quest);
    Require(!player.IsActiveQuest(quest) && !player.HasItemCount(Doses[2]), "Abandoning left a recorded dose");
    station.Use(&player);
    Require(Menu(player) == 11587, "An inactive visitor could start sampling");
    Move(player, engineer.GetPosition());
    Accept(player, engineer, quest);

    auto mix = [&](std::array<uint32, 5> const& choices, uint32 product, bool fullBags = false)
    {
        Move(player, station.GetPosition());
        station.Use(&player);
        Select(player, station, 11586, 0);
        for (auto choice : choices)
            Select(player, station, Menu(player), choice);
        Require(Menu(player) == 11592, "The native mix option did not require five doses");
        if (fullBags)
        {
            FillBags(player);
            Select(player, station, 11592, 1);
            Require(Menu(player) == 11592 && !player.HasItemCount(product) &&
                player.GetItemCount(Doses[1]) == 2 && player.GetItemCount(Doses[2]) == 3, "A full backpack lost the mixture or advanced the quest");
            player.DestroyItemCount(2589, player.GetItemCount(2589), true);
        }
        Select(player, station, 11592, 1);
        Require(player.GetItemCount(product) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
            std::none_of(Doses.begin(), Doses.end(), [&player](uint32 entry) { return player.HasItemCount(entry); }),
            "A native mix did not exchange exactly five doses for the real sample without progress");
        Select(player, station, 11592, 1);
        Require(player.GetItemCount(product) == 1, "A repeated mix selection granted a second product");
    };

    auto grade = [&]()
    {
        Move(player, engineer.GetPosition());
        Talk(player, engineer);
        Require(Menu(player) == ReviewMenu && player.PlayerTalkClass->GetGossipOptionAction(1) >= 30,
            "The original faction engineer did not offer to assess the actual sample");
        Select(player, engineer, ReviewMenu, 1);
    };

    for (auto const& recipe : std::array<std::array<uint32, 6>, 4>{{{0,0,2,2,2,56827}, {1,1,1,2,2,56828}, {1,2,2,2,2,56829}, {0,1,1,2,2,56831}}})
    {
        mix({recipe[0], recipe[1], recipe[2], recipe[3], recipe[4]}, recipe[5]);
        grade();
        Require(!player.HasItemCount(recipe[5]) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
            "The engineer accepted an unsuccessful five-dose blend as usable fuel");
    }

    mix({1,1,2,2,2}, Promising);
    Abandon(player, quest);
    Require(!player.IsActiveQuest(quest) && !player.HasItemCount(Promising), "Abandoning retained the recorded fuel sample");
    Move(player, engineer.GetPosition());
    Accept(player, engineer, quest);
    Require(player.AddItem(Promising, 1), "The fixture could not store an unrelated sample");
    Talk(player, engineer);
    Require(player.PlayerTalkClass->GetGossipOptionAction(1) == 0 && !player.CanRewardQuest(info, false),
        "A pre-existing sample alone could be assessed or rewarded");
    player.DestroyItemCount(Promising, 1, true);
    mix({1,2,1,2,2}, Promising, true);
    Move(player, otherEngineer.GetPosition());
    Talk(player, otherEngineer);
    Select(player, otherEngineer, ReviewMenu, 1);
    Require(player.HasItemCount(Promising) && !player.CanRewardQuest(info, false), "The opposing engineer consumed or accepted the sample");
    grade();
    Require(!player.HasItemCount(Promising) && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.CanRewardQuest(info, false),
        "Real assessment failed to release the native reward");
    Reward(player, engineer, quest);
    Require(player.GetQuestRewardStatus(quest), "The original engineer did not accept the normal reward packet");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS native fuel prerequisites, both placements, five physical doses, all five blend outcomes, full-bag retry, reset, abandon, correct engineer and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFuel, false); }
