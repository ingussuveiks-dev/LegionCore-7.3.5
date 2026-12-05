#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "EventObjectData.h"
#include "FelsoulHuntRide.h"
#include "MoveSpline.h"
#include "ScriptsData.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_suramar();
void AddSC_SmartScripts();

struct FelsoulInvokerQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(FelsoulInvokerQueueTag);
};
template struct FixtureAccess<FelsoulInvokerQueueTag, &Unit::m_Functions>;

struct FelsoulDelayedTeleportTag
{
    using Type = void (Player::*)(bool);
    friend Type Access(FelsoulDelayedTeleportTag);
};
template struct FixtureAccess<FelsoulDelayedTeleportTag, &Player::SetDelayedTeleportFlag>;

namespace
{
constexpr uint32 FelsoulMap = FelsoulHuntRide::Map;
constexpr uint32 Entrance = 110, EntranceSpawn = 400164, BurningSky = 189062;
constexpr uint32 DalaranMap = 1220, DalaranBat = 94321, DalaranSpawn = 376288;
Position const Route{753.71f, 4963.45f, 123.764f, 5.92892f};

struct Rider : NativePlayer
{
    Rider(WorldSession& session, Map& map, uint32 low, uint8 race) : NativePlayer(&session, map, low, Route)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
        SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
        setFactionForRace(race);
        uint32 const display = sChrRacesStore.LookupEntry(race)->MaleDisplayID;
        SetNativeDisplayId(display);
        SetDisplayId(display);
        SetLevel(100);
        SetPhaseId({4991}, false);
        uint32 zone = 0, area = 0;
        GetZoneAndAreaId(zone, area);
        Require(area == FelsoulHuntRide::Area, "The real trigger did not resolve to Felsoul Hold");
        UpdateZone(zone, area);
    }
    ~Rider() { ExitVehicle(); GetSession()->SetPlayer(nullptr); }
};

Creature* BatFor(Player& player)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(FelsoulHuntRide::Bat))
        if (Creature* bat = player.GetMap()->GetCreature(guid); bat && bat->IsAlive() && !bat->IsDespawn() && !bat->IsQuestObjectExpired())
        {
            Require(!result, "One owner published multiple live Illidari Fel Bats");
            result = bat;
        }
    return result;
}

void InvokeQueue(Player& player)
{
    (player.*Access(FelsoulInvokerQueueTag{})).Update(250);
    player.m_Events.Update(20);
}

void CheckDalaranClick()
{
    Map map(DalaranMap, 310, 0, DIFFICULTY_NONE);
    Position const dock{-844.613f, 4253.91f, 746.366f, 0};
    WorldSession session(0, "Felsoul Dalaran departure", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 103, dock);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_NIGHTELF);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    player.setFactionForRace(RACE_NIGHTELF);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.SetPhaseId({4602}, false);

    auto* const clicker = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, DalaranBat, DalaranSpawn));
    Require(clicker && clicker->InSamePhase(&player) && player.canSeeSpellClickOn(clicker), "The authored Dalaran clicker did not publish");
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = clicker->GetGUID();
    Player::ScopedTeleportDelay delay(player);
    session.HandleSpellClick(click);
    InvokeQueue(player);
    Require(!player.HasPendingTeleport(), "An unqualified click started a Felsoul transfer");
    for (auto quest : {FelsoulHuntRide::Quest, FelsoulHuntRide::AlternateQuest})
    {
        player.SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, quest);
        session.HandleSpellClick(click);
        InvokeQueue(player);
        Require(player.HasPendingTeleport() && player.GetTeleportDest().GetMapId() == FelsoulMap &&
            player.GetTeleportDest().GetExactDist(&Route) < 0.1f, "The Dalaran click did not queue the authored Felsoul transfer");
        Require(!player.GetQuestObjectiveData(quest, FelsoulHuntRide::Credit) && !BatFor(player),
            "The Dalaran click awarded boarding credit or published a bat before arrival");
        (player.*Access(FelsoulDelayedTeleportTag{}))(false);
        player.SetSemaphoreTeleportFar(false);
        player.RemoveActiveQuest(quest);
        player.SetQuestSlot(0, 0);
    }
    session.SetPlayer(nullptr);
    std::cout << "PASS Dalaran SpellClick queues the native transfer for both variants without boarding credit\n";
}

void CheckRide(bool baseline)
{
    InstanceMap map(FelsoulMap, 310, 331, DIFFICULTY_N_SCENARIO, nullptr);
    auto const entryGuid = sObjectMgr->GetGenerator<HighGuid::EventObject>()->GetNextAfterMaxUsed();
    WorldSession allianceSession(0, "Felsoul Alliance", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Felsoul Horde", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    Rider alliance(allianceSession, map, 101, RACE_NIGHTELF), horde(hordeSession, map, 102, RACE_BLOODELF);
    auto* entrance = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(FelsoulMap, Entrance, entryGuid));
    Require(entrance && entrance->eventTemplate && entrance->GetDBTableGUIDLow() == EntranceSpawn, "The real Felsoul EventObject did not publish");
    if (!baseline)
    {
        entrance->Update(100);
        Require(!entrance->ActivatedForPlayer(&alliance) && !entrance->ActivatedForPlayer(&horde),
            "An ineligible entrant consumed the event before accepting the quest");
    }
    alliance.SetQuestStatus(FelsoulHuntRide::Quest, QUEST_STATUS_INCOMPLETE);
    alliance.SetQuestSlot(0, FelsoulHuntRide::Quest);
    horde.SetQuestStatus(FelsoulHuntRide::AlternateQuest, QUEST_STATUS_INCOMPLETE);
    horde.SetQuestSlot(0, FelsoulHuntRide::AlternateQuest);
    entrance->Update(100);
    InvokeQueue(alliance);
    InvokeQueue(horde);
    Creature* allianceBat = BatFor(alliance);
    Creature* hordeBat = BatFor(horde);
    Require(bool(allianceBat) == !baseline && bool(hordeBat) == !baseline, "Native EventObject admission did not match the baseline or repaired data");
    if (!baseline)
    {
        Require(allianceBat != hordeBat && alliance.canSeeOrDetect(allianceBat) && !horde.canSeeOrDetect(allianceBat) &&
            !alliance.canSeeOrDetect(hordeBat) && horde.canSeeOrDetect(hordeBat), "The bats are not isolated by their actual summoner");
        Require(!alliance.GetQuestObjectiveData(FelsoulHuntRide::Quest, FelsoulHuntRide::Credit) &&
            !horde.GetQuestObjectiveData(FelsoulHuntRide::AlternateQuest, FelsoulHuntRide::Credit), "The summon itself awarded boarding credit");
        alliance.CastSpell(&alliance, FelsoulHuntRide::Summon, true);
        Require(BatFor(alliance) == allianceBat, "A duplicate native cast replaced the existing actor");
        horde.CastSpell(allianceBat, FelsoulHuntRide::Board, true);
        InvokeQueue(horde);
        Require(horde.GetVehicleBase() != allianceBat, "A foreign player could take the owner's bat");
        for (auto* pair : {allianceBat, hordeBat})
            pair->AI()->UpdateAI(1);
        InvokeQueue(alliance);
        InvokeQueue(horde);
        Require(alliance.GetVehicleBase() == allianceBat && horde.GetVehicleBase() == hordeBat,
            "The authored boarding spell did not seat each original player");
        Require(alliance.GetQuestObjectiveData(FelsoulHuntRide::Quest, FelsoulHuntRide::Credit) == 1 &&
            horde.GetQuestObjectiveData(FelsoulHuntRide::AlternateQuest, FelsoulHuntRide::Credit) == 1 &&
            alliance.HasAura(BurningSky) && horde.HasAura(BurningSky), "Boarding did not acknowledge the flight and apply its screen effect");
        Require(static_cast<SmartAI*>(allianceBat->AI())->HasEscortState(SMART_ESCORT_ESCORTING) &&
            static_cast<SmartAI*>(hordeBat->AI())->HasEscortState(SMART_ESCORT_ESCORTING), "The real rider did not start waypoint path 94324");

        alliance.ExitVehicle();
        allianceBat->AI()->UpdateAI(10);
        map.RemoveAllObjectsInRemoveList();
        Require(!alliance.HasAura(BurningSky) && !BatFor(alliance) && horde.GetVehicleBase() == hordeBat,
            "Early dismount retained the bat or removed another player's flight");
        auto* const authoredPath = sSmartWaypointMgr->GetPath(FelsoulHuntRide::Bat);
        Require(authoredPath && authoredPath->size() == 17 && authoredPath->count(17), "The authored flight did not retain all 17 waypoints");
        // Supply the native movement callback at its recorded endpoint. The AI
        // must execute the original jump and the timed list on its own.
        auto const* last = authoredPath->at(17);
        map.CreatureRelocation(hordeBat, last->x, last->y, last->z, hordeBat->GetOrientation());
        hordeBat->AI()->MovementInform(POINT_MOTION_TYPE, last->id);
        auto const destination = hordeBat->movespline->FinalDestination();
        Require(std::abs(destination.x - 1263.34f) < 0.1f && std::abs(destination.y - 5236.33f) < 0.1f,
            "The authored final waypoint did not dispatch the existing landing jump");
        auto const hordeBatGuid = hordeBat->GetGUID();
        for (auto diff : {3100u, 10u, 10u, 10u, 10u, 10u})
            if (Creature* bat = map.GetCreature(hordeBatGuid); bat && bat->IsAlive())
                bat->AI()->UpdateAI(diff);
        map.RemoveAllObjectsInRemoveList();
        Require(!horde.GetVehicle() && !horde.HasAura(BurningSky) && !BatFor(horde),
            "The authored landing list did not retire the alternate bat and restore its rider");
    }
    alliance.RemoveActiveQuest(FelsoulHuntRide::Quest);
    horde.RemoveActiveQuest(FelsoulHuntRide::AlternateQuest);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL Felsoul entrance cannot summon either native bat" :
        "PASS Felsoul EventObject, both actual bat seats, owner-only credit, early dismount and authored landing cleanup") << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=376288");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid=400164");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry=110");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=94324");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
            "(entryorguid=110 AND source_type=13) OR (entryorguid=94324 AND source_type IN(0,9)) OR (entryorguid=94321 AND source_type=0)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry IN(110,94321)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=186671");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        AddSC_suramar();
        sScriptMgr->SwapScriptContext(true);
        sEventObjectDataStore->LoadEventObjectTemplates();
        sEventObjectDataStore->LoadEventObjects();
        sSmartWaypointMgr->LoadFromDB();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        sSpellMgr->LoadSpellAreas();
        bool const baseline = std::getenv("FELSOUL_RIDE_BASELINE") != nullptr;
        if (!baseline)
            sScriptDataStore->LoadSpellScriptNames();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 500001);
        ObjectAccessor::SetGuidSize(HighGuid::EventObject, EntranceSpawn + 1);
        sObjectMgr->LoadCreatures();
        std::unordered_map<uint32, std::vector<uint32>> maps{{FelsoulMap, {}}, {DalaranMap, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        if (!baseline)
            CheckDalaranClick();
        CheckRide(baseline);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
