#ifndef LEGIONCORE_HONORING_SUCCESS_H
#define LEGIONCORE_HONORING_SUCCESS_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace HonoringSuccess
{
constexpr uint32 MapId = 1220, AreaId = 8012, QuestId = 40950;
constexpr uint32 Vanessa = 102534, Ready = 210531, Toast = 210519, ToastEvent = 50640;
constexpr uint32 Raised = 106265, Celebrated = 106257;
constexpr uint32 Jorach = 101513, ReadyCredit = 106260, ReadyCreditSpell = 210520;

inline bool IsInChamber(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && !player->IsBeingTeleported() &&
        player->getClass() == CLASS_ROGUE && player->GetMapId() == MapId && player->GetAreaId() == AreaId &&
        player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(QuestId, Vanessa);
}

inline TempSummon* FindEncounter(Player& player)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Vanessa))
    {
        Creature* actor = player.GetMap()->GetCreature(guid);
        TempSummon* summon = actor ? actor->ToTempSummon() : nullptr;
        if (summon && summon->IsAlive() && !summon->IsDespawn() && summon->GetSummonerGUID() == player.GetGUID() &&
            summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Toast && summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired())
            return summon;
    }
    return nullptr;
}

inline bool CanToast(Player* player)
{
    return IsInChamber(player) && player->HasAura(Ready) && !FindEncounter(*player);
}

inline bool CanRecover(Player const& player)
{
    return player.GetQuestObjectiveData(QuestId, Raised) && player.GetQuestObjectiveData(QuestId, Celebrated);
}
}

#endif
