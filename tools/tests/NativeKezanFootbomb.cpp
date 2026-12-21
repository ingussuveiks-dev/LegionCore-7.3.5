#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CellImpl.h"
#include "CreatureTextMgr.h"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "KezanFootbomb.h"
#include "MoveSpline.h"
#include "ObjectVisitors.hpp"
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
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid IN(146735278,240083,338297)");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The coach's fixture spawn must be isolated");
    // Preserve the live coach placement while keeping this probe's object GUID vector small.
    WorldDatabase.DirectExecute("UPDATE creature SET guid=350278 WHERE guid=146735278 AND id=37106 AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(37106,37179,37213,423070,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(37106,37179,37203,37213,423070,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(37106,37203,423070,48526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints SELECT * FROM legion_world.waypoints WHERE entry=423070");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=201603 LIMIT 1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=201603");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) OR (SourceTypeOrReferenceId=18 AND SourceGroup=48526) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(70052,70065)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(24503,28414)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry=37203)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=48526");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id IN(19,41,24502)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=59087 AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(69993,70016,70052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(69971,69976,69977,69978,69979,69980,69981,69982)");
    auto const* roughnessMigration = std::getenv("LEGION_KEZAN_FOOTBOMB_MIGRATION");
    auto const* goalPredecessor = std::getenv("LEGION_KEZAN_GOAL_PREDECESSOR");
    auto const* goalMigration = std::getenv("LEGION_KEZAN_GOAL_MIGRATION");
    if (roughnessMigration || goalPredecessor || goalMigration)
    {
        for (auto const* table : {"conditions", "creature_template", "spell_script_names", "quest_template",
            "quest_template_addon", "creature_queststarter", "quest_start_scripts", "smart_scripts"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The fixture must shadow all migration tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY (entryorguid,source_type,id,link)");
    }
    for (auto const* migration : {roughnessMigration, goalPredecessor, goalMigration})
    {
        if (!migration)
            continue;

        std::ifstream input(migration);
        Require(bool(input), "The staged Footbomb migration cannot be read");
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
    sSmartWaypointMgr->LoadFromDB();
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

float FootbombSpeed(Creature const& vehicle, uint32 spellId = KezanFootbomb::ThrowFootbomb)
{
    auto const* info = sSpellMgr->GetSpellInfo(spellId);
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

uint32 ShootFootbomb(LootPlayer& player, Creature& vehicle, Position const& destination,
    uint32 spellId = KezanFootbomb::ThrowFootbomb, float pitch = 0.0f)
{
    vehicle.SetOrientation(vehicle.GetAngle(&destination));
    std::cout << "POINT aim " << destination.GetPositionX() << ' ' << destination.GetPositionY() << ' ' << destination.GetPositionZ()
        << " facing=" << vehicle.GetOrientation() << " power=" << vehicle.GetPower(POWER_ENERGY) << std::endl;
    Require(player.GetUnitBeingMoved() == &vehicle, "The rider must control the Buccaneer when firing");
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spellId;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(vehicle.GetMapId(), spellId,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, vehicle.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, destination};
    float const speed = FootbombSpeed(vehicle, spellId);
    packet.Cast.MissileTrajectory.Speed = speed;
    packet.Cast.MissileTrajectory.Pitch = pitch;
    player.GetSession()->HandleCastSpellOpcode(packet);
    auto const* cast = vehicle.GetCurrentSpell(CURRENT_GENERIC_SPELL);
    auto const travelTime = cast && cast->GetSpellInfo()->Id == spellId ? cast->GetDelayMoment() : 0;
    float const horizontalSpeed = speed * std::cos(pitch);
    auto const* info = sSpellMgr->GetSpellInfo(spellId);
    float const launchDelay = info->GetMisc(vehicle.GetMap()->GetDifficultyID())->MiscData.LaunchDelay;
    return 350 + std::max(uint32(travelTime), uint32(std::ceil((vehicle.GetExactDist2d(&destination) / horizontalSpeed + launchDelay) * 1000.f)));
}

void WaitForFootbomb(Creature& ride, uint32 spellId = KezanFootbomb::ThrowFootbomb)
{
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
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
    if (std::getenv("LEGION_KEZAN_GOAL_MIGRATION"))
        Require(player.GetQuestStatus(KezanFootbomb::FourthAndGoal) == QUEST_STATUS_INCOMPLETE,
            "The Roughness reward packet must auto-accept the canonical goal variant");
    std::cout << "PASS Necessary Roughness native boarding, both owners, eight genuine hits, repeat protection, exit, retry, abandonment, timeout and reward" << std::endl;
}

Creature* FindGoalBuccaneer(Map& map, LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(KezanFootbomb::GoalBuccaneer))
        if (auto* ride = map.GetCreature(guid); KezanFootbomb::IsGoalBuccaneer(ride))
            return ride;
    return nullptr;
}

std::list<Creature*> FindGoalScenes(Creature& launcher)
{
    std::list<Creature*> scenes;
    Trinity::AllCreaturesOfEntryInRange checker(&launcher, KezanFootbomb::GoalScene, 100.0f);
    Trinity::CreatureListSearcher<Trinity::AllCreaturesOfEntryInRange> searcher(&launcher, scenes, checker);
    Trinity::VisitNearbyObject(&launcher, 100.0f, searcher);
    return scenes;
}

Creature* EnterGoalRide(Map& map, LootPlayer& player, Creature& launcher, uint32 quest)
{
    using namespace KezanFootbomb;
    VisitMulgore(player, launcher);
    ClickBuccaneer(player, launcher);
    auto* ride = FindGoalBuccaneer(map, player);
    Require(ride && !player.GetVehicle(), "The click must summon the native goal vehicle before the seat acknowledgement");
    ClickBuccaneer(player, launcher);
    Require(player.GetSummonList(GoalBuccaneer)->size() == 1, "Repeated click must keep one goal vehicle");
    TickRun(map, player, ride->GetGUID(), 1000);
    Require(IsGoalDriver(ride, &player) && player.GetVehicleCreatureBase() == ride && player.GetUnitBeingMoved() == ride,
        "The native goal aura must seat the actual owner in the correct vehicle");
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, GoalTarget),
        "An actual seat join must leave the goal unscored");
    return ride;
}

void CheckFourthAndGoal(Map& map, Creature& coach, Creature& launcher)
{
    using namespace KezanFootbomb;
    auto& goal = *Spawn(map, GoalTarget, GoalTargetSpawn);
    LootPlayer kicker(KeepSession(map, "Fourth and Goal player"), map, 361410, coach.GetPosition());
    LootPlayer legacy(KeepSession(map, "Older Fourth and Goal player"), map, 361411, coach.GetPosition());
    for (auto* player : {&kicker, &legacy})
    {
        PrepareVisitor(*player, RACE_GOBLIN);
        player->SetLevel(4);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->GetSession()->SetServerControlledPlayer();
        player->SetRewardedQuest(14071);
        player->SetRewardedQuest(24567);
        player->SetRewardedQuest(Replacements);
        player->SetRewardedQuest(Roughness);
        VisitMulgore(*player, coach);
    }

    auto const* canonical = sQuestDataStore->GetQuestTemplate(FourthAndGoal);
    auto const* oldQuest = sQuestDataStore->GetQuestTemplate(LegacyFourthAndGoal);
    Require(coach.hasQuest(FourthAndGoal) && !coach.hasQuest(LegacyFourthAndGoal) && coach.hasInvolvedQuest(LegacyFourthAndGoal),
        "Coach must offer the 7.3.5 variant and retain the earlier quest's real turn-in");
    Require(sQuestDataStore->GetQuestTemplate(Roughness)->NextQuestIdChain == FourthAndGoal,
        "The ordinary Roughness reward must present the same variant");
    Accept(kicker, coach, FourthAndGoal);
    legacy.AddQuestAndCheckCompletion(oldQuest, &coach); // Model an older accepted log before the offer changed.
    Require(!legacy.CanTakeQuest(canonical, false), "An older accepted quest must suppress the duplicate offer");

    kicker.SetQuestStatus(FourthAndGoal, QUEST_STATUS_COMPLETE);
    Require(!kicker.CanRewardQuest(canonical, false), "An older COMPLETE record without the objective must not grant rewards");
    auto* ride = EnterGoalRide(map, kicker, launcher, FourthAndGoal);
    auto rideGuid = ride->GetGUID();
    VisitMulgore(legacy, launcher);
    legacy.CastSpell(ride, BoardGoalBuccaneer, true);
    Tick(legacy, 300);
    Require(!legacy.GetVehicle() && !legacy.HasAura(BoardGoalBuccaneer), "A second player cannot board the first player's ride");

    auto* otherRide = EnterGoalRide(map, legacy, launcher, LegacyFourthAndGoal);
    auto const otherRideGuid = otherRide->GetGUID();
    Require(otherRide != ride && !kicker.canSeeOrDetect(otherRide) && !legacy.canSeeOrDetect(ride),
        "Both players must have separate visible attempts");
    legacy.ExitVehicle();
    TickRun(map, legacy, otherRideGuid, 300);
    Require(!FindGoalBuccaneer(map, legacy) && !legacy.HasAura(GoalSight) && !legacy.HasAura(BoardGoalBuccaneer),
        "Exit must restore the controls and remove the private vehicle and its auras");
    otherRide = EnterGoalRide(map, legacy, launcher, LegacyFourthAndGoal);
    Require(otherRide->GetGUID() != otherRideGuid, "Retry must allocate a fresh vehicle");

    kicker.KilledMonsterCredit(GoalTarget, goal.GetGUID());
    ride->CastSpell(goal.GetPositionX(), goal.GetPositionY(), goal.GetPositionZ(), GoalImpact, true);
    TickRun(map, kicker, rideGuid, 500);
    Require(!kicker.GetQuestObjectiveData(FourthAndGoal, GoalTarget), "Ordinary kill credit and an unlinked impact must not score");
    Position const miss{ride->GetPositionX() - 30.f, ride->GetPositionY(), ride->GetPositionZ()};
    TickRun(map, kicker, rideGuid, ShootFootbomb(kicker, *ride, miss, KickFootbomb));
    Require(!kicker.GetQuestObjectiveData(FourthAndGoal, GoalTarget), "A real missed shot must leave the quest unfinished");

    auto kickAtGoal = [&map, &goal](LootPlayer& player, Creature& vehicle)
    {
        WaitForFootbomb(vehicle, KickFootbomb);
        float const pitch = std::atan2(goal.GetPositionZ() - vehicle.GetPositionZ(), vehicle.GetExactDist2d(&goal)) + 0.3f;
        auto const guid = vehicle.GetGUID();
        TickRun(map, player, guid, ShootFootbomb(player, vehicle, goal.GetPosition(), KickFootbomb, pitch));
    };
    WaitForFootbomb(*ride, KickFootbomb);
    float const interruptedPitch = std::atan2(goal.GetPositionZ() - ride->GetPositionZ(), ride->GetExactDist2d(&goal)) + 0.3f;
    auto const interruptedFlight = ShootFootbomb(kicker, *ride, goal.GetPosition(), KickFootbomb, interruptedPitch);
    Abandon(kicker, FourthAndGoal);
    TickRun(map, kicker, rideGuid, interruptedFlight);
    Require(!FindGoalBuccaneer(map, kicker) && !kicker.GetVehicle() && FindGoalScenes(launcher).empty() &&
        !legacy.GetQuestObjectiveData(LegacyFourthAndGoal, GoalTarget), "Abandonment must cancel the in-flight shot without scoring for either player");
    VisitMulgore(kicker, coach);
    Accept(kicker, coach, FourthAndGoal);
    ride = EnterGoalRide(map, kicker, launcher, FourthAndGoal);
    rideGuid = ride->GetGUID();

    kickAtGoal(kicker, *ride);
    Require(kicker.GetQuestStatus(FourthAndGoal) == QUEST_STATUS_COMPLETE && kicker.GetQuestObjectiveData(FourthAndGoal, GoalTarget) == 1 &&
        !legacy.GetQuestObjectiveData(LegacyFourthAndGoal, GoalTarget), "Only the seated shooter gets credit for their actual goal hit");
    kickAtGoal(legacy, *otherRide);
    Require(legacy.GetQuestStatus(LegacyFourthAndGoal) == QUEST_STATUS_COMPLETE &&
        legacy.GetQuestObjectiveData(LegacyFourthAndGoal, GoalTarget) == 1, "The retained quest must also complete from a real shot");

    auto scenes = FindGoalScenes(launcher);
    std::cout << "POINT goal scenes found=" << scenes.size() << std::endl;
    Require(scenes.size() == 2, "Two successful players must get two independently published scenes");
    for (auto* scene : scenes)
        Require(IsGoalScene(scene) && kicker.canSeeOrDetect(scene) != legacy.canSeeOrDetect(scene) &&
            !scene->movespline->Finalized(), "Each authored flying scene must be running and visible only to its own player");

    kickAtGoal(kicker, *ride);
    scenes = FindGoalScenes(launcher);
    Require(scenes.size() == 2 && kicker.GetQuestObjectiveData(FourthAndGoal, GoalTarget) == 1,
        "A repeated kick must neither add credit nor replay the scene");

    auto const retriedRide = otherRide->GetGUID();
    std::vector<ObjectGuid> sceneGuids;
    for (auto* scene : scenes)
        sceneGuids.push_back(scene->GetGUID());
    for (uint32 elapsed = 0; elapsed < 90000 && (kicker.GetVehicle() || legacy.GetVehicle()); elapsed += 50)
    {
        for (auto const& guid : sceneGuids)
            if (auto* scene = map.GetCreature(guid))
                scene->Update(50);
        TickRun(map, kicker, rideGuid, 50);
        TickRun(map, legacy, retriedRide, 50);
    }
    Require(!kicker.GetVehicle() && !legacy.GetVehicle() && !FindGoalBuccaneer(map, kicker) && !FindGoalBuccaneer(map, legacy),
        "The scene must finish the rides and restore both movers");
    for (auto const& guid : sceneGuids)
        Require(!map.GetCreature(guid), "The scene actors must despawn at the end of their path");

    VisitMulgore(kicker, coach);
    Reward(kicker, coach, FourthAndGoal);
    VisitMulgore(legacy, coach);
    Reward(legacy, coach, LegacyFourthAndGoal);
    Require(kicker.GetQuestRewardStatus(FourthAndGoal) && legacy.GetQuestRewardStatus(LegacyFourthAndGoal),
        "Coach Crosscheck must reward both completed log variants");
    Require(kicker.FindQuestSlot(24520) < MAX_QUEST_LOG_SIZE && legacy.FindQuestSlot(24520) < MAX_QUEST_LOG_SIZE &&
        !legacy.CanTakeQuest(canonical, false), "Either genuine reward must auto-accept Give Sassy the News without a second goal reward");
    std::cout << "PASS Fourth and Goal native offers, seats, miss, authentic goals, two private scenes, exit, retry and both rewards" << std::endl;
}

void CheckFootbomb()
{
    LoadFootbomb();
    Map map(Kezan, 396, 0, DIFFICULTY_NONE);
    auto& coach = *Spawn(map, 37106, 350278);
    auto& clickTarget = *Spawn(map, 48526, 240083);
    if (std::getenv("LEGION_KEZAN_TEST_GOAL"))
    {
        CheckFourthAndGoal(map, coach, clickTarget);
        return;
    }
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
