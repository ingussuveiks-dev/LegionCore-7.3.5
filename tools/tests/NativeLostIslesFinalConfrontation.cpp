#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "Group.h"
#include "MovementPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "VehiclePackets.h"

#include <thread>

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, WildRide = 25184, SlavePits = 25213, EscapeVelocity = 25214, CandyHeart = 25243;
constexpr uint32 Confrontation = 25251, Victory = 25265, Uniform = 39592, Ride = 39598, Prince = 39582, CombatPrince = 395820;
constexpr uint32 CombatSpawn = 146736042, FieldGoal = 73994;

void ApplyConfrontationMigration(char const* path)
{
    if (!path || !*path)
        return;
    std::ifstream input(path);
    Require(bool(input), "The staged Final Confrontation migration must be readable");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadConfrontation()
{
    std::string const quests = "(14245,24864,24958,25110,25184,25200,25201,25202,25203,25204,25207,25213,25214,25243,25244,25251,25265,25266)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN "
        "(190660,242898,242893,243044,243045,146736042,243122,243138)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(39592,39598)) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(73989,73991,74014,74015,74016,74017,74916))").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_wdb SELECT * FROM legion_world.creature_template_wdb");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(73568,73607,73756,74025)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND "
        "(entryorguid IN(39582,395820,39594) OR (entryorguid=38387 AND event_type=47 AND event_param1=25251))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(38387,39582,395820,39594)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=25265");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=74028");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(39592,39598) OR spell_id=71917");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"creature", "conditions", "creature_template", "creature_template_wdb", "spell_area", "spell_script_names", "quest_template_addon", "smart_scripts"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The confrontation probe requires isolated data before mutations");
    }

    // Load the other deployed Lost Isles bindings into the older disposable snapshot.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE area=4720 AND spell=73756 AND quest_start=25184 AND quest_end=25265 AND quest_end_status=74");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart_offer',AIName='' WHERE entry=39341 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart' WHERE entry=39329 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling: real lure owner')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73746,'spell_lost_isles_summon_mine_cart' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73746 AND ScriptName='spell_lost_isles_summon_mine_cart')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73755,'spell_lost_isles_mine_cart_exit' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73755 AND ScriptName='spell_lost_isles_mine_cart_exit')");
    ApplyConfrontationMigration(std::getenv("LEGION_LOST_ISLES_GREELY_MIGRATION"));
    ApplyConfrontationMigration(std::getenv("LEGION_LOST_ISLES_BRANCH_MIGRATION"));
    ApplyConfrontationMigration(std::getenv("LEGION_LOST_ISLES_FINAL_MIGRATION"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 18);
    for (uint32 id : {25200u, 25201u, 25202u, 25203u, EscapeVelocity, CandyHeart, 25244u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    sObjectMgr->LoadNPCSpellClickSpells();
    LoadMulgoreActors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, CombatSpawn + 1);
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellTargetPositions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void PrepareContender(LootPlayer& player)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 prerequisite : {WildRide, SlavePits, EscapeVelocity, CandyHeart})
        player.SetRewardedQuest(prerequisite);
}

Creature* BoardUniform(LootPlayer& player, Creature& uniform)
{
    VisitMulgore(player, uniform);
    Require(uniform.InSamePhase(&player), "The original uniform must be visible to the contender");
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = uniform.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Advance(player, 1500);
    auto* vehicle = player.GetVehicleCreatureBase();
    if (vehicle)
        vehicle->Update(100);
    std::cout << "POINT Uniform boarding actual=" << bool(vehicle) << " owned=" << player.GetSummonList(Ride)->size()
        << " objective=" << player.GetQuestObjectiveData(Confrontation, Uniform)
        << " status=" << unsigned(player.GetQuestStatus(Confrontation)) << " zone=" << player.GetZoneId() << std::endl;
    if (!vehicle)
        return nullptr;
    Require(vehicle->GetEntry() == Ride && vehicle->ToTempSummon() &&
        vehicle->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Seating must happen on the player's actual summoned uniform");
    return vehicle;
}

void CheckConfrontation()
{
    LoadConfrontation();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 38387, 242898);
    auto& uniform = *Spawn(map, Uniform, 242893);
    auto& enemy = *Spawn(map, CombatPrince, CombatSpawn);
    auto& thrall = *Spawn(map, 39594, 243045);
    Group group;
    LootPlayer outsider(KeepSession(map, "Lost Isles final visitor"), map, 361410, uniform.GetPosition());
    LootPlayer contender(KeepSession(map, "Lost Isles final rider"), map, 361411, sassy.GetPosition());
    LootPlayer member(KeepSession(map, "Lost Isles final group member"), map, 361412, sassy.GetPosition());
    PrepareContender(outsider);
    PrepareContender(contender);
    bool const baseline = std::getenv("LEGION_LOST_ISLES_FINAL_BASELINE");
    Require(bool(sObjectMgr->GetCreatureData(243044)) == baseline,
        "The extra static surrender actor must be present only in the counterfactual");
    Require(enemy.GetPhaseMask() == (baseline ? 65535u : 32768u), "The hostile prince must publish in the intended confrontation phase");
    auto* unrelatedRide = BoardUniform(outsider, uniform);
    Require(bool(unrelatedRide) == baseline, "The original flag alone must admit an outsider only in the counterfactual");
    if (unrelatedRide)
        outsider.ExitVehicle();

    VisitMulgore(contender, sassy);
    Accept(contender, sassy, Confrontation);
    Require(contender.GetQuestStatus(Confrontation) == QUEST_STATUS_INCOMPLETE, "Sassy must start the real Final Confrontation");
    auto* ride = BoardUniform(contender, uniform);
    Require(ride && ride->GetVehicleKit() && ride->GetVehicleKit()->GetPassenger(0) == &contender &&
        contender.GetQuestObjectiveData(Confrontation, Uniform) == 1, "The genuine player seat must award the original uniform objective once");

    Position const attack = enemy.GetNearPosition(7.f, 0.f);
    auto reachDock = [&](LootPlayer& player, Creature* suit)
    {
        Require(suit != nullptr, "The active contender could not board their own suit");
        map.CreatureRelocation(suit, attack.GetPositionX(), attack.GetPositionY(), attack.GetPositionZ(), attack.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        Advance(player, 200);
    };
    if (!baseline)
    {
        ObjectGuid const abandoned = ride->GetGUID();
        Abandon(contender, Confrontation);
        ride->Update(100);
        map.RemoveAllObjectsInRemoveList();
        Require(!contender.GetVehicle() && !map.GetCreature(abandoned), "Abandonment must clear the old driver and suit");
        auto const* summonSpell = sSpellMgr->GetSpellInfo(73991);
        uint32 const cooldown = std::max(summonSpell->GetRecoveryTime(), summonSpell->Cooldowns.StartRecoveryTime);
        Require(cooldown <= 10000, "Review the native uniform cooldown before extending the probe");
        std::this_thread::sleep_for(std::chrono::milliseconds(cooldown + 100));
        GameTime::UpdateGameTimers();
        Advance(contender, 2000);
        VisitMulgore(contender, sassy);
        Accept(contender, sassy, Confrontation);
        ride = BoardUniform(contender, uniform);
        Require(ride && ride->GetGUID() != abandoned && contender.GetQuestObjectiveData(Confrontation, Uniform) == 1,
            "The new accepted attempt must board a fresh suit and earn its own credit");

        PrepareContender(member);
        for (auto* other : {&member, &outsider})
        {
            VisitMulgore(*other, sassy);
            Accept(*other, sassy, Confrontation);
            reachDock(*other, BoardUniform(*other, uniform));
        }
        for (auto* grouped : {&contender, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = grouped->GetGUID();
            slot.Class = grouped->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            grouped->SetGroup(&group, 0);
        }
        Require(!ride->IsInPersonnalVisibilityList(member.GetGUID()) &&
            !ride->IsInPersonnalVisibilityList(outsider.GetGUID()), "Another rider cannot see the contender's personal suit");
    }
    reachDock(contender, ride);
    Require(enemy.InSamePhase(ride) && ride->IsWithinDistInMap(&enemy, 35.f), "The ridden uniform must reach the original dock encounter");
    uint64 before = enemy.GetHealth(ride);
    auto const result = ride->CastSpell(&enemy, FieldGoal, false);
    for (uint32 elapsed = 0; elapsed < 4000 && enemy.GetHealth(ride) == before; elapsed += 100)
    {
        ride->Update(100);
        enemy.Update(100);
        thrall.Update(100);
        Advance(contender, 100);
        map.MoveAllCreaturesInMoveList();
    }
    std::cout << "POINT Gallywix Field Goal result=" << unsigned(result) << " before=" << before << " after=" << enemy.GetHealth(ride)
        << " boss-phase=" << enemy.GetPhaseMask() << " Thrall-phase=" << thrall.GetPhaseMask() << std::endl;
    Require(enemy.GetHealth(ride) < before, "The original Field Goal must damage the hostile Gallywix");
    auto lethal = [&enemy](Unit& source)
    {
        uint32 const damage = uint32(std::ceil(double(enemy.GetHealth(&source)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&source)))) + 1;
        source.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (baseline)
        lethal(*ride);
    else
    {
        lethal(thrall);
        Require(enemy.IsAlive() && !contender.GetQuestObjectiveData(Confrontation, Prince),
            "Thrall must not finish the encounter for the players");
        LootPet pet(contender, map);
        pet.setFaction(contender.getFaction());
        pet.SetPhaseMask(contender.GetPhaseMask(), false);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        contender.SetMinion(&pet, true);
        pet.SetOwnerGUID(contender.GetGUID());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &contender,
            "The finishing pet must be registered to the actual rider");
        lethal(pet);
        contender.SetMinion(&pet, false);
        lethal(*ride);
        Require(member.GetQuestStatus(Confrontation) == QUEST_STATUS_COMPLETE &&
            member.GetQuestObjectiveData(Confrontation, Prince) == 1 && !outsider.GetQuestObjectiveData(Confrontation, Prince),
            "The pet's owner and eligible party member should get credit once without crediting a similarly eligible bystander");
        contender.SetGroup(nullptr, 0);
        member.SetGroup(nullptr, 0);
    }
    Advance(contender, 1500);
    bool const hasCredit = contender.GetQuestObjectiveData(Confrontation, Prince) == 1;
    std::cout << "POINT Gallywix final hit alive=" << enemy.IsAlive() << " credit=" << hasCredit
        << " objective=" << unsigned(contender.GetQuestStatus(Confrontation)) << std::endl;
    if (baseline)
    {
        Require(!enemy.IsAlive(), "The baseline must kill the combat Gallywix");
        std::cout << "EXPECTED COUNTERFACTUAL the unrelated player can board and combat Gallywix dies directly" << std::endl;
        return;
    }

    Require(hasCredit && contender.GetQuestStatus(Confrontation) == QUEST_STATUS_COMPLETE, "The genuine encounter must complete the original quest");
    std::list<Creature*> surrenderActors;
    contender.GetCreatureListWithEntryInGrid(surrenderActors, Prince, 45.f);
    Require(surrenderActors.size() == 1 && surrenderActors.front()->IsAlive() && surrenderActors.front()->ToTempSummon() &&
        surrenderActors.front()->ToTempSummon()->GetSummonerGUID() == enemy.GetGUID(),
        "The valid final hit must publish one living surrender actor from the combat prince");
    ObjectGuid const surrenderGuid = surrenderActors.front()->GetGUID();
    ObjectGuid const enemyGuid = enemy.GetGUID();
    ObjectGuid const thrallGuid = thrall.GetGUID();
    for (uint32 elapsed = 0; elapsed < 64000; elapsed += 100)
    {
        for (auto const& guid : {enemyGuid, surrenderGuid, thrallGuid})
            if (auto* actor = map.GetCreature(guid))
                actor->Update(100);
        ride->Update(100);
        Advance(contender, 100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    auto* remainingThrall = map.GetCreature(thrallGuid);
    std::cout << "POINT Dialogue cleanup surrender=" << bool(map.GetCreature(surrenderGuid)) <<
        " Thrall alive=" << (remainingThrall && remainingThrall->IsAlive()) <<
        " Thrall visible=" << (remainingThrall && remainingThrall->IsVisible()) << std::endl;
    Require(!map.GetCreature(surrenderGuid) && (!remainingThrall || (!remainingThrall->IsAlive() && !remainingThrall->IsVisible())),
        "The original surrender replies must finish and clear both dialogue actors before the fallback despawn");
    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    contender.GetSession()->HandleRequestVehicleExit(exit);
    Require(!contender.GetVehicle(), "The real vehicle exit must return control to the contender");
    VisitMulgore(contender, sassy);
    Reward(contender, sassy, Confrontation);
    Require(contender.GetQuestRewardStatus(Confrontation), "Sassy must reward the actual confrontation");
    if (!contender.IsActiveQuest(Victory))
        Accept(contender, sassy, Victory);
    Advance(contender, 1500);
    if (contender.IsBeingTeleportedNear())
    {
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = contender.GetGUID();
        contender.GetSession()->HandleMoveTeleportAck(ack);
    }
    Advance(contender, 1500);
    auto& receiver = *Spawn(map, 38935, 243122);
    Require(contender.GetQuestStatus(Victory) == QUEST_STATUS_COMPLETE && receiver.InSamePhase(&contender) &&
        contender.IsWithinDistInMap(&receiver, INTERACTION_DISTANCE), "Victory must send the contender to the actual phased Thrall at the docks");
    Reward(contender, receiver, Victory);
    Require(contender.GetQuestRewardStatus(Victory), "The original throne-side Thrall must reward Victory");
    Accept(contender, receiver, 25266);
    Require(contender.IsActiveQuest(25266), "Thrall must open Warchief's Emissary after Victory");
    std::cout << "PASS original uniform, vehicle combat, confrontation credit and Victory reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckConfrontation, false); }
