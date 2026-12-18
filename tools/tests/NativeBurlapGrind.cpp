#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BurlapGrind.h"
#include "LootMgr.h"
#include "NPCPackets.h"
#include "VehiclePackets.h"
#include <fstream>

void AddSC_the_burlap_grind();

namespace
{
using namespace BurlapGrind;

constexpr uint32 Previous = 30746;
constexpr uint32 KafaFlask = 81183;
constexpr uint32 Snack = 117671;
constexpr uint32 Headbutt = 117677;
constexpr uint32 HeavyHanded = 117675;
constexpr uint32 OtherBurrberry = 480456;
Position const TrailStart{2757.11f,2092.88f,599.463f,4.35f};
Position const FirstPack{2740.0f,2052.0f,595.138f,4.35f};
std::string UpdateFile;

void LoadBurlapTrail()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(30746,30747,30821)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30746,30747,30821)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(369645,480456)");
    // The test snapshot predates the alternate Burrberry in the current world database.
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 480456,60679,870,5841,6156,1,1,2456.54,2502.98,742.296,0,300 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=480456)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30746,30747,30821)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30746,30747,30821)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(117621,117632,117671,117673,117676,117677)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=60587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=60587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(117632,117671)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Burlap Trail migration is missing");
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
    Require(statement.empty(), "Incomplete Burlap Trail migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30746,30747,30821)");
    LoadBarrensQuests(sql.c_str(), 3);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30746,30747,30821)");
    Require(addons && addons->GetRowCount() == 3, "The Burlap Trail quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_burlap_grind();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadNPCText();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    LoadLootTemplates_Creature();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, OtherBurrberry + 1);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void TickTrail(LootPlayer& player, uint32 duration)
{
    Map* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        if (player.NeedPhaseRecalculate)
            player.GetPhaseMgr().Recalculate();
        if (player.NeedPhaseUpdate)
            player.GetPhaseMgr().Update();

        auto const rides = *player.GetSummonList(KotaVehicle);
        for (auto const& guid : rides)
            if (auto* actor = map->GetCreature(guid); actor && actor->IsInWorld() && !actor->IsPreDelete())
                actor->Update(100);
        for (auto entry : Hozen)
        {
            auto const owned = *player.GetSummonList(entry);
            for (auto const& guid : owned)
                if (auto* actor = map->GetCreature(guid); actor && actor->IsInWorld() && !actor->IsPreDelete())
                    actor->Update(100);
        }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

bool TalkToKota(LootPlayer& player, Creature& camp)
{
    Move(player, camp.GetNearPosition(1.0f,0.0f));
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = camp.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != Kota || !menu.GetItem(0))
        return false;

    WorldPackets::NPC::GossipSelectOption selection{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    selection.GossipUnit = camp.GetGUID();
    selection.GossipID = Kota;
    selection.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(selection);
    TickTrail(player, 1500);
    return true;
}

Creature* Mount(LootPlayer& player, Creature& camp, uint32 quest)
{
    Require(TalkToKota(player, camp), "Kota did not offer the native feeding or riding gossip option");
    auto* kota = player.GetVehicleCreatureBase();
    Require(IsRide(kota) && kota->GetCustomData() == quest && kota->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetUnitBeingMoved() == kota && kota->HasSpell(Leap) && kota->HasSpell(Snack) && kota->HasSpell(Headbutt) &&
        kota->HasAura(HeavyHanded) && player.HasPhaseId(RidePhase) && camp.ShouldHideFor(player.GetGUID()),
        "Kota's controller seat, quest phase, action bar, or camp visibility was missing");
    return kota;
}

void Steer(LootPlayer& player, Creature& kota, Position const& destination)
{
    WorldPackets::Movement::ClientPlayerMovement move{WorldPacket(CMSG_MOVE_HEARTBEAT)};
    move.movementInfo.Guid = kota.GetGUID();
    move.movementInfo.Pos = destination;
    move.movementInfo.ClientMoveTime = getMSTime();
    move.movementInfo.MoveTime = GameTime::GetGameTimeMS();
    player.GetSession()->HandleMovementOpcodes(move);
    player.GetMap()->MoveAllCreaturesInMoveList();
    Require(kota.GetExactDist(destination) < 1.0f, "Kota ignored the actual rider's movement packet");
}

void Cast(LootPlayer& player, Creature& kota, uint32 spell, Position const* destination = nullptr)
{
    // The test advances movement ticks independently of the cooldown clock.
    player.RemoveSpellCooldown(spell);
    kota.RemoveCreatureSpellCooldown(spell);
    kota.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    if (destination)
    {
        packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
        packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, *destination};
    }
    player.GetSession()->HandleCastSpellOpcode(packet);
}

Creature* NearestHozen(Player& player, Creature& kota)
{
    Creature* result = nullptr;
    float distance = 90.0f;
    for (auto entry : Hozen)
        for (auto const& guid : *player.GetSummonList(entry))
            if (auto* candidate = player.GetMap()->GetCreature(guid); candidate && candidate->IsAlive() && !candidate->IsDespawn() &&
                !candidate->IsQuestObjectExpired() && candidate->GetExactDist(kota) < distance)
            {
                result = candidate;
                distance = candidate->GetExactDist(kota);
            }
    return result;
}

void Exit(LootPlayer& player, Creature& camp)
{
    WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    player.GetSession()->HandleRequestVehicleExit(leave);
    TickTrail(player, 1500);
    Require(!player.GetVehicle() && !player.HasAura(BeginRide) && !player.HasPhaseId(RidePhase) &&
        player.GetUnitBeingMoved() == &player && !camp.ShouldHideFor(player.GetGUID()),
        "Leaving Kota failed to restore the normal mover, phase or camp actor");
}

void CheckTrip(LootPlayer& player, Creature& camp, Creature& burrberry, uint32 quest, bool testRecovery)
{
    Move(player, burrberry.GetPosition());
    Accept(player, burrberry, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(KafaFlask) == (quest == FirstQuest),
        "Burrberry did not begin the requested outing with its correct flask requirement");

    auto* kota = Mount(player, camp, quest);
    Require(!NearestHozen(player, *kota) && !player.GetQuestObjectiveData(quest, Credit),
        "Mounting in the camp started combat or advanced the kill counter");
    if (quest == DailyQuest && testRecovery)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickTrail(player, 1200);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE && !player.GetVehicle() && !player.HasPhaseId(RidePhase) &&
            !camp.ShouldHideFor(player.GetGUID()), "Abandoning left the player mounted or the camp Kota hidden");
        Move(player, burrberry.GetPosition());
        Accept(player, burrberry, quest);
        kota = Mount(player, camp, quest);
    }
    Steer(player, *kota, TrailStart);
    TickTrail(player, 2200);
    Steer(player, *kota, FirstPack);
    TickTrail(player, 2200);
    auto* target = NearestHozen(player, *kota);
    Require(target && kota->IsValidAttackTarget(target), "No attackable Hozen appeared on the actual trail");
    auto const fullHealth = kota->GetHealth();
    kota->SetHealth(fullHealth / 2);
    Cast(player, *kota, Snack);
    bool sawPassenger = false;
    for (uint32 elapsed = 0; elapsed < 1400; elapsed += 100)
    {
        TickTrail(player, 100);
        if (auto* passenger = kota->GetVehicleKit()->GetPassenger(1))
            sawPassenger = passenger->ToCreature() && IsPersonalTarget(*passenger->ToCreature());
    }
    Require(sawPassenger && player.GetQuestObjectiveData(quest, Credit) == 1 && kota->GetHealth() > fullHealth * 3 / 4,
        "Hozen Snack did not use the passenger, grant one death credit and heal Kota");

    Steer(player, *kota, TrailStart);
    Cast(player, *kota, Leap, &FirstPack);
    TickTrail(player, 4600);
    Require(kota->GetExactDist(FirstPack) < 4.0f && player.GetQuestObjectiveData(quest, Credit) > 1,
        "An actual Leap Smash did not land and count additional enemies");

    if (testRecovery)
    {
        auto const kills = player.GetQuestObjectiveData(quest, Credit);
        Exit(player, camp);
        Require(player.GetQuestObjectiveData(quest, Credit) == kills, "Leaving early erased the accepted outing's real kills");
        kota = Mount(player, camp, quest);
        Steer(player, *kota, FirstPack);
        TickTrail(player, 2000);
    }

    for (uint32 attempt = 0; attempt < 210 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; ++attempt)
    {
        auto* enemy = NearestHozen(player, *kota);
        if (!enemy)
        {
            TickTrail(player, 2200);
            continue;
        }
        kota->SetOrientation(kota->GetAngle(enemy));
        Cast(player, *kota, Headbutt);
        TickTrail(player, 3200);
        if (attempt % 20 == 0)
            std::cout << "SITE trail " << unsigned(player.getRace()) << ' ' << quest << ' ' << attempt << ' '
                << player.GetQuestObjectiveData(quest, Credit) << '\n';
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, Credit) == 100 &&
        player.GetVehicleBase() == kota, "The real Kota abilities did not count exactly 100 kills and allow her to return mounted");
    Steer(player, *kota, camp.GetPosition());
    Exit(player, camp);
    Move(player, burrberry.GetPosition());
    auto const money = player.GetMoney();
    Reward(player, burrberry, quest);
    Require(player.GetMoney() > money && (quest == FirstQuest ? player.GetQuestRewardStatus(quest) :
        player.GetQuestStatus(quest) == QUEST_STATUS_REWARDED && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false)),
        "Burrberry did not deliver the outing reward or record the daily completion");
    std::cout << "PASS faction " << unsigned(player.getRace()) << " quest " << quest << " 100 deaths and reward\n";
}

void Validate()
{
    LoadBurlapTrail();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* burrberry = Spawn(map, Burrberry, CampBurrberry);
    auto* other = Spawn(map, Burrberry, OtherBurrberry);
    auto* camp = Spawn(map, Kota, CampKota);
    for (auto race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "The Burlap Grind"), map, 3074700 + race, camp->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(90);
        Require(!TalkToKota(player, *camp), "Kota offered a ride with no accepted outing");
        Move(player, burrberry->GetPosition());
        Accept(player, *burrberry, FirstQuest);
        Require(player.GetQuestStatus(FirstQuest) == QUEST_STATUS_NONE, "The first ride ignored A Fair Trade");
        player.RewardQuest(sQuestDataStore->GetQuestTemplate(Previous), 0, burrberry, false);
        Move(player, other->GetPosition());
        Accept(player, *other, FirstQuest);
        Require(player.GetQuestStatus(FirstQuest) == QUEST_STATUS_NONE, "An unrelated Burrberry offered the outing");
        Move(player, burrberry->GetPosition());
        Accept(player, *burrberry, DailyQuest);
        Require(player.GetQuestStatus(DailyQuest) == QUEST_STATUS_NONE, "The daily opened before the first ride");
        CheckTrip(player, *camp, *burrberry, FirstQuest, race == RACE_HUMAN);
        CheckTrip(player, *camp, *burrberry, DailyQuest, race == RACE_ORC);
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, Validate, false);
}
