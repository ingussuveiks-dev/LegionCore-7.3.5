#ifndef DRAENOR_WAR_PLANNING_H
#define DRAENOR_WAR_PLANNING_H

#include "Player.h"
#include "World.h"

namespace DraenorWarPlanning
{
constexpr uint32 DraenorMap = 1116;
constexpr std::array<uint32, 2> BoardEntries{236165, 236206};
constexpr std::array<uint32, 2> BoardSpells{171252, 172141};
constexpr std::array<std::array<uint32, 2>, 2> GarrisonMaps{{{1159, 1331}, {1153, 1330}}};
constexpr std::array<uint32, 2> AshranOrders{36684, 36698};
constexpr uint32 AshranOrderCredit = 10000;

struct Assault
{
    std::array<uint32, 2> Order;
    std::array<uint32, 2> Missive;
    std::array<uint32, 2> Task;
    uint32 Credit;
};

// Alliance and Horde orders and missives point to their own area tasks.
constexpr std::array<Assault, 15> Assaults{{
    {{36648, 36669}, {38189, 38176}, {35637, 35641}, 91953},  // Stonefury Cliffs
    {{36675, 36697}, {38190, 38177}, {36826, 36827}, 91952},  // Magnarok
    {{36674, 36696}, {38191, 38178}, {36822, 36823}, 91955},  // Iron Siegeworks
    {{36676, 36695}, {38192, 38179}, {36815, 36814}, 91966},  // Everbloom Wilds
    {{36677, 36694}, {38193, 38180}, {36816, 36817}, 91965},  // Broken Precipice
    {{37523, 37524}, {38194, 38202}, {38204, 38205}, 91963},  // Gorian Proving Grounds
    {{36678, 36693}, {38195, 38181}, {36818, 36819}, 91964},  // Mok'gol Watchpost
    {{36679, 36692}, {38196, 38182}, {35974, 35977}, 91962},  // Darktide Roost
    {{36680, 36691}, {38197, 38183}, {36348, 36347}, 91961},  // Socrethar's Rise
    {{36681, 36690}, {38198, 38184}, {36860, 36860}, 91960},  // Lost Veil Anzu
    {{36682, 36689}, {38199, 38185}, {36490, 36491}, 91958},  // Pillars of Fate
    {{36683, 36688}, {38200, 38186}, {36069, 36070}, 91957},  // Skettis
    {{36649, 36667}, {38201, 38187}, {36808, 36338}, 91959},  // Shattrath Harbor
    {{36685, 36699}, {40944, 40943}, {36809, 36807}, 103087}, // Heart of Shattrath
    {{36686, 36701}, {40942, 40941}, {36383, 36489}, 103086}  // The Pit
}};

inline std::size_t Faction(Player const& player) { return player.GetTeam() == HORDE ? 1 : 0; }

struct Choice
{
    uint32 Id;
    std::array<uint32, 2> Responses;
    std::array<uint32, 2> AllianceOrders;
};

constexpr std::array<Choice, 15> Choices{{
    {63,   {143, 144},   {36648, 36649}},
    {65,   {147, 148},   {36675, 36686}},
    {70,   {157, 158},   {36680, 36686}},
    {72,   {161, 162},   {36683, 36686}},
    {86,   {189, 190},   {36682, 36685}},
    {87,   {191, 192},   {36680, 36685}},
    {91,   {199, 200},   {36679, 36685}},
    {95,   {207, 208},   {36676, 36649}},
    {109,  {235, 236},   {36675, 36674}},
    {116,  {249, 250},   {36682, AshranOrders[0]}},
    {120,  {257, 258},   {36675, AshranOrders[0]}},
    {5101, {5101, 5102}, {36677, 36686}},
    {5102, {5103, 5104}, {37523, 36685}},
    {5103, {5105, 5106}, {36678, 36686}},
    {5104, {5107, 5108}, {36681, 36685}}
}};

inline Choice const& DailyChoice() { return Choices[(sWorld->GetNextDailyQuestsResetTime() / DAY) % Choices.size()]; }

inline bool IsAshranOrder(uint32 quest) { return quest == AshranOrders[0] || quest == AshranOrders[1]; }

inline bool IsWarBoardChoice(uint32 choice)
{
    return std::any_of(Choices.begin(), Choices.end(), [choice](Choice const& row) { return row.Id == choice; });
}

inline Assault const* ByTask(uint32 quest)
{
    auto it = std::find_if(Assaults.begin(), Assaults.end(), [quest](Assault const& row) { return row.Task[0] == quest || row.Task[1] == quest; });
    return it != Assaults.end() ? &*it : nullptr;
}

inline Assault const* ByOrder(uint32 quest)
{
    auto it = std::find_if(Assaults.begin(), Assaults.end(), [quest](Assault const& row)
    {
        return row.Order[0] == quest || row.Order[1] == quest || row.Missive[0] == quest || row.Missive[1] == quest;
    });
    return it != Assaults.end() ? &*it : nullptr;
}

inline bool HasUnfinishedOrder(Player const& player, Assault const& assault)
{
    std::size_t const faction = Faction(player);
    return player.GetQuestStatus(assault.Order[faction]) == QUEST_STATUS_INCOMPLETE ||
        player.GetQuestStatus(assault.Missive[faction]) == QUEST_STATUS_INCOMPLETE;
}

inline bool CanBeginTask(Player const& player, Assault const& assault, uint32 quest)
{
    return player.GetMapId() == DraenorMap && assault.Task[Faction(player)] == quest && HasUnfinishedOrder(player, assault);
}
}

#endif
