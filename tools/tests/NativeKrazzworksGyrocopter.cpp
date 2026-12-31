#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_twilight_shores();

namespace
{
constexpr uint32 KrazzWorks = 28595, Samophlange = 64584, Parked = 50268, Flying = 50267;
constexpr uint64 TowerTaxi = 540918, TowerNewt = 540917;
Position const Landing{-2741.62f, -6531.87f, 200.749f};

void LoadGyrocopter(char const* migration)
{
    std::string const quests = "(28592,28593,28594,28595,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Krazzworks taxi requires private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest=28595");
    shadow("creature_questender", "quest=28595");
    shadow("creature", "guid IN(153270,153906,153759,153760,540917,540918)");
    shadow("creature_template", "1=1");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry IN(205831,207686)");
    shadow("npc_spellclick_spells", "npc_entry=50268");
    shadow("spell_script_names", "spell_id IN(88983,91976,93323)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry=93323)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_parting_package' WHERE entry=49384");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_gullet_spirit_shrine' WHERE entry IN(47838,47839,47840)");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_shore_thordun' WHERE entry=45172");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_lightning' WHERE entry=45768");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_twilight_highlands_portal' WHERE entry=207686");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 88983,'spell_gullet_purifying_light' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=88983 AND ScriptName='spell_gullet_purifying_light')");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 91976,'spell_highbank_plant_parting_package' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=91976 AND ScriptName='spell_highbank_plant_parting_package')");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Krazzworks exit migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto const tower = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid IN(540917,540918) AND areaId=5140");
    Require(tower && tower->Fetch()[0].GetUInt32() == (migration ? 2 : 0), "The tower actors must load exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 15, 50242);
    LoadMulgoreActors(false);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 541100);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(541100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_twilight_shores();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

Creature* PrivateTaxi(LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(Flying))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
            return creature;
    return nullptr;
}

void FlyTaxi(LootPlayer& player, uint32 millis)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* taxi = PrivateTaxi(player))
            taxi->Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void ClickTaxi(LootPlayer& player, Creature& vehicle)
{
    VisitMulgore(player, vehicle);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = vehicle.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    FlyTaxi(player, 1500);
    std::cout << "SITE taxi " << vehicle.GetDBTableGUIDLow() << " status " << unsigned(player.GetQuestStatus(KrazzWorks))
              << " item " << player.GetItemCount(Samophlange) << " phase " << player.InSamePhase(&vehicle)
              << " pending " << player.HasPendingTeleport() << " flying " << player.IsFlying()
              << " seat " << bool(player.GetVehicle()) << " cooldown " << player.HasSpellCooldown(93323) << std::endl;
}

void CheckGyrocopter()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadGyrocopter(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& patch = *Spawn(map, 49000, 153906);
    auto& captain = *Spawn(map, 48993, 153270);
    auto& groundTaxi = *Spawn(map, Parked, 153759);
    LootPlayer player(KeepSession(map, "Highbank extraction rider"), map, 361473, patch.GetPosition());
    LootPlayer witness(KeepSession(map, "Highbank extraction visitor"), map, 361474, patch.GetPosition());
    for (auto* visitor : {&player, &witness})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(85);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
        for (uint32 quest : {28592u, 28593u, 28594u})
            visitor->SetRewardedQuest(quest);
    }
    VisitMulgore(player, patch);
    Accept(player, patch, KrazzWorks);
    Require(player.GetQuestStatus(KrazzWorks) == QUEST_STATUS_COMPLETE && player.GetItemCount(Samophlange) == 1, "Patch must offer the existing delivery");
    if (!migration)
    {
        Require(!sObjectMgr->GetCreatureData(TowerTaxi) && !sObjectMgr->GetCreatureTemplate(Flying)->VehicleId,
            "The original data must lack the tower taxi and a usable vehicle seat");
        std::cout << "PASS expected counterfactual: native Krazzworks delivery had no tower extraction vehicle" << std::endl;
        return;
    }
    auto& newt = *Spawn(map, 49003, TowerNewt);
    auto& taxi = *Spawn(map, Parked, TowerTaxi);
    Require(newt.GetAreaId() == 5140 && taxi.GetAreaId() == 5140 && newt.GetExactDist(&taxi) < 10.f, "The historical tower actors must stand near each other in Highbank");
    ClickTaxi(witness, taxi);
    Require(!witness.GetVehicle() && !PrivateTaxi(witness), "An unaccepted delivery must not publish the flight");
    ClickTaxi(player, groundTaxi);
    Require(!player.GetVehicle() && !PrivateTaxi(player), "The ground decoration must not start a tower extraction");
    ClickTaxi(player, taxi);
    auto* ride = PrivateTaxi(player);
    Require(ride && ride->HasQuestObjectScope() && !witness.canSeeOrDetect(ride) &&
        ride->GetVehicleKit() && ride->GetVehicleKit()->GetPassenger(0) == &player, "The original click must board the private extraction taxi");
    Abandon(player, KrazzWorks);
    FlyTaxi(player, 1000);
    Require(!PrivateTaxi(player) && !player.GetVehicle() && !player.GetItemCount(Samophlange), "Abandonment must stop the flight and remove its delivery item");
    VisitMulgore(player, patch);
    Accept(player, patch, KrazzWorks);
    player.RemoveSpellCooldown(93323);
    if (auto const* spell = sSpellMgr->GetSpellInfo(93323))
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    ClickTaxi(player, taxi);
    Require(player.GetVehicle() && PrivateTaxi(player), "Retry must board a newly accepted attempt");
    FlyTaxi(player, 103000);
    Require(!player.GetVehicle() && !PrivateTaxi(player) && player.GetExactDist(&Landing) < 6.f, "The actual spline must carry the rider back to the Krazzworks platform");
    Require(player.GetItemCount(Samophlange) == 1 && !player.GetQuestRewardStatus(KrazzWorks), "Arrival must preserve the separate delivery");
    VisitMulgore(player, captain);
    Reward(player, captain, KrazzWorks);
    Require(player.GetQuestRewardStatus(KrazzWorks) && !player.GetItemCount(Samophlange), "Captain Krazz must take the actual delivery");
    std::cout << "PASS repaired native tower click, owner seat, abandonment, retry, physical arrival and separate delivery" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGyrocopter, false); }
