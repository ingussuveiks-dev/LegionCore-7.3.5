#ifndef TRINITY_EMBAARI_YREL_H
#define TRINITY_EMBAARI_YREL_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace EmbaariYrel
{
constexpr uint32 QuestId = 33075, SummonSpell = 153381, Properties = 3538, Companion = 76054;
constexpr uint32 Lunarfall = 1158, Draenor = 1116, ShadowmoonValley = 6719;
constexpr uint32 Embaari = 6923, GloomshadeGrove = 6855, GloomshadeGrotto = 6870, GloomshadeCove = 7246;
constexpr uint32 Samaara = 75005;

inline bool InGloomshade(Player const& player)
{
    uint32 const area = player.GetAreaId();
    return area == GloomshadeGrove || area == GloomshadeGrotto || area == GloomshadeCove;
}

inline bool IsOnRoute(Player const& player)
{
    if (!player.IsInWorld() || !player.IsAlive() || player.IsFlying() || player.GetVehicle())
        return false;
    if (player.GetMapId() == Lunarfall)
        return player.GetMap()->IsGarrison() && player.GetInstanceId() == player.GetGUID().GetCounter();
    return player.GetMapId() == Draenor && player.GetZoneId() == ShadowmoonValley;
}

inline bool NeedsCompanion(Player const& player)
{
    return player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && IsOnRoute(player) && !InGloomshade(player);
}

inline bool IsCompanion(TempSummon const& summon, Player const& player)
{
    return summon.GetEntry() == Companion && summon.GetSummonerGUID() == player.GetGUID() &&
        summon.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSpell &&
        summon.HasQuestObjectScope() && !summon.IsQuestObjectExpired() && !summon.IsDespawn() && summon.IsAlive();
}

inline Creature* FindCompanion(Player& player)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Companion))
        if (Creature* actor = player.GetMap()->GetCreature(guid))
            if (TempSummon const* summon = actor->ToTempSummon(); summon && IsCompanion(*summon, player))
                return actor;
    return nullptr;
}
}

#endif
