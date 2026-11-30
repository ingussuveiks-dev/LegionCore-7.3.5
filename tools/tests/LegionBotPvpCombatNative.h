#pragma once

#include "BattlegroundMap.h"

struct PvPParticipantsTag
{
    using Type = std::map<ObjectGuid, BattlegroundPlayer> Battleground::*;
    friend Type Access(PvPParticipantsTag);
};

template struct FixtureAccess<PvPParticipantsTag, &Battleground::_players>;

namespace
{
void TrackPvpParticipant(Battleground& match, Player& player)
{
    BattlegroundPlayer member;
    member.Team = player.GetBGTeam();
    (match.*Access(PvPParticipantsTag{})).emplace(player.GetGUID(), member);
    match.UpdatePlayersCountByTeam(member.Team, false);
}

struct CombatMatch : Battleground
{
    CombatMatch(BattlegroundMap& map, uint32 id)
    {
        CreateBattlegroundData data = {};
        data.IsArena = true;
        data.bgTypeId = BattlegroundTypeId::ArenaNagrandArena;
        data.MapID = map.GetId();
        data.LevelMin = data.LevelMax = 110;
        data.MinPlayersPerTeam = data.MaxPlayersPerTeam = 2;
        data.BattlegroundName = "Native Legion bot combat fixture";
        Initialize(&data);
        SetInstanceID(id);
        SetJoinType(JoinType::Arena2v2);
        SetStatus(STATUS_IN_PROGRESS);
        SetBgMap(&map);
        map.SetBG(this);
        sBattlegroundMgr->AddBattleground(id, GetTypeID(), this);
    }

};

struct CombatPlayer : DungeonPlayer
{
    CombatPlayer(BattlegroundMap& map, Battleground& match, uint32 guid, uint8 race, uint8 playerClass,
        uint32 spec, Position const& location) : DungeonPlayer(map, race, guid)
    {
        Place(map, location);
        SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
        SetPrimarySpecialization(spec);
        SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, spec);
        GetSession()->SetServerControlledPlayer();
        GetSession()->SetMap(&map);
        SetPhaseMask(1, false);
        SetFloatValue(UNIT_FIELD_MOD_CASTING_SPEED, 1.0f);
        SetFloatValue(UNIT_FIELD_MOD_TIME_RATE, 1.0f);
        SetMaxPower(POWER_MANA, 100000);
        SetPower(POWER_MANA, 100000);
        SetBattlegroundId(match.GetInstanceID(), match.GetTypeID());
        SetBGTeam(GetTeam());
        SetPvP(true);
        TrackPvpParticipant(match, *this);
    }

    void Place(BattlegroundMap& map, Position const& location)
    {
        RemoveFromGrid();
        Relocate(location);
        GetZoneAndAreaId(m_zoneId, m_areaId);
        map.LoadGrid(GetPositionX(), GetPositionY());
        map.AddToGrid(static_cast<Player*>(this), Cell(Trinity::ComputeCellCoord(GetPositionX(), GetPositionY())));
    }
};

struct CombatFixture
{
    std::unique_ptr<MapInstanced> parent = std::make_unique<MapInstanced>(1505, 300);
    std::unique_ptr<BattlegroundMap> map;
    CombatMatch match;

    explicit CombatFixture(uint32 id) : map(std::make_unique<BattlegroundMap>(1505, 300, id, parent.get(), DIFFICULTY_NORMAL)),
        match(*map, id) {}
};

void PumpCombat(std::initializer_list<Player*> players)
{
    for (uint32 i = 0; i < 10; ++i)
        for (Player* player : players)
            player->Unit::Update(10);
}

void TracePvpDecision(Player& bot, Battleground& match)
{
    FILE* trace = nullptr;
    Require(tmpfile_s(&trace) == 0 && trace, "Could not open temporary PvP decision trace");
    g_legionBotTraces[bot.GetGUID()].file = trace;
    RunPvpBot(bot, match);
    g_legionBotTraces.erase(bot.GetGUID());
    std::rewind(trace);
    for (char line[1024]; std::fgets(line, sizeof(line), trace);)
        std::cout << line;
    std::fclose(trace);
}

void CheckCombat()
{
    Position const start(4105.0f, 2945.0f, 13.0f, 0.0f);
    Position const nearby(4110.0f, 2945.0f, 13.0f, 3.14f);
    Position const farther(4120.0f, 2945.0f, 13.0f, 3.14f);
    {
        CombatFixture arena(9996201);
        CombatPlayer bot(*arena.map, arena.match, 400, RACE_DRAENEI, CLASS_SHAMAN, SPEC_SHAMAN_ELEMENTAL, start);
        CombatPlayer opponent(*arena.map, arena.match, 401, RACE_ORC, CLASS_SHAMAN, SPEC_SHAMAN_ELEMENTAL, nearby);
        bot.learnSpell(108271, false);
        bot.SetHealth(bot.GetMaxHealth() * 4 / 10);
        bot.SetInCombatWith(&opponent);
        Require(bot.isInCombat(), "Controlled arena actor did not enter combat");
        TracePvpDecision(bot, arena.match);
        PumpCombat({ &bot, &opponent });
        Require(bot.HasAura(108271), "Low-health PvP bot did not use native Astral Shift");
        std::cout << "PASS actual PvP bot Astral Shift at low health\n";
    }
    {
        CombatFixture arena(9996202);
        CombatPlayer bot(*arena.map, arena.match, 402, RACE_DRAENEI, CLASS_SHAMAN, SPEC_SHAMAN_ELEMENTAL, start);
        CombatPlayer opponent(*arena.map, arena.match, 403, RACE_UNDEAD_PLAYER, CLASS_PRIEST, SPEC_PRIEST_HOLY, nearby);
        bot.learnSpell(57994, false);
        opponent.SetHealth(opponent.GetMaxHealth() / 2);
        Require(opponent.CastSpell(&opponent, 2060, false) == SPELL_CAST_OK, "Native enemy Heal failed to cast");
        Spell const* heal = opponent.GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Require(heal && heal->GetCastTime() > 0 && heal->getState() != SPELL_STATE_FINISHED,
            "Native enemy Heal must be in progress before interrupting it");
        TracePvpDecision(bot, arena.match);
        PumpCombat({ &bot, &opponent });
        Require(g_legionBotLastCast.count(bot.GetGUID()) && g_legionBotLastCast.at(bot.GetGUID()) == 57994 &&
            !opponent.GetCurrentSpell(CURRENT_GENERIC_SPELL), "PvP bot did not interrupt the actual enemy Heal");
        std::cout << "PASS actual PvP bot Wind Shear interrupted enemy Heal\n";
    }
    {
        CombatFixture arena(9996203);
        CombatPlayer bot(*arena.map, arena.match, 404, RACE_DRAENEI, CLASS_SHAMAN, SPEC_SHAMAN_RESTORATION, start);
        CombatPlayer ally(*arena.map, arena.match, 405, RACE_HUMAN, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, nearby);
        CombatPlayer opponent(*arena.map, arena.match, 406, RACE_ORC, CLASS_MAGE, SPEC_MAGE_FROST, farther);
        bot.learnSpell(77130, false);
        Require(opponent.CastSpell(&ally, 118, true) == SPELL_CAST_OK, "Native enemy Polymorph cast failed");
        PumpCombat({ &bot, &ally, &opponent });
        Require(ally.HasAura(118), "Native enemy Polymorph did not affect the ally");
        TracePvpDecision(bot, arena.match);
        PumpCombat({ &bot, &ally, &opponent });
        Require(g_legionBotLastCast.count(bot.GetGUID()) && g_legionBotLastCast.at(bot.GetGUID()) == 77130 &&
            !ally.HasAura(118), "PvP healer did not remove ally Polymorph using native Purify Spirit");
        std::cout << "PASS actual PvP healer removed ally Polymorph\n";
    }
    {
        CombatFixture arena(9996204);
        CombatPlayer bot(*arena.map, arena.match, 407, RACE_DRAENEI, CLASS_SHAMAN, SPEC_SHAMAN_ELEMENTAL, start);
        CombatPlayer closer(*arena.map, arena.match, 408, RACE_ORC, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, nearby);
        CombatPlayer wounded(*arena.map, arena.match, 409, RACE_ORC, CLASS_WARRIOR, SPEC_WARRIOR_ARMS, farther);
        wounded.SetHealth(wounded.GetMaxHealth() / 5);
        RunPvpBot(bot, arena.match);
        Require(bot.GetSelection() == wounded.GetGUID() && bot.getVictim() == &wounded,
            "PvP scoring did not focus the exposed wounded player");
        std::cout << "PASS actual PvP bot targets the vulnerable opponent\n";
    }
}
}
