/*
 * LegionBotAI.cpp
 * LegionBotAI - real player-character bots for LegionCore (7.3.5)
 *
 * Spawns real characters (Player objects with a session) into the world,
 * driven server-side without a network client.
 *
 * Chunk 1: spawn a character from the DB as a bot + dismiss it.
 * (Group integration and AI come in later chunks.)
 */

#include "ScriptMgr.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "BattlegroundArathiBasin.h"
#include "BattlegroundTwinPeaks.h"
#include "BattlegroundWarsongGulch.h"
#include "CellImpl.h"
#include "CharacterPackets.h"
#include "Chat.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GameObject.h"
#include "InstanceSaveMgr.h"
#include "LegionBotEquipment.h"
#include "LegionBotRotation.h"
#include "LegionBotTalents.h"
#include "LoginQueryHolder.h"
#include "LFGMgr.h"
#include "LFGQueue.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "PointMovementGenerator.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "World.h"
#include "WorldSession.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <future>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    enum LegionBotRole : uint8
    {
        LB_ROLE_TANK   = 0,
        LB_ROLE_HEALER = 1,
        LB_ROLE_DPS    = 2
    };

    std::map<ObjectGuid, std::vector<ObjectGuid>> g_legionBots;
    std::map<ObjectGuid, WorldSessionPtr> g_legionBotSessions;   // keeps bot sessions alive without registering them in the world session loop
    std::map<ObjectGuid, uint8> g_legionBotRoles;                // bot guid -> role
    std::set<ObjectGuid> g_legionBotFillers;
    std::map<ObjectGuid, LegionBotEquipment::Activity> g_legionBotGearActivity;
    std::set<ObjectGuid> g_legionBotLfgMembers;
    std::map<ObjectGuid, uint8> g_legionBotLfgState;             // bot guid -> last seen LFG state (debug)
    std::map<ObjectGuid, uint32> g_legionBotLastCast;            // bot guid -> last attempted spell
    std::map<ObjectGuid, uint32> g_legionBotLastCastTime;        // bot guid -> ms of last cast attempt
    std::map<ObjectGuid, uint8> g_legionBotSlot;                 // bot guid -> formation slot (0..3)
    std::map<ObjectGuid, std::map<uint32, uint32>> g_legionBotSpellCooldowns; // bot guid -> spell -> next allowed (ms)
    struct HealingApproach
    {
        ObjectGuid target;
        uint32 attemptedAt = 0;
        uint32 splineId = 0;
    };
    std::map<ObjectGuid, HealingApproach> g_legionBotHealingApproaches;
std::set<ObjectGuid> g_legionPlayerAi;                       // players with self-AI enabled
std::mutex g_legionBotsMutex;

// --- Level / autogear state (playerbot-style leveling) ---
std::map<ObjectGuid, uint32> g_legionBotLastLevelCheck;      // owner guid -> ms of last level sync
std::map<ObjectGuid, std::pair<ObjectGuid, uint32>> g_legionBotTargetSince; // bot guid -> (target guid, ms engaged)

struct BotTrace
{
    FILE* file = nullptr;
    std::string path;
    std::map<std::string, uint32> lastSample;
};

std::map<ObjectGuid, BotTrace> g_legionBotTraces; // owner guid -> open, opt-in trace

void WriteBotTraceUnlocked(ObjectGuid ownerGuid, Unit* actor, char const* event,
                           uint32 spellId, Unit* target, int32 result,
                           char const* detail, uint32 sampleIntervalMs = 0)
{
    auto itr = g_legionBotTraces.find(ownerGuid);
    if (itr == g_legionBotTraces.end() || !actor)
        return;

    BotTrace& trace = itr->second;
    uint32 const now = getMSTime();
    if (sampleIntervalMs)
    {
        std::string const key = std::to_string(actor->GetGUID().GetCounter()) + ':' +
            event + ':' + std::to_string(spellId) + ':' + detail;
        uint32& last = trace.lastSample[key];
        if (last && now - last < sampleIntervalMs)
            return;
        last = now;
    }

    SpellInfo const* spell = spellId ? sSpellMgr->GetSpellInfo(spellId) : nullptr;
    float const distance = target && target->GetMap() == actor->GetMap() ? actor->GetDistance(target) : -1.0f;
    fprintf(trace.file, "%llu\t%u\t%llu\t%llu\t%s\t%u\t%u\t%s\t%u\t%s\t%llu\t%s\t%d\t%.1f\t%.1f\t%.1f\t%.1f\t%u\t%.2f\t%.2f\t%.2f\t%s\n",
        static_cast<unsigned long long>(std::time(nullptr)), now,
        static_cast<unsigned long long>(ownerGuid.GetCounter()),
        static_cast<unsigned long long>(actor->GetGUID().GetCounter()), actor->GetName(),
        uint32(actor->getClass()), actor->ToPlayer() ? actor->ToPlayer()->GetSpecializationId() : 0,
        event, spellId, spell && spell->SpellName ? spell->SpellName : "-",
        target ? static_cast<unsigned long long>(target->GetGUID().GetCounter()) : 0ULL,
        target ? target->GetName() : "-", result, actor->GetHealthPct(),
        actor->GetPowerPct(actor->GetPowerType()), target ? target->GetHealthPct() : -1.0f,
        distance, actor->GetMapId(), actor->GetPositionX(), actor->GetPositionY(), actor->GetPositionZ(), detail);
    fflush(trace.file); // keep the last actions if the server crashes during a test
}

void TraceActorAction(Unit* actor, char const* event, uint32 spellId = 0,
                      Unit* target = nullptr, int32 result = 0,
                      char const* detail = "-", uint32 sampleIntervalMs = 0)
{
    if (!actor)
        return;
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    for (auto const& trace : g_legionBotTraces)
    {
        ObjectGuid const ownerGuid = trace.first;
        bool belongsToOwner = actor->GetGUID() == ownerGuid;
        if (!belongsToOwner)
        {
            auto bots = g_legionBots.find(ownerGuid);
            belongsToOwner = bots != g_legionBots.end() &&
                std::find(bots->second.begin(), bots->second.end(), actor->GetGUID()) != bots->second.end();
        }
        if (belongsToOwner)
            WriteBotTraceUnlocked(ownerGuid, actor, event, spellId, target, result, detail, sampleIntervalMs);
    }
}

// Bots wait this long after picking a new target before attacking, so the
// owner always gets the first swing in (playerbot-style "let the player pull").
uint32 const LB_ENGAGE_DELAY_MS = 1200;

// Bots only engage targets this close to the owner - they fight WITH you,
// never run across the map after something you tagged from range.
float const LB_MAX_ENGAGE_DISTANCE = 30.0f;

    void UnregisterBotSession(ObjectGuid botGuid)
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        g_legionBotSessions.erase(botGuid);
        g_legionBotRoles.erase(botGuid);
        g_legionBotFillers.erase(botGuid);
        g_legionBotLfgMembers.erase(botGuid);
        g_legionBotGearActivity.erase(botGuid);
        g_legionBotLastCast.erase(botGuid);
        g_legionBotLastCastTime.erase(botGuid);
        g_legionBotSlot.erase(botGuid);
        g_legionBotSpellCooldowns.erase(botGuid);
        g_legionBotHealingApproaches.erase(botGuid);
        g_legionBotLfgState.erase(botGuid);
        g_legionBotTargetSince.erase(botGuid);
    }

    uint8 GetBotRole(ObjectGuid botGuid)
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto itr = g_legionBotRoles.find(botGuid);
        return itr != g_legionBotRoles.end() ? itr->second : 255;
    }

    bool IsQueueFiller(ObjectGuid botGuid)
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        return g_legionBotFillers.count(botGuid) != 0;
    }

    bool SharesManualBotParty(Player& owner, Player& bot)
    {
        Group* party = owner.GetOriginalGroup();
        if (!party)
            party = owner.GetGroup();
        return party && (bot.GetGroup() == party || bot.GetOriginalGroup() == party) &&
            party->IsMember(owner.GetGUID()) && party->IsMember(bot.GetGUID());
    }

    LegionBotEquipment::Activity ActivityForMap(Map const* map)
    {
        if (map->IsBattlegroundOrArena())
            return LegionBotEquipment::Activity::PvP;
        if (map->IsDungeonOrRaid())
            return LegionBotEquipment::ForDifficulty(map->GetDifficultyID());
        return LegionBotEquipment::Activity::OpenWorld;
    }

    void EquipForActivity(Player& bot, LegionBotEquipment::Activity activity, bool force = false, bool prioritizeItemLevel = false)
    {
        if (!force)
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto const it = g_legionBotGearActivity.find(bot.GetGUID());
            if (it != g_legionBotGearActivity.end() && it->second == activity)
                return;
        }

        if (LegionBotEquipment::Equip(bot, activity, prioritizeItemLevel))
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            g_legionBotGearActivity[bot.GetGUID()] = activity;
        }
    }

    // Formation offsets: distance behind the owner + lateral spread (radians).
    // roleIndex = this bot's index among bots with the same role (spreads duplicates apart).
    void GetFormationOffset(uint8 role, uint8 slot, uint8 roleIndex, float& dist, float& lateral)
    {
        switch (role)
        {
            case LB_ROLE_HEALER:
                dist = 9.0f;
                lateral = roleIndex ? 0.7f : 0.0f;
                break;
            case LB_ROLE_DPS:
                dist = 4.0f;
                lateral = (roleIndex % 2) ? -0.8f : 0.8f;
                break;
            default: // tank
                dist = 2.5f;
                lateral = roleIndex ? 0.8f : 0.0f;
                break;
        }
    }

    // World position of a bot's formation slot (behind the owner, spread out).
    // Snaps to the ground (vmaps/mmaps now work) so bots don't float on ledges.
    Position GetFormationPosition(Player* owner, uint8 role, uint8 slot, uint8 roleIndex)
    {
        float dist = 2.5f;
        float lateral = 0.0f;
        GetFormationOffset(role, slot, roleIndex, dist, lateral);

        Position pos;
        pos = owner->GetPosition();

        float const angle = owner->GetOrientation() + float(M_PI) + lateral;
        pos.m_positionX += dist * std::cos(angle);
        pos.m_positionY += dist * std::sin(angle);

        float groundZ = owner->GetPositionZ();
        owner->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, groundZ);
        pos.m_positionZ = groundZ;
        return pos;
    }

    // Preserve the presets shipped with the original four companions.
    std::vector<uint32> GetPreferredBotTalents(uint32 specId)
    {
        switch (specId)
        {
            case 250: return { 19166, 19218, 19221, 22014, 19227, 19230, 21209 }; // Blood DK
            case 65:  return { 17565, 17575, 22179, 22181, 17597, 22190, 21668 }; // Holy Paladin
            case 72:  return { 22633, 22372, 22379, 22382, 19140, 22400, 16037 }; // Fury Warrior
            case 257: return { 19752, 22326, 22440, 21750, 19764, 19767, 21644 }; // Holy Priest
            default:  return {};
        }
    }

    bool HasBotTalentInRow(Player const& bot, uint8 row)
    {
        for (auto const& selected : *bot.GetTalentMap(bot.GetActiveTalentGroup()))
            if (selected.second != PLAYERSPELL_REMOVED)
                if (TalentEntry const* talent = sTalentStore.LookupEntry(selected.first); talent && talent->TierID == row)
                    return true;
        return false;
    }

    void LearnBotTalents(Player* bot)
    {
        if (bot->isInCombat() || bot->isDead() || !bot->GetSession()->IsServerControlledPlayer())
            return;

        uint32 const spec = bot->GetSpecializationId();
        auto const& profiles = LegionBotRotation::Attacks();
        auto const profile = profiles.find(spec);
        if (profile == profiles.end())
            return;

        std::vector<uint32> const preferred = GetPreferredBotTalents(spec);
        uint32 const rows = std::min<uint32>(MAX_TALENT_TIERS, bot->GetUInt32Value(PLAYER_FIELD_MAX_TALENT_TIERS));
        for (uint8 row = 0; row < rows; ++row)
        {
            if (HasBotTalentInRow(*bot, row))
                continue;

            std::vector<std::pair<unsigned, uint32>> choices;
            for (uint8 column = 0; column < MAX_TALENT_COLUMNS; ++column)
            {
                TalentEntry const* choice = nullptr;
                // Match Player::LearnTalent's precedence for a spec-specific slot.
                for (TalentEntry const* talent : sDB2Manager._talentByPos[bot->getClass()][row][column])
                {
                    if (!talent->SpecID)
                        choice = talent;
                    else if (talent->SpecID == spec)
                    {
                        choice = talent;
                        break;
                    }
                }

                SpellInfo const* spell = choice && choice->SpellID > 0 ? sSpellMgr->GetSpellInfo(choice->SpellID) : nullptr;
                if (!spell || !SpellMgr::IsSpellValid(spell, bot, false))
                    continue;

                bool const replacesAttack = std::any_of(profile->second.begin(), profile->second.end(), [choice](LegionBotRotation::Action const& action)
                    { return int32(action.spell) == choice->OverridesSpellID; });
                unsigned score = 3;
                if (std::find(preferred.begin(), preferred.end(), choice->ID) != preferred.end())
                    score = 0;
                else if (replacesAttack && spell->IsPassive())
                    score = 4; // Prefer an active builder for bots that have no saved choice yet.
                else if (std::any_of(profile->second.begin(), profile->second.end(), [choice](LegionBotRotation::Action const& action)
                    { return int32(action.spell) == choice->SpellID || int32(action.spell) == choice->OverridesSpellID; }))
                    score = 1;
                else if (spell->IsPassive())
                    score = 2;
                choices.emplace_back(score, choice->ID);
            }

            std::sort(choices.begin(), choices.end());
            for (auto const& candidate : choices)
                if (bot->LearnTalent(candidate.second))
                    break;
        }
    }

    void LearnBotPvpTalents(Player& bot, LegionBotTalents::Profile const& profile)
    {
        if (!bot.GetSession()->IsServerControlledPlayer() || bot.getLevel() < 110 || !bot.IsAlive() || bot.isInCombat())
            return;

        for (uint8 row = 0; row < MAX_PVP_TALENT_TIERS; ++row)
        {
            PvpTalentEntry const* preferred = sPvpTalentStore.LookupEntry(profile.honor[row]);
            SpellInfo const* preferredSpell = preferred ? sSpellMgr->GetSpellInfo(preferred->SpellID) : nullptr;
            if (preferred && (bot.HasPvPTalent(preferred->SpellID) ||
                (preferredSpell && SpellMgr::IsSpellValid(preferredSpell, &bot, false) &&
                    (bot.GetPrestigeLevel() || sDB2Manager.GetRequiredHonorLevelForPvpTalent(preferred) <= bot.GetHonorLevel()) &&
                    bot.LearnPvpTalent(preferred->ID))))
                continue;

            auto const* selected = bot.GetPvPTalentMap(bot.GetActiveTalentGroup());
            if (std::any_of(selected->begin(), selected->end(), [row](auto const& entry)
                {
                    auto const* talent = sDB2Manager.GetPvpTalentBySpellID(entry.first);
                    return entry.second != PLAYERSPELL_REMOVED && talent && talent->TierID == row;
                }))
                continue;

            std::vector<std::pair<bool, uint16>> choices;
            for (uint8 column = 0; column < MAX_TALENT_COLUMNS; ++column)
                for (PvpTalentEntry const* talent : sDB2Manager.GetPvpTalentByPosition(bot.getClass(), row, column))
                {
                    if ((talent->SpecID && talent->SpecID != bot.GetSpecializationId()) ||
                        (!bot.GetPrestigeLevel() && sDB2Manager.GetRequiredHonorLevelForPvpTalent(talent) > bot.GetHonorLevel()))
                        continue;

                    SpellInfo const* spell = sSpellMgr->GetSpellInfo(talent->SpellID);
                    if (spell && SpellMgr::IsSpellValid(spell, &bot, false))
                        choices.emplace_back(!spell->IsPassive(), talent->ID);
                }

            std::sort(choices.begin(), choices.end());
            for (auto const& candidate : choices)
                if (bot.LearnPvpTalent(candidate.second))
                    break;
        }
    }

    void ApplyManagedBotTalents(Player& bot, bool pvp)
    {
        if (!bot.GetSession()->IsServerControlledPlayer() || !bot.IsAlive() || bot.isInCombat())
            return;

        auto const profile = LegionBotTalents::Profiles().find(bot.GetSpecializationId());
        if (profile == LegionBotTalents::Profiles().end())
            return;

        // The managed session provisions a temporary build before entering the queue.
        bool const canChange = bot.HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_ALLOW_CHANGING_TALENTS);
        bot.SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_ALLOW_CHANGING_TALENTS);
        auto const& selected = pvp ? profile->second.pvp : profile->second.pve;
        uint32 const rows = std::min<uint32>(selected.size(), bot.GetUInt32Value(PLAYER_FIELD_MAX_TALENT_TIERS));
        for (uint32 row = 0; row < rows; ++row)
            if (!bot.HasTalent(selected[row], bot.GetActiveTalentGroup()) && !bot.LearnTalent(selected[row]))
                TC_LOG_WARN("scripts.custom.legionbot", "Could not select talent %u for managed bot specialization %u in %s",
                    selected[row], bot.GetSpecializationId(), pvp ? "PvP" : "PvE");

        if (pvp)
            LearnBotPvpTalents(bot, profile->second);
        if (!canChange)
            bot.RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_ALLOW_CHANGING_TALENTS);
    }

    // ------------------------------------------------------------------
    // Level / autogear (playerbot-style: bots level with the player and
    // auto-equip gear that fits their level - basic starting gear at 1)
    // ------------------------------------------------------------------

    enum LegionBotLevelMode : uint8
    {
        LB_LEVEL_SYNC  = 0,   // bots follow the owner's level
        LB_LEVEL_MAX   = 1,   // bots at max level
        LB_LEVEL_FIXED = 2    // bots at a specific level
    };

    enum LegionBotAssistMode : uint8
    {
        LB_ASSIST_FULL   = 0, // defend the whole team (default)
        LB_ASSIST_DEFEND = 1, // defend the owner or the bot itself
        LB_ASSIST_CHILL  = 2  // no automatic assistance; self-defense/manual orders remain
    };

    struct LegionBotSettings
    {
        uint8 levelMode  = LB_LEVEL_SYNC;
        uint8 fixedLevel = 1;
        bool  playerTank = false;   // true = the PLAYER holds aggro (bots don't taunt/boost threat)
        uint8 assistMode = LB_ASSIST_FULL;
        bool  holdPosition = false; // true = "stay": bots hold their position instead of following
        bool  loaded     = false;
    };

    std::map<ObjectGuid, LegionBotSettings> g_legionBotSettings;

    std::set<std::string> ReadLegionBotSettingsColumns()
    {
        std::set<std::string> columns;
        if (QueryResult result = CharacterDatabase.Query(
                "SELECT COLUMN_NAME FROM information_schema.COLUMNS "
                "WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_legionbot_settings'"))
        {
            do
                columns.insert(result->Fetch()[0].GetString());
            while (result->NextRow());
        }
        return columns;
    }

    bool EnsureLegionBotSettingsTable()
    {
        static std::mutex schemaMutex;
        static bool ready = false;
        std::lock_guard<std::mutex> lock(schemaMutex);
        if (ready)
            return true;

        CharacterDatabase.DirectExecute(
            "CREATE TABLE IF NOT EXISTS `character_legionbot_settings` ("
            "`guid` INT UNSIGNED NOT NULL,"
            "`level_mode` TINYINT UNSIGNED NOT NULL DEFAULT 0,"
            "`fixed_level` TINYINT UNSIGNED NOT NULL DEFAULT 1,"
            "`player_tank` TINYINT UNSIGNED NOT NULL DEFAULT 0,"
            "`assist_mode` TINYINT UNSIGNED NOT NULL DEFAULT 0,"
            "`hold_position` TINYINT UNSIGNED NOT NULL DEFAULT 0,"
            "PRIMARY KEY (`guid`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
        std::set<std::string> columns = ReadLegionBotSettingsColumns();
        if (!columns.count("guid") || !columns.count("level_mode") || !columns.count("fixed_level"))
        {
            TC_LOG_ERROR("sql.sql", "Legion bot settings table is missing its base columns.");
            return false;
        }

        // MySQL does not accept ADD COLUMN IF NOT EXISTS. Check metadata before
        // upgrading older tables and confirm the result before loading settings.
        bool upgraded = false;
        for (char const* column : { "player_tank", "assist_mode", "hold_position" })
        {
            if (columns.count(column))
                continue;

            CharacterDatabase.DirectPExecute(
                "ALTER TABLE `character_legionbot_settings` ADD COLUMN `%s` TINYINT UNSIGNED NOT NULL DEFAULT 0", column);
            upgraded = true;
        }

        if (upgraded)
            columns = ReadLegionBotSettingsColumns();

        ready = columns.count("player_tank") && columns.count("assist_mode") && columns.count("hold_position");
        if (!ready)
            TC_LOG_ERROR("sql.sql", "Legion bot settings table upgrade did not provide all required columns.");
        return ready;
    }

    LegionBotSettings& GetLegionBotSettings(Player* owner)
    {
        LegionBotSettings& s = g_legionBotSettings[owner->GetGUID()];
        if (!s.loaded && EnsureLegionBotSettingsTable())
        {
            s.loaded = true;
            if (QueryResult r = CharacterDatabase.PQuery(
                    "SELECT level_mode, fixed_level, player_tank, assist_mode, hold_position FROM character_legionbot_settings WHERE guid = %u",
                    owner->GetGUID().GetCounter()))
            {
                Field* f = r->Fetch();
                s.levelMode = f[0].GetUInt8();
                s.fixedLevel = f[1].GetUInt8();
                s.playerTank = f[2].GetUInt8() != 0;
                s.assistMode = f[3].GetUInt8();
                s.holdPosition = f[4].GetUInt8() != 0;
                if (s.levelMode > LB_LEVEL_FIXED)
                    s.levelMode = LB_LEVEL_SYNC;
                if (s.fixedLevel < 1)
                    s.fixedLevel = 1;
                if (s.assistMode > LB_ASSIST_CHILL)
                    s.assistMode = LB_ASSIST_FULL;
            }
        }
        return s;
    }

    void SaveLegionBotSettings(Player* owner, LegionBotSettings const& settings)
    {
        CharacterDatabase.PExecute(
            "INSERT INTO character_legionbot_settings (guid, level_mode, fixed_level, player_tank, assist_mode, hold_position) VALUES (%u, %u, %u, %u, %u, %u) "
            "ON DUPLICATE KEY UPDATE level_mode = VALUES(level_mode), fixed_level = VALUES(fixed_level), player_tank = VALUES(player_tank), assist_mode = VALUES(assist_mode), hold_position = VALUES(hold_position)",
            owner->GetGUID().GetCounter(), uint32(settings.levelMode), uint32(settings.fixedLevel), uint32(settings.playerTank ? 1 : 0),
            uint32(settings.assistMode), uint32(settings.holdPosition ? 1 : 0));
    }

    bool CanChangeLegionBotSettings(LegionBotSettings const& settings, ChatHandler& handler)
    {
        if (settings.loaded)
            return true;

        handler.SendSysMessage("LegionBot: settings are unavailable. Try again after the database issue is resolved.");
        handler.SetSentErrorMessage(true);
        return false;
    }

    uint8 GetLegionBotTargetLevel(Player* owner)
    {
        LegionBotSettings& s = GetLegionBotSettings(owner);
        switch (s.levelMode)
        {
            case LB_LEVEL_MAX:   return uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
            case LB_LEVEL_FIXED: return s.fixedLevel;
            default:             return owner->getLevel();
        }
    }

    SpellInfo const* GetBotCastSpell(Player& bot, uint32 spellId)
    {
        SpellInfo const* base = sSpellMgr->GetSpellInfo(spellId);
        if (!base)
            return nullptr;

        SpellInfo const* spell = bot.GetCastSpellInfo(base, 0);
        if (!spell || spell->IsPassive() || spell->SpellLevel > bot.getLevel())
            return nullptr;

        if (bot.HasActiveSpell(spell->Id))
            return spell;

        // Temporary action-bar overrides come from a native aura and may
        // never appear as standalone spells in the character's spellbook.
        if (spell != base && bot.HasActiveSpell(base->Id) && bot.Unit::GetCastSpellInfo(base) == spell)
            return spell;
        return nullptr;
    }

    void FaceForBotCast(Player& caster, Unit& target)
    {
        if (!caster.GetSession()->IsServerControlledPlayer())
        {
            caster.SetFacingToObject(&target);
            return;
        }

        auto const& spline = *caster.movespline;
        if (caster.isMoving() || (!spline.Finalized() && !spline.splineIsFacingOnly))
            return;

        uint32 const previousSpline = spline.GetId();
        caster.SetFacingToObject(&target);
        // A facing-only spline sends the turn to clients without changing position.
        if (spline.GetId() != previousSpline && spline.splineIsFacingOnly)
            caster.RemoveUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    }

    // Cast normally so resource costs, range, the GCD and spell cooldowns apply.
    bool BotCast(Player* bot, Unit* target, uint32 spellId, uint32 minCooldown = 1500)
    {
        if (!bot)
            return false;
        if (!target || !target->IsAlive())
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "target_dead", 5000);
            return false;
        }

        SpellInfo const* spellInfo = GetBotCastSpell(*bot, spellId);
        if (!spellInfo)
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "inactive_spell", 5000);
            return false;
        }
        spellId = spellInfo->Id;
        if (bot->HasSpellCooldown(spellId))
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "cooldown", 5000);
            return false;
        }
        if (bot->GetGlobalCooldownMgr().HasGlobalCooldown(spellInfo))
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "global_cooldown", 5000);
            return false;
        }
        if (bot->IsNonMeleeSpellCast(false))
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "casting", 5000);
            return false;
        }

        uint32 const now = getMSTime();

        bool throttled = false;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto const& spellMap = g_legionBotSpellCooldowns[bot->GetGUID()];
            auto itr = spellMap.find(spellId);
            if (itr != spellMap.end() && now < itr->second)
                throttled = true;
        }
        if (throttled)
        {
            TraceActorAction(bot, "cast_skip", spellId, target, 0, "ai_cooldown", 5000);
            return false;
        }

        if (target != bot)
            FaceForBotCast(*bot, *target);

        SpellCastResult const result = bot->CastSpell(target, spellInfo, false);
        if (result != SPELL_CAST_OK)
        {
            TraceActorAction(bot, "cast_failed", spellId, target, int32(result), "cast_result", 1000);
            return false;
        }

        uint32 cooldown = minCooldown;
        if (spellInfo->Cooldowns.RecoveryTime > 0)
            cooldown = std::max(cooldown, uint32(spellInfo->Cooldowns.RecoveryTime));
        if (spellInfo->Cooldowns.CategoryRecoveryTime > 0)
            cooldown = std::max(cooldown, uint32(spellInfo->Cooldowns.CategoryRecoveryTime));
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            g_legionBotSpellCooldowns[bot->GetGUID()][spellId] = now + cooldown;
            g_legionBotLastCast[bot->GetGUID()] = spellId;
            g_legionBotLastCastTime[bot->GetGUID()] = now;
        }
        TraceActorAction(bot, "cast_accepted", spellId, target);
        return true;
    }

    uint32 CountInjuredAllies(Player* owner, std::vector<ObjectGuid> const& botGuids, Unit* center, float radius)
    {
        uint32 count = 0;
        auto consider = [&](Player* ally)
        {
            if (ally && ally->IsAlive() && ally->IsInWorld() && ally->GetMap() == center->GetMap() &&
                ally->GetHealthPct() < 85.0f && center->GetDistance(ally) <= radius)
                ++count;
        };

        consider(owner);
        for (ObjectGuid guid : botGuids)
            consider(ObjectAccessor::FindPlayer(guid));
        return count;
    }

    bool IsAttackingAlly(Unit* enemy, Player* ally)
    {
        return enemy && ally && enemy->IsAlive() && enemy->IsInWorld() &&
            ally->IsAlive() && ally->IsInWorld() && enemy->GetMap() == ally->GetMap() &&
            (enemy->getVictim() == ally || ally->getAttackers()->count(enemy) != 0);
    }

    bool IsPartyAggressor(Player* owner, std::vector<ObjectGuid> const& botGuids, Unit* enemy)
    {
        if (IsAttackingAlly(enemy, owner))
            return true;
        for (ObjectGuid guid : botGuids)
            if (IsAttackingAlly(enemy, ObjectAccessor::FindPlayer(guid)))
                return true;
        return false;
    }

    Unit* GetOwnerPeriodicCombatTarget(Player* owner)
    {
        Unit* target = owner->GetSelectedUnit();
        if (!target || !target->IsCreature() || !target->IsAlive() || !target->IsInWorld() ||
            target->GetMap() != owner->GetMap() || target->HasUnitState(UNIT_STATE_EVADE) ||
            target->GetCharmerOrOwnerPlayerOrPlayerItself() || !owner->IsValidAttackTarget(target) ||
            target->getThreatManager().getThreat(owner) <= 0.0f)
            return nullptr;

        ObjectGuid const caster = owner->GetGUID();
        for (AuraType const type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_LEECH })
        {
            auto const& effects = target->GetAuraEffectsByType(type);
            if (std::any_of(effects.begin(), effects.end(), [caster](AuraEffect const* effect)
            {
                return effect->GetCasterGUID() == caster && effect->GetTickNumber() != 0;
            }))
                return target;
        }

        return nullptr;
    }

    bool MaintainCombatForm(Player* bot);

    bool TryTaunt(Player* owner, std::vector<ObjectGuid> const& botGuids, Player* tank)
    {
        uint32 spellId;
        switch (tank->getClass())
        {
            case CLASS_DEATH_KNIGHT: spellId = tank->HasSpellCooldown(56222) ? 49576 : 56222; break;
            case CLASS_PALADIN: spellId = 62124; break;
            case CLASS_WARRIOR: spellId = 355; break;
            case CLASS_MONK: spellId = 115546; break;
            case CLASS_DRUID: spellId = 6795; break;
            case CLASS_DEMON_HUNTER: spellId = 185245; break;
            default: return false;
        }

        auto protect = [&](Player* ally)
        {
            if (!ally || ally == tank || !ally->IsAlive() || !ally->IsInWorld() || ally->GetMap() != tank->GetMap())
                return false;

            for (Unit* enemy : *ally->getAttackers())
            {
                if (!enemy->IsAlive() || !enemy->IsInWorld() || enemy->getVictim() != ally ||
                    tank->GetDistance(enemy) > LB_MAX_ENGAGE_DISTANCE || !tank->IsValidAttackTarget(enemy))
                    continue;

                if (spellId == 6795 && MaintainCombatForm(tank))
                    return true;
                if (BotCast(tank, enemy, spellId))
                    return true;
            }
            return false;
        };

        if (protect(owner))
            return true;
        Group* group = tank->GetGroup();
        if (group)
            for (GroupReference* member = group->GetFirstMember(); member; member = member->next())
                if (Player* ally = member->getSource(); ally != owner && protect(ally))
                    return true;

        for (ObjectGuid guid : botGuids)
            if ((!group || !group->IsMember(guid)) && protect(ObjectAccessor::FindPlayer(guid)))
                return true;
        return false;
    }

    bool TryDispel(Player* owner, std::vector<ObjectGuid> const& botGuids, Player* healer)
    {
        uint32 const spellId = LegionBotRotation::RemoveHarmfulAura(healer->GetSpecializationId());
        SpellInfo const* spellInfo = spellId ? GetBotCastSpell(*healer, spellId) : nullptr;
        if (!spellInfo)
            return false;

        // Derive the removable types from this runtime's spell effects.
        uint32 const dispelMask = spellInfo->GetSimilarEffectsMiscValueMask(SPELL_EFFECT_DISPEL, healer);
        if (!dispelMask)
            return false;
        auto cleanse = [&](Player* ally)
        {
            if (!ally || !ally->IsAlive() || !ally->IsInWorld() ||
                ally->GetMap() != healer->GetMap() || healer->GetDistance(ally) > 40.0f)
                return false;
            DispelChargesList auras;
            ally->GetDispellableAuraList(healer, dispelMask, auras);
            for (auto const& entry : auras)
            {
                AuraApplication* application = entry.first->GetApplicationOfTarget(ally->GetGUID());
                if (application && !application->IsPositive())
                    return BotCast(healer, ally, spellId);
            }
            return false;
        };

        if (cleanse(owner))
            return true;
        for (ObjectGuid guid : botGuids)
            if (cleanse(ObjectAccessor::FindPlayer(guid)))
                return true;
        return false;
    }

    bool TryInterrupt(Player* bot, Unit* target)
    {
        Spell* cast = target->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!cast || cast->getState() == SPELL_STATE_FINISHED || cast->GetCastTime() <= 0)
            cast = target->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!cast || cast->getState() == SPELL_STATE_FINISHED || !cast->IsInterruptable())
            return false;

        uint32 const spell = LegionBotRotation::Interrupt(bot->getClass(), bot->GetSpecializationId());
        return spell && BotCast(bot, target, spell);
    }

    bool TryInterruptEngagedCast(Player* owner, std::vector<ObjectGuid> const& botGuids,
                                 Player* bot, bool defendOnly)
    {
        auto checkAlly = [&](Player* ally)
        {
            if (!ally || !ally->IsAlive() || !ally->IsInWorld() || ally->GetMap() != bot->GetMap())
                return false;
            for (Unit* attacker : *ally->getAttackers())
                if (IsPartyAggressor(owner, botGuids, attacker) &&
                    bot->IsValidAttackTarget(attacker) && TryInterrupt(bot, attacker))
                    return true;
            return false;
        };

        if (checkAlly(owner) || checkAlly(bot))
            return true;
        if (!defendOnly)
            for (ObjectGuid guid : botGuids)
                if (guid != bot->GetGUID() && checkAlly(ObjectAccessor::FindPlayer(guid)))
                    return true;
        return false;
    }

    void CastHealAbility(Player* healer, Unit* target, Player* owner, std::vector<ObjectGuid> const& botGuids)
    {
        switch (healer->GetSpecializationId())
        {
            case SPEC_PRIEST_DISCIPLINE:
                if (!target->HasAura(17, healer->GetGUID()) && BotCast(healer, target, 17))
                    return;
                if (!BotCast(healer, target, 47540))
                    BotCast(healer, target, 186263);
                return;
            case SPEC_SHAMAN_RESTORATION:
                if (!target->HasAura(61295, healer->GetGUID()) && BotCast(healer, target, 61295))
                    return;
                BotCast(healer, target, target->GetHealthPct() < 50.0f ? 8004 : 77472);
                return;
            case SPEC_MONK_MISTWEAVER:
                if (!target->HasAura(119611, healer->GetGUID()) && BotCast(healer, target, 115151))
                    return;
                if (target->GetHealthPct() >= 45.0f || !BotCast(healer, target, 124682))
                    BotCast(healer, target, 116670);
                return;
            case SPEC_DRUID_RESTORATION:
                if (!target->HasAura(774, healer->GetGUID()) && BotCast(healer, target, 774))
                    return;
                if (target->GetHealthPct() < 60.0f &&
                    (BotCast(healer, target, 18562) || BotCast(healer, target, 8936)))
                    return;
                BotCast(healer, target, 5185);
                return;
            default:
                break;
        }

        if (healer->GetSpecializationId() == SPEC_PRIEST_HOLY)
        {
            if (target->GetHealthPct() < 25.0f && BotCast(healer, target, 47788)) // Guardian Spirit
                return;
            if (CountInjuredAllies(owner, botGuids, target, 15.0f) >= 3 && BotCast(healer, target, 596)) // Prayer of Healing
                return;
            if (target->GetHealthPct() < 75.0f && BotCast(healer, target, 2050)) // Holy Word: Serenity
                return;
            if (target->GetHealthPct() < 55.0f && BotCast(healer, target, 2061)) // Flash Heal
                return;
            if (target->GetHealthPct() < 85.0f && !target->HasAura(139, healer->GetGUID()) && BotCast(healer, target, 139)) // Renew
                return;
            if (target->GetHealthPct() < 85.0f && BotCast(healer, target, 2060)) // Heal
                return;
            BotCast(healer, target, 2061); // Low-level fallback
        }
        else if (healer->GetSpecializationId() == SPEC_PALADIN_HOLY)
        {
            if (target->GetHealthPct() < 25.0f && BotCast(healer, target, 633)) // Lay on Hands
                return;
            if (target != healer && healer->GetDistance(target) <= 15.0f &&
                CountInjuredAllies(owner, botGuids, healer, 15.0f) >= 3)
            {
                FaceForBotCast(*healer, *target);
                if (BotCast(healer, healer, 85222)) // Light of Dawn, frontal cone
                    return;
            }
            if (target->GetHealthPct() < 75.0f && BotCast(healer, target, 20473)) // Holy Shock
                return;
            if (target->GetHealthPct() < 55.0f && BotCast(healer, target, 19750)) // Flash of Light
                return;
            if (target->GetHealthPct() < 85.0f && BotCast(healer, target, 223306)) // Bestow Faith talent
                return;
            if (BotCast(healer, target, 82326)) return; // Holy Light
            BotCast(healer, target, 19750); // Low-level fallback
        }
    }

    // Maintain Holy's Beacons and Priest's Prayer of Mending on the tank.
    void MaintainBotBuff(Player* owner, std::vector<ObjectGuid> const& botGuids, Player* bot)
    {
        uint32 const specId = bot->GetSpecializationId();
        if (specId != 65 && specId != 257)
            return;

        Unit* target = owner;
        for (ObjectGuid guid : botGuids)
            if (GetBotRole(guid) == LB_ROLE_TANK)
                if (Player* tank = ObjectAccessor::FindPlayer(guid))
                    if (tank->IsAlive() && tank->IsInWorld())
                    {
                        target = tank;
                        break;
                    }

        if (!target || !target->IsAlive())
            return;

        if (specId == 257)
        {
            if (!target->HasAura(41635, bot->GetGUID()))
                BotCast(bot, target, 33076); // Prayer of Mending applies aura 41635
            return;
        }

        if (!target->HasAura(53563, bot->GetGUID()))
            if (BotCast(bot, target, 53563)) // Beacon of Light
                return;

        if (owner->IsAlive() && target != owner && bot->HasSpell(156910) &&
            !owner->HasAura(156910, bot->GetGUID()))
            BotCast(bot, owner, 156910); // Beacon of Faith talent
    }

    bool MaintainCombatForm(Player* bot)
    {
        switch (bot->GetSpecializationId())
        {
            case SPEC_DRUID_CAT:
                return bot->GetShapeshiftForm() != FORM_CAT && bot->HasSpell(768) && BotCast(bot, bot, 768);
            case SPEC_DRUID_BEAR:
                return bot->GetShapeshiftForm() != FORM_BEAR && bot->HasSpell(5487) && BotCast(bot, bot, 5487);
            case SPEC_DRUID_BALANCE:
                return bot->GetShapeshiftForm() != FORM_MOONKIN && bot->HasSpell(24858) && BotCast(bot, bot, 24858);
            default:
                return false;
        }
    }

    void AssistWithPet(Player* bot, Unit* target)
    {
        if (!bot->GetSession()->IsServerControlledPlayer())
            return;

        if (Pet* pet = bot->GetPet())
        {
            if (pet->IsAlive() && pet->GetMap() == bot->GetMap() && pet->getVictim() != target &&
                pet->IsValidAttackTarget(target))
                if (CreatureAI* ai = pet->AI())
                    ai->AttackStart(target);
        }
    }

    void PrepareCombatPet(Player* bot)
    {
        if (!bot->GetPetGUID().IsEmpty() || bot->isInCombat() || !bot->IsAlive())
            return;

        if (bot->getClass() == CLASS_HUNTER && bot->GetSpecializationId() != SPEC_HUNTER_MARKSMAN && bot->HasSpell(1515))
        {
            // Local 7.3.5 Young Wolf template. Establish the native controlled pet for this session.
            if (Pet* pet = bot->CreateTamedPetFrom(uint32(299), 1515))
            {
                if (pet->GetMap()->AddToMap(pet->ToCreature()))
                {
                    bot->SetMinion(pet, true);
                    bot->PetSpellInitialize();
                }
                else
                    delete pet;
            }
        }
        else if (bot->getClass() == CLASS_WARLOCK && bot->HasSpell(688))
            BotCast(bot, bot, 688);
    }

    void CastClassAbilities(Player* caster, Unit* target, bool allowDamage = true)
    {
        AssistWithPet(caster, target);
        uint32 const spec = caster->GetSpecializationId();
        if (spec == SPEC_DK_BLOOD)
        {
            if (caster->GetHealthPct() < 35.0f && BotCast(caster, caster, 55233))
                return;
            if (caster->GetHealthPct() < 30.0f && BotCast(caster, caster, 48792))
                return;
            Aura* armor = caster->GetAura(195181);
            if ((!armor || armor->GetStackAmount() < 5) && BotCast(caster, target, 195182))
                return;
        }
        if (spec == SPEC_WARRIOR_FURY && caster->GetHealthPct() < 40.0f && BotCast(caster, caster, 184364))
            return;
        if (!allowDamage || MaintainCombatForm(caster))
            return;

        auto const& rotations = LegionBotRotation::Attacks();
        auto const rotation = rotations.find(spec);
        if (rotation == rotations.end())
            return;

        for (auto const& action : rotation->second)
        {
            using C = LegionBotRotation::Condition;
            if ((action.condition == C::MissingAura || action.condition == C::MissingFinisherAura) &&
                target->HasAura(action.spell, caster->GetGUID()))
                continue;
            if ((action.condition == C::Finisher || action.condition == C::MissingFinisherAura) &&
                caster->GetPower(POWER_COMBO_POINTS) < 4)
                continue;
            if (action.condition == C::Execute && target->GetHealthPct() >= 20.0f)
                continue;
            if (action.condition == C::RunicPower && caster->GetPowerPct(POWER_RUNIC_POWER) < 70.0f)
                continue;
            if (action.condition == C::ArcaneCharges && caster->GetPower(POWER_ARCANE_CHARGES) < 4)
                continue;
            auto const proc = LegionBotRotation::RequiredProc(action.condition);
            if ((proc.caster || proc.target) && !(proc.caster && caster->HasAura(proc.caster)) &&
                !(proc.target && target->HasAura(proc.target, caster->GetGUID())))
                continue;
            if (action.condition == C::Flametongue && caster->HasAura(LegionBotRotation::FlametongueAura))
                continue;

            auto const* spell = GetBotCastSpell(*caster, action.spell);
            if (!spell || (!caster->InBattleground() && spell->IsTargetingArea()))
                continue;
            if (BotCast(caster, target, action.spell))
                return;
        }
    }


    constexpr float HealRange = 40.0f;
    constexpr float HealerFollowDistance = 30.0f;
    constexpr uint32 LegionBotFormationPoint = 0x4C424F54;
    constexpr float MaxHealingWalk = 45.0f;

    bool CanReachHeal(Player const& healer, Unit const& target)
    {
        return &healer == &target || (healer.IsWithinDistInMap(&target, HealRange) && healer.IsWithinLOSInMap(&target));
    }

    bool StopBotPursuit(Player& bot)
    {
        MotionMaster* motion = bot.GetMotionMaster();
        if (motion->GetMotionSlot(MOTION_SLOT_CONTROLLED) || bot.HasUnitState(UNIT_STATE_LOST_CONTROL) ||
            bot.IsFalling() || bot.IsFlying() || bot.GetTransport() || bot.GetVehicle())
            return false;

        if (motion->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE)
        {
            auto const* point = dynamic_cast<PointMovementGenerator<Player> const*>(motion->GetMotionSlot(MOTION_SLOT_ACTIVE));
            if (!point || point->GetMovementId() != LegionBotFormationPoint)
                return false;
        }

        bot.StopMoving();
        motion->MovementExpired();
        return true;
    }

    // Keep tank priority, while allowing a reachable ally to be treated if the first choice is blocked.
    Unit* FindLowestHpAlly(Player* owner, Player* bot, bool reachableOnly = false)
    {
        Unit* best = nullptr;
        float lowest = 85.0f;
        Unit* tank = nullptr;
        auto consider = [&](Player* ally)
        {
            if (!ally || ally == bot || !ally->IsAlive() || ally->IsBeingTeleported() ||
                !bot->IsInMap(ally) || !bot->InSamePhase(ally) || bot->GetExactDist(ally) > MaxHealingWalk + HealRange)
                return;

            float const hp = ally->GetHealthPct();
            if (hp >= 85.0f || (reachableOnly && !CanReachHeal(*bot, *ally)))
                return;
            if (ally != owner && hp < 75.0f && GetBotRole(ally->GetGUID()) == LB_ROLE_TANK &&
                (!tank || hp < tank->GetHealthPct()))
                tank = ally;
            if (hp < lowest)
            {
                best = ally;
                lowest = hp;
            }
        };

        consider(owner);
        if (Group* group = bot->GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref != nullptr; ref = ref->next())
                if (ref->getSource() != owner)
                    consider(ref->getSource());

        if (tank)
            return tank;

        if (!best && bot->GetHealthPct() < 60.0f)
            best = bot;

        return best;
    }

    bool FindHealingPath(Player& healer, Unit const& target, PathGenerator& path)
    {
        Map const* map = healer.GetMap();
        auto hasSight = [&](G3D::Vector3 const& from, G3D::Vector3 const& to, float height)
        {
            return map->isInLineOfSight(from.x, from.y, from.z + height, to.x, to.y, to.z + height,
                healer.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, nullptr, &healer);
        };
        G3D::Vector3 const ally(target.GetPositionX(), target.GetPositionY(), target.GetPositionZ());
        float const towardHealer = target.GetAngle(&healer);
        path.SetPathLengthLimit(MaxHealingWalk);
        for (float radius : { 12.0f, 24.0f })
        {
            for (float offset : { 0.0f, 0.7854f, -0.7854f, 1.5708f, -1.5708f, 3.1416f })
            {
                float const angle = towardHealer + offset;
                float const x = ally.x + radius * std::cos(angle);
                float const y = ally.y + radius * std::sin(angle);
                float const z = healer.GetHeight(x, y, ally.z + 3.0f, true, 8.0f);
                if (z <= INVALID_HEIGHT || std::abs(z - ally.z) > 5.0f ||
                    healer.GetExactDist(x, y, z) > MaxHealingWalk ||
                    !hasSight({ x, y, z }, ally, 2.0f) ||
                    !path.CalculatePath(x, y, z) || path.GetPathType() != PATHFIND_NORMAL)
                    continue;

                auto const& points = path.GetPath();
                if (points.size() < 2 || (points.back() - ally).length() > HealRange ||
                    !hasSight(points.back(), ally, 2.0f))
                    continue;

                // Mmaps alone cannot see a closed dynamic gameobject in the route.
                float length = 0.0f;
                size_t step = 1;
                for (; step < points.size(); ++step)
                {
                    length += (points[step] - points[step - 1]).length();
                    if (length > MaxHealingWalk || !hasSight(points[step - 1], points[step], 1.0f))
                        break;
                }
                if (step == points.size() && length >= 1.5f)
                    return true;
            }
        }
        return false;
    }

    bool UpdateHealingApproach(Player& healer, Unit* target)
    {
        HealingApproach previous;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto const it = g_legionBotHealingApproaches.find(healer.GetGUID());
            if (it != g_legionBotHealingApproaches.end())
                previous = it->second;
        }

        auto* motion = healer.GetMotionMaster();
        bool const canWalk = healer.CanFreeMove() && !healer.HasUnitState(UNIT_STATE_LOST_CONTROL) &&
            !healer.IsNonMeleeSpellCast(false) && !healer.IsFalling() && !healer.IsFlying() &&
            !healer.IsInWater() && !healer.GetTransport() && !healer.GetVehicle() &&
            motion->GetCurrentSlot() != MOTION_SLOT_CONTROLLED;
        bool const movingToHeal = previous.splineId && !healer.movespline->Finalized() &&
            healer.movespline->GetId() == previous.splineId;
        if (movingToHeal)
        {
            if (canWalk && target && target->GetGUID() == previous.target)
                return true;
            healer.StopMoving();
        }
        else if (!healer.movespline->Finalized() && motion->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
            return false;
        if (!target || !canWalk)
            return false;

        uint32 const now = getMSTime();
        if (previous.attemptedAt && now - previous.attemptedAt < 1200)
            return false;

        HealingApproach next{ target->GetGUID(), now, 0 };
        PathGenerator path(&healer);
        if (FindHealingPath(healer, *target, path))
        {
            Movement::MoveSplineInit movement(healer);
            movement.MovebyPath(path.GetPath());
            uint32 const previousSplineId = healer.movespline->GetId();
            motion->LaunchMoveSpline(std::move(movement));
            if (!healer.movespline->Finalized() && healer.movespline->GetId() != previousSplineId)
                next.splineId = healer.movespline->GetId();
        }
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            g_legionBotHealingApproaches[healer.GetGUID()] = next;
        }
        TraceActorAction(&healer, "heal_reposition", 0, target, next.splineId != 0,
            next.splineId ? "route_found" : "no_walkable_sight", 1200);
        return next.splineId != 0;
    }

    template <class Function>
    auto RunOnBotMap(Map* map, Function&& function)
    {
        if (!map || map->IsOnUpdateThread())
            return function();

        using Result = std::invoke_result_t<Function>;
        auto task = std::make_shared<std::packaged_task<Result()>>(std::forward<Function>(function));
        auto completed = task->get_future();
        map->m_Functions.AddDelayedEvent(0, [task] { (*task)(); });
        return completed.get();
    }

    void DestroyBotPlayer(ObjectGuid botGuid, WorldSessionPtr session)
    {
        Player* bot = session ? session->GetPlayer() : nullptr;
        if (!bot)
            return;

        if (!bot->GetGroup())
            sLFGMgr->LeaveLfg(botGuid);

        Map* map = bot->FindMap();
        RunOnBotMap(map, [bot, botGuid, session, map]
        {
            if (Battleground* bg = bot->GetBattleground())
                bg->RemovePlayerAtLeave(botGuid, false, false);
            if (Group* botGroup = bot->GetGroup())
                botGroup->RemoveMember(botGuid);

            LegionBotEquipment::Clear(*bot);
            session->SetPlayer(nullptr);
            TC_LOG_INFO("scripts.custom.legionbot", "PlayerBot: dismissing bot %u", botGuid.GetCounter());

            bot->CleanupsBeforeDelete();
            if (map && (bot->IsInWorld() || bot->IsInGrid()))
                map->RemovePlayerFromMap(bot, true);
            else
            {
                sObjectAccessor->RemoveObject(bot);
                delete bot;
            }
        });
    }
}

// Used by the optional NPC companions and the rotation test dummies.
void LegionBot_LogAction(Player* owner, Unit* actor, char const* event,
                         uint32 spellId, Unit* target, int32 result, char const* detail)
{
    if (!owner || !actor)
        return;
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    WriteBotTraceUnlocked(owner->GetGUID(), actor, event, spellId, target, result, detail,
        std::strcmp(event, "cast_failed") == 0 ? 1000 : 0);
}

void LegionBot_LogActor(Unit* actor, char const* event, uint32 spellId,
                        Unit* target, int32 result, char const* detail)
{
    TraceActorAction(actor, event, spellId, target, result, detail);
}

void LegionBot_LogHeartbeat(Player* owner, Unit* actor)
{
    if (!owner || !actor)
        return;
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    WriteBotTraceUnlocked(owner->GetGUID(), actor, "state", 0, actor->getVictim(),
        actor->isInCombat() ? 1 : 0, "heartbeat", 5000);
}

bool LegionBot_IsBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    for (auto const& entry : g_legionBots)
        for (ObjectGuid botGuid : entry.second)
            if (botGuid == guid)
                return true;
    return false;
}

std::vector<ObjectGuid> LegionBot_GetBotsOf(ObjectGuid ownerGuid)
{
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    auto itr = g_legionBots.find(ownerGuid);
    if (itr == g_legionBots.end())
        return std::vector<ObjectGuid>();
    return itr->second;
}

void LegionBot_LogCommand(Player* owner, std::string const& arg, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    auto existing = g_legionBotTraces.find(owner->GetGUID());
    if (arg == "status")
    {
        handler->PSendSysMessage("|cff33ff99LegionBot:|r rotation log %s%s%s",
            existing == g_legionBotTraces.end() ? "off" : "on",
            existing == g_legionBotTraces.end() ? "" : " - ",
            existing == g_legionBotTraces.end() ? "" : existing->second.path.c_str());
        return;
    }
    if (arg == "off")
    {
        if (existing == g_legionBotTraces.end())
        {
            handler->SendSysMessage("|cff33ff99LegionBot:|r rotation log is already off.");
            return;
        }
        WriteBotTraceUnlocked(owner->GetGUID(), owner, "trace_stop", 0, nullptr, 0, "command");
        std::string const path = existing->second.path;
        fclose(existing->second.file);
        g_legionBotTraces.erase(existing);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r rotation log saved: %s", path.c_str());
        return;
    }
    if (arg != "on")
    {
        handler->SendSysMessage("|cff33ff99LegionBot:|r usage: .lbot log on | off | status");
        return;
    }
    if (existing != g_legionBotTraces.end())
    {
        handler->PSendSysMessage("|cff33ff99LegionBot:|r rotation log already on: %s", existing->second.path.c_str());
        return;
    }

    std::error_code error;
    std::filesystem::create_directories("logs", error);
    if (error)
    {
        handler->PSendSysMessage("|cffff4444LegionBot:|r cannot create logs directory: %s", error.message().c_str());
        handler->SetSentErrorMessage(true);
        return;
    }

    std::string const file = "logs/LegionBot-" + std::to_string(owner->GetGUID().GetCounter()) +
        "-" + std::to_string(std::time(nullptr)) + "-" + std::to_string(getMSTime()) + ".tsv";
    FILE* stream = fopen(file.c_str(), "w");
    if (!stream)
    {
        handler->PSendSysMessage("|cffff4444LegionBot:|r cannot open rotation log: %s", file.c_str());
        handler->SetSentErrorMessage(true);
        return;
    }

    fprintf(stream, "epoch_s\tuptime_ms\towner_guid\tactor_guid\tactor\tclass\tspec\tevent\tspell_id\tspell\ttarget_guid\ttarget\tresult\thp_pct\tpower_pct\ttarget_hp_pct\tdistance\tmap\tx\ty\tz\tdetail\n");
    BotTrace& trace = g_legionBotTraces[owner->GetGUID()];
    trace.file = stream;
    trace.path = std::filesystem::absolute(file).string();
    WriteBotTraceUnlocked(owner->GetGUID(), owner, "trace_start", 0, nullptr, 0, "command");
    handler->PSendSysMessage("|cff33ff99LegionBot:|r rotation log on: %s", trace.path.c_str());
}

// Toggle the self-AI for a player (the bot AI fights for them). Returns the new state.
bool LegionBot_ToggleSelfAI(Player* player)
{
    if (!player)
        return false;

    bool enabled = false;
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto itr = g_legionPlayerAi.find(player->GetGUID());
        if (itr != g_legionPlayerAi.end())
        {
            g_legionPlayerAi.erase(itr);
            enabled = false;
        }
        else
        {
            g_legionPlayerAi.insert(player->GetGUID());
            enabled = true;
        }
    }

    return enabled;
}

void LegionBot_DebugInfo(Player* owner, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    std::vector<ObjectGuid> bots = LegionBot_GetBotsOf(owner->GetGUID());
    uint32 now = getMSTime();

    LegionBotSettings const& settings = GetLegionBotSettings(owner);
    char const* modeName = settings.levelMode == LB_LEVEL_MAX ? "max" : (settings.levelMode == LB_LEVEL_FIXED ? "fixed" : "sync");
    char const* assistName = settings.assistMode == LB_ASSIST_DEFEND ? "defend" : (settings.assistMode == LB_ASSIST_CHILL ? "chill" : "full");
    handler->PSendSysMessage("|cff33ff99LegionBot:|r level |cffffff00%s|r (target %u) | assist |cffffff00%s|r | aggro |cffffff00%s|r | movement |cffffff00%s|r | %u bot(s) online",
        modeName, uint32(GetLegionBotTargetLevel(owner)), assistName, settings.playerTank ? "you" : "bot", settings.holdPosition ? "stay" : "follow", uint32(bots.size()));

    for (ObjectGuid botGuid : bots)
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot)
        {
            handler->PSendSysMessage("|cff33ff99Bot|r guid %u not in world", botGuid.GetCounter());
            continue;
        }

        uint8 role = 255;
        uint32 lastCast = 0;
        uint32 lastCastTime = 0;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto rItr = g_legionBotRoles.find(botGuid);
            if (rItr != g_legionBotRoles.end())
                role = rItr->second;
            auto cItr = g_legionBotLastCast.find(botGuid);
            if (cItr != g_legionBotLastCast.end())
                lastCast = cItr->second;
            auto tItr = g_legionBotLastCastTime.find(botGuid);
            if (tItr != g_legionBotLastCastTime.end())
                lastCastTime = tItr->second;
        }

        Item* mainHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        uint32 mainHandEntry = mainHand ? mainHand->GetEntry() : 0;
        Unit* victim = bot->getVictim();

        handler->PSendSysMessage("|cff33ff99Bot|r %s (lvl %u) role %u | %s hp %.0f%% | combat %d victim %s (%.1f yd) | mainhand %u | spells %u | lastCast %u (%u s ago)",
            bot->GetName(), uint32(bot->getLevel()), role, bot->isDead() ? "DEAD" : "alive", bot->GetHealthPct(), bot->isInCombat() ? 1 : 0,
            victim ? victim->GetName() : "-", victim ? bot->GetDistance(victim) : -1.0f,
            mainHandEntry, uint32(bot->GetSpellMap().size()),
            lastCast, lastCastTime ? (now - lastCastTime) / 1000 : 0);
    }
}

// ---------------------------------------------------------------------------
// Level / autogear command API (used by the command script)
// ---------------------------------------------------------------------------

void LegionBot_LevelCommand(Player* owner, std::string const& arg, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    LegionBotSettings& s = GetLegionBotSettings(owner);
    if (!CanChangeLegionBotSettings(s, *handler))
        return;
    uint8 const maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));

    if (arg == "sync")
    {
        s.levelMode = LB_LEVEL_SYNC;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r level mode = |cffffff00sync|r (bots follow your level, you are %u).", owner->getLevel());
    }
    else if (arg == "max")
    {
        s.levelMode = LB_LEVEL_MAX;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r level mode = |cffffff00max|r (bots set to %u).", maxLevel);
    }
    else if (!arg.empty())
    {
        int requested = atoi(arg.c_str());
        if (requested < 1 || requested > maxLevel)
        {
            handler->PSendSysMessage("|cffff4444LegionBot:|r level must be between 1 and %u.", maxLevel);
            handler->SetSentErrorMessage(true);
            return;
        }
        s.levelMode = LB_LEVEL_FIXED;
        s.fixedLevel = uint8(requested);
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r level mode = |cffffff00fixed %u|r.", requested);
    }
    else
    {
        handler->PSendSysMessage("|cff33ff99LegionBot:|r usage: .lbot level sync | max | <1-%u>", maxLevel);
        return;
    }

    // Apply immediately to the whole team
    uint8 const target = GetLegionBotTargetLevel(owner);
    for (ObjectGuid botGuid : LegionBot_GetBotsOf(owner->GetGUID()))
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot || !bot->IsInWorld())
            continue;
        if (bot->getLevel() != target)
        {
            bot->GiveLevel(target);
            EquipForActivity(*bot, ActivityForMap(bot->GetMap()), true);
        }
        LearnBotTalents(bot);
    }
}

void LegionBot_AutogearTeam(Player* owner, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    uint32 count = 0;
    for (ObjectGuid botGuid : LegionBot_GetBotsOf(owner->GetGUID()))
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot || !bot->IsInWorld())
            continue;
        EquipForActivity(*bot, ActivityForMap(bot->GetMap()), true);
        ++count;
    }

    if (count)
        handler->PSendSysMessage("|cff33ff99LegionBot:|r autogear applied to %u bot(s) at their current levels.", count);
    else
        handler->PSendSysMessage("|cffff4444LegionBot:|r no bots online - spawn the team first (.lbot team).");
}

void LegionBot_TankCommand(Player* owner, std::string const& arg, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    LegionBotSettings& s = GetLegionBotSettings(owner);
    if (!CanChangeLegionBotSettings(s, *handler))
        return;

    if (arg == "me" || arg == "player")
    {
        s.playerTank = true;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r tank mode = |cffffff00you|r - the bots will not taunt or boost threat. You hold aggro.");
    }
    else if (arg == "bot")
    {
        s.playerTank = false;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r tank mode = |cffffff00bot|r - the tank bot holds aggro (default).");
    }
    else
    {
        handler->PSendSysMessage("|cff33ff99LegionBot:|r usage: .lbot aggro me | bot");
    }
}

void LegionBot_AssistCommand(Player* owner, std::string const& arg, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    LegionBotSettings& s = GetLegionBotSettings(owner);
    if (!CanChangeLegionBotSettings(s, *handler))
        return;

    if (arg == "full")
    {
        s.assistMode = LB_ASSIST_FULL;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r assist = |cffffff00full|r - bots defend anyone in the team against active attackers.");
    }
    else if (arg == "defend")
    {
        s.assistMode = LB_ASSIST_DEFEND;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r assist = |cffffff00defend|r - bots defend you and themselves against active attackers.");
    }
    else if (arg == "chill")
    {
        s.assistMode = LB_ASSIST_CHILL;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r assist = |cffffff00chill|r - bots never start fights (follow, heal, buff only - they still fight back if attacked).");
    }
    else
    {
        handler->PSendSysMessage("|cff33ff99LegionBot:|r usage: .lbot assist full | defend | chill");
    }
}

void LegionBot_FollowCommand(Player* owner, std::string const& arg, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    LegionBotSettings& s = GetLegionBotSettings(owner);
    if (!CanChangeLegionBotSettings(s, *handler))
        return;

    if (arg == "stay")
    {
        s.holdPosition = true;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r bots will |cffffff00stay|r where they are (.lbot follow to resume).");
    }
    else
    {
        s.holdPosition = false;
        SaveLegionBotSettings(owner, s);
        handler->PSendSysMessage("|cff33ff99LegionBot:|r bots will |cffffff00follow|r you.");
    }
}

void LegionBot_AttackCommand(Player* owner, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    Unit* target = owner->getVictim();
    if (!target)
        target = owner->getAttackerForHelper();

    if (!target || !target->IsAlive())
    {
        handler->PSendSysMessage("|cffff4444LegionBot:|r no target - select an enemy first.");
        handler->SetSentErrorMessage(true);
        return;
    }

    std::vector<ObjectGuid> const botGuids = LegionBot_GetBotsOf(owner->GetGUID());
    if (!IsPartyAggressor(owner, botGuids, target))
    {
        handler->PSendSysMessage("|cffff4444LegionBot:|r target must already be attacking you or a bot.");
        handler->SetSentErrorMessage(true);
        return;
    }

    uint32 count = 0;
    for (ObjectGuid botGuid : botGuids)
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot || !bot->IsInWorld() || bot->isDead())
            continue;
        if (!IsPartyAggressor(owner, botGuids, target) || !bot->IsValidAttackTarget(target) ||
            bot->GetMap() != target->GetMap() || bot->GetDistance(target) > LB_MAX_ENGAGE_DISTANCE)
            continue;

        // Engage immediately (a manual attack order skips the first-swing delay)
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            g_legionBotTargetSince[bot->GetGUID()] = std::make_pair(target->GetGUID(), uint32(0));
        }

        bot->Attack(target, true);
        bot->GetMotionMaster()->MoveChase(target);
        TraceActorAction(bot, "manual_attack", 0, target);
        ++count;
    }

    handler->PSendSysMessage("|cff33ff99LegionBot:|r attacking |cffffff00%s|r with %u bot(s).", target->GetName(), count);
}

void LegionBot_ComeCommand(Player* owner, ChatHandler* handler)
{
    if (!owner || !handler)
        return;

    uint32 count = 0;
    for (ObjectGuid botGuid : LegionBot_GetBotsOf(owner->GetGUID()))
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot || !bot->IsInWorld())
            continue;
        if (bot->GetMap() != owner->GetMap())
            continue;

        Position pos;
        pos = owner->GetPosition();
        bot->NearTeleportTo(pos.m_positionX, pos.m_positionY, pos.m_positionZ, owner->GetOrientation());
        ++count;
    }

    handler->PSendSysMessage("|cff33ff99LegionBot:|r %u bot(s) called to you.", count);
}

static Player* FinishLegionBotLogin(Player* owner, std::string const& safeName, ChatHandler* handler,
    uint8 role, bool automatic, LegionBotEquipment::Activity activity, uint32 accountId, uint32 lowGuid,
    uint32 specialization, LoginQueryHolder const& holder, bool prioritizeItemLevel = false)
{
    ObjectGuid const botGuid = ObjectGuid::Create<HighGuid::Player>(lowGuid);
    if (!accountId || accountId != uint32(sConfigMgr->GetIntDefault("LegionBot.AccountId", 0)) ||
        sWorld->FindSession(accountId) || ObjectAccessor::GetObjectInOrOutOfWorld(botGuid, static_cast<Player*>(nullptr)) ||
        LegionBot_IsBot(botGuid))
        return nullptr;
    // Create a socket-less session for the bot.
    // NOTE: we intentionally do NOT register it with sWorld->AddSession() or map->AddSession().
    // Both would tick the session like a real client connection; without a socket that
    // fails and the core logs the player out (Map::UpdateSessions -> session->Update -> LogoutPlayer).
    // We keep the session alive ourselves and drive the bot from the owner's PlayerScript update.
    auto session = std::make_shared<WorldSession>(accountId, std::string(safeName), nullptr, SEC_PLAYER, 6, 0, "bot",
        LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, std::unordered_map<uint8, int64>());
    session->SetServerControlledPlayer();
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        if (!g_legionBotSessions.emplace(botGuid, session).second)
            return nullptr;
    }

    Player* bot = new Player(session.get());
    if (!bot->LoadFromDB(botGuid, holder))
    {
        session->SetPlayer(nullptr);
        UnregisterBotSession(ObjectGuid::Create<HighGuid::Player>(lowGuid));
        delete bot;
        if (handler)
        {
            handler->PSendSysMessage("|cffff4444Playerbot:|r failed to load character '%s'.", safeName.c_str());
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    session->SetPlayer(bot);
    bot->GetMotionMaster()->Initialize();

    // Party companions start near the owner. Queue fillers wait at their own home.
    Map* map = nullptr;
    if (owner && !automatic)
    {
        map = owner->GetMap();
        bot->Relocate(owner->GetPositionX(), owner->GetPositionY(), owner->GetPositionZ(), owner->GetOrientation());
        bot->SetPhaseMask(owner->GetPhaseMask(), false);
    }
    else
        map = sMapMgr->CreateMap(bot->GetMapId(), bot);

    if (!map)
    {
        session->SetPlayer(nullptr);
        UnregisterBotSession(ObjectGuid::Create<HighGuid::Player>(lowGuid));
        delete bot;
        if (handler)
        {
            handler->PSendSysMessage("|cffff4444Playerbot:|r failed to create a map for '%s'.", safeName.c_str());
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    session->SetMap(map);
    bot->SetMap(map);

    // Prepare the full actor before adding it to a map update thread. Low-level
    // saved characters can have their talents reset during LoadFromDB.
    uint8 const spawnLevel = owner ? (automatic ? owner->getLevel() : GetLegionBotTargetLevel(owner)) :
        uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
    if (bot->getLevel() != spawnLevel)
        bot->GiveLevel(spawnLevel);
    if (auto const* spec = sChrSpecializationStore.LookupEntry(specialization))
        if (spawnLevel >= 10 && spec->ClassID == bot->getClass() && bot->GetSpecializationId() != specialization)
        {
            bot->SetPrimarySpecialization(specialization);
            bot->SetActiveTalentGroup(spec->OrderIndex);
            bot->SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, specialization);
            bot->UnlearnSpellsFromOtherClasses();
        }
    bot->LearnSpecializationSpells();
    if (automatic)
        ApplyManagedBotTalents(*bot, activity == LegionBotEquipment::Activity::PvP);
    else
        LearnBotTalents(bot);
    EquipForActivity(*bot, automatic ? activity : ActivityForMap(map), true, prioritizeItemLevel);

    bool placed = RunOnBotMap(map, [bot, map]
    {
        if (!map->AddPlayerToMap(bot) || !bot->IsInWorld())
            return false;
        sObjectAccessor->AddObject(bot);
        return true;
    });

    if (!placed)
    {
        Position const failedPosition = bot->GetPosition();
        TC_LOG_ERROR("scripts.custom.legionbot", "PlayerBot: AddPlayerToMap failed for %s (map %u inst %u pos %.1f %.1f %.1f ownerMap %u ownerInst %u)",
            safeName.c_str(), map->GetId(), map->GetInstanceId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            owner ? owner->GetMapId() : 0, owner ? owner->GetInstanceId() : 0);
        DestroyBotPlayer(botGuid, session);
        UnregisterBotSession(botGuid);
        if (handler)
        {
            handler->PSendSysMessage("|cffff4444LegionBot:|r failed to place '%s' (map %u inst %u pos %.1f %.1f %.1f).", safeName.c_str(),
                map->GetId(), map->GetInstanceId(), failedPosition.GetPositionX(), failedPosition.GetPositionY(), failedPosition.GetPositionZ());
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    TC_LOG_INFO("scripts.custom.legionbot", "PlayerBot: %s (guid %u) entered world map %u inst %u pos %.1f %.1f %.1f (inWorld=%d canContact=%d)",
        safeName.c_str(), lowGuid, bot->GetMapId(), bot->GetInstanceId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
        bot->IsInWorld() ? 1 : 0, bot->CanContact() ? 1 : 0);

    // Derive the role from the class when not explicitly given
    if (role > LB_ROLE_DPS)
    {
        switch (bot->GetSpecializationRole())
        {
            case ROLES_TANK: role = LB_ROLE_TANK; break;
            case ROLES_HEALER: role = LB_ROLE_HEALER; break;
            default: role = LB_ROLE_DPS; break;
        }
    }

    if (owner && !automatic)
    {
        // Join the owner's party (create one if needed)
        Group* group = owner->GetGroup();
        if (!group)
        {
            group = new Group();
            if (group->Create(owner))
                sGroupMgr->AddGroup(group);
            else
            {
                delete group;
                group = nullptr;
            }
        }

        if (!group || (!group->IsMember(bot->GetGUID()) && !group->AddMember(bot)))
        {
            DestroyBotPlayer(botGuid, session);
            UnregisterBotSession(botGuid);
            if (handler)
            {
                handler->PSendSysMessage("|cffff4444LegionBot:|r could not add '%s' to your party.", safeName.c_str());
                handler->SetSentErrorMessage(true);
            }
            return nullptr;
        }
    }

    if (owner)
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        g_legionBotSlot[bot->GetGUID()] = uint8(g_legionBots[owner->GetGUID()].size());
        g_legionBots[owner->GetGUID()].push_back(bot->GetGUID());
        g_legionBotRoles[bot->GetGUID()] = role;
        if (automatic)
            g_legionBotFillers.insert(bot->GetGUID());
    }

    TraceActorAction(bot, "spawn", 0, owner, int32(role), "player_bot");
    if (handler)
    {
        char const* roleName = (role == LB_ROLE_TANK) ? "tank" : ((role == LB_ROLE_HEALER) ? "healer" : "damage");
        handler->PSendSysMessage("|cff33ff99Playerbot:|r %s (%s, guid %u) has entered the world and joined your party.", safeName.c_str(), roleName, lowGuid);
    }
    return bot;
}

static Player* LoadLegionBot(Player* owner, std::string const& charName, ChatHandler* handler, uint8 role, bool automatic,
    LegionBotEquipment::Activity activity = LegionBotEquipment::Activity::OpenWorld)
{
    // Sanitize the name (character names are alphanumeric only) to keep the query safe
    std::string safeName;
    for (char c : charName)
        if (isalnum(static_cast<unsigned char>(c)))
            safeName += c;

    if (safeName.empty())
    {
        if (handler)
        {
            handler->SendSysMessage("|cffff4444Playerbot:|r invalid character name.");
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    // Locate the character + its account
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT guid, account, specialization FROM characters WHERE name = '%s' AND online = 0 AND deleteDate IS NULL",
        safeName.c_str());
    if (!result)
    {
        if (handler)
        {
            handler->PSendSysMessage("|cffff4444Playerbot:|r no character named '%s' exists.", charName.c_str());
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    Field* fields = result->Fetch();
    uint32 lowGuid = fields[0].GetUInt32();
    uint32 accountId = fields[1].GetUInt32();
    uint32 const specialization = fields[2].GetUInt32();

    // Only characters on the designated bot account may be loaded by a player command.
    uint32 const botAccountId = uint32(sConfigMgr->GetIntDefault("LegionBot.AccountId", 0));
    if (!botAccountId || accountId != botAccountId)
    {
        if (handler)
        {
            handler->SendSysMessage("|cffff4444Playerbot:|r character is not on the configured bot account.");
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    ObjectGuid const botGuid = ObjectGuid::Create<HighGuid::Player>(lowGuid);
    if (sWorld->FindSession(accountId) || ObjectAccessor::FindPlayer(botGuid, false) || LegionBot_IsBot(botGuid))
    {
        if (handler)
        {
            handler->SendSysMessage("|cffff4444Playerbot:|r this character is already online.");
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    auto holder = std::make_shared<LoginQueryHolder>(accountId, botGuid);
    if (!holder->Initialize())
    {
        if (handler)
        {
            handler->PSendSysMessage("|cffff4444Playerbot:|r failed to prepare login queries for '%s'.", safeName.c_str());
            handler->SetSentErrorMessage(true);
        }
        return nullptr;
    }

    auto callback = CharacterDatabase.DelayQueryHolder(holder);
    callback.m_future.get();
    return FinishLegionBotLogin(owner, safeName, handler, role, automatic, activity, accountId, lowGuid, specialization, *holder);
}

void LegionBot_Spawn(Player* owner, std::string const& charName, ChatHandler* handler, uint8 role)
{
    LoadLegionBot(owner, charName, handler, role, false);
}

bool LegionBot_CheckLoadouts(ChatHandler* handler, bool pvp)
{
    if (handler->GetSession() || sWorld->GetPlayerCount())
        return false;

    int32 const account = sConfigMgr->GetIntDefault("LegionBot.AccountId", 0);
    if (account <= 0 || sWorld->FindSession(uint32(account)))
        return false;

    QueryResult roster = CharacterDatabase.PQuery(
        "SELECT name, specialization FROM characters WHERE account = %u AND online = 0 AND deleteDate IS NULL "
        "AND guid BETWEEN 910000 AND 910071 AND name REGEXP '^Legion(av|hv)[a-b][a-z]$' ORDER BY guid", account);
    if (!roster)
        return false;

    constexpr uint32 randomLegionHeroic = 1046;
    uint32 const heroicQueueId = sLFGMgr->GetQueueId(randomLegionHeroic);
    unsigned heroicReady = 0;
    uint32 lowestHeroicAverage = std::numeric_limits<uint32>::max();
    unsigned loaded = 0;
    unsigned valid = 0;
    unsigned talents = 0;
    unsigned rotations = 0;
    unsigned healerDispels = 0;
    unsigned pvpTalents = 0;
    unsigned pvpActions = 0;
    unsigned trinkets = 0;
    unsigned tanks = 0;
    unsigned tanksWithPrydaz = 0;
    auto const hasBuild = [](Player const& bot, auto const& expected)
    {
        auto const* selected = bot.GetTalentMap(bot.GetActiveTalentGroup());
        return std::count_if(selected->begin(), selected->end(), [](auto const& entry) { return entry.second != PLAYERSPELL_REMOVED; }) == expected.size() &&
            std::all_of(expected.begin(), expected.end(), [&bot](uint32 id) { return bot.HasTalent(id, bot.GetActiveTalentGroup()); });
    };

    auto const checkPve = [&](Player* bot, uint32 savedSpec)
    {
        ObjectGuid const guid = bot->GetGUID();
        uint32 const average = RunOnBotMap(bot->GetMap(), [bot] { return uint32(bot->GetAverageItemLevelTotal(false)); });
        lowestHeroicAverage = std::min(lowestHeroicAverage, average);
        lfg::LfgDungeonSet selection = { randomLegionHeroic };
        // This console check exercises native admission in isolation, then removes the queue entry immediately.
        sLFGMgr->JoinLfg(bot, bot->GetSpecializationRoleMaskForGroup(), selection);
        if (sLFGMgr->GetState(guid, heroicQueueId) == lfg::LFG_STATE_QUEUED)
        {
            ++heroicReady;
            sLFGMgr->LeaveLfg(guid, heroicQueueId);
        }
        else
        {
            handler->PSendSysMessage("LegionBot Heroic admission failed for specialization %u (average ilvl %u)",
                savedSpec, average);
            RunOnBotMap(bot->GetMap(), [bot, handler]
            {
                std::string levels;
                for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                    if (slot != EQUIPMENT_SLOT_BODY && slot != EQUIPMENT_SLOT_TABARD && slot != EQUIPMENT_SLOT_RANGED)
                    {
                        Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                        levels += ' ' + std::to_string(slot) + '=' + std::to_string(item ? item->GetItemLevel(bot->getLevel()) : 0);
                    }
                handler->PSendSysMessage("LegionBot Heroic slot ilvls:%s", levels.c_str());
            });
        }

        RunOnBotMap(bot->GetMap(), [bot] { EquipForActivity(*bot, LegionBotEquipment::Activity::Keystone, true); });

        bool artifact = false;
        unsigned legendary = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item || !item->IsTemporaryBotEquipment())
                continue;

            legendary += item->GetTemplate()->IsLegionLegendary();
            if (auto const* entry = sArtifactStore.LookupEntry(item->GetTemplate()->GetArtifactID()))
                if (entry->ChrSpecializationID == savedSpec && !item->HasFlag(ITEM_FIELD_DYNAMIC_FLAGS, ITEM_FLAG_CHILD))
                {
                    auto const* pair = sDB2Manager.GetItemChildEquipment(item->GetEntry());
                    Item* child = pair ? bot->GetItemByPos(INVENTORY_SLOT_BAG_0, pair->ChildItemEquipSlot) : nullptr;
                    artifact = !pair || (child && child->IsTemporaryBotEquipment() &&
                        child->GetGUID() == item->GetChildItem() && child->GetEntry() == uint32(pair->ChildItemID) &&
                        child->GetGuidValue(ITEM_FIELD_CREATOR) == item->GetGUID());
                }
        }
        if (artifact && legendary == 2)
            ++valid;
        else
            handler->PSendSysMessage("LegionBot loadout check failed for specialization %u (active %u): artifact=%u, legendaries=%u",
                savedSpec, bot->GetSpecializationId(), uint32(artifact), legendary);

        RunOnBotMap(bot->GetMap(), [&, bot]
        {
            uint32 const spec = bot->GetSpecializationId();
            if (bot->isInTankSpec())
            {
                ++tanks;
                Item const* neck = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_NECK);
                if (neck && neck->IsTemporaryBotEquipment() && neck->GetEntry() == LegionBotEquipment::PrydazItemId &&
                    bot->GetAura(LegionBotEquipment::PrydazEquipSpellId, bot->GetGUID(), neck->GetGUID()))
                    ++tanksWithPrydaz;
                else
                    handler->PSendSysMessage("LegionBot Prydaz item or equipped aura missing for specialization %u", spec);
            }

            Item const* firstTrinket = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1);
            Item const* secondTrinket = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2);
            if (firstTrinket && firstTrinket->IsTemporaryBotEquipment() &&
                LegionBotEquipment::HasOnlyAutomaticTrinketEffects(*firstTrinket->GetTemplate()) &&
                secondTrinket && secondTrinket->IsTemporaryBotEquipment() &&
                LegionBotEquipment::HasOnlyAutomaticTrinketEffects(*secondTrinket->GetTemplate()))
                ++trinkets;
            else
                handler->PSendSysMessage("LegionBot trinket check failed for specialization %u: items=%u,%u", spec,
                    firstTrinket ? firstTrinket->GetEntry() : 0, secondTrinket ? secondTrinket->GetEntry() : 0);

            auto const& profile = LegionBotTalents::Profiles().at(spec);
            if (hasBuild(*bot, profile.pve))
                ++talents;
            else
                handler->PSendSysMessage("LegionBot PvE talent build mismatch for specialization %u", spec);

            bool rotationReady = true;
            bool singleTargetReady = false;
            for (auto const& action : LegionBotRotation::Attacks().at(spec))
            {
                if (auto const* spell = GetBotCastSpell(*bot, action.spell))
                    singleTargetReady |= !spell->IsTargetingArea() && action.condition == LegionBotRotation::Condition::Ready;
                else if (!action.talent || bot->HasActiveSpell(action.spell))
                {
                    rotationReady = false;
                    handler->PSendSysMessage("LegionBot inactive rotation spell %u for specialization %u", action.spell, spec);
                }
            }
            if (rotationReady && singleTargetReady)
                ++rotations;
            if (!singleTargetReady)
                handler->PSendSysMessage("LegionBot no active single-target fallback for specialization %u", spec);

            if (bot->GetSpecializationRole() == ROLES_HEALER)
            {
                auto const* dispel = GetBotCastSpell(*bot, LegionBotRotation::RemoveHarmfulAura(spec));
                if (dispel && dispel->GetSimilarEffectsMiscValueMask(SPELL_EFFECT_DISPEL, bot))
                    ++healerDispels;
                else
                    handler->PSendSysMessage("LegionBot active healing dispel missing for specialization %u", spec);
            }

        });
    };

    auto const checkPvp = [&](Player* bot)
    {
        RunOnBotMap(bot->GetMap(), [&, bot]
        {
            uint32 const spec = bot->GetSpecializationId();
            auto const& profile = LegionBotTalents::Profiles().at(spec);
            if (hasBuild(*bot, profile.pvp))
                ++talents;
            else
                handler->PSendSysMessage("LegionBot PvP talent build mismatch for specialization %u", spec);

            bot->EnablePvpRules(false);
            auto const* honors = bot->GetPvPTalentMap(bot->GetActiveTalentGroup());
            bool const honorBuild = std::count_if(honors->begin(), honors->end(), [](auto const& entry)
                { return entry.second != PLAYERSPELL_REMOVED; }) == MAX_PVP_TALENT_TIERS &&
                std::all_of(profile.honor.begin(), profile.honor.end(), [bot](uint32 id)
                {
                    auto const* choice = sPvpTalentStore.LookupEntry(id);
                    return choice && bot->HasPvPTalent(choice->SpellID) && bot->HasSpell(choice->SpellID);
                });
            if (!honorBuild)
                handler->PSendSysMessage("LegionBot honor talent build or activation mismatch for specialization %u (honor=%u)", spec, bot->GetHonorLevel());

            auto const& rotation = LegionBotRotation::PvpProfiles().at(spec);
            bool actionsReady = true;
            for (uint32 spell : { rotation.defensive, rotation.control.spell, rotation.pressure.spell, rotation.rescue })
                if (spell && !GetBotCastSpell(*bot, spell))
                {
                    actionsReady = false;
                    handler->PSendSysMessage("LegionBot inactive PvP spell %u for specialization %u", spell, spec);
                }
            if (actionsReady)
                ++pvpActions;

            bot->DisablePvpRules(false, false);
            if (!sWorld->getBoolConfig(CONFIG_PLAYER_ALLOW_PVP_TALENTS_ALL_THE_TIME) && bot->HasPvpRulesEnabled())
                handler->PSendSysMessage("LegionBot honor talents remained active after PvP rules ended for specialization %u", spec);
            else if (honorBuild)
                ++pvpTalents;
        });
    };

    auto const activity = pvp ? LegionBotEquipment::Activity::PvP : LegionBotEquipment::ForDifficulty(DIFFICULTY_HEROIC);
    std::map<uint32, WorldSessionPtr> mapAnchors;
    do
    {
        Field* row = roster->Fetch();
        Player* bot = LoadLegionBot(nullptr, row[0].GetString(), nullptr, 255, true, activity);
        if (!bot)
            continue;
        ++loaded;
        if (pvp)
            checkPvp(bot);
        else
            checkPve(bot, row[1].GetUInt32());

        ObjectGuid const guid = bot->GetGUID();
        WorldSessionPtr session;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            session = g_legionBotSessions.at(guid);
        }
        if (!mapAnchors.emplace(bot->GetMapId(), session).second)
        {
            DestroyBotPlayer(guid, session);
            UnregisterBotSession(guid);
        }
    }
    while (roster->NextRow());

    for (auto const& anchor : mapAnchors)
    {
        ObjectGuid const guid = anchor.second->GetPlayer()->GetGUID();
        DestroyBotPlayer(guid, anchor.second);
        UnregisterBotSession(guid);
    }

    if (pvp)
    {
        handler->PSendSysMessage("LegionBot PvP talent check: loaded=%u ordinary=%u honor=%u", loaded, talents, pvpTalents);
        handler->PSendSysMessage("LegionBot PvP rotation check: active=%u", pvpActions);
        return loaded == 72 && talents == loaded && pvpTalents == loaded && pvpActions == loaded;
    }

    handler->PSendSysMessage("LegionBot Heroic check: admitted=%u min_average_ilvl=%u", heroicReady, loaded ? lowestHeroicAverage : 0);
    handler->PSendSysMessage("LegionBot loadout check: loaded=%u valid=%u", loaded, valid);
    handler->PSendSysMessage("LegionBot PvE talent and rotation check: talents=%u rotations=%u", talents, rotations);
    handler->PSendSysMessage("LegionBot rotation support check: healer_dispels=%u", healerDispels);
    handler->PSendSysMessage("LegionBot trinket check: valid=%u", trinkets);
    handler->PSendSysMessage("LegionBot Prydaz check: tanks=%u equipped=%u", tanks, tanksWithPrydaz);
    return loaded == 72 && heroicReady == loaded && valid == loaded && talents == loaded && rotations == loaded &&
        trinkets == loaded && healerDispels == 12 && tanks == 12 && tanksWithPrydaz == tanks;
}

void LegionBot_DismissAll(Player* owner, ChatHandler* handler)
{
    if (!owner)
        return;

    std::vector<ObjectGuid> bots;
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto itr = g_legionBots.find(owner->GetGUID());
        if (itr != g_legionBots.end())
        {
            bots = itr->second;
            g_legionBots.erase(itr);
        }
    }

    uint32 count = 0;
    for (ObjectGuid botGuid : bots)
    {
        WorldSessionPtr session;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto itr = g_legionBotSessions.find(botGuid);
            if (itr != g_legionBotSessions.end())
            {
                session = itr->second;
                g_legionBotSessions.erase(itr);
            }
        }

        if (Player* bot = session ? session->GetPlayer() : nullptr)
        {
            LegionBot_LogAction(owner, bot, "dismiss", 0, owner, 0, "player_bot");
            DestroyBotPlayer(botGuid, session);
            ++count;
        }
        UnregisterBotSession(botGuid);
    }

    if (handler)
        handler->PSendSysMessage("|cff33ff99Playerbot:|r %u bot(s) removed.", count);
}

// ---------------------------------------------------------------------------
// Follow / assist update loop (called from the world tick)
// ---------------------------------------------------------------------------

namespace
{
    // Self-AI: fight attackers using the player's learned abilities.
    void UpdateSelfAI(Player* player)
    {
        bool enabled = false;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            enabled = g_legionPlayerAi.find(player->GetGUID()) != g_legionPlayerAi.end();
        }
        if (!enabled || !player->IsAlive())
            return;

        // Self-AI does not initiate combat from a selected or auto-attack target.
        Unit* target = player->getAttackerForHelper();
        if (!IsAttackingAlly(target, player))
            target = player->getVictim();

        if (IsAttackingAlly(target, player) && player->IsValidAttackTarget(target))
        {
            if (player->getVictim() != target)
            {
                TraceActorAction(player, "target_acquire", 0, target, 0, "self_ai");
                player->Attack(target, true);
                player->GetMotionMaster()->MoveChase(target);
            }
            if (!TryInterrupt(player, target))
                CastClassAbilities(player, target);
        }
    }

    void DismissBotsOfOwner(ObjectGuid ownerGuid, Group const* retainedParty = nullptr)
    {
        std::vector<ObjectGuid> bots;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto itr = g_legionBots.find(ownerGuid);
            if (itr != g_legionBots.end())
                bots = itr->second;
        }

        for (ObjectGuid botGuid : bots)
        {
            WorldSessionPtr session;
            {
                std::lock_guard<std::mutex> lock(g_legionBotsMutex);
                auto itr = g_legionBotSessions.find(botGuid);
                if (itr != g_legionBotSessions.end())
                {
                    session = itr->second;
                    Player* bot = session->GetPlayer();
                    if (retainedParty && bot && bot->GetGroup() == retainedParty && g_legionBotLfgMembers.count(botGuid))
                        continue;
                    g_legionBotSessions.erase(itr);
                }
                auto owner = g_legionBots.find(ownerGuid);
                if (owner != g_legionBots.end())
                {
                    std::erase(owner->second, botGuid);
                    if (owner->second.empty())
                        g_legionBots.erase(owner);
                }
            }

            DestroyBotPlayer(botGuid, session);
            UnregisterBotSession(botGuid);
        }
    }
}

void LegionBot_OnPlayerUpdate(Player* player, uint32 /*diff*/)
{
    if (!player || !player->IsInWorld() || player->GetSession()->PlayerLogout())
        return;

    // Player self-AI (independent of the bot team)
    UpdateSelfAI(player);

    std::vector<ObjectGuid> botGuids;
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto itr = g_legionBots.find(player->GetGUID());
        if (itr != g_legionBots.end())
            botGuids = itr->second;
    }

    botGuids.erase(std::remove_if(botGuids.begin(), botGuids.end(), [player](ObjectGuid guid)
    {
        Player* bot = ObjectAccessor::FindPlayer(guid);
        if (!bot || bot->IsBeingTeleported())
            return true;
        if (!IsQueueFiller(guid))
            return !SharesManualBotParty(*player, *bot);
        return !player->GetGroup() || player->GetGroup() != bot->GetGroup() ||
            !player->GetMap()->IsDungeonOrRaid() || player->GetMap() != bot->GetMap();
    }), botGuids.end());

    if (botGuids.empty())
        return;

    // Level sync (every 2s): keep the team at the owner's chosen level
    {
        uint32 const now = getMSTime();
        bool doSync = false;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            uint32& last = g_legionBotLastLevelCheck[player->GetGUID()];
            if (last == 0 || now - last >= 2000)
            {
                last = now;
                doSync = true;
            }
        }
        if (doSync)
        {
            uint8 const target = GetLegionBotTargetLevel(player);
            for (ObjectGuid botGuid : botGuids)
            {
                Player* bot = ObjectAccessor::FindPlayer(botGuid);
                if (!bot || !bot->IsInWorld() || bot->isDead() || IsQueueFiller(botGuid))
                    continue;
                if (bot->getLevel() != target)
                {
                    bot->GiveLevel(target);
                    EquipForActivity(*bot, ActivityForMap(bot->GetMap()), true);
                    LearnBotTalents(bot);
                }
            }
        }
    }

    LegionBotSettings& settings = GetLegionBotSettings(player);
    Unit* const periodicTarget = settings.assistMode == LB_ASSIST_FULL ? GetOwnerPeriodicCombatTarget(player) : nullptr;
    auto isAssistTarget = [&](Unit* target)
    {
        return target && (target == periodicTarget || IsPartyAggressor(player, botGuids, target));
    };

    for (ObjectGuid botGuid : botGuids)
    {
        Player* bot = ObjectAccessor::FindPlayer(botGuid);
        if (!bot || !bot->IsInWorld())
            continue;

        if (bot->isDead())
        {
            TraceActorAction(bot, "dead", 0, nullptr, 0, "waiting_resurrection", 5000);
            // Resurrect bots once the fight is over
            if (!player->isInCombat())
            {
                bot->ResurrectPlayer(1.0f, false);
                bot->SpawnCorpseBones();
                bot->SetHealth(bot->GetMaxHealth());
                ChatHandler(player->GetSession()).PSendSysMessage("|cff33ff99LegionBot:|r %s has been resurrected.", bot->GetName());
            }
            continue;
        }

        if (bot->GetMap() == player->GetMap())
        {
            EquipForActivity(*bot, ActivityForMap(bot->GetMap()));
            PrepareCombatPet(bot);
        }

        TraceActorAction(bot, "state", 0, bot->getVictim(), bot->isInCombat() ? 1 : 0,
            "heartbeat", 5000);

        uint8 role = LB_ROLE_DPS;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto roleItr = g_legionBotRoles.find(botGuid);
            if (roleItr != g_legionBotRoles.end())
                role = roleItr->second;
        }

        // Formation slot = position in the owner's live bot list (always unique, never stale)
        uint8 slot = 0;
        uint8 roleIndex = 0;
        for (size_t i = 0; i < botGuids.size(); ++i)
        {
            if (botGuids[i] == botGuid)
            {
                slot = uint8(i);
                break;
            }
            if (GetBotRole(botGuids[i]) == role)
                ++roleIndex;
        }

        // Same map/instance?
        if (bot->GetMap() != player->GetMap())
        {
            ObjectGuid const ownerGuid = player->GetGUID();
            WorldLocation const destination(player->GetMapId(), GetFormationPosition(player, role, slot, roleIndex));
            uint32 const instance = player->GetInstanceId();
            bot->GetMap()->m_Functions.AddDelayedEvent(0, [botGuid, ownerGuid, destination, instance]
            {
                Player* follower = ObjectAccessor::FindPlayer(botGuid);
                Player* leader = ObjectAccessor::FindPlayer(ownerGuid);
                if (!follower || !leader || follower->IsBeingTeleported() || !leader->CanContact() ||
                    !leader->GetGroup() || follower->GetGroup() != leader->GetGroup() ||
                    follower->GetMap() == leader->GetMap() || leader->GetMapId() != destination.GetMapId() ||
                    leader->GetInstanceId() != instance)
                    return;

                uint32 const options = follower->GetMapId() == destination.GetMapId() ? TELE_TO_ZONE_MAP : 0;
                follower->SafeTeleport(destination, options);
            });
            continue;
        }

        Unit* healTarget = nullptr;
        Unit* blockedHealTarget = nullptr;
        if (role == LB_ROLE_HEALER && bot->GetPowerPct(POWER_MANA) > 5.0f)
        {
            healTarget = FindLowestHpAlly(player, bot);
            if (healTarget && !CanReachHeal(*bot, *healTarget))
            {
                blockedHealTarget = healTarget;
                healTarget = FindLowestHpAlly(player, bot, true);
            }
        }

        float dist = bot->GetDistance(player);
        float zDiff = fabs(bot->GetPositionZ() - player->GetPositionZ());
        float const preferredRange = LegionBotRotation::PreferredRange(bot->GetSpecializationId());
        bool const casting = bot->IsNonMeleeSpellCast(false, false, true);
        bool const holdToHeal = role == LB_ROLE_HEALER && (healTarget || blockedHealTarget || casting);
        bool const healerNearCombat = role == LB_ROLE_HEALER && (player->isInCombat() || bot->isInCombat()) &&
            dist <= HealerFollowDistance && CanReachHeal(*bot, *player);
        bool const holdForCast = (role == LB_ROLE_HEALER || preferredRange > 0.0f) && casting;
        if ((holdToHeal || holdForCast || (healerNearCombat && !bot->getVictim())) && StopBotPursuit(*bot))
            TraceActorAction(bot, "cast_position", 0, healTarget, 0, holdToHeal ? "heal_hold" : "formation_hold", 1000);

        bool const canUseFormation = !settings.holdPosition && !holdToHeal && !healerNearCombat && !holdForCast &&
            (role != LB_ROLE_HEALER || bot->GetMotionMaster()->GetCurrentMovementGeneratorType() != EFFECT_MOTION_TYPE);

        // If we're really far away or on a different floor/level, snap to the formation slot
        // (unless "stay" mode is active - the bots hold their position)
        if (canUseFormation && (dist > 80.0f || zDiff > 3.0f))
        {
            Position formPos = GetFormationPosition(player, role, slot, roleIndex);
            bot->NearTeleportTo(formPos.m_positionX, formPos.m_positionY, formPos.m_positionZ, player->GetOrientation());
        }
        else
        {
            // Nobody repositions while attacking; the healer keeps distance when idle
            bool const canFollow = canUseFormation && !bot->getVictim() && (role == LB_ROLE_HEALER || !bot->isInCombat());
            if (canFollow)
            {
                Position formPos = GetFormationPosition(player, role, slot, roleIndex);
                float const slotDist = bot->GetDistance(formPos.m_positionX, formPos.m_positionY, formPos.m_positionZ);
                if (slotDist > 2.5f && bot->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    bot->GetMotionMaster()->MovePoint(LegionBotFormationPoint, formPos, false);
            }
        }

        // LFG: automatically answer role checks and accept dungeon-ready proposals
        if (Group* lfgGroup = bot->GetGroup())
        {
            if (sLFGMgr->GetState(lfgGroup->GetGUID(), 0) == lfg::LFG_STATE_ROLECHECK)
            {
                uint8 lfgRoles = (role == LB_ROLE_TANK) ? lfg::PLAYER_ROLE_TANK : lfg::PLAYER_ROLE_DAMAGE;

                if (role == LB_ROLE_HEALER)
                {
                    // Dungeons only allow one healer: the first healer queues as healer,
                    // any extra healer queues as damage (they still heal in combat).
                    bool firstHealer = true;
                    for (ObjectGuid otherGuid : botGuids)
                    {
                        if (otherGuid == bot->GetGUID())
                            break;
                        if (GetBotRole(otherGuid) == LB_ROLE_HEALER)
                        {
                            firstHealer = false;
                            break;
                        }
                    }
                    lfgRoles = firstHealer ? lfg::PLAYER_ROLE_HEALER : lfg::PLAYER_ROLE_DAMAGE;
                }

                sLFGMgr->UpdateRoleCheck(lfgGroup->GetGUID(), bot->GetGUID(), lfgRoles);
            }
        }

        // LFG: accept the dungeon-ready proposal as soon as it appears (no client to click it)
        {
            lfg::LfgState playerLfgState = sLFGMgr->GetState(bot->GetGUID(), sLFGMgr->GetQueueId(bot->GetGUID()));

            uint8 lastState = 255;
            bool stateChanged = false;
            {
                std::lock_guard<std::mutex> lock(g_legionBotsMutex);
                auto stateItr = g_legionBotLfgState.find(bot->GetGUID());
                if (stateItr != g_legionBotLfgState.end())
                    lastState = stateItr->second;
                if (uint8(playerLfgState) != lastState)
                {
                    g_legionBotLfgState[bot->GetGUID()] = uint8(playerLfgState);
                    stateChanged = true;
                }
            }

            if (stateChanged)
                TC_LOG_DEBUG("scripts.custom.legionbot", "LFG bot %u state: %u", bot->GetGUID().GetCounter(), uint32(playerLfgState));

            if (sLFGMgr->AutoAcceptProposal(bot->GetGUID()))
                ChatHandler(player->GetSession()).PSendSysMessage("|cff33ff99LegionBot|r %s accepted the dungeon proposal.", bot->GetName());
        }

        // ---- Team tactics ----

        if (role == LB_ROLE_TANK && !settings.playerTank && TryTaunt(player, botGuids, bot))
            continue;

        if (!blockedHealTarget && (!healTarget || healTarget->GetHealthPct() >= 40.0f) &&
            settings.assistMode != LB_ASSIST_CHILL &&
            TryInterruptEngagedCast(player, botGuids, bot, settings.assistMode == LB_ASSIST_DEFEND))
            continue;

        // Healer: triage heals first; attack when everyone is taken care of
        bool healerCanDps = false;
        if (role == LB_ROLE_HEALER)
        {
            Unit* moveTarget = !settings.holdPosition && (!healTarget || healTarget->GetHealthPct() >= 40.0f)
                ? blockedHealTarget : nullptr;
            if (UpdateHealingApproach(*bot, moveTarget))
                continue;

            if ((healTarget || blockedHealTarget) && bot->getVictim())
                bot->AttackStop();

            if (bot->GetPowerPct(POWER_MANA) > 5.0f)
            {
                // Critical healing wins over cleansing; otherwise remove a
                // dispellable harmful aura before routine healing or damage.
                if (healTarget && healTarget->GetHealthPct() < 40.0f)
                    CastHealAbility(bot, healTarget, player, botGuids);
                else if (TryDispel(player, botGuids, bot))
                    continue;
                else if (healTarget)
                    CastHealAbility(bot, healTarget, player, botGuids);
                else
                    healerCanDps = !blockedHealTarget;
            }

        }

        MaintainBotBuff(player, botGuids, bot);
        if (healTarget || blockedHealTarget)
            continue;

        // Target selection (respects the assist mode)
        Unit* target = nullptr;
        if (settings.assistMode == LB_ASSIST_CHILL)
        {
            // chill: bots never attack - follow/heal/buff only (an explicit
            // ".lbot attack" order still works until that target dies)
            Unit* ordered = bot->getVictim();
            if (ordered && ordered->IsAlive() && bot->IsValidAttackTarget(ordered))
                target = ordered;
        }
        else if (settings.assistMode == LB_ASSIST_DEFEND)
        {
            // defend: only fight mobs that are attacking the owner
            target = player->getAttackerForHelper();
            if (!target)
            {
                Unit* ordered = bot->getVictim();
                if (ordered && ordered->IsAlive() && bot->IsValidAttackTarget(ordered))
                    target = ordered;
            }
        }
        else if (role == LB_ROLE_TANK)
        {
            target = player->getAttackerForHelper();
            if (!target)
                target = bot->getVictim();
            if (!target)
                target = player->getVictim();
        }
        else if ((role == LB_ROLE_DPS || (role == LB_ROLE_HEALER && healerCanDps)) && (player->isInCombat() || bot->isInCombat()))
        {
            // Player-tank mode: assist the owner's target directly
            if (settings.playerTank)
            {
                target = player->getVictim();
                if (!target)
                    target = player->getAttackerForHelper();
            }
            if (!target)
            {
                for (ObjectGuid otherGuid : botGuids)
                {
                    if (otherGuid == bot->GetGUID() || GetBotRole(otherGuid) != LB_ROLE_TANK)
                        continue;
                    if (Player* tank = ObjectAccessor::FindPlayer(otherGuid))
                        if (tank->IsInWorld() && tank->getVictim() && tank->getVictim()->IsAlive())
                        {
                            target = tank->getVictim();
                            break;
                        }
                }
            }
            if (!target)
                target = player->getAttackerForHelper();
            if (!target)
                target = player->getVictim();
        }

        // Self-defense: if a mob is attacking the bot directly, fight it back.
        // Works in every assist mode - a bot being beaten on should never just stand there.
        if (!target)
        {
            Unit* attacker = bot->getAttackerForHelper();
            if (attacker && attacker->IsAlive() && bot->IsValidAttackTarget(attacker))
                target = attacker;
        }

        // Full assist can also join the owner's selected periodic damage target once it has threat.
        if (!isAssistTarget(target))
            target = nullptr;
        if (!target && settings.assistMode == LB_ASSIST_FULL)
        {
            auto findAttacker = [&](Player* ally)
            {
                if (!ally || !ally->IsAlive() || !ally->IsInWorld() || ally->GetMap() != bot->GetMap())
                    return static_cast<Unit*>(nullptr);
                for (Unit* attacker : *ally->getAttackers())
                    if (IsPartyAggressor(player, botGuids, attacker) && bot->IsValidAttackTarget(attacker))
                        return attacker;
                return static_cast<Unit*>(nullptr);
            };
            target = findAttacker(player);
            if (!target)
                for (ObjectGuid otherGuid : botGuids)
                    if ((target = findAttacker(ObjectAccessor::FindPlayer(otherGuid))))
                        break;
            if (!target)
                target = periodicTarget;
        }

        if (bot->getVictim() && !isAssistTarget(bot->getVictim()))
        {
            TraceActorAction(bot, "target_drop", 0, bot->getVictim(), 0, "not_attacking_team");
            bot->AttackStop();
            bot->GetMotionMaster()->MoveIdle();
        }

        if (isAssistTarget(target) && bot->IsValidAttackTarget(target) &&
            bot->GetDistance(target) <= LB_MAX_ENGAGE_DISTANCE)
        {
            // Give the owner the first swing: wait briefly after picking a new target
            uint32 const nowMs = getMSTime();
            uint32 engageAt = 0;
            {
                std::lock_guard<std::mutex> lock(g_legionBotsMutex);
                auto& since = g_legionBotTargetSince[bot->GetGUID()];
                if (since.first != target->GetGUID())
                {
                    since.first = target->GetGUID();
                    since.second = nowMs;
                }
                engageAt = since.second;
            }
            if (nowMs - engageAt < LB_ENGAGE_DELAY_MS)
                continue;

            bool const targetChanged = bot->getVictim() != target;
            if (targetChanged)
            {
                TraceActorAction(bot, "target_acquire", 0, target, int32(settings.assistMode),
                    target == periodicTarget ? "owner_periodic_damage" : "defensive");
                bot->Attack(target, preferredRange == 0.0f);
            }

            bool const chasing = bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE;
            float const castRange = chasing ? preferredRange : preferredRange + 4.0f;
            bool const holdAtRange = preferredRange > 0.0f && (casting ||
                (bot->IsWithinDistInMap(target, castRange) && bot->IsWithinLOSInMap(target)));
            if (holdAtRange)
            {
                if (StopBotPursuit(*bot))
                    TraceActorAction(bot, "cast_position", 0, target, 0, "ranged_hold", 1000);
            }
            else if (!holdForCast && (targetChanged || !chasing))
                bot->GetMotionMaster()->MoveChase(target, preferredRange);

            if (!TryInterrupt(bot, target))
                CastClassAbilities(bot, target, (role != LB_ROLE_HEALER) || healerCanDps);
        }
    }
}

void LegionBot_OnPlayerLogout(Player* player)
{
    if (!player)
        return;

    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto trace = g_legionBotTraces.find(player->GetGUID());
        if (trace != g_legionBotTraces.end())
        {
            WriteBotTraceUnlocked(player->GetGUID(), player, "trace_stop", 0, nullptr, 0, "logout");
            fclose(trace->second.file);
            g_legionBotTraces.erase(trace);
        }
    }

    Group* group = player->GetGroup();
    DismissBotsOfOwner(player->GetGUID(), group && group->isLFGGroup() &&
        group->IsMember(player->GetGUID()) ? group : nullptr);
    std::lock_guard<std::mutex> lock(g_legionBotsMutex);
    g_legionPlayerAi.erase(player->GetGUID());
    g_legionBotSettings.erase(player->GetGUID());
    g_legionBotLastLevelCheck.erase(player->GetGUID());
}

namespace
{
    struct LfgFiller
    {
        ObjectGuid requester;
        uint32 queueId;
        uint8 role;
        bool leaving = false;
        bool returnRequested = false;
    };

    std::map<ObjectGuid, LfgFiller> g_lfgFillers;

    struct LfgBotLogin
    {
        ObjectGuid requester;
        ObjectGuid joiner;
        uint32 queueId;
        uint32 account;
        time_t joinedAt;
        lfg::LfgDungeonSet selection;
        uint8 role;
        uint32 specialization;
        std::string name;
        LegionBotEquipment::Activity activity;
        uint32 startedAt;
        SQLQueryHolderCallback query;
    };

    std::map<ObjectGuid, LfgBotLogin> g_lfgBotLogins;
    std::map<ObjectGuid, time_t> g_lfgBotRetryAfter;
    constexpr size_t MaxPendingRaidFinderBotLogins = 3;
    struct PvpFiller
    {
        ObjectGuid requester;
        uint8 queueType;
        uint32 instance = 0;
    };
    std::map<ObjectGuid, PvpFiller> g_pvpFillers;

    WorldSessionPtr FindBotSession(ObjectGuid guid)
    {
        std::lock_guard<std::mutex> lock(g_legionBotsMutex);
        auto const found = g_legionBotSessions.find(guid);
        return found == g_legionBotSessions.end() ? nullptr : found->second;
    }

    void RemoveRegisteredBot(ObjectGuid guid, ObjectGuid requester)
    {
        WorldSessionPtr session;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            auto const registered = g_legionBotSessions.find(guid);
            if (registered == g_legionBotSessions.end())
                return;
            session = registered->second;
            g_legionBotSessions.erase(registered);
            auto const owner = g_legionBots.find(requester);
            if (owner != g_legionBots.end())
            {
                auto& team = owner->second;
                team.erase(std::remove(team.begin(), team.end(), guid), team.end());
                if (team.empty())
                    g_legionBots.erase(owner);
            }
        }
        DestroyBotPlayer(guid, session);
        UnregisterBotSession(guid);
    }

    void UpdateManualBotParties()
    {
        std::vector<std::pair<ObjectGuid, ObjectGuid>> manualBots;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            for (auto const& [ownerGuid, bots] : g_legionBots)
                for (ObjectGuid botGuid : bots)
                    if (!g_legionBotFillers.count(botGuid))
                        manualBots.emplace_back(ownerGuid, botGuid);
        }

        // Run after the group update, when removal/disband has detached its members.
        for (auto const& [ownerGuid, botGuid] : manualBots)
        {
            Player* owner = ObjectAccessor::FindPlayer(ownerGuid, false);
            WorldSessionPtr const session = FindBotSession(botGuid);
            Player* bot = session ? session->GetPlayer() : nullptr;
            if (owner && bot && !SharesManualBotParty(*owner, *bot))
                RemoveRegisteredBot(botGuid, ownerGuid);
        }
    }

    void CompleteBotTransfers()
    {
        std::vector<WorldSessionPtr> sessions;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            for (auto const& entry : g_legionBotSessions)
                sessions.push_back(entry.second);
        }

        for (WorldSessionPtr const& session : sessions)
        {
            Player* bot = session->GetPlayer();
            if (!bot || !bot->IsBeingTeleported() || (bot->IsBeingTeleportedFar() && bot->IsInWorld()))
                continue;

            RunOnBotMap(session->GetMap(), [bot, session]
            {
                WorldPackets::Character::LoadingScreenNotify loaded(WorldPacket(CMSG_LOADING_SCREEN_NOTIFY, 0));
                loaded.MapID = bot->IsBeingTeleportedFar() ? bot->GetTeleportDest().GetMapId() : bot->GetMapId();
                session->HandleLoadScreenOpcode(loaded);
                if (bot->IsBeingTeleportedFar())
                    session->HandleWorldPortAck();
                else
                {
                    WorldPackets::Movement::MoveTeleportAck ack(WorldPacket(CMSG_MOVE_TELEPORT_ACK, 0));
                    ack.MoverGUID = bot->GetGUID();
                    session->HandleMoveTeleportAck(ack);
                }
            });
        }
    }

    uint8 QueueRole(ChrSpecializationEntry const& spec)
    {
        switch (spec.Role)
        {
            case ROLES_TANK: return lfg::PLAYER_ROLE_TANK;
            case ROLES_HEALER: return lfg::PLAYER_ROLE_HEALER;
            default: return lfg::PLAYER_ROLE_DAMAGE;
        }
    }

    void UpdateLfgFillers(bool enabled)
    {
        for (auto it = g_lfgFillers.begin(); it != g_lfgFillers.end();)
        {
            ObjectGuid const guid = it->first;
            LfgFiller& filler = it->second;
            WorldSessionPtr session = FindBotSession(guid);
            Player* bot = session ? session->GetPlayer() : nullptr;
            // Like the MoP request lifecycle, retain the filler while the native party owns it.
            Group const* group = bot ? bot->GetGroup() : nullptr;
            bool keep = enabled && !filler.leaving && group && group->isLFGGroup() && group->IsMember(filler.requester) &&
                sLFGMgr->GetQueueId(group->GetGUID()) == filler.queueId;
            if (enabled && bot && !filler.leaving && !keep && !group)
            {
                // A far teleport removes the player from the map, but the connected object still exists.
                Player* owner = ObjectAccessor::GetObjectInOrOutOfWorld(filler.requester, static_cast<Player*>(nullptr));
                if (owner && !owner->IsPreDelete() && !owner->IsDelete() && owner->GetSession() && !owner->GetSession()->PlayerLogout())
                {
                    auto const ownerState = sLFGMgr->GetState(filler.requester, filler.queueId);
                    auto const botState = sLFGMgr->GetState(guid, filler.queueId);
                    keep = (ownerState == lfg::LFG_STATE_QUEUED || ownerState == lfg::LFG_STATE_PROPOSAL) &&
                        (botState == lfg::LFG_STATE_QUEUED || botState == lfg::LFG_STATE_PROPOSAL);
                    if (keep && ownerState == lfg::LFG_STATE_PROPOSAL && botState == lfg::LFG_STATE_PROPOSAL)
                        sLFGMgr->AutoAcceptProposal(guid);
                }
            }

            if (!keep && enabled && bot)
            {
                filler.leaving = true;
                if (bot->IsBeingTeleported())
                {
                    ++it;
                    continue;
                }

                if (group)
                {
                    RunOnBotMap(bot->FindMap(), [bot, guid]
                    {
                        if (Group* party = bot->GetGroup())
                            party->RemoveMember(guid);
                    });
                    ++it;
                    continue;
                }

                if (!filler.returnRequested && bot->IsInWorld() && bot->GetMap()->Instanceable())
                {
                    filler.returnRequested = true;
                    if (RunOnBotMap(bot->GetMap(), [bot]
                    {
                        WorldLocation const& entry = bot->GetBattlegroundEntryPoint();
                        MapEntry const* entryMap = sMapStore.LookupEntry(entry.GetMapId());
                        return entryMap && !entryMap->Instanceable() && bot->TeleportToBGEntryPoint();
                    }))
                    {
                        ++it;
                        continue;
                    }
                    TC_LOG_DEBUG("scripts.custom.legionbot", "LFG bot %u had no usable outside return point", guid.GetCounter());
                }
            }

            if (keep)
                ++it;
            else
            {
                RemoveRegisteredBot(guid, filler.requester);
                it = g_lfgFillers.erase(it);
            }
        }
    }

    void CompleteLfgBotLogins(uint32 account)
    {
        time_t const now = GameTime::GetGameTime();
        std::erase_if(g_lfgBotRetryAfter, [now](auto const& entry) { return entry.second <= now; });

        for (auto it = g_lfgBotLogins.begin(); it != g_lfgBotLogins.end();)
        {
            LfgBotLogin& login = it->second;
            if (login.query.m_future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            {
                ++it;
                continue;
            }

            ObjectGuid const guid = it->first;
            try
            {
                login.query.m_future.get();
            }
            catch (std::exception const& error)
            {
                TC_LOG_ERROR("scripts.custom.legionbot", "LFG bot %u login query failed: %s", guid.GetCounter(), error.what());
                g_lfgBotRetryAfter[guid] = now + 15;
                it = g_lfgBotLogins.erase(it);
                continue;
            }
            Player* owner = account && account == login.account ? ObjectAccessor::FindPlayer(login.requester) : nullptr;
            Group* party = owner ? owner->GetGroup() : nullptr;
            ObjectGuid const joiner = party ? party->GetGUID() : login.requester;
            auto const* data = owner && owner->CanContact() && !owner->GetSession()->PlayerLogout() &&
                (!party || party->IsLeader(login.requester)) && joiner == login.joiner &&
                sLFGMgr->GetState(login.requester, login.queueId) == lfg::LFG_STATE_QUEUED
                ? sLFGMgr->GetQueue(joiner, login.queueId).GetQueueData(joiner) : nullptr;

            auto const* dungeon = data && !data->dungeons.empty()
                ? sLFGMgr->GetLFGDungeon(*data->dungeons.begin(), owner->GetTeam()) : nullptr;
            lfg::LfgRolesMap roles = data ? data->roles : lfg::LfgRolesMap{};
            for (auto const& [fillerGuid, filler] : g_lfgFillers)
                if (!filler.leaving && filler.requester == login.requester && filler.queueId == login.queueId)
                    roles.emplace(fillerGuid, filler.role);
            uint32 attempts = 0;
            if (dungeon && data->joinTime == login.joinedAt &&
                sLFGMgr->GetSelectedDungeons(login.requester, login.queueId) == login.selection &&
                roles.size() < dungeon->dbc->GetMaxGroupSize() && roles.emplace(guid, login.role).second &&
                sLFGMgr->CheckGroupRoles(roles, lfg::LfgRoleData(dungeon), attempts))
            {
                uint8 const botRole = login.role == lfg::PLAYER_ROLE_TANK ? LB_ROLE_TANK :
                    (login.role == lfg::PLAYER_ROLE_HEALER ? LB_ROLE_HEALER : LB_ROLE_DPS);
                Player* bot = FinishLegionBotLogin(owner, login.name, nullptr, botRole, true, login.activity,
                    account, guid.GetCounter(), login.specialization, static_cast<LoginQueryHolder const&>(*login.query.m_holder),
                    dungeon->dbc->Substruct == LFG_QUEUE_LFR);
                if (bot)
                {
                    sLFGMgr->JoinLfgFiller(bot, login.role, login.selection, login.requester);
                    auto const state = sLFGMgr->GetState(guid, login.queueId);
                    if (state == lfg::LFG_STATE_QUEUED || state == lfg::LFG_STATE_PROPOSAL)
                    {
                        g_lfgFillers.emplace(guid, LfgFiller{ login.requester, login.queueId, login.role });
                        {
                            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
                            g_legionBotLfgMembers.insert(guid);
                        }
                        TC_LOG_INFO("scripts.custom.legionbot", "LFG bot %u joined queue %u %u ms after login reservation",
                            guid.GetCounter(), login.queueId, GetMSTimeDiffToNow(login.startedAt));
                    }
                    else
                    {
                        RemoveRegisteredBot(guid, login.requester);
                        g_lfgBotRetryAfter[guid] = now + 15;
                    }
                }
                else
                    g_lfgBotRetryAfter[guid] = now + 15;
            }
            it = g_lfgBotLogins.erase(it);
        }
    }

    bool FillLfgRequest(Player& owner, uint32 queueId, uint32 account, time_t delay)
    {
        ObjectGuid const ownerGuid = owner.GetGUID();
        Group* group = owner.GetGroup();
        ObjectGuid const joiner = group ? group->GetGUID() : ownerGuid;
        if (sLFGMgr->GetState(ownerGuid, queueId) != lfg::LFG_STATE_QUEUED)
            return false;

        auto const& selection = sLFGMgr->GetSelectedDungeons(ownerGuid, queueId);
        auto const* data = sLFGMgr->GetQueue(joiner, queueId).GetQueueData(joiner);
        if (!data || selection.empty() || data->dungeons.empty() || GameTime::GetGameTime() - data->joinTime < delay)
            return false;

        auto const* dungeon = sLFGMgr->GetLFGDungeon(*data->dungeons.begin(), owner.GetTeam());
        if (!dungeon || (dungeon->dbc->Substruct != LFG_QUEUE_DUNGEON && dungeon->dbc->Substruct != LFG_QUEUE_LFR))
            return false;

        bool const raidFinder = dungeon->dbc->Substruct == LFG_QUEUE_LFR;
        if (raidFinder && g_lfgBotLogins.size() >= MaxPendingRaidFinderBotLogins)
            return false;

        // A leader already inside may fill only their own unfinished run.
        // Unrelated instance, scenario and battleground queues stay excluded.
        if (owner.GetMap()->Instanceable() && (!group || !group->isLFGGroup() ||
            sLFGMgr->GetQueueId(joiner) != queueId || sLFGMgr->GetOldState(joiner, queueId) != lfg::LFG_STATE_DUNGEON ||
            data->dungeons.size() != 1 || sLFGMgr->GetDungeon(joiner) != dungeon->id ||
            (dungeon->dbc->Flags & LFG_FLAG_NON_BACKFILLABLE) || owner.GetMapId() != dungeon->map ||
            owner.GetMap()->GetDifficultyID() != Difficulty(dungeon->difficulty)))
            return false;

        lfg::LfgRolesMap roles = data->roles;
        for (auto const& [guid, filler] : g_lfgFillers)
            if (!filler.leaving && filler.requester == ownerGuid && filler.queueId == queueId)
                roles.emplace(guid, filler.role);
        for (auto const& [guid, login] : g_lfgBotLogins)
            if (login.joiner == joiner && login.queueId == queueId && login.joinedAt == data->joinTime && login.selection == selection)
                roles.emplace(guid, login.role);
        size_t const maxGroupSize = dungeon->dbc->GetMaxGroupSize();
        if (roles.size() >= maxGroupSize)
            return false;

        size_t const reservationLimit = raidFinder
            ? std::min(maxGroupSize - roles.size(), MaxPendingRaidFinderBotLogins - g_lfgBotLogins.size()) : 1;
        size_t reserved = 0;
        lfg::LfgRoleData const required(dungeon);
        QueryResult candidates = CharacterDatabase.PQuery(
            "SELECT c.guid, c.name, c.race, c.class, c.specialization FROM characters c "
            "WHERE c.account = %u AND c.online = 0 AND c.deleteDate IS NULL "
            "AND NOT EXISTS (SELECT 1 FROM group_member m WHERE m.memberGuid = c.guid) ORDER BY c.guid", account);
        if (!candidates)
            return false;

        do
        {
            Field* row = candidates->Fetch();
            ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(row[0].GetUInt64());
            auto const* spec = sChrSpecializationStore.LookupEntry(row[4].GetUInt32());
            if (!spec || spec->ClassID != row[3].GetUInt8() || Player::TeamForRace(row[2].GetUInt8()) != owner.GetTeam() ||
                roles.count(guid) || g_lfgBotLogins.count(guid) || g_lfgBotRetryAfter.count(guid) || LegionBot_IsBot(guid))
                continue;

            uint8 const role = QueueRole(*spec);
            lfg::LfgRolesMap trial = roles;
            trial.emplace(guid, role);
            uint32 attempts = 0;
            if (!sLFGMgr->CheckGroupRoles(trial, required, attempts))
                continue;

            auto holder = std::make_shared<LoginQueryHolder>(account, guid);
            if (!holder->Initialize())
                continue;
            g_lfgBotLogins.emplace(guid, LfgBotLogin{ ownerGuid, joiner, queueId, account, data->joinTime, selection,
                role, row[4].GetUInt32(), row[1].GetString(), LegionBotEquipment::ForDifficulty(Difficulty(dungeon->difficulty)),
                getMSTime(), CharacterDatabase.DelayQueryHolder(holder) });
            roles.emplace(guid, role);
            if (++reserved == reservationLimit)
                break;
        }
        while (candidates->NextRow());
        return reserved != 0;
    }

    bool MoveToPvpObjective(Player& bot, Battleground& bg, bool carrying)
    {
        bool const alliance = bot.GetBGTeamId() == TEAM_ALLIANCE;
        GameObject* objective = nullptr;
        switch (bg.GetTypeID(true))
        {
            case MS::Battlegrounds::BattlegroundTypeId::BattlegroundWarsongGulch:
                objective = bg.GetBGObject(alliance == carrying ? BG_WS_OBJECT_A_FLAG : BG_WS_OBJECT_H_FLAG);
                break;
            case MS::Battlegrounds::BattlegroundTypeId::BattlegroundTwinPeaks:
                objective = bg.GetBGObject(alliance == carrying ? BG_TP_OBJECT_A_FLAG : BG_TP_OBJECT_H_FLAG);
                break;
            case MS::Battlegrounds::BattlegroundTypeId::BattlegroundArathiBasin:
                objective = bg.GetBGObject(BG_AB_OBJECT_BANNER + bot.GetGUIDLow() % BG_AB_DYNAMIC_NODES_COUNT);
                break;
            default:
                objective = bot.FindNearestGameObjectOfType(GAMEOBJECT_TYPE_CAPTURE_POINT, 90.0f);
                break;
        }

        if (!carrying)
            if (GameObject* dropped = bot.FindNearestGameObjectOfType(GAMEOBJECT_TYPE_FLAGDROP, 40.0f))
                objective = dropped;
        if (!objective || !objective->IsInWorld() || !objective->isSpawned())
            return false;

        if (bot.IsWithinDistInMap(objective, 4.0f) && bot.IsWithinLOSInMap(objective))
        {
            if (!carrying && bot.CanUseBattlegroundObject())
                objective->Use(&bot);
        }
        else if (bot.GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
            bot.GetMotionMaster()->MovePoint(0, objective->GetPosition());
        return true;
    }

    bool DamageWouldBreakControl(Unit const& target)
    {
        return target.HasCrowdControlAura() || target.HasCrowdControlAuraType(SPELL_AURA_MOD_FEAR) ||
            target.HasCrowdControlAuraType(SPELL_AURA_MOD_FEAR_2) || target.HasCrowdControlAuraType(SPELL_AURA_TRANSFORM);
    }

    bool TryPvpAction(Player& bot, Player& target, LegionBotRotation::PvpAction action, bool control)
    {
        SpellInfo const* spell = GetBotCastSpell(bot, action.spell);
        if (!spell)
            return false;

        if (control)
        {
            DiminishingGroup const group = GetDiminishingReturnsGroupForSpell(spell, false);
            if ((group != DIMINISHING_NONE && target.GetDiminishing(group) >= DIMINISHING_LEVEL_IMMUNE) ||
                (action.self && bot.GetDistance(&target) > 8.0f))
                return false;
        }

        if (action.self)
            FaceForBotCast(bot, target);
        return BotCast(&bot, action.self ? &bot : &target, action.spell);
    }

    void RunPvpBot(Player& bot, Battleground& bg)
    {
        if (!bot.CanContact() || bot.GetMap() != bg.GetBgMap())
            return;
        if (bg.GetStatus() == STATUS_WAIT_JOIN)
        {
            PrepareCombatPet(&bot);
            return;
        }
        if (bg.GetStatus() != STATUS_IN_PROGRESS)
            return;

        if (!bot.IsAlive())
        {
            if (bg.IsArena())
                return;
            if (!bot.HasFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_GHOST))
            {
                WorldPackets::Misc::RepopRequest release(WorldPacket(CMSG_REPOP_REQUEST, 0));
                bot.GetSession()->HandleRepopRequest(release);
                return;
            }
            if (!bot.HasAura(SPELL_WAITING_FOR_RESURRECT))
            {
                uint32 const entry = bot.GetBGTeamId() == TEAM_ALLIANCE ?
                    BG_CREATURE_ENTRY_A_SPIRITGUIDE : BG_CREATURE_ENTRY_H_SPIRITGUIDE;
                if (Creature* healer = bot.FindNearestCreature(entry, 25.0f))
                    bg.AddPlayerToResurrectQueue(healer->GetGUID(), bot.GetGUID());
            }
            return;
        }

        auto const profile = LegionBotRotation::PvpProfiles().find(bot.GetSpecializationId());
        if (profile == LegionBotRotation::PvpProfiles().end())
            return;
        auto const& rotation = profile->second;
        bool const carriesFlag = bot.HasAura(SPELL_BG_ALLIANCE_FLAG) || bot.HasAura(SPELL_BG_HORDE_FLAG);
        if (Unit* victim = bot.getVictim(); victim && DamageWouldBreakControl(*victim))
            bot.AttackStop();
        if ((bot.GetHealthPct() < 70.0f || carriesFlag) &&
            (bot.HasUnitState(UNIT_STATE_CONTROLLED) || bot.HasAuraType(SPELL_AURA_MOD_SILENCE) ||
                (carriesFlag && bot.HasUnitState(UNIT_STATE_ROOT))) &&
            BotCast(&bot, &bot, LegionBotRotation::GladiatorsMedallion))
            return;
        if (bot.isInCombat() && bot.GetHealthPct() < 45.0f && BotCast(&bot, &bot, rotation.defensive))
            return;

        PrepareCombatPet(&bot);
        if (Pet* pet = bot.GetPet())
            if (Unit* victim = pet->getVictim(); victim && DamageWouldBreakControl(*victim))
                pet->AttackStop();
        if (!bg.IsArena() && carriesFlag && MoveToPvpObjective(bot, bg, true))
            return;

        Player* enemy = nullptr;
        Player* ally = nullptr;
        Player* controlledAlly = nullptr;
        Player* peel = nullptr;
        float enemyScore = std::numeric_limits<float>::max();
        float peelDistance = std::numeric_limits<float>::max();
        for (auto const& entry : bg.GetPlayers())
        {
            Player* target = ObjectAccessor::FindPlayer(entry.first);
            if (!target || target->GetMap() != bot.GetMap() || !target->IsAlive())
                continue;

            float const distance = bot.GetDistance(target);
            if (target->GetBGTeam() == bot.GetBGTeam())
            {
                if (distance < 38.0f && bot.IsWithinLOSInMap(target))
                {
                    if (target->GetHealthPct() < 85.0f && (!ally || target->GetHealthPct() < ally->GetHealthPct()))
                        ally = target;
                    if (target != &bot && (target->HasUnitState(UNIT_STATE_CONTROLLED | UNIT_STATE_ROOT) ||
                        target->HasAuraType(SPELL_AURA_MOD_SILENCE)) &&
                        (!controlledAlly || target->GetHealthPct() < controlledAlly->GetHealthPct()))
                        controlledAlly = target;
                }
                continue;
            }

            if (distance > 85.0f || !bot.canSeeOrDetect(target) || !bot.IsWithinLOSInMap(target) ||
                !bot.IsValidAttackTarget(target) || DamageWouldBreakControl(*target))
                continue;

            Unit* victim = target->getVictim();
            Player* endangered = victim ? victim->ToPlayer() : nullptr;
            bool const threatensAlly = endangered && endangered->GetBGTeam() == bot.GetBGTeam() &&
                endangered->GetHealthPct() < 55.0f;
            Spell* cast = target->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            bool const castingSupport = cast && cast->getState() != SPELL_STATE_FINISHED &&
                cast->GetSpellInfo()->IsPositive();
            if ((threatensAlly || castingSupport) && distance < peelDistance)
            {
                peelDistance = distance;
                peel = target;
            }

            bool const enemyFlag = target->HasAura(SPELL_BG_ALLIANCE_FLAG) || target->HasAura(SPELL_BG_HORDE_FLAG);
            float const score = LegionBotRotation::PvpTargetScore(distance, target->GetHealthPct(), enemyFlag, threatensAlly);
            if (score < enemyScore)
            {
                enemyScore = score;
                enemy = target;
            }
        }

        bool const healer = bot.GetSpecializationRole() == ROLES_HEALER;
        if (healer && controlledAlly && TryDispel(controlledAlly, {}, &bot))
            return;
        if (healer && ally)
        {
            bot.AttackStop();
            if (ally != &bot && ally->GetHealthPct() < 45.0f && BotCast(&bot, ally, rotation.rescue))
                return;
            if (!bot.IsNonMeleeSpellCast(false))
                CastHealAbility(&bot, ally, &bot, {});
            return;
        }

        if (peel && (TryInterrupt(&bot, peel) || TryPvpAction(bot, *peel, rotation.control, true)))
            return;

        if (enemy)
        {
            float const range = LegionBotRotation::PreferredRange(bot.GetSpecializationId());
            if (bot.getVictim() != enemy)
            {
                bot.Attack(enemy, range == 0.0f);
                bot.GetMotionMaster()->MoveChase(enemy, range);
                bot.SetSelection(enemy->GetGUID());
            }
            if (bot.GetMotionMaster()->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE)
                bot.GetMotionMaster()->MoveChase(enemy, range);
            if (enemy != peel && TryInterrupt(&bot, enemy))
                return;
            if (enemy->GetHealthPct() < 75.0f && bot.GetDistance(enemy) < range + 12.0f &&
                TryPvpAction(bot, *enemy, rotation.pressure, false))
                return;
            CastClassAbilities(&bot, enemy);
            return;
        }

        bot.AttackStop();
        if (!bg.IsArena() && MoveToPvpObjective(bot, bg, false))
            return;
        TeamId const opponent = bot.GetBGTeamId() == TEAM_ALLIANCE ? TEAM_HORDE : TEAM_ALLIANCE;
        if (Position const* start = bg.GetTeamStartPosition(opponent))
            if (bot.GetDistance(*start) > 4.0f && bot.GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                bot.GetMotionMaster()->MovePoint(0, *start);
    }

    void UpdatePvpFillers(bool enabled)
    {
        for (auto it = g_pvpFillers.begin(); it != g_pvpFillers.end();)
        {
            ObjectGuid const guid = it->first;
            PvpFiller& filler = it->second;
            BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(filler.queueType);
            WorldSessionPtr session = FindBotSession(guid);
            Player* bot = session ? session->GetPlayer() : nullptr;
            Player* owner = ObjectAccessor::FindPlayer(filler.requester, false);
            bool keep = enabled && bot && owner && !owner->IsDelete() && !owner->GetSession()->PlayerLogout();
            GroupQueueInfo botQueue = {};
            bool const queued = bot && queue.GetPlayerGroupInfoData(guid, &botQueue);
            if (keep && filler.instance)
            {
                Battleground* bg = bot->GetBattleground();
                keep = bg && bg->GetStatus() != STATUS_WAIT_LEAVE &&
                    owner->GetBattlegroundId() == filler.instance && bot->GetBattlegroundId() == filler.instance;
                if (keep)
                {
                    if (Map* map = bot->FindMap())
                        map->m_Functions.AddDelayedEvent(0, [guid, map, instance = filler.instance]
                        {
                            Player* player = ObjectAccessor::FindPlayer(guid);
                            if (!player || player->GetMap() != map || player->GetBattlegroundId() != instance)
                                return;
                            if (Battleground* active = player->GetBattleground())
                                RunPvpBot(*player, *active);
                        });
                }
            }
            else if (keep)
            {
                GroupQueueInfo ownerQueue = {};
                keep = queued && (queue.GetPlayerGroupInfoData(filler.requester, &ownerQueue) ||
                    (botQueue.IsInvitedToBGInstanceGUID && owner->GetBattlegroundId() == botQueue.IsInvitedToBGInstanceGUID));
                if (keep && botQueue.IsInvitedToBGInstanceGUID && owner->GetBattlegroundId() == botQueue.IsInvitedToBGInstanceGUID)
                {
                    RunOnBotMap(bot->FindMap(), [bot, session, queueType = filler.queueType]
                    {
                        WorldPackets::Battleground::Port port(WorldPacket(CMSG_BATTLEFIELD_PORT, 0));
                        port.Ticket.Id = bot->GetBattlegroundQueueIndex(queueType);
                        port.AcceptedInvite = true;
                        session->HandleBattleFieldPort(port);
                    });
                    filler.instance = bot->GetBattlegroundId();
                }
            }

            if (keep)
                ++it;
            else
            {
                if (queued)
                    queue.RemovePlayer(guid, true);
                if (bot)
                    bot->RemoveBattlegroundQueueId(filler.queueType);
                RemoveRegisteredBot(guid, filler.requester);
                it = g_pvpFillers.erase(it);
            }
        }
    }

    bool FillPvpRequest(Player& owner, uint8 queueType, uint32 account, uint32 waitMs)
    {
        using namespace MS::Battlegrounds;
        if (queueType == BattlegroundQueueTypeId::None || queueType >= BattlegroundQueueTypeId::Max)
            return false;

        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
        GroupQueueInfo request = {};
        if (!queue.GetPlayerGroupInfoData(owner.GetGUID(), &request) || request.IsRated || request.IsInvitedToBGInstanceGUID ||
            GetMSTimeDiffToNow(request.JoinTime) < waitMs)
            return false;

        Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(request.BgTypeId);
        if (!bg || bg->IsBrawl() || bg->IsRBG() || (request.JoinType != 0 &&
            (request.BgTypeId != BattlegroundTypeId::ArenaAll || request.JoinType != JoinType::Arena2v2)))
            return false;
        if (request.JoinType == 0 && bg->IsArena())
            return false;

        PVPDifficultyEntry const* bracket = sDB2Manager.GetBattlegroundBracketByLevel(bg->GetMapId(), owner.getLevel());
        if (!bracket)
            return false;

        std::map<uint32, uint32> counts = { { ALLIANCE, 0 }, { HORDE, 0 } };
        for (auto const& real : sWorld->GetAllSessions())
        {
            Player* player = real.second ? real.second->GetPlayer() : nullptr;
            GroupQueueInfo entry = {};
            if (player && player->CanContact() && queue.GetPlayerGroupInfoData(player->GetGUID(), &entry) &&
                !entry.IsRated && !entry.IsInvitedToBGInstanceGUID && entry.BgTypeId == request.BgTypeId &&
                sDB2Manager.GetBattlegroundBracketByLevel(bg->GetMapId(), player->getLevel()) == bracket)
                ++counts[entry.Team];
        }

        for (auto const& [guid, filler] : g_pvpFillers)
        {
            GroupQueueInfo entry = {};
            if (!filler.instance && filler.queueType == queueType && queue.GetPlayerGroupInfoData(guid, &entry) &&
                entry.BgTypeId == request.BgTypeId && !entry.IsInvitedToBGInstanceGUID)
                if (Player* bot = ObjectAccessor::FindPlayer(guid))
                    if (sDB2Manager.GetBattlegroundBracketByLevel(bg->GetMapId(), bot->getLevel()) == bracket)
                        ++counts[entry.Team];
        }

        uint32 const minimum = request.JoinType ? request.JoinType : bg->GetMinPlayersPerTeam();
        uint32 const team = counts[ALLIANCE] < counts[HORDE] ? ALLIANCE : HORDE;
        if (counts[team] >= minimum)
            return false;

        QueryResult candidates = CharacterDatabase.PQuery(
            "SELECT guid, name, race, class, specialization FROM characters "
            "WHERE account = %u AND online = 0 AND deleteDate IS NULL ORDER BY guid", account);
        if (!candidates)
            return false;
        do
        {
            Field* row = candidates->Fetch();
            ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(row[0].GetUInt64());
            auto const* spec = sChrSpecializationStore.LookupEntry(row[4].GetUInt32());
            if (!spec || spec->ClassID != row[3].GetUInt8() || Player::TeamForRace(row[2].GetUInt8()) != team ||
                LegionBot_IsBot(guid) || (request.JoinType && spec->Role != ROLES_DPS))
                continue;

            uint8 const role = spec->Role == ROLES_HEALER ? LB_ROLE_HEALER : LB_ROLE_DPS;
            Player* bot = LoadLegionBot(&owner, row[1].GetString(), nullptr, role, true, LegionBotEquipment::Activity::PvP);
            if (!bot)
                continue;

            WorldSession* session = bot->GetSession();
            if (request.JoinType)
            {
                WorldPackets::Battleground::JoinSkirmish join(WorldPacket(CMSG_BATTLEMASTER_JOIN_SKIRMISH, 0));
                join.Bracket = JoinType::Skirmish2v2;
                join.RolesMask = QueueRole(*spec);
                session->HandleJoinSkirmish(join);
            }
            else
            {
                WorldPackets::Battleground::Join join(WorldPacket(CMSG_BATTLEMASTER_JOIN, 0));
                join.QueueID = QueueOffsets::Battleground + request.BgTypeId;
                join.RolesMask = QueueRole(*spec);
                session->HandleBattlemasterJoin(join);
            }

            if (queue.AttachFillerRequester(guid, owner.GetGUID()))
            {
                g_pvpFillers.emplace(guid, PvpFiller{ owner.GetGUID(), queueType });
                return true;
            }

            GroupQueueInfo failed = {};
            if (queue.GetPlayerGroupInfoData(guid, &failed))
                queue.RemovePlayer(guid, true);
            bot->RemoveBattlegroundQueueId(queueType);
            RemoveRegisteredBot(guid, owner.GetGUID());
        }
        while (candidates->NextRow());
        return false;
    }
}

class LegionBotWorldScript : public WorldScript
{
public:
    LegionBotWorldScript() : WorldScript("LegionBotWorldScript") {}

    void OnUpdate(uint32 diff) override
    {
        CompleteBotTransfers();
        if (diff < _remaining)
        {
            _remaining -= diff;
            return;
        }
        _remaining = 1000;

        UpdateManualBotParties();
        int32 const account = sConfigMgr->GetIntDefault("LegionBot.AccountId", 0);
        bool const enabled = account > 0 && sConfigMgr->GetBoolDefault("LegionBot.Lfg.Enabled", false);
        bool const pvp = account > 0 && sConfigMgr->GetBoolDefault("LegionBot.Pvp.Enabled", false);
        UpdateLfgFillers(enabled);
        CompleteLfgBotLogins(enabled ? uint32(account) : 0);
        UpdatePvpFillers(pvp);
        if ((!enabled && !pvp) || sWorld->FindSession(uint32(account)))
            return;

        time_t const delay = std::max(0, sConfigMgr->GetIntDefault("LegionBot.Lfg.DelaySeconds", 15));
        uint32 const pvpWait = 1000 * std::clamp(sConfigMgr->GetIntDefault("LegionBot.Pvp.DelaySeconds", 20), 0, 3600);
        for (auto const& entry : sWorld->GetAllSessions())
        {
            WorldSessionPtr const& session = entry.second;
            Player* owner = session ? session->GetPlayer() : nullptr;
            if (!owner || !owner->CanContact() || owner->IsBeingTeleported() ||
                (owner->GetGroup() && !owner->GetGroup()->IsLeader(owner->GetGUID())))
                continue;
            if (pvp && !owner->GetMap()->Instanceable() && owner->InBattlegroundQueue())
                for (uint32 slot = 0; slot < PLAYER_MAX_BATTLEGROUND_QUEUES; ++slot)
                    if (FillPvpRequest(*owner, owner->GetBattlegroundQueueTypeId(slot), uint32(account), pvpWait))
                        return;
            if (!enabled)
                continue;
            lfg::LfgDungeonSet queues = sLFGMgr->GetPlayerQueueIds(owner->GetGUID());
            if (owner->GetGroup())
                queues.insert(sLFGMgr->GetQueueId(owner->GetGroup()->GetGUID()));
            for (uint32 queueId : queues)
                if (FillLfgRequest(*owner, queueId, uint32(account), delay))
                    return;
        }
    }

    void OnShutdown() override
    {
        g_lfgBotLogins.clear();
        g_lfgBotRetryAfter.clear();
        UpdateLfgFillers(false);
        UpdatePvpFillers(false);
        std::vector<ObjectGuid> owners;
        {
            std::lock_guard<std::mutex> lock(g_legionBotsMutex);
            for (auto const& entry : g_legionBots)
                owners.push_back(entry.first);
        }
        for (ObjectGuid guid : owners)
            DismissBotsOfOwner(guid);
    }

private:
    uint32 _remaining = 1000;
};

class LegionBotPlayerScript : public PlayerScript
{
public:
    LegionBotPlayerScript() : PlayerScript("LegionBotPlayerScript") {}

    void OnUpdate(Player* player, uint32 diff) override
    {
        LegionBot_OnPlayerUpdate(player, diff);
    }

    void OnLogout(Player* player) override
    {
        LegionBot_OnPlayerLogout(player);
    }

    void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        if (spell && spell->GetSpellInfo())
            TraceActorAction(player, "spell_begin", spell->GetSpellInfo()->Id,
                spell->m_targets.GetUnitTarget());
    }
};

void AddSC_LegionBotAI()
{
    new LegionBotPlayerScript();
    new LegionBotWorldScript();
}
