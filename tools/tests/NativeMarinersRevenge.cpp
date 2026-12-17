#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "MoveSpline.h"
#include "VehiclePackets.h"
#include <array>
#include <fstream>

void AddSC_the_mariners_revenge();

namespace
{
constexpr uint32 MapId = 870, QuestId = 31190, Previous = 31189;
constexpr uint32 Boat = 64350, Cannon = 64235, Jiao = 63330, Captain = 63317, DockCaptain = 64379;
constexpr uint32 Harpoon = 125243, Controller = 125685;
constexpr std::array<uint32, 4> WeakPoints{64222, 64228, 64229, 64230};
constexpr std::array<uint32, 4> Wounds{125776, 125777, 125778, 125779};
Position const Dock{-1293.0f, 3112.0f, 0.523f, 2.55f};
Position const Sea{-1416.92f, 3217.34f, 11.0f};
std::array<Position, 4> const Lane{{
    {-1299.0f, 3116.0f, 0.12f}, {-1312.0f, 3116.0f, 0.12f},
    {-1340.0f, 3190.0f, 0.12f}, {-1361.92f, 3217.34f, 0.12f}
}};
std::string UpdateFile;

void LoadMarinerData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(31189,31190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=235855");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31189,31190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(31189,31190)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_questender ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(63317,64378,64379)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(125243,125245,125776,125777,125778,125779)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(125245,125776,125777,125778,125779)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Mariner migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Mariner migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31189,31190)");
    LoadBarrensQuests(sql.c_str(), 2);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_mariners_revenge();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            !creature->IsQuestObjectExpired())
        {
            Require(!result, "Duplicate Mariner journey actor");
            result = creature;
        }
    return result;
}

Creature* GetSeat(Creature* parent, int8 seat)
{
    auto* kit = parent ? parent->GetVehicleKit() : nullptr;
    auto* passenger = kit ? kit->GetPassenger(seat) : nullptr;
    return passenger ? passenger->ToCreature() : nullptr;
}

void TickVehicle(Creature& actor)
{
    for (int8 index = 0; index < MAX_VEHICLE_SEATS; ++index)
        if (auto* seated = GetSeat(&actor, index))
            seated->Update(100);

    // A native vehicle join remains queued on its accessory until the child
    // receives a world tick, even when the child is not yet in the seat map.
    for (uint32 entry : {Cannon, 64378u, WeakPoints[0], WeakPoints[1], WeakPoints[2], WeakPoints[3]})
    {
        std::list<Creature*> children;
        actor.GetCreatureListWithEntryInGrid(children, entry, 20.0f);
        for (auto* child : children)
            if (auto const* summon = child->ToTempSummon(); summon && summon->GetSummonerGUID() == actor.GetGUID() &&
                !child->GetVehicle() && !child->IsDespawn())
                child->Update(100);
    }
}

void Tick(Map& map, std::initializer_list<LootPlayer*> players, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        for (auto* player : players)
        {
            player->Unit::Update(100);
            sScriptMgr->OnUpdate(player, 100);
            if (player->IsBeingTeleportedNear())
            {
                Require(player->GetTeleportDest().GetExactDist(Dock) < 1.0f,
                    "The voyage issued a teleport somewhere other than the verified pier");
                WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
                ack.MoverGUID = player->GetGUID();
                player->GetSession()->HandleMoveTeleportAck(ack);
            }
            for (auto entry : {Boat, Jiao, DockCaptain, 64378u})
                if (auto* actor = PersonalActor(*player, entry); actor && !actor->GetVehicle())
                {
                    if (actor->GetVehicleKit())
                        TickVehicle(*actor);
                    actor->Update(100);
                }
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Board(LootPlayer& player, Creature& boat)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = boat.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void Fire(LootPlayer& player, Creature& cannon, Position const& target)
{
    Require(cannon.HasSpell(Harpoon) && player.GetUnitBeingMoved() == &cannon,
        "The genuine Mariner cannon did not expose its original action bar and mover");
    cannon.SetOrientation(cannon.GetAngle(&target));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Harpoon;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Harpoon,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, cannon.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    packet.Cast.MissileTrajectory.Speed = 45.0f;
    packet.Cast.MissileTrajectory.Pitch = std::atan2(target.GetPositionZ() - cannon.GetPositionZ(),
        cannon.GetExactDist2d(target.GetPositionX(), target.GetPositionY()));
    player.GetSession()->HandleCastSpellOpcode(packet);
}

uint32 Hits(Player const& player)
{
    uint32 total = 0;
    for (auto entry : WeakPoints)
        total += player.GetQuestObjectiveData(QuestId, entry);
    return total;
}

void CheckMariner()
{
    LoadMarinerData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    bool clearLane = true;
    for (size_t edge = 1; edge < Lane.size(); ++edge)
        for (uint8 step = 0; step <= 40; ++step)
        {
            float const fraction = step / 40.0f;
            float const x = Lane[edge - 1].GetPositionX() + fraction * (Lane[edge].GetPositionX() - Lane[edge - 1].GetPositionX());
            float const y = Lane[edge - 1].GetPositionY() + fraction * (Lane[edge].GetPositionY() - Lane[edge - 1].GetPositionY());
            map.LoadGrid(x, y);
            float const floor = map.GetHeight(x, y, 15.0f, true, 100.0f);
            float const water = map.GetWaterLevel(x, y);
            if (floor >= 0.0f || water != 0.0f)
            {
                std::cout << "SITE obstructed route " << x << ' ' << y << " floor " << floor << " water " << water << '\n';
                clearLane = false;
            }
        }
    Require(clearLane, "The fishing boat route crosses solid ground");
    auto const* pose = sObjectMgr->GetCreatureData(235855);
    Require(pose, "Captain Su-Dao's original questgiver is missing");
    map.LoadGrid(pose->posX, pose->posY);
    auto* giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Captain, 235855));
    Require(giver, "Captain Su-Dao's original questgiver did not enter the map");
    LootPlayer alliance(KeepSession(map, "Mariner Alliance"), map, 3119001, giver->GetPosition());
    LootPlayer horde(KeepSession(map, "Mariner Horde"), map, 3119002, giver->GetPosition());
    LootPlayer guest(KeepSession(map, "Mariner observer"), map, 3119003, Dock);
    for (auto* player : {&alliance, &horde, &guest})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(90);
    }
    auto const* previous = sQuestDataStore->GetQuestTemplate(Previous);
    for (auto* player : {&alliance, &horde})
    {
        Accept(*player, *giver, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The voyage was offered before Reeltime Strategy");
        player->RewardQuest(previous, 0, giver, false);
        Accept(*player, *giver, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Captain did not start the voyage");
        auto* guide = PersonalActor(*player, 64378);
        Require(guide && !guide->movespline->Finalized(), "The captain could not follow the original walkable dock route");
        Move(*player, Dock);
    }
    Tick(map, {&alliance, &horde, &guest}, 44000);
    auto* allianceBoat = PersonalActor(alliance, Boat);
    auto* hordeBoat = PersonalActor(horde, Boat);
    std::cout << "SITE native dock seats " << bool(allianceBoat) << ' ' << bool(hordeBoat) << ' '
        << bool(GetSeat(allianceBoat, 0)) << ' ' << bool(GetSeat(allianceBoat, 1)) << ' '
        << bool(GetSeat(hordeBoat, 0)) << ' ' << bool(GetSeat(hordeBoat, 1)) << '\n';
    Require(allianceBoat && hordeBoat && allianceBoat != hordeBoat && GetSeat(allianceBoat, 0) &&
        GetSeat(allianceBoat, 1) && GetSeat(hordeBoat, 0) && GetSeat(hordeBoat, 1),
        "Each boat must publish the original two native accessories at the dock");
    Require(!guest.canSeeOrDetect(allianceBoat) && !alliance.canSeeOrDetect(hordeBoat), "An unrelated visitor sees a private voyage");
    Board(guest, *allianceBoat);
    Board(alliance, *hordeBoat);
    Tick(map, {&alliance, &horde, &guest}, 500);
    Require(!guest.GetVehicle() && !alliance.GetVehicle(), "A foreign click boarded someone else's cannon");
    Board(alliance, *allianceBoat);
    Board(horde, *hordeBoat);
    Tick(map, {&alliance, &horde, &guest}, 12000);
    auto* allianceCannon = GetSeat(allianceBoat, 0);
    auto* hordeCannon = GetSeat(hordeBoat, 0);
    Require(alliance.GetVehicleBase() == allianceCannon && horde.GetVehicleBase() == hordeCannon &&
        alliance.HasAura(Controller) && horde.HasAura(Controller), "The original nested player seats did not depart");
    auto* allianceJiao = PersonalActor(alliance, Jiao);
    auto* hordeJiao = PersonalActor(horde, Jiao);
    Require(allianceJiao && hordeJiao && allianceJiao != hordeJiao && allianceJiao->GetExactDist(Sea) < 3.0f,
        "Boarding did not publish independent Jiao actors in the sea");
    for (std::size_t i = 0; i < WeakPoints.size(); ++i)
    {
        auto* point = GetSeat(allianceJiao, i);
        Require(point && point->GetEntry() == WeakPoints[i] && point->HasQuestObjectScope(),
            "The original Jiao vehicle did not publish the correct private weak point");
    }
    Require(allianceBoat->GetExactDist(Sea) < 65.0f && !allianceBoat->movespline->Finalized(), "The ship did not reach its live orbit");

    Position const miss{-1380.0f, 3280.0f, 35.0f};
    Fire(alliance, *allianceCannon, miss);
    Tick(map, {&alliance, &horde, &guest}, 2500);
    Require(!Hits(alliance) && !Hits(horde) && !Hits(guest), "A shot into open water awarded a hit");

    for (uint8 attempt = 0; attempt < 30 && !Hits(alliance); ++attempt)
    {
        Fire(alliance, *allianceCannon, GetSeat(allianceJiao, 0)->GetPosition());
        Tick(map, {&alliance, &horde, &guest}, 1500);
    }
    uint32 const beforeExit = Hits(alliance);
    Require(beforeExit > 0 && beforeExit < 20 && !Hits(horde), "The first genuine salvo did not belong only to its operator");
    WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    alliance.GetSession()->HandleRequestVehicleExit(leave);
    Tick(map, {&alliance, &horde, &guest}, 2000);
    Require(!alliance.GetVehicle() && alliance.GetExactDist(Dock) < 5.0f && Hits(alliance) == beforeExit,
        "Leaving early changed earned hits or stranded the operator at sea");
    allianceBoat = PersonalActor(alliance, Boat);
    Require(allianceBoat, "The boat did not return to the dock for another attempt");
    Board(alliance, *allianceBoat);
    Tick(map, {&alliance, &horde, &guest}, 12000);
    allianceCannon = GetSeat(allianceBoat, 0);
    allianceJiao = PersonalActor(alliance, Jiao);
    Require(allianceCannon && alliance.GetVehicleBase() == allianceCannon && allianceJiao && Hits(alliance) == beforeExit,
        "Reboarding lost the previous legitimate hits or failed to start a fresh voyage");

    for (auto* player : {&alliance, &horde})
    {
        auto* original = player == &alliance ? allianceJiao : hordeJiao;
        auto* cannon = player == &alliance ? allianceCannon : hordeCannon;
        auto const cannonGuid = cannon->GetGUID();
        std::array<bool, 4> wounded{};
        for (uint32 trial = 0; trial < 400 && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; ++trial)
        {
            int8 closest = -1;
            float distance = 100.0f;
            for (int8 index = 0; index < int8(WeakPoints.size()); ++index)
                if (auto* point = GetSeat(original, index); point && cannon->GetExactDist(point) < distance)
                {
                    distance = cannon->GetExactDist(point);
                    closest = index;
                }
            if (closest >= 0 && player->GetQuestObjectiveData(QuestId, WeakPoints[closest]) < 20)
                Fire(*player, *cannon, GetSeat(original, closest)->GetPosition());
            Tick(map, {&alliance, &horde, &guest}, 800);
            cannon = map.GetCreature(cannonGuid);
            if (!cannon)
                break;
            for (size_t index = 0; index < WeakPoints.size(); ++index)
                if (!wounded[index] && player->GetQuestObjectiveData(QuestId, WeakPoints[index]) == 20)
                {
                    Require(original->HasAura(Wounds[index]), "Jiao did not display the wound for the defeated weak point");
                    wounded[index] = true;
                }
        }
        std::cout << "SITE salvo " << unsigned(player->getRace());
        for (auto entry : WeakPoints)
            std::cout << ' ' << player->GetQuestObjectiveData(QuestId, entry);
        std::cout << '\n';
        Require(Hits(*player) == 80 && player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
            std::all_of(wounded.begin(), wounded.end(), [](bool displayed) { return displayed; }),
            "The original moving cannon did not confirm twenty aimed hits at every distinct weak point");
    }

    Tick(map, {&alliance, &horde, &guest}, 30000);
    for (auto* player : {&alliance, &horde})
    {
        Require(!player->GetVehicle() && player->GetUnitBeingMoved() == player && !player->HasAura(Controller) &&
            player->GetExactDist(Dock) < 5.0f, "The successful voyage did not restore the player at the pier");
        auto* receiver = PersonalActor(*player, DockCaptain);
        Require(receiver && receiver->hasInvolvedQuest(QuestId), "The returned captain does not accept the completed voyage");
        Reward(*player, *receiver, QuestId);
        Require(player->GetQuestRewardStatus(QuestId), "The captain did not deliver the genuine choice reward");
        std::cout << "PASS faction " << unsigned(player->getRace()) << " boarding, eighty trajectory hits, return and reward\n";
    }
    Require(!Hits(guest), "An observing visitor received an unrelated hit");
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckMariner, false);
}
