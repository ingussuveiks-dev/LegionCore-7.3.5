#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "ScriptSystem.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

#include <thread>

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, ToTheCliffs = 14240, GetToTheGyrochoppa = 14241, PreciousCargo = 14242;
constexpr uint32 GallywixLaborMine = 25109, Ideas = 25110, MoraleBoost = 25122, Gyrochoppa = 36143, Greely = 39199;
constexpr uint32 Keys = 49424, Cola = 52483, RescueCola = 52484;
constexpr Material Pilot{36129, 190178, Keys, 1};
constexpr Material Overseer{39193, 242563, Cola, 1};

enum class LostIslesFixture { KeysAndCola, Supplies, UpperDeck, Sling, Soulstone, Tunnel };

void NormalizeLostIslesFixtureScripts()
{
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling: real lure owner')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73746,'spell_lost_isles_summon_mine_cart' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73746 AND ScriptName='spell_lost_isles_summon_mine_cart')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73755,'spell_lost_isles_mine_cart_exit' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73755 AND ScriptName='spell_lost_isles_mine_cart_exit')");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart_offer',AIName='' WHERE entry=39341 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart' WHERE entry=39329 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='', ScriptName='FinalUniformAI' WHERE entry=39598 AND VehicleId=696");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='', ScriptName='FinalPrinceAI' WHERE entry=395820");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names SELECT 73991,'spell_lost_isles_summon_final_uniform' WHERE NOT EXISTS "
        "(SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73991 AND ScriptName='spell_lost_isles_summon_final_uniform')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names SELECT 73989,'spell_lost_isles_board_final_uniform' WHERE NOT EXISTS "
        "(SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73989 AND ScriptName='spell_lost_isles_board_final_uniform')");
}

void LoadKeysAndCola(LostIslesFixture fixture = LostIslesFixture::KeysAndCola)
{
    bool const supplies = fixture == LostIslesFixture::Supplies;
    bool const upperDeck = fixture == LostIslesFixture::UpperDeck || fixture == LostIslesFixture::Sling;
    bool const sling = fixture == LostIslesFixture::Sling;
    bool const tunnel = fixture == LostIslesFixture::Tunnel;
    bool const soulstone = fixture == LostIslesFixture::Soulstone || tunnel;
    std::string quests = "(14237,14240,14241,14242,14243,14245,14326,24864,24958,25109,25110,25122,25123,25124,25125,25184,25213";
    if (upperDeck)
        quests += ",14445";
    if (sling)
        quests += ",14244,24868";
    quests += ')';
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(190104,190105,190160,190178,190106,190664,190107,242591,242563,"
        "242570,242572,242575,242576,242579,242580,242582,242628,242630,242637)") +
        (upperDeck ? " OR (map=648 AND (id=36176 OR guid IN(190064,190086,240739,240801)))" : "") +
        (soulstone ? " OR (map=648 AND guid IN(242607,242608,242656,242657))" : "") +
        (tunnel ? " OR (map=648 AND guid=242666)" : "")).c_str());
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(32689,101700,101714,101723,"
        "101730,101735,101749,101750,101755,101756)") + (sling ? " OR guid IN(63398,101262)" : "") +
        (soulstone ? " OR (map=648 AND id=202574)" : "")).c_str());
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(2908,35591,196439,201938,202463,202472,202552,202553,202554)") + (soulstone ? " OR entry=202574" : "")).c_str());
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template "
        "WHERE Entry IN(202552,202553,202554)") + (soulstone ? " OR Entry=202574" : "")).c_str());
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(36103,36129,39193)") + (soulstone ? " OR Entry IN(39194,39195)" : "")).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14241,14242,14243,14244,14245,14326,14445,25110,25122,25123)) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(68386,68387,73603,73604,73631)) OR "
        "(SourceTypeOrReferenceId IN(1,30) AND SourceEntry IN(49424,52483,52484))") +
        (sling ? " OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=10808)" : "") +
        (soulstone ? " OR (SourceTypeOrReferenceId=13 AND SourceEntry=73702)" : "") +
        (tunnel ? " OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25124,25125,25184))" : "")).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute(sling ? "CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67852,67853,68421,68750,73065,73568,73607) OR (spell=67851 AND quest_start=14242)"
        : "CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67852,67853,68421,73065,73568,73607) OR (spell=67851 AND quest_start=14242)");
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(36112,36145,36161,36425,36470,36622,39199,38441,38647,38746,38409,38745))") +
        (sling ? " OR (source_type=1 AND entryorguid=196439)" : "") +
        (soulstone ? " OR (source_type=0 AND entryorguid IN(39194,39195))" : "")).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36112,36143,36161,36178,36425,36470,36622,39194,39195,39199,38441,38647,38746,38409,38745)");
    WorldDatabase.DirectExecute(upperDeck ? "CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id IN(14242,14326,14243)"
        : "CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=14242");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint SELECT * FROM legion_world.script_waypoint WHERE entry IN(36143,36178,36505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints SELECT * FROM legion_world.waypoints WHERE entry=38441");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"conditions", "creature_template", "creature_text", "spell_area", "spell_script_names", "gameobject_loot_template", "gameobject_template", "smart_scripts"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The quest probe requires isolated data before mutations");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE area=4720 AND quest_end=14326 AND quest_end_status=74 AND "
        "((spell=67852 AND quest_start=14237) OR (spell=67853 AND quest_start=14241))");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065 AND quest_start=24958 AND quest_end=25184 AND quest_end_status=66");
    if (upperDeck)
    {
        // Bring the disposable snapshot's shore and ship phases up to the deployed rows.
        WorldDatabase.DirectExecute("DELETE FROM spell_area WHERE spell=67851 AND area=4720 AND quest_start=14242 AND quest_end=14326");
        WorldDatabase.DirectExecute("INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status) "
            "VALUES (67851,4720,14242,14326,0,0,0,0,2,1,64,33)");
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND quest_end=14245 AND quest_end_status=66 AND "
            "((spell=68421 AND quest_start=14326) OR (spell=67853 AND quest_start=14243))");
    }
    if (sling)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=10808");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=10808");
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE spell=68750 AND area=4720 AND quest_start=14245 AND quest_end=24868");
    }
    if (auto const* path = std::getenv("LEGION_LOST_ISLES_PLUNGER_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The staged plunger migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    NormalizeLostIslesFixtureScripts();
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_lost_isles_land_mine' WHERE entry=202472 AND type=10 AND Data12=202463 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names SELECT 73425,'spell_lost_isles_mine_impact' WHERE NOT EXISTS ("
        "SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73425 AND ScriptName='spell_lost_isles_mine_impact')");
    // Keep the original admits while making cola replenishment reproducible.
    WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=52484");
    if (auto const* path = std::getenv("LEGION_LOST_ISLES_KEYS_COLA_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The staged Greely phase migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    if (auto const* path = std::getenv("LEGION_LOST_ISLES_SOULSTONE_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The staged soulstone migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    for (auto const* variable : {"LEGION_LOST_ISLES_DELICIA_MIGRATION", "LEGION_LOST_ISLES_SOULSTONE_OBJECT_MIGRATION"})
        if (auto const* path = std::getenv(variable))
        {
            std::ifstream input(path);
            Require(bool(input), "The staged Blastshadow encounter migration must be readable");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    if (tunnel)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=73746");
        auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_target_position");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The cart destination must be isolated");
        WorldDatabase.DirectExecute("INSERT INTO spell_target_position (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation) "
            "SELECT 73746,648,2058.64,1841.99,139.985,0.314159 WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_target_position WHERE id=73746)");
    }
    if (supplies)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE fishing_loot_template SELECT * FROM legion_world.fishing_loot_template WHERE Entry IN(0,4720)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pickpocketing_loot_template SELECT * FROM legion_world.pickpocketing_loot_template WHERE Entry IN(36103,36129)");
        for (auto const* name : {"fishing_loot_template", "creature_loot_template"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Supply migration requires isolated loot tables");
        }
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=52483");
        if (auto const* path = std::getenv("LEGION_LOST_ISLES_SUPPLIES_MIGRATION"))
        {
            std::ifstream input(path);
            Require(bool(input), "The staged supply migration must be readable");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, sling ? 20 : upperDeck ? 18 : 17);
    if (sling)
    {
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenu();
        sGossipDataStore->LoadGossipMenuItems();
    }
    sObjectMgr->LoadNPCSpellClickSpells();
    for (uint32 id : {MoraleBoost, 25123u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->ExclusiveGroup == -25122, "The original mine quests must retain their prerequisite group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    if (supplies)
    {
        LootTemplates_Fishing.LoadAndCollectLootIds(used);
        LootTemplates_Pickpocketing.LoadAndCollectLootIds(used);
    }
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    if (tunnel)
        sSpellMgr->LoadSpellTargetPositions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptSystemMgr->LoadScriptWaypoints();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});

    // Keep the original loot eligibility and make the low-rate corpse drops reproducible.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 40.f);
}

void PrepareQuestVisitor(LootPlayer& player)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void LootMineCan(LootPlayer& player, Map& map, uint32 spawn, uint32 item)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "The original mine cola can must exist");
    map.LoadGrid(placement->posX, placement->posY);
    auto* can = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, placement->id, spawn));
    Require(can != nullptr, "The original mine can must load");
    VisitMulgore(player, *can);
    Require(can->InSamePhase(&player) && can->ActivateToQuest(&player), "The original mine can must admit a player on the matching quest");
    can->Update(10000);
    Require(can->getLootState() == GO_READY && can->GetGOInfo()->GetLockId() == 1818 &&
        player.CastSpell(can, 61437, false) == SPELL_CAST_OK, "The native opening spell must accept the original cola lock");
    Tick(player, 6000);
    Require(player.GetLootGUID() == can->GetGUID(), "Opening the original can must publish native loot");
    auto* loot = can->IsPersonal() ? player.GetPersonalLoot(can->GetGUID()) : &can->loot;
    Require(loot != nullptr, "The original cola can must have a loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto entry = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& row) { return row.Loot.ItemID == item; });
    Require(entry != response.Items.end(), "An actual can must offer the quest's version of the cola");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), entry->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = can->GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckKeys(Map& map)
{
    auto& brax = *Spawn(map, 36112, 190104);
    auto& aircraft = *Spawn(map, 36127, 190105);
    LootPlayer player(KeepSession(map, "Lost Isles Gyrochoppa"), map, 361410, brax.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(14237);
    VisitMulgore(player, brax);
    Accept(player, brax, GetToTheGyrochoppa);
    Require(!player.IsActiveQuest(GetToTheGyrochoppa), "Brax must require the original To the Cliffs reward");
    player.SetRewardedQuest(ToTheCliffs);
    Accept(player, brax, GetToTheGyrochoppa);
    Require(player.IsActiveQuest(GetToTheGyrochoppa), "The original Brax must offer Get to the Gyrochoppa");
    LootMaterial(player, map, Pilot, 1);
    VisitMulgore(player, aircraft);
    Reward(player, aircraft, GetToTheGyrochoppa);
    Require(player.GetQuestRewardStatus(GetToTheGyrochoppa) && !player.GetItemCount(Keys), "The aircraft must consume the pilot's key through the genuine reward");
    Accept(player, aircraft, PreciousCargo);
    Require(player.IsActiveQuest(PreciousCargo), "The same aircraft must offer Precious Cargo");
    Advance(player, 1500);
    auto* rider = player.GetVehicleCreatureBase();
    Require(rider && rider->GetEntry() == Gyrochoppa && rider->ToTempSummon() &&
        rider->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Precious Cargo acceptance must create and board the native aircraft");
    Position const arrival(971.514f, 3802.34f, 14.3616f);
    auto const suit = rider->GetGUID();
    for (uint32 elapsed = 0; elapsed < 180000 && player.GetVehicle(); elapsed += 100)
    {
        auto* current = map.GetCreature(suit);
        if (!current)
            break;
        current->Update(100);
        Advance(player, 100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    std::cout << "POINT Gyrochoppa landing distance=" << player.GetDistance(arrival) << " vehicle=" << bool(player.GetVehicle())
        << " mover=" << (player.GetUnitBeingMoved() == &player) << " objective=" << player.GetQuestObjectiveData(PreciousCargo, 36145) << std::endl;
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && player.GetDistance(arrival) < 3.f &&
        !player.GetQuestObjectiveData(PreciousCargo, 36145), "The original six-point route must end on the Vengeance Wake with native disembark and restored control");
    for (uint64 spawn : {190664u, 190106u})
    {
        auto& cargo = *Spawn(map, 36145, spawn);
        VisitMulgore(player, cargo);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = cargo.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
        Advance(player, 100);
        if (spawn == 190106u)
        {
            Require(player.GetQuestObjectiveData(PreciousCargo, 36145) == 1, "The shipboard Thrall must credit locating the cargo");
            Reward(player, cargo, PreciousCargo);
            Require(player.GetQuestRewardStatus(PreciousCargo), "Shipboard Thrall must reward Precious Cargo");
            Accept(player, cargo, 14326);
            Require(player.IsActiveQuest(14326), "Shipboard Thrall must offer Meet Me Up Top after Cargo");
        }
        else
            Require(!player.GetQuestObjectiveData(PreciousCargo, 36145), "The distant out-of-phase actor must leave the cargo objective open");
    }
    std::cout << "PASS original Precious Cargo flight, landing, shipboard reward and Meet Me Up Top offer" << std::endl;
}

void UseRescueCola(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(RescueCola);
    Require(item != nullptr, "The native item-use packet requires a carried Kaja'Cola Zero-One");
    auto const& effects = item->GetTemplate()->Effects;
    auto const drink = std::find_if(effects.begin(), effects.end(), [](auto effect) { return effect->SpellID == 73583; });
    Require(drink != effects.end() && (*drink)->CoolDownMSec == 1500, "The original item must retain its short native cooldown");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = 73583;
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(packet);
    Advance(player, 1500);
    std::this_thread::sleep_for(std::chrono::milliseconds((*drink)->CoolDownMSec + 100));
    GameTime::UpdateGameTimers();
}

void CompleteMoraleBoost(LootPlayer& owner, Map& map, Creature& greely)
{
    struct Rescue
    {
        uint32 Entry;
        uint32 Spawn;
        uint32 Can;
        uint32 Objective;
        uint32 Count;
    };
    for (auto const& rescue : {Rescue{38409, 242572, 0, 38409, 1}, Rescue{38745, 242570, 101714, 38409, 2},
        Rescue{38745, 242575, 101723, 38409, 3}, Rescue{38409, 242579, 101730, 38409, 4},
        Rescue{38409, 242580, 101735, 38409, 5}, Rescue{38746, 242628, 101749, 38746, 1},
        Rescue{38647, 242630, 101750, 38647, 1}, Rescue{38441, 242637, 101755, 38441, 1},
        Rescue{38745, 242582, 101756, 38409, 6}})
    {
        auto* actor = Spawn(map, rescue.Entry, rescue.Spawn);
        if (rescue.Can)
            LootMineCan(owner, map, rescue.Can, RescueCola);
        VisitMulgore(owner, *actor);
        Require(actor->InSamePhase(&owner) && actor->IsAlive(), "The real rescue target must be present in the mine phase");
        UseRescueCola(owner, *actor);
        Require(owner.GetQuestObjectiveData(MoraleBoost, rescue.Objective) == rescue.Count,
            "Each native rescue must satisfy its own objective one time");
    }
    VisitMulgore(owner, greely);
    Reward(owner, greely, MoraleBoost);
    Require(owner.GetQuestRewardStatus(MoraleBoost), "The original personal Greely must reward all nine real rescues");
}

void CheckCola(Map& map)
{
    auto& assistant = *Spawn(map, 38124, 242591);
    LootPlayer owner(KeepSession(map, "Lost Isles Greely owner"), map, 361411, assistant.GetPosition());
    LootPlayer other(KeepSession(map, "Lost Isles Greely visitor"), map, 361412, assistant.GetPosition());
    for (auto* player : {&owner, &other})
    {
        PrepareQuestVisitor(*player);
        player->SetRewardedQuest(24958);
        VisitMulgore(*player, assistant);
    }
    Require(assistant.InSamePhase(&owner) && owner.HasAura(73065), "The original mine phase must expose Assistant Greely");
    Accept(owner, assistant, Ideas);
    Require(!owner.IsActiveQuest(Ideas), "The original mine prerequisite must gate Ideas");
    owner.SetRewardedQuest(GallywixLaborMine);
    Accept(owner, assistant, Ideas);
    Require(owner.IsActiveQuest(Ideas), "Assistant Greely must offer Ideas in the labor mine");
    LootMaterial(owner, map, Overseer, 1);
    VisitMulgore(owner, assistant);
    Reward(owner, assistant, Ideas);
    Require(owner.GetQuestRewardStatus(Ideas) && !owner.GetItemCount(Cola), "Greely must consume the real cola and reward Ideas");
    if (!std::getenv("LEGION_LOST_ISLES_KEYS_COLA_BASELINE"))
        Require(owner.HasAura(73607), "The actual reward must apply the native first-summon aura before the cart quest");
    Advance(owner, 1500);
    std::list<Creature*> followers;
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    if (std::getenv("LEGION_LOST_ISLES_KEYS_COLA_BASELINE"))
    {
        Require(followers.empty() && owner.GetSummonList(Greely)->empty(), "The old reward must reproduce each suppressed summon");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 25110 does not create Assistant Greely after genuine reward" << std::endl;
        return;
    }
    Require(followers.size() == 1, "The native reward spell must create one Assistant Greely");
    auto& follower = *followers.front();
    Require(follower.ToTempSummon() && follower.ToTempSummon()->GetSummonerGUID() == owner.GetGUID(), "The follow-up Greely must belong to the rewarded player");
    Require(follower.IsInPersonnalVisibilityList(owner.GetGUID()) &&
        !follower.IsInPersonnalVisibilityList(other.GetGUID()), "The native summon properties must publish Greely only to her owner");
    follower.Update(200);
    Require(follower.GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The original follow-up Greely must follow her owner");
    VisitMulgore(other, follower);
    Accept(other, follower, MoraleBoost);
    Require(!other.IsActiveQuest(MoraleBoost) && !other.GetItemCount(RescueCola), "A visitor must not gain the reward owner's next quest or cola");
    VisitMulgore(owner, follower);
    Accept(owner, follower, MoraleBoost);
    Require(owner.IsActiveQuest(MoraleBoost) && owner.GetItemCount(RescueCola) == 1, "The summoned Greely must offer Morale Boost with its separate quest item");
    auto& citizen = *Spawn(map, 38745, 242576);
    VisitMulgore(owner, citizen);
    Require(citizen.InSamePhase(&owner) && citizen.IsWithinLOSInMap(&owner), "The selected citizen must be an actual visible mine-phase original");
    LootMineCan(owner, map, 101700, RescueCola);
    bool const moraleBaseline = std::getenv("LEGION_LOST_ISLES_MORALE_BASELINE");
    if (!moraleBaseline)
    {
        VisitMulgore(owner, assistant);
        UseRescueCola(owner, assistant);
        Require(owner.GetItemCount(RescueCola) == 2 && !assistant.IsDespawn(),
            "Using cola on a non-captive must preserve both servings");
    }
    VisitMulgore(owner, citizen);
    Require(owner.GetItemCount(RescueCola) == 2, "The starter and one genuine can must supply two uses");
    UseRescueCola(owner, citizen);
    Require(owner.GetQuestObjectiveData(MoraleBoost, 38409) == 1 && citizen.IsDespawn() && owner.GetItemCount(RescueCola) == 1,
        "An original captive must take one serving and award exactly one rescue");
    citizen.Update(1600);
    UseRescueCola(owner, citizen);
    if (moraleBaseline)
    {
        Require(owner.GetQuestObjectiveData(MoraleBoost, 38409) == 2 && !owner.GetItemCount(RescueCola),
            "The original Morale Boost must consume the second serving and count the same departing captive");
        std::cout << "EXPECTED COUNTERFACTUAL one departing captive consumes two servings and counts twice" << std::endl;
        return;
    }
    Require(owner.GetQuestObjectiveData(MoraleBoost, 38409) == 1 && owner.GetItemCount(RescueCola) == 1,
        "A departing citizen must retain one credit, with the second serving still in inventory");
    Abandon(owner, MoraleBoost);
    Require(!owner.GetItemCount(RescueCola), "Abandoning Morale Boost must remove its starter cola");
    VisitMulgore(owner, assistant);
    Tick(owner, 12000);
    followers.clear();
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    Require(followers.size() == 1 && followers.front() == &follower, "The original follow-up Greely must remain available without a duplicate");
    ObjectGuid const first = follower.GetGUID();
    follower.ToTempSummon()->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    VisitMulgore(owner, assistant);
    Require(owner.HasAura(73607) && owner.HasAura(73568), "The original mine entry checks must permit the first-summon and visibility auras");
    Tick(owner, 1500);
    followers.clear();
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    Require(followers.size() == 1 && followers.front()->GetGUID() != first &&
        followers.front()->ToTempSummon()->GetSummonerGUID() == owner.GetGUID(), "Mine-entry recovery must restore one missing personal assistant");
    auto& rejoined = *followers.front();
    VisitMulgore(owner, rejoined);
    Accept(owner, rejoined, MoraleBoost);
    Require(owner.IsActiveQuest(MoraleBoost) && owner.GetItemCount(RescueCola) == 1 &&
        !owner.GetQuestObjectiveData(MoraleBoost, 38409), "Reaccepting Morale Boost must restore its starter item and clear the previous attempt");
    CompleteMoraleBoost(owner, map, rejoined);
    std::cout << "PASS Morale Boost rejects repeated and unrelated targets, accepts all nine real rescues and rewards" << std::endl;
    // The full cart ride is exercised by NativeLostIslesMineCart. Drive its
    // normal quest completion dispatcher here to check the earlier actor.
    owner.AddQuest(sQuestDataStore->GetQuestTemplate(25184), nullptr);
    Require(owner.GetQuestStatus(25184) == QUEST_STATUS_INCOMPLETE, "The mine handoff must stay open while the ride is active");
    owner.CompleteQuest(25184);
    VisitMulgore(owner, assistant);
    Tick(owner, 1500);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "POINT Greely mine exit first-summon=" << owner.HasAura(73607)
        << " visibility=" << owner.HasAura(73568) << " owned-summons=" << owner.GetSummonList(Greely)->size() << std::endl;
    Require(!owner.HasAura(73607) && !owner.HasAura(73568) && owner.GetSummonList(Greely)->empty(),
        "Completing the ride must close both mine auras and remove its earlier assistant");
    std::cout << "PASS Quest 25110 original Overseer loot, native reward summon and Morale Boost source item" << std::endl;
}

void CheckKeysAndCola()
{
    LoadKeysAndCola();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    CheckKeys(map);
    CheckCola(map);
}
}

#ifndef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKeysAndCola, false); }
#endif
