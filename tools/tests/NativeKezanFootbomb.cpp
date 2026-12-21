#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameTime.h"
#include "KezanFootbomb.h"
#include "MoveSpline.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include "Vehicle.h"

void AddSC_kezan_footbomb();

namespace
{
constexpr uint32 Kezan = 648, Replacements = 24488, Roughness = 24502, Shark = 37114, BoardingCredit = 48271;

void LoadFootbomb()
{
    std::string const quests = "(14071,14116,14126,14245,24488,24502,24503,24520,24567,24958,25213,28414)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid IN(146735278,240083)");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The coach's fixture spawn must be isolated");
    // Preserve the live coach placement while keeping this probe's object GUID vector small.
    WorldDatabase.DirectExecute("UPDATE creature SET guid=350278 WHERE guid=146735278 AND id=37106 AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(37106,37179,37213,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(37106,37179,37213,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(37106,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=201603 LIMIT 1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=201603");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) OR (SourceTypeOrReferenceId=18 AND SourceGroup=48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=48526");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=24502");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=59087 AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(69993,70016)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(69971,69976,69977,69978,69979,69980,69981,69982)");
    if (auto const* migration = std::getenv("LEGION_KEZAN_FOOTBOMB_MIGRATION"))
    {
        for (auto const* table : {"conditions", "creature_template", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The fixture must shadow all migration tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Roughness migration cannot be read");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                statements.push_back(std::move(statement));
        for (unsigned pass = 0; pass < 2; ++pass)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 12);
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kezan_footbomb();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kezan, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kezan, {}}});
}

void ClickBuccaneer(LootPlayer& player, Creature const& source)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void TickRun(Map& map, LootPlayer& player, ObjectGuid const& vehicleGuid, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
    {
        Tick(player, 50);
        if (auto* ride = map.GetCreature(vehicleGuid))
        {
            ride->Update(50);
            auto const sharks = *ride->GetSummonList(Shark);
            for (auto const& guid : sharks)
                if (auto* shark = map.GetCreature(guid))
                    shark->Update(50);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

Creature* FindBuccaneer(Map& map, LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(KezanFootbomb::Buccaneer))
        if (auto* ride = map.GetCreature(guid); KezanFootbomb::IsRoughnessBuccaneer(ride))
            return ride;
    return nullptr;
}

float FootbombSpeed(Creature const& vehicle)
{
    auto const* info = sSpellMgr->GetSpellInfo(KezanFootbomb::ThrowFootbomb);
    return info->GetMisc(vehicle.GetMap()->GetDifficultyID())->MiscData.Speed;
}

Position AimAtShark(Creature const& vehicle, Creature const& shark)
{
    if (shark.movespline->Finalized())
        return shark.GetPosition();
    // Account for the shark's current spline while the ball is in flight.
    Movement::MoveSpline projection = *shark.movespline;
    projection.updateState(int32(vehicle.GetExactDist2d(&shark) * 1000.f / FootbombSpeed(vehicle)));
    auto const position = projection.ComputePosition();
    return {position.x, position.y, position.z, position.orientation};
}

uint32 ShootFootbomb(LootPlayer& player, Creature& vehicle, Position const& destination)
{
    vehicle.SetOrientation(vehicle.GetAngle(&destination));
    std::cout << "POINT aim " << destination.GetPositionX() << ' ' << destination.GetPositionY() << ' ' << destination.GetPositionZ()
        << " facing=" << vehicle.GetOrientation() << " power=" << vehicle.GetPower(POWER_ENERGY) << std::endl;
    Require(player.GetUnitBeingMoved() == &vehicle, "The rider must control the Buccaneer when firing");
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = KezanFootbomb::ThrowFootbomb;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(vehicle.GetMapId(), KezanFootbomb::ThrowFootbomb,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, vehicle.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, destination};
    float const speed = FootbombSpeed(vehicle);
    packet.Cast.MissileTrajectory.Speed = speed;
    player.GetSession()->HandleCastSpellOpcode(packet);
    auto const* cast = vehicle.GetCurrentSpell(CURRENT_GENERIC_SPELL);
    auto const travelTime = cast && cast->GetSpellInfo()->Id == KezanFootbomb::ThrowFootbomb ? cast->GetDelayMoment() : 0;
    return 350 + std::max(uint32(travelTime), uint32(std::ceil(vehicle.GetExactDist2d(&destination) * 1000.f / speed)));
}

void WaitForFootbomb(Creature& ride)
{
    auto const* spell = sSpellMgr->GetSpellInfo(KezanFootbomb::ThrowFootbomb);
    for (unsigned attempt = 0; attempt < 120 &&
        (ride.GetGlobalCooldownMgr().HasGlobalCooldown(spell) || ride.HasSpellCooldown(spell->Id)); ++attempt)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(!ride.GetGlobalCooldownMgr().HasGlobalCooldown(spell) && !ride.HasSpellCooldown(spell->Id),
        "The action must be off cooldown before the next button request");
}

void CheckRepairedRoughness(Map& map, LootPlayer& player, Creature& coach, Creature& launcher)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(Roughness);
    player.CompleteQuest(Roughness);
    Require(!player.CanRewardQuest(quest, false), "A legacy completion with neither receipt must not pay out");

    VisitMulgore(player, launcher);
    ClickBuccaneer(player, launcher);
    auto* ride = FindBuccaneer(map, player);
    Require(ride && ride->GetEntry() == KezanFootbomb::Buccaneer, "The original click must summon a private native Buccaneer");
    auto const rideGuid = ride->GetGUID();
    TickRun(map, player, rideGuid, 300);
    Require(player.GetVehicleCreatureBase() == ride && player.GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(Roughness, BoardingCredit) == 1 && player.GetQuestObjectiveData(Roughness, Shark) == 0,
        "A real boarding must record just the one boarding objective and recover the legacy log");
    ClickBuccaneer(player, launcher);
    Require(player.GetSummonList(KezanFootbomb::Buccaneer)->size() == 1, "A second click cannot spawn another ride");

    LootPlayer observer(KeepSession(map, "Second Kezan Footbomb player"), map, 361411, coach.GetPosition());
    PrepareVisitor(observer, RACE_GOBLIN);
    observer.SetLevel(4);
    observer.GetSession()->SetServerControlledPlayer();
    observer.SetRewardedQuest(14071);
    observer.SetRewardedQuest(Replacements);
    VisitMulgore(observer, coach);
    Accept(observer, coach, Roughness);
    VisitMulgore(observer, launcher);
    Require(!observer.canSeeOrDetect(ride), "The observer cannot see a different attempt's Buccaneer");
    ClickBuccaneer(observer, launcher);
    auto* otherRide = FindBuccaneer(map, observer);
    Require(otherRide && otherRide != ride, "The second player must be able to start their own attempt at the same launcher");
    auto const otherRideGuid = otherRide->GetGUID();
    TickRun(map, observer, otherRideGuid, 300);
    Require(observer.GetVehicleCreatureBase() == otherRide && observer.GetQuestObjectiveData(Roughness, BoardingCredit) == 1,
        "The second actual rider must receive their own boarding receipt");

    TickRun(map, player, rideGuid, 5350);
    TickRun(map, observer, otherRideGuid, 5350);
    auto const sharks = *ride->GetSummonList(Shark);
    Require(sharks.size() == KezanFootbomb::SharkCount, "The native vehicle must launch eight sharks");
    std::set<uint32> summons;
    for (auto const& guid : sharks)
    {
        auto* shark = map.GetCreature(guid);
        Require(shark && shark->IsAlive() && !observer.canSeeOrDetect(shark), "The native sharks must be private live residents of the attempt");
        summons.insert(shark->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL));
    }
    Require(summons == std::set<uint32>{69971,69976,69977,69978,69979,69980,69981,69982}, "The eight original summon placements must all be used");

    auto const firstTarget = sharks.front();
    player.KilledMonsterCredit(Shark, firstTarget);
    Require(!player.GetQuestObjectiveData(Roughness, Shark), "Ordinary player or pet kill credit cannot replace a Footbomb impact");

    Position const firstLanding = map.GetCreature(firstTarget)->GetPosition();
    TickRun(map, player, rideGuid, ShootFootbomb(player, *ride, firstLanding));
    auto count = player.GetQuestObjectiveData(Roughness, Shark);
    Require(count > 0 && count < 8, "A real aimed Footbomb must credit one or more native sharks without completing the whole round");
    Require(!observer.GetQuestObjectiveData(Roughness, Shark), "Another player cannot receive that private vehicle's credit");

    WaitForFootbomb(*ride);
    TickRun(map, player, rideGuid, ShootFootbomb(player, *ride, firstLanding));
    Require(player.GetQuestObjectiveData(Roughness, Shark) == count, "A repeat impact at an already downed shark cannot credit it twice");

    for (auto const& guid : sharks)
    {
        auto* shark = map.GetCreature(guid);
        if (!shark || shark->IsDespawn() || shark->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH))
            continue;
        WaitForFootbomb(*ride);
        TickRun(map, player, rideGuid, ShootFootbomb(player, *ride, AimAtShark(*ride, *shark)));
        auto const after = player.GetQuestObjectiveData(Roughness, Shark);
        std::cout << "POINT shot credits=" << after << " previous=" << count << std::endl;
        Require(after > count, "The aimed shot must hit the advancing shark or its nearby team members");
        count = after;
        if (count == KezanFootbomb::SharkCount)
            break;
    }
    Require(count == KezanFootbomb::SharkCount && player.GetQuestStatus(Roughness) == QUEST_STATUS_COMPLETE,
        "Eight unique shark acknowledgements must complete the original quest");
    TickRun(map, player, rideGuid, 500);
    Require(!player.GetVehicle() && !FindBuccaneer(map, player) && FindBuccaneer(map, observer),
        "Completion must remove only the finishing rider's vehicle and restore their controls");
    // The map still updates actors whose vehicle has departed, including the final hit's one-second detonation.
    for (uint32 elapsed = 0; elapsed < 1000; elapsed += 50)
    {
        for (auto const& guid : sharks)
            if (auto* shark = map.GetCreature(guid))
                shark->Update(50);
        map.RemoveAllObjectsInRemoveList();
    }
    for (auto const& guid : sharks)
        Require(!map.GetCreature(guid), "Completion must clear each native shark");

    observer.ExitVehicle();
    TickRun(map, observer, otherRideGuid, 500);
    Require(!observer.GetVehicle() && !FindBuccaneer(map, observer) && observer.GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE,
        "Early exit must clean up the attempt and leave the objective available");
    VisitMulgore(observer, launcher);
    ClickBuccaneer(observer, launcher);
    otherRide = FindBuccaneer(map, observer);
    Require(otherRide && otherRide->GetGUID() != otherRideGuid, "A fresh vehicle must be available after an early exit");
    auto const retry = otherRide->GetGUID();
    TickRun(map, observer, retry, 300);
    Require(observer.GetVehicleCreatureBase() == otherRide && observer.GetQuestObjectiveData(Roughness, BoardingCredit) == 1,
        "Reboarding cannot count the boarding objective twice");
    Abandon(observer, Roughness);
    TickRun(map, observer, retry, 500);
    Require(!observer.GetVehicle() && !FindBuccaneer(map, observer), "Abandoning during a ride must cancel the private encounter");

    VisitMulgore(observer, coach);
    Accept(observer, coach, Roughness);
    VisitMulgore(observer, launcher);
    ClickBuccaneer(observer, launcher);
    auto* timedRide = FindBuccaneer(map, observer);
    Require(timedRide, "The reaccepted quest must start another native attempt");
    auto const timedGuid = timedRide->GetGUID();
    TickRun(map, observer, timedGuid, 6500);
    auto const missed = *timedRide->GetSummonList(Shark);
    Require(missed.size() == KezanFootbomb::SharkCount, "The reaccepted attempt must publish its own eight sharks");
    TickRun(map, observer, timedGuid, 45000);
    Require(!FindBuccaneer(map, observer) && !observer.GetVehicle() && observer.GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE &&
        !observer.GetQuestObjectiveData(Roughness, Shark), "A shark reaching the end of its run must leave an unfinished quest and restore controls");
    for (auto const& guid : missed)
        Require(!map.GetCreature(guid), "A failed round must despawn all its sharks");

    VisitMulgore(player, coach);
    Reward(player, coach, Roughness);
    Require(player.GetQuestRewardStatus(Roughness), "Coach Crosscheck must accept the completed native objectives");
    std::cout << "PASS Necessary Roughness native boarding, both owners, eight genuine hits, repeat protection, exit, retry, abandonment, timeout and reward" << std::endl;
}

void CheckFootbomb()
{
    LoadFootbomb();
    Map map(Kezan, 396, 0, DIFFICULTY_NONE);
    auto& coach = *Spawn(map, 37106, 350278);
    auto& clickTarget = *Spawn(map, 48526, 240083);
    if (!std::getenv("LEGION_KEZAN_FOOTBOMB_GOAL"))
    {
        LootPlayer player(KeepSession(map, "Kezan Footbomb player"), map, 361410, coach.GetPosition());
        PrepareVisitor(player, RACE_GOBLIN);
        player.SetLevel(4);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        player.SetRewardedQuest(14071);
        player.SetRewardedQuest(24567);
        player.SetRewardedQuest(Replacements);
        VisitMulgore(player, coach);
        Accept(player, coach, Roughness);
        Require(player.GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Roughness, Shark) &&
            !player.GetQuestObjectiveData(Roughness, BoardingCredit), "The authentic offer must leave both objectives untouched on acceptance");

        if (std::getenv("LEGION_KEZAN_FOOTBOMB_MIGRATION"))
        {
            CheckRepairedRoughness(map, player, coach, clickTarget);
            return;
        }

        VisitMulgore(player, clickTarget);
        Require(player.InSamePhase(&clickTarget) && clickTarget.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
            "The existing Buccaneer must be reachable through the ordinary spell-click packet");
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = clickTarget.GetGUID();
        player.GetSession()->HandleSpellClick(click);
        Tick(player, 200);
        std::cout << "POINT click status=" << player.GetQuestStatus(Roughness)
            << " shark=" << player.GetQuestObjectiveData(Roughness, Shark)
            << " seat=" << player.GetQuestObjectiveData(Roughness, BoardingCredit)
            << " actual vehicle=" << (player.GetVehicleCreatureBase() ? player.GetVehicleCreatureBase()->GetEntry() : 0) << std::endl;
        Require(player.GetQuestStatus(Roughness) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(Roughness, Shark),
            "The pinned baseline must reproduce completion without eight hits");
        std::cout << "EXPECTED COUNTERFACTUAL the ordinary Buccaneer click completed Necessary Roughness with zero shark hits" << std::endl;

        return;
    }

    LootPlayer kicker(KeepSession(map, "Kezan goal player"), map, 361411, coach.GetPosition());
    PrepareVisitor(kicker, RACE_GOBLIN);
    kicker.SetLevel(4);
    kicker.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    kicker.GetSession()->SetServerControlledPlayer();
    kicker.SetRewardedQuest(14071);
    kicker.SetRewardedQuest(24567);
    kicker.SetRewardedQuest(Replacements);
    kicker.SetRewardedQuest(Roughness);
    VisitMulgore(kicker, coach);
    Accept(kicker, coach, 24503);
    Require(kicker.GetQuestStatus(24503) == QUEST_STATUS_INCOMPLETE && !kicker.GetQuestObjectiveData(24503, 37203),
        "The actual goal offer starts before any successful kick");
    VisitMulgore(kicker, clickTarget);
    WorldPackets::Spells::SpellClick goalClick{WorldPacket(CMSG_SPELL_CLICK)};
    goalClick.SpellClickUnitGuid = clickTarget.GetGUID();
    kicker.GetSession()->HandleSpellClick(goalClick);
    clickTarget.Unit::Update(200);
    Tick(kicker, 200);
    std::cout << "POINT goal click status=" << kicker.GetQuestStatus(24503)
        << " goal=" << kicker.GetQuestObjectiveData(24503, 37203) << " phase=" << kicker.InSamePhase(&clickTarget)
        << " visible=" << kicker.canSeeOrDetect(&clickTarget) << " spellclick=" << clickTarget.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK)
        << " actual vehicle=" << (kicker.GetVehicleCreatureBase() ? kicker.GetVehicleCreatureBase()->GetEntry() : 0) << std::endl;
    Require(kicker.GetQuestStatus(24503) == QUEST_STATUS_COMPLETE && kicker.GetQuestObjectiveData(24503, 37203) == 1,
        "The pinned baseline must expose awarding the goal before the ball is kicked");
    std::cout << "EXPECTED COUNTERFACTUAL the ordinary Buccaneer click also credited the goal before the kick" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFootbomb, false); }
