#ifndef DraenorInnGuests_h_
#define DraenorInnGuests_h_

#include "Define.h"
#include <array>

class GameObject;
class Player;

namespace DraenorInn
{
struct Guest
{
    uint32 Entry;
    uint32 IntroQuest;
    uint32 DailyQuest;
    uint32 Dungeon;
    uint32 Boss;
    uint32 LootObject;
    uint32 LootItem;
};

inline constexpr uint32 Maximillian = 88001;
inline constexpr uint64 ClawSpawn = 25990370;

inline constexpr std::array<Guest, 3> Guests{{
    {88003, 37164, 37239, 1176, 76407, 237471, 118626}, // Cowled Ranger
    {88006, 37167, 37242, 1208, 80005, 237474, 118643}, // Lonika Stillblade
    {Maximillian, 37162, 37237, 1358, 77120, 237469, 118624}
}};

inline Guest const* ForQuest(uint32 quest)
{
    for (Guest const& guest : Guests)
        if (guest.IntroQuest == quest || guest.DailyQuest == quest)
            return &guest;
    return nullptr;
}

inline bool IsGuest(uint32 entry)
{
    for (Guest const& guest : Guests)
        if (guest.Entry == entry)
            return true;
    return false;
}

Guest const* ForChest(GameObject const& chest);
bool CanLoot(Player const& player, Guest const& guest);
}

#endif
