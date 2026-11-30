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

/* ScriptData
SDName: Stonetalon_Mountains
SD%Complete: 0
SDComment: Quest support:
SDCategory: Stonetalon Mountains
EndScriptData */

/* ContentData
EndContentData */

#include "CreatureAI.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 RumbleInTheLumberMill = 25669;
constexpr uint32 HuntressIlliona = 41071;
constexpr uint32 HuntressIllionaSpawn = 142949;
constexpr uint32 WarlordRoktrog = 41063;
constexpr uint32 IllionaCageKey = 55213;
constexpr uint8 RoktrogSummonGroup = 0;

void StartRoktrogEncounter(Player* player, Creature* illiona)
{
    if (!player || !player->IsAlive() || !player->CanContact() || !illiona->IsAlive() ||
        illiona->GetEntry() != HuntressIlliona || illiona->GetDBTableGUIDLow() != HuntressIllionaSpawn ||
        illiona->GetMapId() != 1 || illiona->GetZoneId() != 406 || !player->IsInMap(illiona) || !player->InSamePhase(illiona) ||
        !illiona->IsWithinDistInMap(player, INTERACTION_DISTANCE) || player->GetQuestStatus(RumbleInTheLumberMill) != QUEST_STATUS_INCOMPLETE ||
        player->HasItemCount(IllionaCageKey, 1, true))
        return;

    std::list<Creature*> nearby;
    illiona->GetCreatureListWithEntryInGrid(nearby, WarlordRoktrog, 100.0f);
    for (Creature* actor : nearby)
        if (auto scope = actor->GetQuestObjectScope().lock(); scope && scope->Owner == player->GetGUID() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn() && (actor->IsAlive() || actor->getDeathState() == CORPSE))
        {
            if (actor->IsAlive() && !actor->isInCombat() && actor->AI())
                actor->AI()->AttackStart(player);
            return;
        }

    auto const* group = sObjectMgr->GetSummonGroup(HuntressIlliona, SUMMONER_TYPE_CREATURE, RoktrogSummonGroup);
    if (!group || group->size() != 1 || group->front().entry != WarlordRoktrog ||
        group->front().sumType != TEMPSUMMON_TIMED_OR_DEAD_DESPAWN || !group->front().time)
    {
        TC_LOG_ERROR("scripts", "Windshear: missing or invalid Roktrog summon group for Huntress Illiona");
        return;
    }
    auto const& data = group->front();
    Map* map = illiona->GetMap();
    auto boss = std::make_unique<TempSummon>(nullptr, illiona, false);
    if (!boss->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, illiona->GetPhaseMask(), WarlordRoktrog,
        0, 0, data.pos.GetPositionX(), data.pos.GetPositionY(), data.pos.GetPositionZ(), data.pos.GetOrientation()))
    {
        TC_LOG_ERROR("scripts", "Windshear: failed to create Warlord Roktrog at Illiona's encounter position");
        return;
    }
    boss->SetHomePosition(data.pos);
    boss->SetPhaseId(illiona->GetPhases(), false);
    player->BindQuestObject(RumbleInTheLumberMill, boss.get());
    boss->InitStats(data.time);
    boss->SetTempSummonType(data.sumType);
    if (!map->AddToMap(static_cast<Creature*>(boss.get())))
    {
        TC_LOG_ERROR("scripts", "Windshear: failed to publish Warlord Roktrog at Illiona's encounter position");
        return;
    }
    auto* published = boss.release();
    published->InitSummon();
    if (published->AI())
        published->AI()->AttackStart(player);
}

class npc_windshear_huntress_illiona : public CreatureScript
{
public:
    npc_windshear_huntress_illiona() : CreatureScript("npc_windshear_huntress_illiona") { }

    CreatureAI* GetAI(Creature* creature) const override { return new SmartAI(creature); }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == RumbleInTheLumberMill)
            StartRoktrogEncounter(player, creature);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        StartRoktrogEncounter(player, creature);
        return false;
    }
};
}

void AddSC_stonetalon_mountains()
{
    new npc_windshear_huntress_illiona();
}
