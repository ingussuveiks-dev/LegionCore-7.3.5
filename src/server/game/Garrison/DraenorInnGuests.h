#ifndef DraenorInnGuests_h_
#define DraenorInnGuests_h_

#include "Define.h"
#include <array>

class GameObject;
class Player;

namespace DraenorInn
{
enum LootMode : uint8
{
    NormalLoot = 1,
    HeroicLoot = 2,
    MythicLoot = 4
};

struct Guest
{
    uint32 Entry;
    uint32 IntroQuest;
    uint32 DailyQuest;
    uint32 Dungeon;
    uint32 Boss;
    uint32 LootObject;
    uint32 LootItem;
    std::array<uint64, 2> LootSpawns;
    uint8 LootModes = HeroicLoot | MythicLoot;
    float InnX = 0.0f;
    float InnY = 0.0f;
};

inline constexpr uint32 Maximillian = 88001;
inline constexpr uint32 Leonid = 87997;
inline constexpr uint32 Lilian = 87996;
inline constexpr uint32 Johnny = 88022;
inline constexpr uint32 Lunk = 88013;
inline constexpr uint32 Budd = 88017;
inline constexpr uint32 Taoshi = 88023;
inline constexpr uint32 Oralius = 88024;
inline constexpr uint32 Impsy = 88027;
inline constexpr uint32 Mylune = 88025;
inline constexpr uint32 Keeshan = 88026;
inline constexpr uint32 Cro = 87991;
inline constexpr uint32 Millhouse = 88009;

inline constexpr std::array<Guest, 25> Guests{{
    {88003, 37164, 37239, 1176, 76407, 237471, 118626, {105382, 0}}, // Cowled Ranger
    {88006, 37167, 37242, 1208, 80005, 237474, 118643, {25700079, 25700080}}, // Lonika Stillblade
    {Maximillian, 37162, 37237, 1358, 77120, 237469, 118624, {25990370, 0}},
    {Leonid, 37154, 37233, 1182, 77734, 237465, 118620, {25990372, 0}},
    {Lilian, 37156, 37232, 1182, 77734, 237464, 118619, {25680018, 0}},
    {Johnny, 0, 37146, 1182, 77734, 237479, 118648, {25800023, 0}, NormalLoot},
    {Lunk, 0, 37142, 1175, 74790, 237477, 118646, {105411, 0}, NormalLoot | HeroicLoot},
    {Budd, 0, 37145, 1195, 83612, 237478, 118647, {105196, 0}, NormalLoot},
    {Taoshi, 0, 37147, 1209, 76266, 237480, 118649, {105691, 0}, NormalLoot},
    {Oralius, 37148, 37244, 1358, 77120, 237481, 118650, {105290, 0}, NormalLoot | HeroicLoot},
    {Impsy, 37149, 37245, 1176, 76407, 237482, 118651, {105379, 0}, NormalLoot | HeroicLoot},
    {Mylune, 37150, 37227, 1279, 83846, 237483, 118652, {106388, 0}, NormalLoot | HeroicLoot | MythicLoot},
    {Keeshan, 37151, 37209, 1208, 80005, 237484, 118653, {25700083, 25700084}, NormalLoot | HeroicLoot | MythicLoot},
    {87992, 37153, 37229, 1175, 74790, 237461, 118616, {105412, 0}, HeroicLoot | MythicLoot, 2.0f, 4.5f},
    {87994, 37157, 37230, 1195, 83612, 237462, 118617, {105187, 0}, HeroicLoot | MythicLoot, 0.5f, 3.0f},
    {87995, 37155, 37231, 1195, 83612, 237463, 118618, {105177, 0}, HeroicLoot | MythicLoot, 0.5f, 4.5f},
    {87998, 37158, 37234, 1209, 76266, 237466, 118621, {105699, 0}, HeroicLoot | MythicLoot, 3.5f, 4.5f},
    {87999, 37159, 37235, 1209, 76266, 237467, 118622, {105698, 0}, HeroicLoot | MythicLoot, -0.5f, 2.0f},
    {88000, 37161, 37236, 1358, 77120, 237468, 118623, {105335, 0}, HeroicLoot | MythicLoot, -1.0f, 0.0f},
    {88002, 37163, 37238, 1176, 76407, 237470, 118625, {105377, 0}, HeroicLoot | MythicLoot, 5.0f, -1.0f},
    {88004, 37165, 37240, 1279, 83846, 237472, 118627, {106386, 0}, HeroicLoot | MythicLoot, -1.0f, -1.5f},
    {88005, 37166, 37241, 1279, 83846, 237473, 118628, {106383, 0}, HeroicLoot | MythicLoot, -1.0f, -3.0f},
    {88007, 37160, 37243, 1208, 80005, 237475, 118644, {25700081, 25700082}, HeroicLoot | MythicLoot, 5.0f, -3.0f},
    {Cro, 37152, 37228, 1175, 74790, 0, 118534, {0, 0}, HeroicLoot | MythicLoot, -1.0f, 3.5f},
    {Millhouse, 37179, 0, 1358, 77120, 237476, 118645, {105277, 0}}
}};

// Millhouse is an upstairs visitor and shares a reset window with a regular guest.
static_assert(Guests.back().Entry == Millhouse);
inline constexpr std::size_t RegularVisitorCount = Guests.size() - 1;

inline bool IsScheduled(Guest const& guest, uint32 dailyGuest)
{
    return guest.Entry == dailyGuest || (guest.Entry == Millhouse && dailyGuest == Cro);
}

inline Guest const* ForQuest(uint32 quest)
{
    if (!quest)
        return nullptr;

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
bool IsDungeonDifficultyAllowed(Player const& player, Guest const& guest);
bool CanLoot(Player const& player, Guest const& guest);
}

#endif
