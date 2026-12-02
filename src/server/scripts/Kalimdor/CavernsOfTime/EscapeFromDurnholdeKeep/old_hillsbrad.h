/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DEF_OLD_HILLSBRAD_H
#define DEF_OLD_HILLSBRAD_H

#include "Player.h"

#define DataHeader "OH"

#define TYPE_BARREL_DIVERSION 1
#define TYPE_THRALL_EVENT     2
#define TYPE_THRALL_PART1     3
#define TYPE_THRALL_PART2     4
#define TYPE_THRALL_PART3     5
#define TYPE_THRALL_PART4     6
#define DATA_THRALL           7
#define DATA_TARETHA          8
#define DATA_EPOCH            9
#define DATA_BURNED_LODGES    10
#define DATA_SKARLOC          11
#define WORLD_STATE_OH        2436

namespace OldHillsbrad
{
    constexpr uint32 MapId = 560;
    constexpr uint32 IncendiaryBombs = 25853;
    constexpr uint32 DiversionQuest = 29598;
    constexpr uint32 LegacyDiversionQuest = 10283;
    constexpr uint32 EscapeQuest = 29599;
    constexpr uint32 LegacyEscapeQuest = 10284;
    constexpr uint32 LodgeCount = 5;
    constexpr int32 EpochDefeated = 1;

    inline bool CanCarryIncendiaryBombs(Player const& player)
    {
        return player.GetQuestStatus(DiversionQuest) == QUEST_STATUS_INCOMPLETE ||
            player.GetQuestStatus(LegacyDiversionQuest) == QUEST_STATUS_INCOMPLETE ||
            player.GetQuestStatus(EscapeQuest) == QUEST_STATUS_INCOMPLETE ||
            player.GetQuestStatus(LegacyEscapeQuest) == QUEST_STATUS_INCOMPLETE ||
            player.GetQuestRewardStatus(DiversionQuest) || player.GetQuestRewardStatus(LegacyDiversionQuest);
    }
}
#endif

