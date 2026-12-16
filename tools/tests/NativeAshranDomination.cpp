#define main AshranBriefingReferenceMain
#include "NativeAshranReporting.cpp"
#undef main
#include "../../src/server/scripts/OutdoorPvP/Ashran/AshranInstance.cpp"

void AddSC_AshranNPCNeutral();

struct AshranLiveTag { using Type = bool OutdoorPvPAshran::*; friend Type Access(AshranLiveTag); };
template struct FixtureAccess<AshranLiveTag, &OutdoorPvPAshran::m_IsInitialized>;
struct AshranRosterTag { using Type = GuidSet (OutdoorPvPAshran::*)[TEAM_NEUTRAL]; friend Type Access(AshranRosterTag); };
template struct FixtureAccess<AshranRosterTag, &OutdoorPvPAshran::m_PlayersInWar>;
struct AshranEventTimersTag { using Type = uint32 (OutdoorPvPAshran::*)[MaxEvents]; friend Type Access(AshranEventTimersTag); };
template struct FixtureAccess<AshranEventTimersTag, &OutdoorPvPAshran::m_AshranEvents>;
struct AshranEventRunningTag { using Type = bool (OutdoorPvPAshran::*)[MaxEvents]; friend Type Access(AshranEventRunningTag); };
template struct FixtureAccess<AshranEventRunningTag, &OutdoorPvPAshran::m_AshranEventsLaunched>;
struct AshranBattleStateTag { using Type = uint32 OutdoorPvPAshran::*; friend Type Access(AshranBattleStateTag); };
template struct FixtureAccess<AshranBattleStateTag, &OutdoorPvPAshran::m_CurrentBattleState>;
struct AshranResetTag { using Type = bool OutdoorPvPAshran::*; friend Type Access(AshranResetTag); };
template struct FixtureAccess<AshranResetTag, &OutdoorPvPAshran::m_WillBeReset>;

namespace
{
class TestAshran : public OutdoorPvPAshran
{
public:
    using OutdoorPvP::AddCreature;
};

void CompleteDominationQuest(TestAshran& ashran, LootPlayer& player, Creature& giver, uint32 quest, uint32 criterion)
{
    Map& map = *player.GetMap();
    TeamId const team = player.GetTeamId();
    bool const alliance = team == TEAM_ALLIANCE;
    Move(player, giver.GetPosition());
    if (!player.IsActiveQuest(quest))
        Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original Domination quest did not start");

    ashran.InitializeEvents();
    auto const& timers = ashran.*Access(AshranEventTimersTag{});
    Require(timers[EventKorlokTheOgreKing] && std::is_sorted(timers, timers + MaxEvents) &&
        std::adjacent_find(timers, timers + MaxEvents) == timers + MaxEvents,
        "Ashran event timers are missing or overlap at initialization");

    auto const& flag = g_RacingFlagsPos[alliance ? 0 : 6];
    Position const stadium{flag.x, flag.y, flag.z};
    Move(player, stadium);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    Require(area == 7279, "The original starting flag is outside the Stadium");
    player.UpdateZone(zone, area);
    auto& running = ashran.*Access(AshranEventRunningTag{});
    for (uint32 won = 0; won != 4; ++won)
    {
        // Drive the real score and cleanup callbacks with the original race launched.
        running[EventStadiumRacing] = true;
        ashran.SetEventData(EventStadiumRacing, team, MaxStadiumRacingLaps - 1);
        Require(player.GetQuestObjectiveData(quest, 95099) == won, "A partial lap count gave a victory");
        ashran.SetEventData(EventStadiumRacing, team, 1);
        ashran.SetEventData(EventStadiumRacing, team, 1);
        Require(player.GetQuestObjectiveData(quest, 95099) == won + 1, "The final lap did not give one victory");
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Four wins bypassed the hostile commander");

    auto const& location = g_FactionBossesSpawn[alliance ? 3 : 0];
    Require(ashran.AddCreature(alliance ? HordeFactionBoss : AllianceFactionBoss, location),
        "The original enemy commander could not publish");
    auto* boss = map.GetCreature(ashran.GetCreature(alliance ? HordeFactionBoss : AllianceFactionBoss));
    Require(boss && boss->IsAlive() && boss->AI(), "The original enemy commander has no AI");
    ashran.OnCreatureCreate(boss);
    Move(player, boss->GetNearPosition(3.0f, 0.0f));
    ashran.*Access(AshranLiveTag{}) = true;
    ashran.*Access(AshranResetTag{}) = false;
    ashran.*Access(AshranBattleStateTag{}) = alliance ? WorldStateHighWarlordVolrath : WorldStateGrandMarshalTrembladeBattle;
    ashran.HandleFactionBossDeath(*boss);
    Require(!player.GetQuestObjectiveData(quest, criterion), "A live commander gave victory credit");
    if (alliance)
        player.Kill(boss, false);
    else
    {
        LootPet pet(player, map);
        pet.Kill(boss, false);
    }
    ashran.HandleFactionBossDeath(*boss);
    player.Unit::Update(1500);
    Require(player.GetQuestObjectiveData(quest, criterion) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "The real enemy death did not give one quest criterion after four wins");
    Move(player, giver.GetPosition());
    Reward(player, giver, quest);
    Require(!player.IsActiveQuest(quest) && player.GetQuestStatus(quest) == QUEST_STATUS_REWARDED,
        "The original Domination questgiver did not award the quest");
    std::cout << "PASS Ashran Domination " << quest << " four Stadium victories, enemy commander and reward\n";
}

void CheckDomination(uint8 race, uint32 first, uint32 firstCriterion, uint32 followUp, uint32 followUpCriterion, Contact contact)
{
    MapInstanced parent(AshranMapID, 300);
    InstanceMap map(AshranMapID, 300, followUp, DIFFICULTY_WORLD_PVP_SCENARIO, &parent);
    TestAshran ashran;
    ashran.SetMap(&map);
    std::set<OutdoorPvP*> controllers{&ashran};
    map.OutdoorPvPList = &controllers;
    auto const* placement = sObjectMgr->GetCreatureData(contact.Spawn);
    Require(placement && placement->id == contact.Entry, "The original Domination placement is missing");
    LootPlayer player(KeepSession(map, "Ashran Domination"), map, followUp,
        {placement->posX, placement->posY, placement->posZ, placement->orientation});
    std::list<Creature*> contacts;
    player.GetCreatureListWithEntryInGrid(contacts, contact.Entry, 10.0f);
    Creature* giver = contacts.empty() ? nullptr : contacts.front();
    Require(giver && giver->IsAlive(), "The real Domination questgiver is missing");
    PrepareVisitor(player, race);
    player.SetLevel(PlayerMinLevel);
    auto& roster = ashran.*Access(AshranRosterTag{});
    roster[player.GetTeamId()].insert(player.GetGUID());
    Accept(player, *giver, followUp);
    Require(player.GetQuestStatus(followUp) == QUEST_STATUS_NONE, "An unqualified player could start Continue the Domination");
    OfferAshranQuests(&player);
    Require(player.IsActiveQuest(first), "A qualified player entering Ashran did not receive Ashran Dominance");
    CompleteDominationQuest(ashran, player, *giver, first, firstCriterion);
    CompleteDominationQuest(ashran, player, *giver, followUp, followUpCriterion);
    map.OutdoorPvPList = nullptr;
}

void LoadDominationData()
{
    std::string quests =
#include "NativeAshranReportingQuests.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38923,38924,38925,38926,39294,39525)");
    LoadBarrensQuests(quests.c_str(), 6);
    auto edges = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN(38923,38925,39294,39525)");
    Require(edges && edges->GetRowCount() == 4, "The original Ashran quest graph is missing");
    do
    {
        auto* row = edges->Fetch();
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[1].GetUInt32())))
            next->prevQuests.push_back(row[0].GetUInt32());
    } while (edges->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(257475,257915)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38923,38924,38925,38926)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(38923,38924,38925,38926)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_AshranNPCNeutral();
    sScriptMgr->SwapScriptContext(true);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{AshranMapID, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{AshranMapID, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(10000);
}

void LoadDomination()
{
    LoadDominationData();
    CheckDomination(RACE_HUMAN, 38925, 46085, 38926, 46087, {82909, 257475, 0});
    CheckDomination(RACE_ORC, 38923, 46081, 38924, 46083, {83869, 257915, 0});
}
}

#ifndef ASHRAN_DOMINATION_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, LoadDomination, false); }
#endif
