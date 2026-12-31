#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "GameObjectModel.h"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "Transport.h"
#include "Vehicle.h"

void AddSC_skyshredder_dispatch();
void AddSC_skyshredder_shore();
void AddSC_twilight_aiming_high();

namespace
{
constexpr uint32 Skyshredder = 207227, ShipPath = 2600, Deck = 765, Turret = 49135, OffTheWall = 28591;
constexpr uint32 AllianceCannon = 207277, CannonSpawn = 540902, ShipSpawn = 26;
constexpr uint64 FirstTurret = 11800235;

void LoadSkyshredder(char const* migration, char const* dispatchMigration, char const* ammunitionMigration,
    char const* shoreMigration, char const* aimingMigration, char const* assaultMigration)
{
    std::string const quests = "(28589,28590,28591,28592,28593,28594,28597,28598,28599,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Skyshredder requires private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "map=765 OR guid IN(153270,153905,153906,152340,153456,152794,153389,260979)");
    shadow("gameobject", "map=765 OR id=207277");
    shadow("gameobject_template", "entry IN(207227,207263,207277,207296)");
    shadow("npc_spellclick_spells", "npc_entry=49135");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup=49135 AND SourceEntry=57346) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(91571,91574))");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry IN(1554,49025,49124)");
    shadow("transports", "entry=207227 OR guid=26");
    if (dispatchMigration || ammunitionMigration || aimingMigration || shoreMigration)
        shadow("creature_template", "1=1");
    if (dispatchMigration || aimingMigration || shoreMigration)
        shadow("spell_script_names", "spell_id IN(91959,91787)");
    for (auto file : {migration, dispatchMigration, ammunitionMigration, shoreMigration, aimingMigration, assaultMigration})
    {
        if (!file)
            continue;
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(file);
            Require(bool(input), "The staged Skyshredder migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    // Transport-local coordinates have no standalone area. Supply the attack area's metadata
    // inside the private shadows so the test loaders can keep their read-only database session.
    WorldDatabase.DirectExecute("UPDATE creature SET zoneId=4922, areaId=5140 WHERE map=765");
    WorldDatabase.DirectExecute("UPDATE gameobject SET zoneId=4922, areaId=5140 WHERE map=765");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 20, 50242);
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {Deck, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadMulgoreActors(false);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11800300);
    ObjectAccessor::SetGuidSize(HighGuid::Transport, ShipSpawn + 1);
    HashMapHolder<GameObject>::SetSize(25174000);
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    sTransportMgr->LoadTransportTemplates();
    if (dispatchMigration || aimingMigration || shoreMigration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        if (dispatchMigration)
            AddSC_skyshredder_dispatch();
        if (shoreMigration)
            AddSC_skyshredder_shore();
        if (aimingMigration)
            AddSC_twilight_aiming_high();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void MoveOnSkyshredder(LootPlayer& player, Transport& ship, Position offset)
{
    auto movement = player.m_movementInfo;
    movement.Guid = player.GetGUID();
    movement.transport.Guid = ship.GetGUID();
    movement.transport.MoveTime = ship.GetPathProgress();
    float x = offset.GetPositionX(), y = offset.GetPositionY(), z = offset.GetPositionZ(), o = offset.GetOrientation();
    ship.CalculatePassengerPosition(x, y, z, &o);
    auto const floor = ship.m_model->getHeight(x, y, z + 1.0f, 4.0f, ship.GetPhases(), false);
    Require(std::isfinite(floor) && std::abs(floor - z) < 2.f, "The original collision shape must support a passenger at the deck entrance");
    Move(player, {x, y, floor + 1.f, o});
    movement.Pos.Relocate(x, y, floor, o);
    z = floor;
    ship.CalculatePassengerOffset(x, y, z, &o);
    movement.transport.Pos.Relocate(x, y, z, o);
    player.GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
    Require(player.GetTransport() == &ship && ship.GetPassengers().count(&player), "The native movement packet must register the real deck");
}

void ClickTurret(LootPlayer& player, Creature& turret)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = turret.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    player.Unit::Update(200);
    turret.Update(200);
}

void Shoot(Creature& turret, LootPlayer& gunner, Creature& target, uint32 round)
{
    SpellCastTargets aim;
    turret.SetOrientation(turret.GetAngle(&target));
    aim.SetSrc(turret);
    auto aimPoint = target.GetPosition();
    aimPoint.m_positionZ += 1.0f;
    aim.SetDst(aimPoint);
    aim.SetPitch(0.05f);
    auto const* spell = sSpellMgr->GetSpellInfo(round);
    aim.SetSpeed(spell->GetMisc(turret.GetMap()->GetDifficultyID())->MiscData.Speed);
    turret.RemoveCreatureSpellCooldown(round);
    turret.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    Require(turret.CastSpell(aim, spell, nullptr) == SPELL_CAST_OK, "The aimed native turret round must launch");
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
    {
        turret.Unit::Update(100);
        gunner.Unit::Update(100);
    }
}

void FireRound(Map& map, Transport& ship, LootPlayer& gunner, uint64 turretSpawn,
    uint32 targetEntry, uint64 targetSpawn, uint32 round, uint32 node, float progress)
{
    auto& target = *Spawn(map, targetEntry, targetSpawn);
    auto const& frames = sTransportMgr->GetTransportTemplate(Skyshredder)->keyFrames;
    auto frame = std::find_if(frames.begin(), frames.end(), [node](KeyFrame const& value) { return value.Node->NodeIndex == node; });
    Require(frame != frames.end() && !frame->IsTeleportFrame(), "The firing position must use the authored flight spline");
    G3D::Vector3 at, dir;
    frame->Spline->evaluate_percent(frame->Index, progress, at);
    frame->Spline->evaluate_derivative(frame->Index, progress, dir);
    gunner.ExitVehicle();
    map.LoadGrid(at.x, at.y);
    ship.UpdatePosition(at.x, at.y, at.z, std::atan2(dir.y, dir.x) + float(M_PI));
    map.MoveAllCreaturesInMoveList();
    Creature* turret = nullptr;
    for (auto* object : ship._staticPassengers)
        if (auto* creature = object->ToCreature(); creature && creature->GetDBTableGUIDLow() == turretSpawn)
            turret = creature;
    Require(turret && turret->GetEntry() == Turret && turret->HasSpell(round), "The original moving turret must have its round in the action bar");

    // The trajectory regression starts at the gunner's platform. Deck walking
    // and attaching through the movement handler are covered above.
    VisitMulgore(gunner, *turret);
    ClickTurret(gunner, *turret);
    Require(turret->GetVehicleKit()->GetPassenger(0) == &gunner, "The original round must launch while the gunner controls the turret");
    Position aimPoint = target.GetPosition();
    aimPoint.m_positionZ += 1.0f;
    Require(turret->IsWithinLOS(aimPoint.GetPositionX(), aimPoint.GetPositionY(), aimPoint.GetPositionZ()),
        "The original firing position must have terrain and hull line of sight");
    auto const previous = gunner.GetQuestObjectiveData(OffTheWall, targetEntry);
    for (uint8 shot = 0; shot < 4 && target.IsAlive(); ++shot)
    {
        auto const health = target.GetHealth();
        Shoot(*turret, gunner, target, round);
        std::cout << "SITE native round " << round << " entry " << targetEntry << " health " << health
            << " to " << target.GetHealth() << " objective " << gunner.GetQuestObjectiveData(OffTheWall, targetEntry) << std::endl;
        Require(target.GetHealth() < health, "The native round must damage the original unblocked defense");
    }
    Require(!target.IsAlive() && gunner.GetQuestObjectiveData(OffTheWall, targetEntry) == previous + 1,
        "The native vehicle round must kill and credit the actual Highbank defender");
}

void RunAssault(Map& map, Transport& ship, LootPlayer& gunner, LootPlayer& visitor)
{
    auto records = WorldDatabase.Query("SELECT id,guid FROM creature WHERE map=0 AND PhaseId='361' AND guid BETWEEN 951000 AND 951190 ORDER BY guid");
    Require(records && records->GetRowCount() == 191, "All 191 original phase-361 defenses must load");
    std::vector<Creature*> targets;
    do
    {
        auto row = records->Fetch();
        targets.push_back(Spawn(map, row[0].GetUInt32(), row[1].GetUInt64()));
    }
    while (records->NextRow());

    Require(gunner.GetPhases().contains(361) && !visitor.GetPhases().contains(361) &&
        targets.front()->InSamePhase(&gunner) && !targets.front()->InSamePhase(&visitor),
        "The original assault phase must be private to participating Horde questers");

    auto const* quest = sQuestDataStore->GetQuestTemplate(OffTheWall);
    uint32 shots = 0;
    for (auto const& frame : ship.GetKeyFrames())
    for (float progress : {0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f})
    {
        if (frame.IsTeleportFrame() || gunner.GetQuestStatus(OffTheWall) != QUEST_STATUS_INCOMPLETE)
            break;
        G3D::Vector3 at, dir;
        frame.Spline->evaluate_percent(frame.Index, progress, at);
        frame.Spline->evaluate_derivative(frame.Index, progress, dir);
        map.LoadGrid(at.x, at.y);
        ship.UpdatePosition(at.x, at.y, at.z, std::atan2(dir.y, dir.x) + float(M_PI));
        map.MoveAllCreaturesInMoveList();
        for (auto* object : ship._staticPassengers)
        {
            auto* turret = object->ToCreature();
            if (!turret || turret->GetEntry() != Turret || gunner.GetQuestStatus(OffTheWall) != QUEST_STATUS_INCOMPLETE)
                continue;
            bool seated = false;
            for (auto* target : targets)
            {
                if (!target->IsAlive() || gunner.GetQuestStatus(OffTheWall) != QUEST_STATUS_INCOMPLETE)
                    continue;
                auto goal = std::find_if(quest->GetObjectives().begin(), quest->GetObjectives().end(),
                    [target](QuestObjective const& objective) { return objective.ObjectID == target->GetEntry(); });
                if (goal == quest->GetObjectives().end() || gunner.GetQuestObjectiveData(OffTheWall, target->GetEntry()) >= goal->Amount)
                    continue;

                uint32 const round = shots == 0 ? 91571 : 91574;
                auto const* spell = sSpellMgr->GetSpellInfo(round);
                if (turret->GetExactDist(target) > spell->GetMaxRange(false, turret) ||
                    !turret->IsWithinLOS(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() + 1.0f))
                    continue;
                if (!seated)
                {
                    gunner.ExitVehicle();
                    VisitMulgore(gunner, *turret);
                    ClickTurret(gunner, *turret);
                    seated = turret->GetVehicleKit()->GetPassenger(0) == &gunner;
                    Require(seated, "An original assault turret must accept a phased Horde gunner");
                }
                Shoot(*turret, gunner, *target, round);
                ++shots;
            }
        }
    }

    std::cout << "SITE assault fired " << shots << " native shots, credited "
        << gunner.GetQuestObjectiveData(OffTheWall, 49124) << "/80 marksmen, "
        << gunner.GetQuestObjectiveData(OffTheWall, 49025) << "/12 cannoneers, "
        << gunner.GetQuestObjectiveData(OffTheWall, 49060) << "/4 cannons" << std::endl;
    Require(gunner.GetQuestStatus(OffTheWall) == QUEST_STATUS_COMPLETE,
        "The complete assault must be achievable using the restored native defenses, rounds and route");
}

void AcknowledgeTeleport(LootPlayer& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

void UseExplosives(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(64660);
    Require(item, "The original Fargo explosives must be carried");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = 91787;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 2000);
}

void CheckAimingHigh(Map& map, Transport& ship)
{
    auto& fargo = *Spawn(map, 49020, 153389);
    LootPlayer player(KeepSession(map, "Flintlocke cannon rider"), map, 361478, fargo.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(85);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(28597);
    VisitMulgore(player, fargo);
    Accept(player, fargo, 28598);
    Require(player.IsActiveQuest(28598) && !player.GetQuestObjectiveData(28598, 49180), "Fargo must offer the quest without advance credit");

    for (uint32 elapsed = 0; elapsed < ship.GetTransportPeriod() + 15000 && !player.GetQuestObjectiveData(28598, 49180); elapsed += 100)
    {
        map.UpdateTransport(100);
        map.Update(100);
        if (player.IsBeingTeleportedNear())
            AcknowledgeTeleport(player);
    }
    Require(player.GetTransport() == &ship && player.GetQuestObjectiveData(28598, 49180) == 1 &&
        !player.GetQuestObjectiveData(28598, 49212), "The original cannon sequence must land on the moving deck before awarding launch credit");
    std::cout << "PASS Fargo's launch and actual Skyshredder deck acknowledgment" << std::endl;

    GameObject* focus = nullptr;
    for (auto* object : ship._staticPassengers)
        if (auto* go = object->ToGameObject(); go && go->GetEntry() == 207296)
            focus = go;
    Require(focus && focus->GetDBTableGUIDLow() == 540903, "The lower deck must contain the real bomb focus");
    MoveOnSkyshredder(player, ship, focus->GetTransOffset());
    map.Update(100);
    UseExplosives(player);
    auto const* summons = player.GetSummonList(49212);
    Require(summons->size() == 1 && !player.GetQuestObjectiveData(28598, 49212), "The original item must plant one charge before detonation");
    auto* charge = map.GetCreature(summons->front());
    Require(charge && charge->GetTransport() == &ship && charge->HasQuestObjectScope(),
        "The charge must be personal and attached to the same moving deck");
    Position escape = focus->GetPosition();
    escape.m_positionY -= 13.0f;
    escape.m_positionZ -= 20.0f;
    ship.RemovePassenger(&player);
    Move(player, escape);
    Require(!player.GetTransport(), "The test quester must leave the deck before the explosion");
    for (uint32 elapsed = 0; elapsed < 21000 && !player.GetQuestObjectiveData(28598, 49212); elapsed += 100)
    {
        map.Update(100);
        map.DelayedUpdate(100);
        map.UpdateTransport(100);
    }
    Require(player.GetQuestStatus(28598) == QUEST_STATUS_COMPLETE, "A planted charge must detonate and grant credit after leaving the deck");
    VisitMulgore(player, fargo);
    Reward(player, fargo, 28598);
    Require(player.GetQuestRewardStatus(28598) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(28599), false),
        "Fargo must reward the real launch and detonation and unlock the next assignment");
    std::cout << "PASS personal charge, armed delay, detonation after leaving and Fargo's reward" << std::endl;
}

void CheckSkyshredder()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    char const* dispatchMigration = std::getenv("LEGION_TWILIGHT_DISPATCH_MIGRATION");
    char const* ammunitionMigration = std::getenv("LEGION_TWILIGHT_TURRET_MIGRATION");
    char const* shoreMigration = std::getenv("LEGION_TWILIGHT_SHORE_MIGRATION");
    char const* aimingMigration = std::getenv("LEGION_TWILIGHT_AIMING_MIGRATION");
    char const* assaultMigration = std::getenv("LEGION_TWILIGHT_ASSAULT_MIGRATION");
    LoadSkyshredder(migration, dispatchMigration, ammunitionMigration, shoreMigration, aimingMigration, assaultMigration);
    auto const route = sTransportMgr->GetTransportTemplate(Skyshredder);
    Require(route && !route->inInstance && ShipPath < sTaxiPathNodesByPath.size() && sTaxiPathNodesByPath[ShipPath].size() == 12,
        "The moving Skyshredder must retain its authored 12-node world path");
    auto const row = WorldDatabase.Query("SELECT guid FROM transports WHERE entry=207227");
    if (!migration)
    {
        Require(!row && !sObjectMgr->GetGOData(CannonSpawn), "The baseline must lack both the moving transport and the original cannon");
        std::cout << "PASS expected counterfactual: native Skyshredder route had no moving spawn" << std::endl;
        return;
    }

    Require(row && row->GetRowCount() == 1 && row->Fetch()[0].GetUInt64() == ShipSpawn, "The original Skyshredder must spawn exactly once");
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& captain = *Spawn(map, 48993, 153270);
    auto& patchAtShore = *Spawn(map, 49000, 153906);
    auto& cannon = CollectionSource(map, CannonSpawn);
    Require(cannon.GetEntry() == AllianceCannon && cannon.GetAreaId() == 5140, "Fargo's original cannon must appear in Highbank");
    auto* ship = sTransportMgr->CreateTransport(Skyshredder, ShipSpawn, &map);
    Require(ship && ship->GetGOInfo()->GetSpawnMap() == Deck && ship->GetTransportPeriod() > 0 &&
        ship->m_model && ship->m_model->isCollisionEnabled(), "The real route must create its original moving deck geometry");
    map.LoadGrid(ship->GetPositionX(), ship->GetPositionY());
    if (ship->_staticPassengers.empty())
        ship->LoadStaticPassengers();
    map.Update(0);
    Require(ship->_staticPassengers.size() == (aimingMigration ? 33u : 32u),
        "All original deck actors and any restored lower-deck focus must be on the transport");
    Creature* turret = nullptr;
    Creature* patch = nullptr;
    for (auto* object : ship->_staticPassengers)
        if (auto* creature = object->ToCreature())
        {
            if (creature->GetDBTableGUIDLow() == FirstTurret)
                turret = creature;
            if (creature->GetDBTableGUIDLow() == 153905)
                patch = creature;
        }
    Require(turret && turret->GetEntry() == Turret && turret->GetVehicleKit() && turret->GetTransport() == ship,
        "The original turret must ride the transport with its native vehicle");
    Require(patch && patch->GetEntry() == 49378 && patch->GetTransport() == ship && patch->hasInvolvedQuest(28590) &&
        patch->hasQuest(OffTheWall) && !patch->hasQuest(28593) && !patch->hasQuest(28594) &&
        patchAtShore.hasQuest(28593) && patchAtShore.hasQuest(28594),
        "Only the airborne Patch should handle Reprisal and the turret assignment");

    {
        LootPlayer horde(KeepSession(map, "Skyshredder gunner"), map, 361475, captain.GetPosition());
        LootPlayer alliance(KeepSession(map, "Skyshredder Alliance visitor"), map, 361476, captain.GetPosition());
        PrepareVisitor(horde, RACE_ORC);
        PrepareVisitor(alliance, RACE_HUMAN);
        for (auto* visitor : {&horde, &alliance})
        {
            visitor->SetLevel(85);
            visitor->GetSession()->SetServerControlledPlayer();
        }
        Position turretPosition = turret->m_movementInfo.transport.Pos;
        turretPosition.m_positionY -= 0.6f;
        MoveOnSkyshredder(alliance, *ship, turretPosition);
        ClickTurret(alliance, *turret);
        Require(!alliance.GetVehicle(), "The Alliance must not board the original Horde quest turret");
        MoveOnSkyshredder(horde, *ship, turretPosition);
        ClickTurret(horde, *turret);
        Require(!horde.GetVehicle(), "A Horde visitor without the actual quest must not board a turret");
        ship->RemovePassenger(&horde);
        horde.SetRewardedQuest(28589);
        VisitMulgore(horde, captain);
        Accept(horde, captain, 28590);
        Require(horde.GetQuestStatus(28590) == QUEST_STATUS_COMPLETE, "Captain Krazz must still offer the delivery to Patch");
        Reward(horde, *patch, 28590);
        Require(!horde.GetQuestRewardStatus(28590), "The distant deck receiver must not reward Reprisal");
        if (dispatchMigration)
        {
            Require(horde.HasAura(91959, captain.GetGUID()), "The original Captain must start the native blackout");
            Abandon(horde, 28590);
            Advance(horde, 9000);
            Require(!horde.GetTransport() && !horde.HasPendingTeleport(), "Abandonment must cancel the dispatch");
            VisitMulgore(horde, captain);
            Accept(horde, captain, 28590);
            Require(horde.HasAura(91959, captain.GetGUID()), "A fresh acceptance must restart the Captain's blackout");
            Advance(horde, 9000);
            Require(horde.GetTransport() == ship && horde.IsBeingTeleportedNear() && !horde.GetQuestRewardStatus(28590),
                "The native blackout must dispatch the quester to the actual transport before rewarding anything");
            auto const& frame = *std::next(route->keyFrames.begin());
            auto const& at = frame.Node->Loc;
            map.LoadGrid(at.X, at.Y);
            ship->UpdatePosition(at.X, at.Y, at.Z, frame.InitialOrientation);
            map.MoveAllCreaturesInMoveList();
            AcknowledgeTeleport(horde);
            Require(!horde.HasPendingTeleport() && ship->GetPassengers().count(&horde) &&
                horde.GetExactDist(patch) < INTERACTION_DISTANCE, "Acknowledgment must land at the moved deck beside the real Patch");
            auto const& first = route->keyFrames.front();
            ship->UpdatePosition(first.Node->Loc.X, first.Node->Loc.Y, first.Node->Loc.Z, first.InitialOrientation);
            map.MoveAllCreaturesInMoveList();
            std::cout << "PASS Captain Krazz's blackout, abandoned attempt, fresh acceptance and moving-deck acknowledgment" << std::endl;
        }
        else
        {
            Require(!horde.HasAura(91959) && !horde.GetTransport(), "The old route must lack the Captain's automatic dispatch");
            auto patchPosition = patch->m_movementInfo.transport.Pos;
            patchPosition.m_positionY -= 0.6f;
            MoveOnSkyshredder(horde, *ship, patchPosition);
        }
        Reward(horde, *patch, 28590);
        Require(horde.GetQuestRewardStatus(28590), "The genuine deck receiver must reward Reprisal");
        Accept(horde, *patch, OffTheWall);
        Require(horde.IsActiveQuest(OffTheWall), "The original Off The Wall quest must be active");
        Advance(horde, 200);
        MoveOnSkyshredder(horde, *ship, turretPosition);
        ClickTurret(horde, *turret);
        Require(turret->GetVehicleKit()->GetPassenger(0) == &horde, "The actual deck turret must board an eligible quester");
        if (ammunitionMigration)
        {
            if (shoreMigration)
            {
                Require(!horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(28592), false) &&
                    !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(28593), false) &&
                    !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(28594), false), "The shore quests must require the rewarded assault");
            }
            if (assaultMigration)
                RunAssault(map, *ship, horde, alliance);
            else
            {
                FireRound(map, *ship, horde, 11800235, 49025, 152340, 91574, 1, 0.0f);
                FireRound(map, *ship, horde, 11800236, 49060, 153456, 91574, 6, 0.375f);
                FireRound(map, *ship, horde, 11800238, 49124, 152794, 91571, 8, 0.125f);
            }
            Require(!alliance.GetQuestObjectiveData(OffTheWall, 49124) && !alliance.GetQuestObjectiveData(OffTheWall, 49025) &&
                !alliance.GetQuestObjectiveData(OffTheWall, 49060), "The same rounds must give no credit to a visitor");
            std::cout << "PASS both native rounds killed and credited all three Highbank defense types" << std::endl;
            if (shoreMigration)
            {
                horde.ExitVehicle();
                auto const& first = route->keyFrames.front();
                map.LoadGrid(first.Node->Loc.X, first.Node->Loc.Y);
                ship->UpdatePosition(first.Node->Loc.X, first.Node->Loc.Y, first.Node->Loc.Z, first.InitialOrientation);
                map.MoveAllCreaturesInMoveList();
                Position patchPosition = patch->GetTransOffset();
                patchPosition.m_positionY -= 0.6f;
                MoveOnSkyshredder(horde, *ship, patchPosition);
                Require(horde.GetQuestStatus(OffTheWall) == QUEST_STATUS_COMPLETE, "The actual turret hits must complete the assault");
                Reward(horde, *patch, OffTheWall);
                Require(horde.IsBeingTeleportedNear() && !horde.GetTransport(), "Only the genuine assault reward must dispatch the gunner to shore");
                AcknowledgeTeleport(horde);
                Require(horde.GetExactDist(&patchAtShore) < INTERACTION_DISTANCE, "The shore acknowledgment must land beside the real Patch");
                Accept(horde, patchAtShore, 28593);
                Accept(horde, patchAtShore, 28594);
                Require(horde.IsActiveQuest(28593) && horde.IsActiveQuest(28594), "The real shore Patch must offer both follow-up quests");
                auto& ticker = *Spawn(map, 49002, 260979);
                VisitMulgore(horde, ticker);
                Accept(horde, ticker, 28592);
                Require(horde.IsActiveQuest(28592), "The real shore Ticker must offer the third follow-up quest");
                std::cout << "PASS full assault, Patch's native reward, shore acknowledgment and three quest admissions" << std::endl;
            }
        }
        horde.ExitVehicle();
        ship->RemovePassenger(&horde);
        ship->RemovePassenger(&alliance);
    }
    if (aimingMigration)
        CheckAimingHigh(map, *ship);
    ship->CleanupsBeforeDelete();
    map.RemoveAllObjectsInRemoveList();
    map.RemoveFromMap(ship, true);
    std::cout << "PASS repaired native moving Skyshredder, original cannon, deck collision, original passengers and turret admission" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSkyshredder, false); }
