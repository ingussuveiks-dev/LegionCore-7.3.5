#pragma once

#include "Player.h"
#include "World.h"

namespace TanaanPlanningMap
{
constexpr uint32 MapId = 1464;
constexpr uint32 Zone = 6723;
constexpr uint32 OilCredit = 98104;
constexpr uint32 BonusCredit = 96044;
constexpr std::array<uint32, 2> BoardEntry{239902, 241725};
constexpr std::array<uint64, 2> BoardSpawn{116798, 116812};
constexpr std::array<uint32, 2> Introduction{38446, 38001};
constexpr std::array<uint32, 2> AnyChoice{37887, 37892};
constexpr std::array<uint32, 2> PressingTheAttack{39574, 39526};
constexpr std::array<std::array<uint32, 6>, 2> Gathering{{
    {39567, 39568, 39569, 39570, 39571, 39573}, {39509, 39510, 39511, 39512, 39513, 39514}
}};

struct Assault
{
    uint32 AreaGroup;
    std::array<uint32, 2> Oil, Chapter, Bonus, FirstBonus, Tracker, TrackerSpell;
};

// Every pair is ordered Alliance, Horde.
constexpr std::array<Assault, 7> Assaults{{
    {4232, {37891, 37940}, {37866, 37865}, {39451, 39452}, {0, 0},         {37886, 37946}, {179679, 179904}},
    {4237, {38250, 38252}, {37938, 38009}, {39447, 39448}, {38868, 38869}, {37939, 38010}, {181101, 181117}},
    {4244, {37968, 38449}, {37966, 38020}, {39449, 39450}, {0, 0},         {37967, 38021}, {180078, 182393}},
    {4252, {38045, 38044}, {38043, 38040}, {39441, 39442}, {38871, 38870}, {38042, 38041}, {180501, 180499}},
    {4253, {38046, 38047}, {38051, 38054}, {39443, 39444}, {38866, 38865}, {38039, 38038}, {184106, 184099}},
    {4283, {38440, 38441}, {38439, 37970}, {39445, 39446}, {38877, 38876}, {38438, 38437}, {182339, 182340}},
    {4295, {38585, 38586}, {38587, 38588}, {39453, 39454}, {0, 0},         {38583, 38584}, {183200, 183203}}
}};

struct DailyChoice
{
    uint32 Id;
    std::array<uint32, 2> Responses;
    std::array<std::size_t, 2> Sites;
};

constexpr std::array<DailyChoice, 4> Choices{{
    {192,  {401, 402},   {0, 5}},
    {202,  {421, 422},   {2, 6}},
    {204,  {425, 426},   {3, 5}},
    {5000, {5001, 5002}, {1, 4}}
}};

inline std::size_t Faction(Player const& player) { return player.GetTeam() == HORDE ? 1 : 0; }
inline std::size_t RotationDay() { return std::size_t(sWorld->GetNextDailyQuestsResetTime() / DAY); }

inline bool IsFollowup(uint32 id)
{
    if (id < 39509 || id > 39574)
        return false;
    return id == PressingTheAttack[0] || id == PressingTheAttack[1] ||
        std::find(Gathering[0].begin(), Gathering[0].end(), id) != Gathering[0].end() ||
        std::find(Gathering[1].begin(), Gathering[1].end(), id) != Gathering[1].end();
}

inline Assault const* ForOil(uint32 id)
{
    for (auto const& site : Assaults)
        if (site.Oil[0] == id || site.Oil[1] == id)
            return &site;
    return nullptr;
}

inline Assault const* ForTask(uint32 id)
{
    for (auto const& site : Assaults)
        for (std::size_t faction : {0, 1})
            if (id == site.Chapter[faction] || id == site.Bonus[faction] || (id && id == site.FirstBonus[faction]))
                return &site;
    return nullptr;
}

inline bool IsWeightedKill(QuestObjective const& objective)
{
    return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.TaskStep > 0.0f &&
        (objective.Flags & (QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR | QUEST_OBJECTIVE_FLAG_HIDE_ITEM_GAINS));
}

inline Assault const* FinishedOil(Player const& player)
{
    auto const faction = Faction(player);
    for (auto const& site : Assaults)
    {
        uint32 const oil = site.Oil[faction];
        if (player.IsQuestDailyRewarded(oil))
            return &site;
    }
    return nullptr;
}

inline bool CanStartTask(Player const& player, Assault const& site, uint32 id)
{
    if (player.GetMapId() != MapId)
        return false;

    auto const faction = Faction(player);
    uint32 const oil = site.Oil[faction];
    if (id == site.Chapter[faction])
        return player.GetQuestStatus(oil) == QUEST_STATUS_INCOMPLETE;

    // Completing a one-time bonus consumes that site's bonus for the day.
    auto const* finish = FinishedOil(player);
    if (!finish || finish == &site || player.IsQuestDailyRewarded(site.Bonus[faction]))
        return false;

    uint32 const first = site.FirstBonus[faction];
    return id == (first && !player.IsQuestRewarded(first) ? first : site.Bonus[faction]);
}

inline bool CanStartFollowup(Player const& player, uint32 id)
{
    if (id < 39509 || id > 39574)
        return true;

    if (id == PressingTheAttack[0] || id == PressingTheAttack[1])
        return id == PressingTheAttack[Faction(player)] && FinishedOil(player);

    for (std::size_t faction : {0, 1})
        for (auto const gathering : Gathering[faction])
            if (id == gathering)
            {
                if (faction != Faction(player) || id != Gathering[faction][RotationDay() % Gathering[faction].size()] ||
                    !FinishedOil(player))
                    return false;

                for (auto const other : Gathering[faction])
                    if (other != id && player.GetQuestStatus(other) != QUEST_STATUS_NONE)
                        return false;
                return true;
            }
    return true;
}
}
