#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using uint32 = std::uint32_t;

constexpr uint32 SKILL_ALL_GUILD_PERKS = 1;
constexpr uint32 Profession = 2;
constexpr uint32 Riding = 3;
constexpr uint32 AT_LOGIN_RESET_SPELLS = 2;

bool IsProfessionOrRidingSkill(uint32 skill)
{
    return skill == Profession || skill == Riding;
}

struct SkillAbility
{
    uint32 SkillLine;
};

using SkillLineAbilityMap = std::multimap<uint32, SkillAbility const*>;
using SkillLineAbilityMapBounds = std::pair<SkillLineAbilityMap::const_iterator, SkillLineAbilityMap::const_iterator>;

SkillAbility const GuildAbility{SKILL_ALL_GUILD_PERKS}, ProfessionAbility{Profession}, RidingAbility{Riding};

struct SpellManager
{
    SkillLineAbilityMap const abilities{{11, &GuildAbility}, {12, &ProfessionAbility}, {13, &RidingAbility}};

    SkillLineAbilityMapBounds GetSkillLineAbilityMapBounds(uint32 spell) const
    {
        return abilities.equal_range(spell);
    }
};

SpellManager const manager;
SpellManager const* sSpellMgr = &manager;

using PlayerSpellMap = std::unordered_map<uint32, bool>;

struct Player
{
    // Both NEW spells and a linked spell can be erased during removal.
    PlayerSpellMap m_spells{{10, true}, {11, true}, {12, true}, {13, true}, {14, true}, {15, true}, {16, true}};
    bool resetPending = true, persistNow = false, failRelearn = false;
    std::vector<uint32> completed;

    bool HasAtLoginFlag(uint32 flag) const { return flag == AT_LOGIN_RESET_SPELLS && resetPending; }

    void RemoveAtLoginFlag(uint32 flag, bool persist = false)
    {
        assert(flag == AT_LOGIN_RESET_SPELLS);
        resetPending = false;
        persistNow = persist;
    }

    void removeSpell(uint32 spell, bool disabled, bool learnLowRank)
    {
        assert(!disabled && !learnLowRank);
        m_spells.erase(spell);
        if (spell == 10)
            m_spells.erase(14);
    }

    void LearnDefaultSkills()
    {
        if (failRelearn)
            throw std::runtime_error("interrupted rebuild");
        m_spells.emplace(101, true);
        completed.push_back(1);
    }

    void LearnCustomSpells() { m_spells.emplace(102, true); completed.push_back(2); }
    void learnQuestRewardedSpells() { m_spells.emplace(103, true); completed.push_back(3); }
    void UpdateSkillsForLevel() { completed.push_back(4); }
    void resetSpells();
};

#include "ResetSpells.inc"

int main()
{
    Player player;
    player.failRelearn = true;
    try
    {
        player.resetSpells();
        return 1;
    }
    catch (std::runtime_error const&)
    {
        assert(player.resetPending && !player.persistNow);
    }

    player.failRelearn = false;
    player.resetSpells();
    assert(!player.resetPending && !player.persistNow);
    assert(player.completed == std::vector<uint32>({1, 2, 3, 4}));
    assert(player.m_spells.size() == 6);
    for (uint32 expected : {11u, 12u, 13u, 101u, 102u, 103u})
        assert(player.m_spells.count(expected) == 1);

    std::cout << "PASS spellbook erasure, retained skills, ordered relearn and reset-flag retry\n";
}
