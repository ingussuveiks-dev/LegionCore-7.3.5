#ifndef LEGION_TANAAN_ASSAULT_BASE_H
#define LEGION_TANAAN_ASSAULT_BASE_H

#include "Position.h"

class Creature;
class GameObject;
class Player;
class WorldObject;

namespace TanaanAssaultBase
{
constexpr uint32 MapId = 1464;
constexpr uint32 BannerCredit = 90374;
constexpr uint32 EscortProperties = 3054;
constexpr uint32 SceneRequested = 1;

struct Route
{
    uint32 Quest, Starter, StarterSpawn, Escort, EscortSpell, EscortCredit;
    uint32 Banner, SceneSpell, Scene, ScenePackage, FlagSpell;
    Position Start, EscortEnd, Flag;
};

inline Route const Alliance{38445, 91923, 11317739, 91929, 182368, 91932, 241036, 187381, 1022, 1405, 188391,
    {4035.35f, -1570.16f, 65.5443f, 4.63504f}, {3861.19f, -1321.84f, 90.8049f}, {3859.46f, -1312.36f, 91.3614f, 6.12569f}};
inline Route const Horde{37935, 90238, 11317733, 90466, 180051, 90375, 240006, 179989, 1021, 1406, 182310,
    {4152.42f, -1576.77f, 54.3554f, 3.35435f}, {4283.33f, -1486.76f, 80.3212f}, {4289.41f, -1487.19f, 80.0244f, 2.29899f}};

inline bool IsScene(uint32 scene)
{
    return scene == Alliance.Scene || scene == Horde.Scene;
}

inline Route const* ForEscortSpell(uint32 spell)
{
    if (spell == Alliance.EscortSpell)
        return &Alliance;
    return spell == Horde.EscortSpell ? &Horde : nullptr;
}

inline Route const* ForBanner(uint32 entry)
{
    if (entry == Alliance.Banner)
        return &Alliance;
    return entry == Horde.Banner ? &Horde : nullptr;
}

Route const& For(Player const& player);
bool CanSummonEscort(Player* player, Route const& route);
bool CanPublishBanner(WorldObject& source, Route const& route, Position const& position);
}

#endif
