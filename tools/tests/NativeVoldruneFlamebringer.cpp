#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "Vehicle.h"
#include "VehiclePackets.h"
#include "VoldruneFlamebringer.h"

void AddSC_grizzly_hills();

namespace
{
using namespace VoldruneFlamebringer;
constexpr Actor Chained{Source, SourceSpawn};
constexpr Actor AllianceGiver{27391, 64185}, HordeGiver{27388, 63828};
constexpr uint32 AllianceQuest = 12255, HordeQuest = 12259, Thane = 27377;

void LoadVoldrune(char const* migration)
{
    std::string const quests = "(12222,12223,12255,12256,12257,12259,41782,41783,46089,48066,48067,48079,49756,50242)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(55133,62460,63828,64185)");
    shadow("creature_template", "TRUE");
    shadow("conditions", "(SourceTypeOrReferenceId=15 AND SourceGroup=9512) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(48600,48620,52812)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=394)");
    shadow("gossip_menu", "MenuID=9512");
    shadow("gossip_menu_option", "MenuID=9512");
    shadow("phase_definitions", "zoneId=394");
    shadow("creature_loot_template", "Entry IN(1554,27377)");
    shadow("gameobject", "guid=103588");

    ApplyReleasedOutlandUpdate("2027_01_01_10_voldrune_alliance_prerequisites.sql");
    if (migration)
    {
        ApplyEarlyOutlandMigration(migration);
        ApplyEarlyOutlandMigration(migration);
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=13 "
            "AND SourceEntry IN(48620,52812) AND ConditionValue2=27377");
        Require(rows && rows->Fetch()[0].GetUInt64() == 3, "The original ability conditions must be idempotent");
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);

    sObjectMgr->LoadPageTexts();
    LoadMulgoreActors(false, MapId);
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_grizzly_hills();
        sScriptMgr->SwapScriptContext(true);
    }
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
}

bool OpenGossip(LootPlayer& player, Creature& chained)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = chained.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    return gossip.GetMenuId() == Menu && gossip.GetItem(0);
}

void SelectUnchain(LootPlayer& player, Creature& chained)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = chained.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* PersonalRide(LootPlayer& player, Map& map)
{
    Creature* result = nullptr;
    for (ObjectGuid const& guid : *player.GetSummonList(Ride))
        if (Creature* ride = map.GetCreature(guid); ride && !ride->IsDespawn())
        {
            Require(!result, "More than one unchained ride was published for a player");
            result = ride;
        }
    return result;
}

void TickRide(LootPlayer& player, Creature& ride, uint32 time)
{
    player.m_Events.Update(time);
    ride.Update(time);
    player.m_Events.Update(time);
    ride.m_Events.Update(time);
}

void CheckSeat(LootPlayer& player, Creature& ride, uint32 quest)
{
    for (uint8 tick = 0; tick < 10 && !player.GetVehicle(); ++tick)
        TickRide(player, ride, 100);
    auto* kit = ride.GetVehicleKit();
    Require(kit && kit->GetVehicleInfo()->ID == 50 && kit->GetPassenger(DriverSeat) == &player &&
        player.GetVehicleCreatureBase() == &ride && player.GetUnitBeingMoved() == &ride,
        "The real 48600 control aura did not put the quest owner in the driver seat");
    Require(ride.HasAura(Flight), "The boarded actor did not acquire the original flight aura");
    Require(ride.HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY), "The original flight aura did not enable the movement flag");
    Require(ride.HasSpell(48619) && ride.HasSpell(48620) && ride.HasSpell(52812), "The original action bar did not load");
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, Thane),
        "Boarding improperly counted as defeating the Thane");
}

void LeaveRide(LootPlayer& player, Creature& ride, Map& map)
{
    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    auto const guid = ride.GetGUID();
    player.GetSession()->HandleRequestVehicleExit(exit);
    TickRide(player, ride, 100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(guid) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player,
        "Dismount left the private vehicle or retained the vehicle mover");
}

void CheckVoldruneBoarding()
{
    char const* migration = std::getenv("LEGION_VOLDRUNE_FLAMEBRINGER_MIGRATION");
    LoadVoldrune(migration);
    auto const* nativeSummon = sSpellMgr->GetSpellInfo(Summon)->GetEffect(EFFECT_0);
    Require(nativeSummon->MiscValue == Ride && nativeSummon->MiscValueB == SummonProperties &&
        sSpellMgr->GetSpellInfo(Unchain)->GetEffect(EFFECT_0)->TriggerSpell == Summon &&
        sSpellMgr->GetSpellInfo(RideCue)->GetEffect(EFFECT_0)->TriggerSpell == Control &&
        sSpellMgr->GetSpellInfo(Control)->HasAura(SPELL_AURA_CONTROL_VEHICLE), "The matching native spell graph changed");

    Map map(MapId, 327, 0, DIFFICULTY_NONE);
    auto& chained = FindOutlandActor(map, Chained);
    auto& drake = FindOutlandActor(map, AllianceGiver);
    auto& nazgrim = FindOutlandActor(map, HordeGiver);
    LootPlayer alliance(KeepSession(map, "Alliance Flamebringer rider"), map, 361409, drake.GetPosition());
    LootPlayer horde(KeepSession(map, "Horde Flamebringer rider"), map, 361410, nazgrim.GetPosition());
    for (auto* player : {&alliance, &horde})
    {
        PrepareVisitor(*player, player == &alliance ? RACE_HUMAN : RACE_ORC);
        player->SetLevel(75);
        player->SetFullHealth();
        player->GetSession()->SetServerControlledPlayer();
        VisitMulgore(*player, chained);
        Require(!OpenGossip(*player, chained), "Flamebringer offered unchaining before quest acceptance");
    }

    alliance.SetRewardedQuest(12222);
    alliance.SetRewardedQuest(12223);
    horde.SetRewardedQuest(12256);
    horde.SetRewardedQuest(12257);
    AcceptAt(alliance, drake, AllianceQuest);
    AcceptAt(horde, nazgrim, HordeQuest);
    Require(alliance.IsActiveQuest(AllianceQuest) && horde.IsActiveQuest(HordeQuest), "The respective Thane offers must be accepted");

    VisitMulgore(alliance, chained);
    VisitMulgore(horde, chained);
    bool const allianceOption = OpenGossip(alliance, chained);
    bool const hordeOption = OpenGossip(horde, chained);
    if (!migration)
    {
        Require(!allianceOption && !hordeOption && !sObjectMgr->GetCreatureTemplate(Ride)->VehicleId,
            "The original data did not reproduce both missing options and the missing vehicle kit");
        std::cout << "PASS expected counterfactual 12255 and 12259 have no unchain option or ride vehicle kit\n";
        return;
    }

    Require(allianceOption && hordeOption, "Both active quests must expose the same original unchain option");
    auto* fixedTemplate = sObjectMgr->GetCreatureTemplate(Ride);
    Require(fixedTemplate && fixedTemplate->VehicleId == 50, "The summoned actor's vehicle data did not load");

    Move(alliance, drake.GetPosition());
    SelectUnchain(alliance, chained);
    Require(!PersonalRide(alliance, map), "A stale out-of-range gossip selection published a ride");
    VisitMulgore(alliance, chained);
    Require(OpenGossip(alliance, chained), "The stale selection blocked a fresh attempt");
    Require(CanUnchain(&alliance, &chained) && CanUnchain(&horde, &chained) &&
        chained.GetCreatureTemplate()->ScriptID != 0, "The original gossip actor must admit both players through the registered AI");
    SelectUnchain(alliance, chained);
    auto* interrupted = PersonalRide(alliance, map);
    Require(interrupted, "The unchain cue did not publish the pending ride");
    auto const interruptedGuid = interrupted->GetGUID();
    Move(alliance, drake.GetPosition());
    Require(!CanBoard(&alliance, interrupted), "The pending ride must lose its boarding range when its owner leaves");
    TickRide(alliance, *interrupted, 2000);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(interruptedGuid) && !alliance.GetVehicle(), "A lost boarding attempt left an actor or a seat");
    VisitMulgore(alliance, chained);
    Require(OpenGossip(alliance, chained), "A failed board prevented the owner from retrying");
    SelectUnchain(alliance, chained);
    Require(!alliance.PlayerTalkClass->GetGossipMenu().GetItem(0), "Alliance selection did not reach the unchain action");
    SelectUnchain(alliance, chained);
    SelectUnchain(horde, chained);
    Require(!horde.PlayerTalkClass->GetGossipMenu().GetItem(0), "Horde selection did not reach the unchain action");
    chained.m_Events.Update(100);
    alliance.m_Events.Update(100);
    horde.m_Events.Update(100);
    auto* allianceRide = PersonalRide(alliance, map);
    auto* hordeRide = PersonalRide(horde, map);
    Require(allianceRide && hordeRide && allianceRide != hordeRide, "The real unchain cue did not publish independent actors");
    Require(allianceRide->HasQuestObjectScope() && allianceRide->IsInPersonnalVisibilityList(alliance.GetGUID()) &&
        !allianceRide->IsInPersonnalVisibilityList(horde.GetGUID()) && !hordeRide->IsInPersonnalVisibilityList(alliance.GetGUID()),
        "A rider could see another player's unchained actor");
    Require(!allianceRide->HasAura(Flight) && !hordeRide->HasAura(Flight), "Flight began before either seat was occupied");
    horde.EnterVehicle(allianceRide, DriverSeat);
    horde.m_Events.Update(100);
    Require(!horde.GetVehicle() && !allianceRide->GetVehicleKit()->GetPassenger(DriverSeat),
        "The native seat accepted a different eligible player");

    CheckSeat(alliance, *allianceRide, AllianceQuest);
    CheckSeat(horde, *hordeRide, HordeQuest);
    LeaveRide(alliance, *allianceRide, map);
    Require(horde.GetVehicleCreatureBase() == hordeRide, "Alliance dismount interrupted the Horde passenger");

    auto const oldHordeRide = hordeRide->GetGUID();
    Abandon(horde, HordeQuest);
    // Abandonment can remove the scoped actor synchronously.
    if (auto* lingering = map.GetCreature(oldHordeRide))
        lingering->Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(oldHordeRide) && !horde.GetVehicle() && horde.GetUnitBeingMoved() == &horde,
        "Abandonment retained an occupied ride or its mover");
    VisitMulgore(horde, chained);
    Require(!OpenGossip(horde, chained), "Horde retained the unchain option after abandonment");
    AcceptAt(horde, nazgrim, HordeQuest);
    VisitMulgore(horde, chained);
    Require(OpenGossip(horde, chained), "A fresh Horde attempt could not reopen the original gossip");
    SelectUnchain(horde, chained);
    hordeRide = PersonalRide(horde, map);
    Require(hordeRide && hordeRide->GetGUID() != oldHordeRide, "Re-acceptance reused the canceled actor");
    CheckSeat(horde, *hordeRide, HordeQuest);
    LeaveRide(horde, *hordeRide, map);
    Abandon(horde, HordeQuest);
    Abandon(alliance, AllianceQuest);
    std::cout << "PASS Alliance 12255 and Horde 12259 native gossip, private summon, owner seat, flight, dismount and re-acceptance\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVoldruneBoarding, false); }
