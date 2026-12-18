#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "GossipData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "ScriptsData.h"
#include "UnleashHell.h"
#include <fstream>

void AddSC_unleash_hell();

namespace
{
using namespace UnleashHell;
constexpr uint32 Aircraft = 66295;
constexpr uint32 Turret = 66299;
constexpr uint32 Barrel = 66435;
constexpr uint32 Rocket = 130396;

void LoadFlight()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(19616246,369582)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=19616920",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29548,31732,31733)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(29548,31732,31733)",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(29547,29548,31732,31733,31745)",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(66295,66297,66299,66516)",
        "CREATE TEMPORARY TABLE vehicle_template_accessory SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(66295,66297,66516)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(130396,130721)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=133422",
        "CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=5785",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=5785 AND SourceEntry=14",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=31732"})
        WorldDatabase.DirectExecute(statement);
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_jade_forest_pawdon_rogers' WHERE entry=66292");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,npcflag,spawntimesecs) "
        "SELECT 19616246,66292,870,5785,6516,-459.513,-1901.63,53.4028,0,3,180 WHERE NOT EXISTS (SELECT 1 FROM legion_world.creature WHERE guid=19616246)");
    for (auto variable : {"LEGION_UNLEASH_HELL_UPDATE", "LEGION_UNLEASH_HELL_ACCESSORY_UPDATE"})
    {
        auto* migration = std::getenv(variable);
        Require(migration, "Set the staged flight migration paths");
        std::ifstream update(migration);
        Require(bool(update), "A staged flight migration is missing");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29547,29548,31732,31733,31745)");
    LoadBarrensQuests(query.c_str(), 5);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_unleash_hell();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    Require(sObjectMgr->GetCreatureTemplate(Aircraft)->VehicleId == 0 &&
        sObjectMgr->GetCreatureTemplate(Turret)->VehicleId == 0 &&
        !sObjectMgr->GetCreatureTemplate(Turret)->spells[0], "A private flight change leaked onto the shared templates");
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616925);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 19616925);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{0, {}}, {MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}, {MapId, {}}});
}

Creature& Placed(Map& map, uint32 entry, uint64 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->mapid == map.GetId() && placement->id == entry, "The original flight NPC placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The real flight NPC failed to load");
    return *actor;
}

std::vector<ObjectGuid> OwnedActors(Player& player, uint32 entry)
{
    auto const* actors = player.GetSummonList(entry);
    return {actors->begin(), actors->end()};
}

void TickFlight(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.NeedPhaseRecalculate)
            player.GetPhaseMgr().Recalculate();
        if (player.NeedPhaseUpdate)
            player.GetPhaseMgr().Update();
        for (auto entry : {Aircraft, Turret, Grunt, Shredder, Barrel})
            for (auto guid : OwnedActors(player, entry))
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Hello(Player& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void BoardSkyfire(Player& player, Creature& actor)
{
    Hello(player, actor);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    auto const& choices = menu.GetMenuItems();
    auto option = std::find_if(choices.begin(), choices.end(), [](auto const& choice) { return choice.second.Action == 317320; });
    Require(option != choices.end(), "The real travel gossip option is missing");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = option->first;
    player.GetSession()->HandleGossipSelectOption(select);
}

void AcknowledgeLanding(Player& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

void Click(Player& player, Creature const& actor)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = actor.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void StartOperator(LootPlayer& player, Creature& rogers, Creature& parked)
{
    Move(player, rogers.GetPosition());
    Accept(player, rogers, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Deck Rogers did not admit the real quest");
    Move(player, parked.GetPosition());
    Click(player, parked);
    Click(player, parked);
    TickFlight(player, 1000);
    auto* plane = Owned(player, Aircraft);
    auto* gun = Owned(player, Turret);
    Require(plane && gun && player.GetVehicleCreatureBase() == gun && player.GetUnitBeingMoved() == gun && gun->HasSpell(Rocket) &&
        gun->GetVehicleBase() == plane && gun->GetVehicleKit()->GetPassenger(0) == &player && plane->GetVehicleKit()->GetPassenger(1) == gun,
        "The real gyro did not board the original controllable turret");
    Require(OwnedActors(player, Aircraft).size() == 1, "Duplicate click launched a second aircraft");
}

void Shoot(LootPlayer& player, Creature& gun, Position const& target)
{
    auto const* rocket = sSpellMgr->GetSpellInfo(Rocket);
    gun.RemoveCreatureSpellCooldown(Rocket);
    gun.GetGlobalCooldownMgr().CancelGlobalCooldown(rocket);
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Rocket;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Rocket,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, gun.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    packet.Cast.MissileTrajectory.Speed = 95.f;
    packet.Cast.MissileTrajectory.Pitch = std::atan2(target.GetPositionZ() - gun.GetPositionZ(), gun.GetExactDist2d(target));
    player.GetSession()->HandleCastSpellOpcode(packet);
    TickFlight(player, 3000);
}

void CheckFlight()
{
    LoadFlight();
    {
        Map city(0, 31733, 0, DIFFICULTY_NONE);
        auto& rell = Placed(city, 55789, 369582);
        LootPlayer visitor(KeepSession(city, "Skyfire recruit"), city, 3173202, rell.GetPosition());
        PrepareVisitor(visitor, RACE_HUMAN);
        visitor.SetLevel(90);
        Require(!visitor.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Mission), false),
            "The Mission did not require The King's Command");
        auto* command = sQuestDataStore->GetQuestTemplate(29547);
        visitor.AddQuest(command, nullptr);
        visitor.CompleteQuest(29547);
        visitor.RewardQuest(command, 0, nullptr, false);
        Accept(visitor, rell, Mission);
        Require(visitor.GetQuestStatus(Mission) == QUEST_STATUS_INCOMPLETE, "Stormwind Rell did not admit The Mission");
        // This fixture has no socket session table. Inspect the native queued transfer.
        Player::ScopedTeleportDelay delay(visitor);
        BoardSkyfire(visitor, rell);
        Require(visitor.IsBeingTeleportedFar() && visitor.GetTeleportDest().GetMapId() == MapId &&
            visitor.GetTeleportDest().GetExactDist(-662.f, -1484.5f, 130.3f) < 1.f,
            "Stormwind Rell did not issue the original Skyfire transfer");
        visitor.GetSession()->SetPlayer(nullptr);
    }

    Map map(MapId, 31732, 0, DIFFICULTY_NONE);
    auto& rogers = Placed(map, Rogers, DeckRogers);
    auto& parked = Placed(map, 66297, 19616921);
    auto& pawdon = Placed(map, Rogers, 19616246);
    LootPlayer player(KeepSession(map, "Skyfire operator"), map, 3173201, pawdon.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    auto* flight = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(!player.CanTakeQuest(flight, false), "The flight became available before The Mission");
    auto* mission = sQuestDataStore->GetQuestTemplate(Mission);
    player.AddQuest(mission, nullptr);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(OnwardAndInward), nullptr);
    BoardSkyfire(player, pawdon);
    Require(player.GetQuestStatus(Mission) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(OnwardAndInward, PawdonArrival) == 1, "The original ground Rogers lost his separate arrival credit");
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(rogers.GetPosition()) < 4.f,
        "The original native transfer from Paw'don did not reach the deck");
    AcknowledgeLanding(player);
    TickFlight(player, 1000);
    Require(player.GetPhases().count(1740) && player.InSamePhase(&rogers), "The flight deck phase is missing");
    float height = map.GetHeight(player.GetPhases(), parked.GetPositionX(), parked.GetPositionY(), parked.GetPositionZ() + 1.f, true, 6.f);
    Require(std::abs(height - parked.GetPositionZ()) < 1.f, "The flight deck does not provide collision");
    Hello(player, rogers);
    Require(player.GetQuestStatus(Mission) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Mission, Rogers) == 1,
        "Talking to deck Rogers did not acknowledge the Mission");
    Reward(player, rogers, Mission);
    Require(player.GetQuestRewardStatus(Mission) && player.CanTakeQuest(flight, false), "The Mission did not unlock the original flight quest");
    Move(player, parked.GetPosition());
    Click(player, parked);
    TickFlight(player, 1000);
    Require(!Owned(player, Aircraft), "The parked gyrocopter launched before quest acceptance");
    StartOperator(player, rogers, parked);
    TickFlight(player, 7000);
    Require(Owned(player, Grunt), "The first actual flight missed the ground targets");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    TickFlight(player, 2000);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.GetVehicle() && !Owned(player, Aircraft) && !Owned(player, Grunt),
        "Abandoning left an active operator or private encounter behind");
    AcknowledgeLanding(player);
    Require(player.GetExactDist(parked.GetPosition()) < 6.f, "Abandoning in midair did not recover the player to the real deck");

    StartOperator(player, rogers, parked);
    TickFlight(player, 7000);
    sScriptMgr->OnPlayerBeforeLogout(&player);
    Require(!player.GetVehicle() && player.IsBeingTeleportedFar() &&
        player.GetTeleportDest().GetExactDist(parked.GetPosition()) < 6.f && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "Logout while airborne did not save the deck and retain the accepted flight");
    Position const reload = player.GetTeleportDest();
    player.SetSemaphoreTeleportFar(false);
    player.StopMoving();
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
    Move(player, reload);
    TickFlight(player, 2000);
    Click(player, parked);
    TickFlight(player, 8000);
    auto* gun = Owned(player, Turret);
    Require(gun && player.GetUnitBeingMoved() == gun, "Reloading could not resume from the real launch point");
    Require(Owned(player, Grunt) && Owned(player, Shredder), "The actual flight did not reach the ground targets");
    Shoot(player, *gun, gun->GetPosition().GetPositionWithOffset({0.f, 0.f, 45.f}));
    Require(!player.GetQuestObjectiveData(QuestId, Grunt) && !player.GetQuestObjectiveData(QuestId, Shredder) &&
        !player.GetQuestObjectiveData(QuestId, 66400) && !player.GetQuestObjectiveData(QuestId, 66401),
        "A missed rocket gave quest progress");
    std::cout << "SITE Deck arrival, Mission reward, scoped gyro, nested native turret and flight reached the real targets" << std::endl;

    for (size_t shot = 0; shot < 220 && player.GetVehicleCreatureBase() == gun; ++shot)
    {
        if (player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
            break;
        Creature* target = nullptr;
        float seek = 145.f;
        for (auto entry : {Barrel, Shredder, Grunt})
        {
            if ((entry == Grunt && player.GetQuestObjectiveData(QuestId, Grunt) == 60) ||
                (entry == Shredder && player.GetQuestObjectiveData(QuestId, Shredder) == 8))
                continue;
            for (auto guid : OwnedActors(player, entry))
                if (auto* actor = map.GetCreature(guid); actor && actor->IsAlive() && gun->GetExactDist(actor) < seek)
                {
                    seek = gun->GetExactDist(actor);
                    target = actor;
                }
        }
        if (target)
            Shoot(player, *gun, target->GetPosition());
        else
            TickFlight(player, 3000);
        if (shot % 10 == 0)
            std::cout << "SITE flight shot=" << shot << " grunts=" << player.GetQuestObjectiveData(QuestId, Grunt) <<
                " shredders=" << player.GetQuestObjectiveData(QuestId, Shredder) << " ships=" <<
                player.GetQuestObjectiveData(QuestId, 66400) << '/' << player.GetQuestObjectiveData(QuestId, 66401) << std::endl;
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Grunt) == 60 &&
        player.GetQuestObjectiveData(QuestId, Shredder) == 8 && player.GetQuestObjectiveData(QuestId, 66400) == 1 &&
        player.GetQuestObjectiveData(QuestId, 66401) == 1, "The real rocket attacks did not credit the two quotas and ships");
    TickFlight(player, 50000);
    Require(!player.GetVehicle() && !Owned(player, Aircraft) && player.GetExactDist(parked.GetPosition()) < 6.f,
        "The return flight did not put the operator back on the actual deck");
    Move(player, rogers.GetPosition());
    Reward(player, rogers, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(TouchingGround), false),
        "The real quest reward failed or the Touching Ground follow-up was not offered");
    Reward(player, rogers, QuestId);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Skyfire deck, real native rockets, 60 grunts, eight shredders, both ships, landing and Rogers reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFlight, false); }
