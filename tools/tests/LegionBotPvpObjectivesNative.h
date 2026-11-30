#pragma once

#include "ArenaNagrand.h"

struct ArenaWinnerTag
{
    using Type = uint8 Battleground::*;
    friend Type Access(ArenaWinnerTag);
};

template struct FixtureAccess<ArenaWinnerTag, &Battleground::m_Winner>;

namespace
{
template<class Match>
struct PvpObjectiveFixture
{
    std::unique_ptr<MapInstanced> parent;
    std::unique_ptr<BattlegroundMap> map;
    Match match;

    PvpObjectiveFixture(uint32 mapID, uint16 type, uint32 instanceID, bool arena = false) :
        parent(std::make_unique<MapInstanced>(mapID, 300)),
        map(std::make_unique<BattlegroundMap>(mapID, 300, instanceID, parent.get(), DIFFICULTY_NORMAL))
    {
        CreateBattlegroundData data = {};
        data.IsArena = arena;
        data.bgTypeId = type;
        data.MapID = mapID;
        data.LevelMin = data.LevelMax = 110;
        data.MinPlayersPerTeam = data.MaxPlayersPerTeam = arena ? 2 : 10;
        data.BattlegroundName = "Native Legion bot objectives fixture";
        match.Initialize(&data);
        match.Reset();
        match.SetInstanceID(instanceID);
        match.SetRandomTypeID(type);
        match.SetBG(!arena);
        match.SetJoinType(arena ? JoinType::Arena2v2 : JoinType::None);
        match.SetBracket(sDB2Manager.GetBattlegroundBracketByLevel(mapID, 110));
        match.SetStatus(STATUS_IN_PROGRESS);
        match.SetBgMap(map.get());
        map->SetBG(&match);
        sBattlegroundMgr->AddBattleground(instanceID, type, &match);
    }
};

template<class Match>
void CheckFlag(uint32 mapID, uint16 type, uint32 instanceID, uint32 targetObject, uint32 captureTrigger, uint8 race,
    char const* label)
{
    PvpObjectiveFixture<Match> zone(mapID, type, instanceID);
    Require(zone.match.SetupBattleground(), "Native flag battleground setup failed");
    zone.match.StartingEventOpenDoors();
    GameObject* flag = zone.match.GetBGObject(targetObject);
    AreaTriggerEntry const* trigger = sAreaTriggerStore.LookupEntry(captureTrigger);
    Require(flag && trigger && trigger->ContinentID == mapID, "Native flag stand or capture trigger unavailable");
    Position const scoring(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z, 0.0f);
    CombatPlayer defender(*zone.map, zone.match, 430, race, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, scoring);
    CombatPlayer runner(*zone.map, zone.match, 431, race, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, flag->GetPosition());
    Require(defender.GetGUID() < runner.GetGUID() && defender.IsInAreaTriggerRadius(captureTrigger),
        "Defender must be first in the scoring area");
    Require(MoveToPvpObjective(runner, zone.match, false), "Bot did not find the native enemy flag stand");
    uint32 const flagAura = runner.GetBGTeamId() == TEAM_ALLIANCE ? SPELL_BG_HORDE_FLAG : SPELL_BG_ALLIANCE_FLAG;
    Require(runner.HasAura(flagAura), "Bot did not pick up the actual enemy flag");
    runner.Place(*zone.map, scoring);
    auto const team = runner.GetBGTeamId();
    zone.match._CheckPositions(1);
    Require(zone.match.GetTeamScore(team) == 1 && !runner.HasAura(flagAura), "Native capture blocked by the earlier teammate");
    zone.match._CheckPositions(1);
    Require(zone.match.GetTeamScore(team) == 1, "Native position polling awarded the same flag twice");
    std::cout << "PASS " << label << " enemy flag pickup and single capture with friendly defender\n";
}

void CheckArathi()
{
    PvpObjectiveFixture<BattlegroundArathiBasin> zone(529, BattlegroundTypeId::BattlegroundArathiBasin, 9996305);
    Require(zone.match.SetupBattleground(), "Native Arathi setup failed");
    zone.match.StartingEventOpenDoors();
    uint32 const guid = 445;
    GameObject* banner = zone.match.GetBGObject(BG_AB_OBJECT_BANNER + guid % BG_AB_DYNAMIC_NODES_COUNT);
    Require(banner && banner->GetGoType() == GAMEOBJECT_TYPE_CAPTURE_POINT, "Native Arathi banner unavailable");
    CombatPlayer bot(*zone.map, zone.match, guid, RACE_HUMAN, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, banner->GetPosition());
    Require(MoveToPvpObjective(bot, zone.match, false), "Bot did not find its assigned Arathi objective");
    zone.match.PostUpdateImpl(Milliseconds(60001));
    Require(zone.match._GetCapturedNodesForTeam(TEAM_ALLIANCE) == 1 && zone.match._GetCapturedNodesForTeam(TEAM_HORDE) == 0,
        "Native Arathi assault did not become an Alliance capture");
    std::cout << "PASS Arathi Basin bot assault and capture timer\n";
}

void CheckArenaFinish()
{
    PvpObjectiveFixture<ArenaNagrandArena> zone(1505, BattlegroundTypeId::ArenaNagrandArena, 9996306, true);
    zone.match.SetSkirmish(true);
    // Use the native no-rewards mode for synthetic characters without saved rows.
    zone.match.SetWargame(true);
    Battleground& match = zone.match;
    Position const start(4105.0f, 2945.0f, 13.0f, 0.0f);
    CombatPlayer first(*zone.map, zone.match, 450, RACE_HUMAN, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, start);
    CombatPlayer second(*zone.map, zone.match, 451, RACE_HUMAN, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, start);
    CombatPlayer third(*zone.map, zone.match, 452, RACE_ORC, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, start);
    CombatPlayer fourth(*zone.map, zone.match, 453, RACE_ORC, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, start);
    third.setDeathState(DEAD);
    match.CheckWinConditions();
    Require(match.GetStatus() == STATUS_IN_PROGRESS, "Arena ended before the last opponent was eliminated");
    fourth.setDeathState(DEAD);
    match.CheckWinConditions();
    Require(match.GetStatus() == STATUS_WAIT_LEAVE && (match.*Access(ArenaWinnerTag{})) == WINNER_ALLIANCE,
        "Native 2v2 arena did not declare the surviving team the winner");
    for (Player* player : std::initializer_list<Player*>{ &first, &second, &third, &fourth })
    {
        match.IncreaseInvitedCount(player->GetBGTeam());
        match.RemovePlayerAtLeave(player->GetGUID(), false, false);
        Require(!player->GetBattlegroundId(), "Arena exit left an instance bound to the player");
    }
    Require(match.GetPlayers().empty() && !match.GetPlayersCountByTeam(ALLIANCE) &&
        !match.GetPlayersCountByTeam(HORDE) && !match.GetInvitedCount(ALLIANCE) && !match.GetInvitedCount(HORDE),
        "Arena retained players or invitations after native leave");
    std::cout << "PASS 2v2 Nagrand Arena winner and native leave cleanup\n";
}

void CheckObjectives()
{
    CheckFlag<BattlegroundWarsongGulch>(489, BattlegroundTypeId::BattlegroundWarsongGulch, 9996301, BG_WS_OBJECT_H_FLAG, 3646,
        RACE_HUMAN, "Warsong Alliance");
    CheckFlag<BattlegroundWarsongGulch>(489, BattlegroundTypeId::BattlegroundWarsongGulch, 9996302, BG_WS_OBJECT_A_FLAG, 3647,
        RACE_ORC, "Warsong Horde");
    CheckFlag<BattlegroundTwinPeaks>(726, BattlegroundTypeId::BattlegroundTwinPeaks, 9996303, BG_TP_OBJECT_H_FLAG, 5904,
        RACE_HUMAN, "Twin Peaks Alliance");
    CheckFlag<BattlegroundTwinPeaks>(726, BattlegroundTypeId::BattlegroundTwinPeaks, 9996304, BG_TP_OBJECT_A_FLAG, 5905,
        RACE_ORC, "Twin Peaks Horde");
    CheckArathi();
    CheckArenaFinish();
}
}
