#ifndef ASHBRINGER_OPENING_H
#define ASHBRINGER_OPENING_H

#include "Creature.h"
#include "InstanceScript.h"
#include "Player.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "TemporarySummon.h"

namespace AshbringerOpening
{
    constexpr uint32 ScenarioId = 775;
    constexpr uint32 QuestId = 38376;
    constexpr uint32 Horn = 190359;
    constexpr uint32 HornAura = 190360;
    constexpr uint32 HornEvent = 46018;
    constexpr uint32 MaxwellSpawn = 366287;
    constexpr uint32 BattleImmunities = UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;

    inline Scenario* GetScenario(WorldObject const& object)
    {
        Scenario* scenario = sScenarioMgr->GetScenario(object.GetInstanceId());
        return scenario && scenario->GetScenarioId() == ScenarioId ? scenario : nullptr;
    }

    inline bool CanUseHorn(Player const& player, Creature const* maxwell)
    {
        return player.IsInWorld() && player.IsAlive() && player.getClass() == CLASS_PALADIN &&
            player.GetMapId() == 1500 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            maxwell && maxwell->GetDBTableGUIDLow() == MaxwellSpawn && maxwell->IsAlive() &&
            player.IsWithinDistInMap(maxwell, 45.0f) && player.IsWithinLOSInMap(maxwell);
    }

    inline bool IsOpeningDemon(Creature const& creature)
    {
        TempSummon const* summon = creature.ToTempSummon();
        if (!summon || summon->GetSummonerGUID().GetEntry() != NPC_JAILER_ZERUS)
            return false;

        switch (creature.GetEntry())
        {
            case NPC_MOARG_BRUTALIZER:
            case NPC_WRATHGUARD_CLEAVER_1:
            case NPC_WRATHGUARD_CLEAVER_2:
            case NPC_RAVENOUS_FELSTALKER_1:
            case NPC_RAVENOUS_FELSTALKER_2:
            case NPC_BURNING_CRUSHER:
                return true;
            default:
                return false;
        }
    }
}

#endif
