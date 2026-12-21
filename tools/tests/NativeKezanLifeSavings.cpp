#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "KezanLifeSavings.h"
#include "MiscPackets.h"
#include "MoveSpline.h"
#include "MovementPackets.h"
#include "SpellMgr.h"
#include "Vehicle.h"

void AddSC_kezan_life_savings();
void AddSC_lost_isles_intro();

namespace
{
namespace Route = KezanLifeSavings;
constexpr uint32 DontGoIntoTheLight = 14239, NearDeath = 69010;
constexpr uint32 Gizmo = 36600, Doc = 36608;
constexpr uint32 HotRodKey = 46856, UseHotRodKey = 66393;

void LoadLifeSavings()
{
    std::string const quests = "(14001,14071,14113,14115,14116,14120,14121,14122,14123,14124,14125,14126,14153,14239,14245,14474,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(189840,189842,189977,243173)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36600,36608)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(101187,223113)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(207355,201791)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(4737,4720)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(59087,69010) AND area IN(4737,4720)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14113,14125,14126,14153,14239,14001)) "
        "OR (SourceTypeOrReferenceId=23 AND SourceGroup IN(4720,4737))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(92629,70389)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position "
        "WHERE id IN(92633,70390,74100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_end_scripts SELECT * FROM legion_world.quest_end_scripts WHERE id=14126");
    for (auto const* name : {"quest_template","quest_end_scripts","spell_target_position","spell_script_names","spell_area","gameobject","gameobject_template"})
    {
        auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The staged Life Savings migration requires isolated tables");
    }

    auto duplicates = WorldDatabase.Query("SELECT COUNT(*) FROM quest_end_scripts WHERE id=14126 AND command=6");
    Require(duplicates && duplicates->Fetch()[0].GetUInt64() == 139, "The original fixture must retain the 139 duplicated transfers");
    char const* migration = std::getenv("LEGION_KEZAN_LIFE_MIGRATION");
    Require(migration, "The isolated yacht check requires its migration");
    std::ifstream input(migration);
    Require(bool(input), "The staged Life Savings migration must be readable");
    std::vector<std::string> statements;
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            statements.push_back(std::move(statement));
    for (unsigned pass = 0; pass < 2; ++pass)
        for (auto const& statement : statements)
            WorldDatabase.DirectExecute(statement.c_str());
    auto migrated = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM quest_end_scripts WHERE id=14126),"
        "(SELECT COUNT(*) FROM gameobject WHERE id=201791 AND map=648),"
        "(SELECT COUNT(*) FROM spell_script_names WHERE ScriptName='spell_kezan_yacht_boarding')");
    Require(migrated && migrated->Fetch()[0].GetUInt64() == 0 && migrated->Fetch()[1].GetUInt64() == 1 &&
        migrated->Fetch()[2].GetUInt64() == 2, "Repeated import must retain one ladder, two covers and no duplicate end commands");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 18);
    for (uint32 id : {14113u, 14153u, 14123u, 14124u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kezan_life_savings();
    AddSC_lost_isles_intro();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Route::MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Route::MapId, {}}});
}

void PrepareApplicant(LootPlayer& player, Creature& sassy)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 prerequisite : {14071u, 14115u, 14116u, 14120u, 14121u, 14122u, 14123u, 14124u, 14125u})
        player.SetRewardedQuest(prerequisite);
    VisitMulgore(player, sassy);
    Require(player.InSamePhase(&sassy) && player.HasAura(59087), "The applicant needs Sassy's actual Kezan phase");
}

GameObject& LoadBoarding(Map& map, uint32 entry, uint64 spawn)
{
    auto const* data = sObjectMgr->GetGOData(spawn);
    Require(data && data->id == entry, "The original yacht boarding object is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object && object->isSpawned(), "The real yacht boarding object must be present");
    return *object;
}

void Use(LootPlayer& player, GameObject& source, bool report = false)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse packet{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        packet.Guid = source.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(packet);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
        packet.Guid = source.GetGUID();
        player.GetSession()->HandleGameObjectUse(packet);
    }
}

void CompleteMovie(LootPlayer& player)
{
    WorldPackets::Misc::CompleteMovie packet{WorldPacket(CMSG_COMPLETE_MOVIE)};
    player.GetSession()->HandleCompleteMovie(packet);
}

void CheckGroundedLanding(Map& map, LootPlayer& player, uint32 spell)
{
    auto const* destination = sSpellMgr->GetSpellTargetPosition(spell);
    Require(destination && destination->target_mapId == Route::MapId, "A native jump or travel must have its data destination");
    float const floor = map.GetHeight(player.GetPhases(), destination->target_X, destination->target_Y,
        destination->target_Z + 0.5f, true, 4.f, nullptr, &player);
    if (std::abs(floor - destination->target_Z) >= 1.0f)
        std::cout << "POINT destination " << spell << " floor=" << floor << " z=" << destination->target_Z << '\n';
    Require(std::abs(floor - destination->target_Z) < 1.0f, "The verified destination must be supported by matching collision geometry");
}

void VerifyJump(LootPlayer& player, uint32 spell)
{
    auto const* destination = sSpellMgr->GetSpellTargetPosition(spell);
    Advance(player, 4000);
    if (!destination || player.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) > 1.0f)
        std::cout << "POINT jump " << spell << " pos=" << player.GetPositionX() << ',' << player.GetPositionY() <<
            ',' << player.GetPositionZ() << " vehicle=" << bool(player.GetVehicle()) << " spline=" <<
            player.movespline->GetTimePassed() << '/' << player.movespline->Duration() << '\n';
    Require(destination && !player.GetVehicle() && player.GetExactDist(destination->target_X, destination->target_Y,
        destination->target_Z) < 1.0f && player.IsActiveQuest(Route::Quest) && player.GetItemCount(Route::Savings) == 1,
        "The original boarding spell must reach the deck with Life Savings still carried");
}

void VerifyArrival(LootPlayer& player)
{
    auto const* destination = sSpellMgr->GetSpellTargetPosition(Route::Travel);
    Require(destination && player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(destination->target_X,
        destination->target_Y, destination->target_Z) < 0.1f && player.m_homebindMapId == Route::MapId &&
        player.m_homebindAreaId == Route::ArrivalArea && std::abs(player.m_homebindX - destination->target_X) < 0.1f,
        "Native 74100 must queue the archived Lost Isles destination and bind its actual area");

    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Advance(player, 300);
    if (player.NeedPhaseRecalculate)
        player.GetPhaseMgr().Recalculate();
    if (player.NeedPhaseUpdate)
        player.GetPhaseMgr().Update();
    if (player.HasPendingTeleport() || player.isWatchingMovie() || player.HasAura(Route::RewardSpell) ||
        player.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) >= 1.0f ||
        player.GetAreaId() != Route::ArrivalArea || !player.HasAura(NearDeath))
        std::cout << "POINT arrival pending=" << player.HasPendingTeleport() << " movie=" << player.isWatchingMovie() <<
            " screen=" << player.HasAura(Route::RewardSpell) << " area=" << player.GetAreaId() <<
            " zone=" << player.GetZoneId() << " nearDeath=" << player.HasAura(NearDeath) <<
            " distance=" << player.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) << '\n';
    Require(!player.HasPendingTeleport() && !player.isWatchingMovie() && !player.HasAura(Route::RewardSpell) &&
        player.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) < 1.f &&
        player.GetAreaId() == Route::ArrivalArea && player.HasAura(NearDeath),
        "The actual arrival ACK must restore movement and trigger the existing Lost Isles arrival state");
}

void CheckLifeSavings()
{
    LoadLifeSavings();
    Map map(Route::MapId, 423, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 34668, 189840);
    auto& headquarters = *Spawn(map, Route::Gallywix, 189842);
    auto& yacht = *Spawn(map, Route::Gallywix, Route::GallywixOnYacht);
    auto& gizmo = *Spawn(map, Gizmo, 243173);
    auto& mortar = LoadBoarding(map, Route::Mortar, Route::MortarSpawn);
    auto& ladder = LoadBoarding(map, Route::Ladder, Route::LadderSpawn);
    LootPlayer player(KeepSession(map, "Life Savings traveler"), map, 361410, sassy.GetPosition());
    PrepareApplicant(player, sassy);
    CheckGroundedLanding(map, player, Route::MortarJump);
    CheckGroundedLanding(map, player, Route::LadderJump);
    CheckGroundedLanding(map, player, Route::Travel);
    Accept(player, sassy, Route::Quest);
    Require(player.GetQuestStatus(Route::Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Route::Savings) == 1,
        "Sassy's native quest acceptance must provide the real Life Savings");
    VisitMulgore(player, headquarters);
    Require(player.GetQuestDialogStatus(&headquarters) == QuestGiverStatus::None, "The headquarters prince must not show the yacht turn-in");
    Reward(player, headquarters, Route::Quest);
    Require(!player.GetQuestRewardStatus(Route::Quest) && player.GetItemCount(Route::Savings) == 1 && !player.isWatchingMovie(),
        "The headquarters prince cannot consume the player's savings or launch the departure");
    Use(player, mortar);
    Advance(player, 500);
    Require(player.GetExactDist(&headquarters) < 10.f, "The mortar cannot launch a player at headquarters");

    VisitMulgore(player, mortar);
    if (!Route::CanBoard(player, mortar))
        std::cout << "POINT mortar phase=" << player.InSamePhase(&mortar) << " los=" << player.IsWithinLOSInMap(&mortar) <<
            " range=" << player.GetExactDist(&mortar) << " area=" << player.GetAreaId() << '\n';
    Use(player, mortar);
    auto const firstLaunch = player.movespline->GetId();
    Use(player, mortar, true);
    Require(player.movespline->GetId() == firstLaunch, "The paired interaction packets must retain one boarding jump");
    VerifyJump(player, Route::MortarJump);
    VisitMulgore(player, yacht);
    Reward(player, yacht, Route::Quest);
    Require(player.GetQuestRewardStatus(Route::Quest) && !player.GetItemCount(Route::Savings) &&
        player.isWatchingMovie() && player.HasAura(Route::RewardSpell) && !player.HasPendingTeleport(),
        "The real yacht turn-in must pay once and begin movie 22 with the original screen effect");
    Advance(player, 6000);
    Require(player.isWatchingMovie() && !player.HasPendingTeleport(), "The prior two-second window cannot interrupt the movie");
    CompleteMovie(player);
    CompleteMovie(player);
    VerifyArrival(player);
    CompleteMovie(player);
    Require(!player.HasPendingTeleport(), "A repeated completion must not send a second Lost Isles transfer");

    // Let the real beach scene provide the next quest rather than creating a questgiver by hand.
    gizmo.AI()->MoveInLineOfSight_Safe(&player);
    Advance(player, 200);
    Creature* doctor = player.FindNearestCreature(Doc, 20.f, true);
    if (!doctor)
        std::cout << "POINT doctor missing gizmo phase=" << player.InSamePhase(&gizmo) <<
            " playerMask=" << player.GetPhaseMask() << " gizmoMask=" << gizmo.GetPhaseMask() <<
            " distance=" << player.GetExactDist(&gizmo) << " nearDeath=" << player.HasAura(NearDeath) <<
            " script=" << gizmo.GetScriptId() << '\n';
    Require(doctor && doctor->IsInPersonnalVisibilityList(player.GetGUID()), "Gizmo must summon the personal Lost Isles doctor");
    for (uint32 time = 0; time < 26000; time += 100)
    {
        Advance(player, 100);
        doctor->Update(100);
    }
    Require(!player.HasAura(NearDeath), "The original doctor must complete the revival before offering the next quest");
    auto const* intro = sQuestDataStore->GetQuestTemplate(DontGoIntoTheLight);
    if (!intro || !intro->IsAutoComplete() || !doctor->hasInvolvedQuest(DontGoIntoTheLight) ||
        !player.CanInteractWithQuestGiver(doctor))
        std::cout << "POINT intro auto=" << (intro && intro->IsAutoComplete()) << " relation=" <<
            doctor->hasInvolvedQuest(DontGoIntoTheLight) << " npcFlags=" << doctor->GetUInt32Value(UNIT_FIELD_NPC_FLAGS) <<
            " inWorld=" << doctor->IsInWorld() << " alive=" << doctor->IsAlive() << " hostile=" <<
            doctor->IsHostileTo(&player) << " distance=" << player.GetExactDist(doctor) <<
            " interact=" << player.CanInteractWithQuestGiver(doctor) << '\n';
    Require(intro && intro->IsAutoComplete() && doctor->hasInvolvedQuest(DontGoIntoTheLight) &&
        player.CanInteractWithQuestGiver(doctor), "The recovered doctor must offer the native objective-free turn-in");
    Reward(player, *doctor, DontGoIntoTheLight);
    Require(player.GetQuestRewardStatus(DontGoIntoTheLight), "The actual first Lost Isles quest must be rewardable after revival");

    LootPlayer ladderUser(KeepSession(map, "Kezan ladder applicant"), map, 361411, sassy.GetPosition());
    PrepareApplicant(ladderUser, sassy);
    // Keep the approach in the water. GetNearPosition snaps to the deck above the ladder.
    Position const water{ladder.GetPositionX() - 0.8f, ladder.GetPositionY(), ladder.GetPositionZ() + 1.0f};
    Move(ladderUser, water);
    Use(ladderUser, ladder, true);
    Advance(ladderUser, 500);
    Require(ladderUser.GetExactDist(&water) < 0.25f, "The ladder must require the actual active quest");
    VisitMulgore(ladderUser, sassy);
    Accept(ladderUser, sassy, Route::Quest);
    Move(ladderUser, water);
    if (!Route::CanBoard(ladderUser, ladder))
        std::cout << "POINT ladder phase=" << ladderUser.InSamePhase(&ladder) << " los=" << ladderUser.IsWithinLOSInMap(&ladder) <<
            " range=" << ladderUser.GetExactDist(&ladder) << " active=" << ladderUser.IsActiveQuest(Route::Quest) << '\n';
    Use(ladderUser, ladder, true);
    VerifyJump(ladderUser, Route::LadderJump);
    VisitMulgore(ladderUser, yacht);
    Reward(ladderUser, yacht, Route::Quest);
    Require(ladderUser.isWatchingMovie() && !ladderUser.HasPendingTeleport(), "Ladder use does not skip the movie");
    Advance(ladderUser, 151000);
    VerifyArrival(ladderUser);

    LootPlayer driver(KeepSession(map, "Kezan Hot Rod applicant"), map, 361412, sassy.GetPosition());
    PrepareApplicant(driver, sassy);
    Accept(driver, sassy, Route::Quest);
    Require(driver.AddItem(HotRodKey, 1), "The fixture needs the carried key from the rewarded Hot Rod quest");
    VisitMulgore(driver, mortar);
    Require(driver.CastSpell(&driver, UseHotRodKey, true, driver.GetItemByEntry(HotRodKey)) == SPELL_CAST_OK,
        "The original Hot Rod key must cast its vehicle summon");
    Advance(driver, 500);
    Require(driver.GetVehicleCreatureBase() && driver.GetVehicleCreatureBase()->GetEntry() == Route::HotRod,
        "The original key must seat the Hot Rod's actual owner");
    if (!Route::CanBoard(driver, mortar))
        std::cout << "POINT mounted mortar contact=" << driver.CanContact() << " phase=" << driver.InSamePhase(&mortar) <<
            " los=" << driver.IsWithinLOSInMap(&mortar) << " mover=" << driver.GetUnitBeingMoved()->GetEntry() <<
            " summon spell=" << driver.GetVehicleCreatureBase()->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) <<
            " active=" << driver.IsActiveQuest(Route::Quest) << '\n';
    Use(driver, mortar, true);
    VerifyJump(driver, Route::MortarJump);

    LootPlayer returning(KeepSession(map, "Interrupted Kezan departure"), map, 361413, sassy.GetPosition());
    PrepareApplicant(returning, sassy);
    returning.SetRewardedQuest(Route::Quest);
    VisitMulgore(returning, yacht);
    sScriptMgr->OnPlayerLogin(&returning, false);
    Advance(returning, 1000);
    Require(!returning.isWatchingMovie(), "Recovery must not replay a cinematic after a saved reward");
    VerifyArrival(returning);
    std::cout << "PASS native mortar, Hot Rod and ladder boarding, yacht-only reward, movie ACK, timeout, recovery, binding, arrival and first Lost Isles quest\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLifeSavings, false); }
