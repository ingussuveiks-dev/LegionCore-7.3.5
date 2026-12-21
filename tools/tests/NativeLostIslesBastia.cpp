#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

#include "MovementPackets.h"

namespace
{
constexpr uint32 Warchief = 25098, BorrowBastia = 25099, LetsRide = 25100, LaborMine = 25109;
constexpr uint32 Bastia = 39152;
Position const TrailEnd(1861.f, 1978.f, 221.f);

void LoadBastia()
{
    std::string const quests = "(14237,14238,14240,14241,14326,14245,24864,24958,25066,25098,25099,25100,25109,25110,25184,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND "
        "guid IN(190068,190070,190104,242408,242457,242477,242478,242558,242591)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(2908,201938,202463,202472)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720)"
        " OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(73531,73532))"
        " OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25098,25099,25100,25109))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67852,73065)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND "
        "((entryorguid=38387 AND id=6) OR (entryorguid=39066 AND id=0))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(38387,39066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id IN(14240,25100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint SELECT * FROM legion_world.script_waypoint WHERE entry IN(36585,39152)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"creature_template", "gameobject_template", "conditions", "spell_area", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The old Bastia fixture data must be shadowed");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE area=4720 AND spell=67852 "
        "AND quest_start=14237 AND quest_end=14326 AND quest_end_status=74");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_lost_isles_town_plunger' WHERE entry=201938 AND type=22 AND Data0=68938 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_lost_isles_land_mine' WHERE entry=202472 AND type=10 AND Data12=202463 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names SELECT 73425,'spell_lost_isles_mine_impact' WHERE NOT EXISTS ("
        "SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73425 AND ScriptName='spell_lost_isles_mine_impact')");
    NormalizeLostIslesFixtureScripts();
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='', ScriptName='npc_lost_isles_mine_assistant' "
        "WHERE entry=39199 AND AIName='SmartAI' AND ScriptName=''");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 16);
    LoadMulgoreActors();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptSystemMgr->LoadScriptWaypoints();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void TickBastia(Map& map, LootPlayer& player, ObjectGuid const& ride, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        Advance(player, 100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        if (auto* creature = map.GetCreature(ride))
            creature->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

ObjectGuid BoardBastia(Map& map, LootPlayer& player, Creature& kilag)
{
    VisitMulgore(player, kilag);
    Accept(player, kilag, LetsRide);
    TickBastia(map, player, ObjectGuid::Empty, 1500);
    auto* ride = player.GetVehicleCreatureBase();
    std::cout << "POINT Bastia admitted status=" << player.GetQuestStatus(LetsRide) << " boarded=" << bool(ride)
        << " summons=" << player.GetSummonList(Bastia)->size() << std::endl;
    Require(ride && ride->GetEntry() == Bastia && ride->ToTempSummon() &&
        ride->ToTempSummon()->GetSummonerGUID() == player.GetGUID() && ride->GetVehicleKit() &&
        ride->GetVehicleKit()->GetPassenger(0) == &player, "Kilag's original quest start must summon and board the real Bastia");
    return ride->GetGUID();
}

void CheckCliffsRide(Map& map)
{
    auto& kilag = *Spawn(map, 35917, 190068);
    auto& brax = *Spawn(map, 36112, 190104);
    LootPlayer player(KeepSession(map, "Lost Isles cliffs rider"), map, 361410, kilag.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(14237);
    player.SetRewardedQuest(14238);
    VisitMulgore(player, kilag);
    Require(kilag.InSamePhase(&player), "The earlier Kilag must remain visible after Infrared = Infradead");
    Accept(player, kilag, 14240);
    TickBastia(map, player, ObjectGuid::Empty, 1500);
    auto* ride = player.GetVehicleCreatureBase();
    Require(ride && ride->GetEntry() == 36585 && ride->ToTempSummon() &&
        ride->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Kilag must board the earlier Bastia from the native quest start");
    TickBastia(map, player, ride->GetGUID(), 180000);
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && player.GetDistance(brax) < 12.f,
        "The earlier Bastia must still dismount at its twentieth point beside Scout Brax");
    VisitMulgore(player, brax);
    Reward(player, brax, 14240);
    Require(player.GetQuestRewardStatus(14240), "Scout Brax must still reward To the Cliffs");
    std::cout << "PASS earlier Bastia route, dismount beside Scout Brax and original reward" << std::endl;
}

void CheckBastia()
{
    LoadBastia();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    if (std::getenv("LEGION_LOST_ISLES_BASTIA_CLIFFS"))
    {
        CheckCliffsRide(map);
        return;
    }
    auto& sassy = *Spawn(map, 38387, 242457);
    auto& thrall = *Spawn(map, 38935, 242408);
    auto& kilag = *Spawn(map, 39066, 242478);
    auto& slinky = *Spawn(map, 38517, 242558);
    LootPlayer player(KeepSession(map, "Lost Isles Bastia rider"), map, 361410, sassy.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(24958);
    player.SetRewardedQuest(25066);
    VisitMulgore(player, sassy);
    Accept(player, sassy, Warchief);
    VisitMulgore(player, thrall);
    Reward(player, thrall, Warchief);
    Require(player.GetQuestRewardStatus(Warchief), "Thrall must reward the original Warchief travel quest");
    Accept(player, thrall, BorrowBastia);
    VisitMulgore(player, kilag);
    Reward(player, kilag, BorrowBastia);
    Require(player.GetQuestRewardStatus(BorrowBastia), "Kilag must reward Borrow Bastia at the original coast");
    ObjectGuid const ride = BoardBastia(map, player, kilag);
    if (std::getenv("LEGION_LOST_ISLES_BASTIA_ABORT"))
    {
        TickBastia(map, player, ride, 6500);
        Require(player.GetVehicle() && player.GetDistance(kilag) > 5.f, "Bastia must have left the original start before abandonment");
        Abandon(player, LetsRide);
        TickBastia(map, player, ride, 2000);
        std::cout << "POINT Bastia cancel seat=" << bool(player.GetVehicle()) << " actor=" << bool(map.GetCreature(ride))
            << " restored=" << (player.GetUnitBeingMoved() == &player) << " coast distance=" << player.GetDistance(kilag) << std::endl;
        if (std::getenv("LEGION_LOST_ISLES_BASTIA_BASELINE"))
        {
            Require(player.GetVehicle() && map.GetCreature(ride), "The old ride must retain the passenger after abandonment");
            player.ExitVehicle();
            std::cout << "EXPECTED COUNTERFACTUAL the abandoned quest leaves the player riding Bastia" << std::endl;
            return;
        }
        Require(!player.GetVehicle() && !map.GetCreature(ride) && player.GetUnitBeingMoved() == &player && player.GetDistance(kilag) < 10.f,
            "The abandoned quest must remove the ride and restore control at the coast");
        ObjectGuid const retry = BoardBastia(map, player, kilag);
        Require(retry != ride, "Kilag must offer a fresh ride when the quest is accepted again");
        TickBastia(map, player, retry, 6500);
        Require(player.GetVehicle() && player.GetDistance(kilag) > 5.f, "The fresh Bastia must leave the coast before early dismount");
        player.ExitVehicle();
        TickBastia(map, player, retry, 2000);
        Require(!map.GetCreature(retry) && player.GetUnitBeingMoved() == &player && player.GetDistance(kilag) < 10.f &&
            player.GetQuestStatus(LetsRide) == QUEST_STATUS_COMPLETE, "Early dismount must clean up the ride without dropping the quest");
        std::cout << "PASS Bastia abandonment, fresh boarding and early dismount" << std::endl;
        return;
    }
    TickBastia(map, player, ride, 240000);
    std::cout << "POINT Bastia arrived seat=" << bool(player.GetVehicle()) << " restored=" << (player.GetUnitBeingMoved() == &player)
        << " route end distance=" << player.GetDistance(TrailEnd) << " Slinky distance=" << player.GetDistance(slinky)
        << " position=" << player.GetPositionX() << ',' << player.GetPositionY() << ',' << player.GetPositionZ() << std::endl;
    Require(!player.GetVehicle() && player.GetDistance(TrailEnd) < 15.f, "The original ride must disembark at its final waypoint");
    Require(player.GetUnitBeingMoved() == &player, "Arrival must restore the player's own movement");
    VisitMulgore(player, slinky);
    Reward(player, slinky, LetsRide);
    Require(player.GetQuestRewardStatus(LetsRide), "Slinky at the original Sky Falls placement must reward the ride");
    Accept(player, slinky, LaborMine);
    Require(player.IsActiveQuest(LaborMine), "Slinky must offer The Gallywix Labor Mine after the ride");
    auto& greely = *Spawn(map, 38124, 242591);
    VisitMulgore(player, greely);
    Reward(player, greely, LaborMine);
    Require(player.GetQuestRewardStatus(LaborMine), "Greely must reward the mine handoff at the original placement");
    Accept(player, greely, 25110);
    Require(player.IsActiveQuest(25110), "Greely must offer Kaja'Cola Gives You IDEAS! after the original arrival");
    std::cout << "PASS original Bastia ride, Sky Falls dismount, Slinky handoff and Greely's mine offer" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBastia, false); }
