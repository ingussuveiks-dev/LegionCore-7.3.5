#ifndef LEGION_BOT_ROTATION_H
#define LEGION_BOT_ROTATION_H

#include "SharedDefines.h"
#include <map>
#include <vector>

namespace LegionBotRotation
{
    enum class Condition
    {
        Ready, MissingAura, Finisher, MissingFinisherAura, Execute, RunicPower,
        ArcaneCharges, ArcaneMissiles, HeatingUp, HotStreak, BrainFreeze, IceLance, HunterMark, Opportunity, Flametongue
    };

    struct ProcAuras
    {
        uint32 caster = 0;
        uint32 target = 0;
    };

    inline constexpr ProcAuras RequiredProc(Condition condition)
    {
        switch (condition)
        {
            case Condition::ArcaneMissiles: return { 79683, 0 };
            case Condition::HeatingUp: return { 48107, 0 };
            case Condition::HotStreak: return { 48108, 0 };
            case Condition::BrainFreeze: return { 190446, 0 };
            case Condition::IceLance: return { 44544, 228358 }; // Fingers of Frost or the caster's Winter's Chill
            case Condition::HunterMark: return { 0, 185365 };
            case Condition::Opportunity: return { 195627, 0 };
            default: return {};
        }
    }

    constexpr uint32 FlametongueAura = 194084;

    struct Action
    {
        uint32 spell;
        Condition condition = Condition::Ready;
        bool talent = false;
    };

    inline std::map<uint32, std::vector<Action>> const& Attacks()
    {
        using C = Condition;
        static std::map<uint32, std::vector<Action>> const entries = {
            { SPEC_WARRIOR_ARMS,               { {163201, C::Execute}, {167105}, {12294}, {772, C::MissingAura, true}, {7384, C::Ready, true}, {1464} } },
            { SPEC_WARRIOR_FURY,               { {5308, C::Execute}, {184367}, {85288}, {23881}, {100130} } },
            { SPEC_WARRIOR_PROTECTION,         { {23922}, {20243} } },
            { SPEC_PALADIN_HOLY,               { {20271}, {35395} } },
            { SPEC_PALADIN_PROTECTION,         { {53600}, {20271}, {53595} } },
            { SPEC_PALADIN_RETRIBUTION,        { {20271}, {85256}, {184575}, {35395} } },
            { SPEC_HUNTER_BEASTMASTER,         { {34026}, {120679}, {193455} } },
            { SPEC_HUNTER_MARKSMAN,            { {185901, C::HunterMark}, {19434}, {185358} } },
            { SPEC_HUNTER_SURVIVAL,            { {185855, C::MissingAura}, {190928}, {186270} } },
            { SPEC_ROGUE_ASSASSINATION,        { {1943, C::MissingFinisherAura}, {32645, C::Finisher}, {1329} } },
            { SPEC_ROGUE_COMBAT,               { {2098, C::Finisher}, {185763, C::Opportunity}, {193315}, {185763} } },
            { SPEC_ROGUE_SUBTLETY,             { {195452, C::MissingFinisherAura}, {196819, C::Finisher}, {185438}, {53} } },
            { SPEC_PRIEST_DISCIPLINE,          { {589, C::MissingAura}, {47540}, {585} } },
            { SPEC_PRIEST_HOLY,                { {14914}, {585} } },
            { SPEC_PRIEST_SHADOW,              { {34914, C::MissingAura}, {589, C::MissingAura}, {32379, C::Execute}, {8092}, {15407} } },
            { SPEC_DK_BLOOD,                   { {49998, C::RunicPower}, {195182}, {49998} } },
            { SPEC_DK_FROST,                   { {49143, C::RunicPower}, {49020}, {49143} } },
            { SPEC_DK_UNHOLY,                  { {77575, C::MissingAura}, {47541, C::RunicPower}, {85948}, {55090}, {47541} } },
            { SPEC_SHAMAN_ELEMENTAL,           { {188389, C::MissingAura}, {51505}, {8042}, {188196} } },
            { SPEC_SHAMAN_ENHANCEMENT,         { {193796, C::Flametongue}, {17364}, {60103}, {193786} } },
            { SPEC_SHAMAN_RESTORATION,         { {188838, C::MissingAura}, {51505}, {403} } },
            { SPEC_MAGE_ARCANE,                { {5143, C::ArcaneMissiles}, {44425, C::ArcaneCharges}, {30451}, {44425} } },
            { SPEC_MAGE_FIRE,                  { {11366, C::HotStreak}, {108853, C::HeatingUp}, {133}, {2948} } },
            { SPEC_MAGE_FROST,                 { {44614, C::BrainFreeze}, {30455, C::IceLance}, {116} } },
            { SPEC_WARLOCK_AFFLICTION,         { {980, C::MissingAura}, {172, C::MissingAura}, {30108}, {198590} } },
            { SPEC_WARLOCK_DEMONOLOGY,         { {104316}, {105174}, {686} } },
            { SPEC_WARLOCK_DESTRUCTION,        { {348, C::MissingAura}, {17962}, {116858}, {29722} } },
            { SPEC_MONK_BREWMASTER,            { {121253}, {205523}, {100780} } },
            { SPEC_MONK_WINDWALKER,            { {107428}, {100784}, {100780} } },
            { SPEC_MONK_MISTWEAVER,            { {107428}, {100784}, {100780} } },
            { SPEC_DRUID_BALANCE,              { {8921, C::MissingAura}, {93402, C::MissingAura}, {78674}, {194153}, {190984} } },
            { SPEC_DRUID_CAT,                  { {1079, C::MissingFinisherAura}, {22568, C::Finisher}, {1822, C::MissingAura}, {5221} } },
            { SPEC_DRUID_BEAR,                 { {33917}, {8921, C::MissingAura}, {6807} } },
            { SPEC_DRUID_RESTORATION,          { {8921, C::MissingAura}, {5176} } },
            { SPEC_DEMON_HUNER_HAVOC,          { {162794}, {162243} } },
            { SPEC_DEMON_HUNER_VENGEANCE,      { {228477}, {203782} } }
        };
        return entries;
    }

    struct PvpAction
    {
        uint32 spell;
        bool self = false;
    };

    struct PvpProfile
    {
        uint32 defensive;
        PvpAction control;
        PvpAction pressure;
        uint32 rescue = 0;
    };

    constexpr uint32 GladiatorsMedallion = 208683;

    inline std::map<uint32, PvpProfile> const& PvpProfiles()
    {
        static std::map<uint32, PvpProfile> const profiles = {
            { SPEC_WARRIOR_ARMS,          { 118038, {107570},        {198817, true} } },
            { SPEC_WARRIOR_FURY,          { 184364, {107570},        {1719, true} } },
            { SPEC_WARRIOR_PROTECTION,    { 871,    {107570},        {198912} } },
            { SPEC_PALADIN_HOLY,          { 498,    {853},           {20473},        6940 } },
            { SPEC_PALADIN_PROTECTION,    { 31850,  {853},           {31935} } },
            { SPEC_PALADIN_RETRIBUTION,   { 184662, {853},           {231895, true} } },
            { SPEC_HUNTER_BEASTMASTER,    { 186265, {19386},         {53209} } },
            { SPEC_HUNTER_MARKSMAN,       { 109304, {213691},        {193526, true} } },
            { SPEC_HUNTER_SURVIVAL,       { 109304, {212638},        {200163} } },
            { SPEC_ROGUE_ASSASSINATION,   { 185311, {408},           {137619} } },
            { SPEC_ROGUE_COMBAT,          { 185311, {207777},        {137619} } },
            { SPEC_ROGUE_SUBTLETY,        { 185311, {408},           {213981, true} } },
            { SPEC_PRIEST_DISCIPLINE,     { 33206,  {8122, true},    {197871, true}, 33206 } },
            { SPEC_PRIEST_HOLY,           { 19236,  {88625},         {14914},        197268 } },
            { SPEC_PRIEST_SHADOW,         { 47585,  {15487},         {211522} } },
            { SPEC_DK_BLOOD,              { 55233,  {47476},         {203173} } },
            { SPEC_DK_FROST,              { 48792,  {207167, true},  {51271, true} } },
            { SPEC_DK_UNHOLY,             { 48707,  {108194},        {223829} } },
            { SPEC_SHAMAN_ELEMENTAL,      { 108271, {204437},        {51505} } },
            { SPEC_SHAMAN_ENHANCEMENT,    { 108271, {51514},         {188089} } },
            { SPEC_SHAMAN_RESTORATION,    { 108271, {51514},         {51505},        204288 } },
            { SPEC_MAGE_ARCANE,           { 198111, {157980},        {12042, true} } },
            { SPEC_MAGE_FIRE,             { 198111, {118},           {190319, true} } },
            { SPEC_MAGE_FROST,            { 198111, {157997},        {198144, true} } },
            { SPEC_WARLOCK_AFFLICTION,    { 104773, {6789},          {63106} } },
            { SPEC_WARLOCK_DEMONOLOGY,    { 104773, {6789},          {212459} } },
            { SPEC_WARLOCK_DESTRUCTION,   { 104773, {6789},          {17877} } },
            { SPEC_MONK_BREWMASTER,       { 122281, {119381, true},  {202335, true} } },
            { SPEC_MONK_WINDWALKER,       { 122783, {119381, true},  {152173, true} } },
            { SPEC_MONK_MISTWEAVER,       { 122783, {198898, true},  {107428},       116849 } },
            { SPEC_DRUID_BALANCE,         { 22812,  {5211},          {102560, true} } },
            { SPEC_DRUID_CAT,             { 61336,  {5211},          {102543, true} } },
            { SPEC_DRUID_BEAR,            { 22812,  {5211},          {102558, true} } },
            { SPEC_DRUID_RESTORATION,     { 22812,  {33786},         {33891, true},  102351 } },
            { SPEC_DEMON_HUNER_HAVOC,     { 198589, {211881},        {198013, true} } },
            { SPEC_DEMON_HUNER_VENGEANCE, { 203720, {211881},        {212084, true} } }
        };
        return profiles;
    }

    inline float PvpTargetScore(float distance, float healthPct, bool carriesFlag, bool threatensAlly)
    {
        return distance + 0.35f * healthPct - (carriesFlag ? 40.0f : 0.0f) - (threatensAlly ? 15.0f : 0.0f);
    }

    inline float PreferredRange(uint32 spec)
    {
        switch (spec)
        {
            case SPEC_HUNTER_BEASTMASTER:
            case SPEC_HUNTER_MARKSMAN:
            case SPEC_PRIEST_DISCIPLINE:
            case SPEC_PRIEST_HOLY:
            case SPEC_PRIEST_SHADOW:
            case SPEC_SHAMAN_ELEMENTAL:
            case SPEC_SHAMAN_RESTORATION:
            case SPEC_MAGE_ARCANE:
            case SPEC_MAGE_FIRE:
            case SPEC_MAGE_FROST:
            case SPEC_WARLOCK_AFFLICTION:
            case SPEC_WARLOCK_DEMONOLOGY:
            case SPEC_WARLOCK_DESTRUCTION:
            case SPEC_DRUID_BALANCE:
            case SPEC_DRUID_RESTORATION:
                return 18.0f;
            default:
                return 0.0f;
        }
    }

    inline uint32 Interrupt(uint8 playerClass, uint32 spec)
    {
        switch (playerClass)
        {
            case CLASS_WARRIOR: return 6552;
            case CLASS_PALADIN: return spec == SPEC_PALADIN_HOLY ? 853 : 96231;
            case CLASS_HUNTER: return spec == SPEC_HUNTER_SURVIVAL ? 187707 : 147362;
            case CLASS_ROGUE: return 1766;
            case CLASS_PRIEST: return spec == SPEC_PRIEST_SHADOW ? 15487 : (spec == SPEC_PRIEST_HOLY ? 88625 : 0);
            case CLASS_DEATH_KNIGHT: return 47528;
            case CLASS_SHAMAN: return 57994;
            case CLASS_MAGE: return 2139;
            case CLASS_WARLOCK: return 119910;
            case CLASS_MONK: return spec == SPEC_MONK_MISTWEAVER ? 0 : 116705;
            case CLASS_DRUID:
                if (spec == SPEC_DRUID_BALANCE)
                    return 78675;
                return spec == SPEC_DRUID_CAT || spec == SPEC_DRUID_BEAR ? 106839 : 0;
            case CLASS_DEMON_HUNTER: return 183752;
            default: return 0;
        }
    }

    inline uint32 RemoveHarmfulAura(uint32 spec)
    {
        switch (spec)
        {
            case SPEC_PALADIN_HOLY: return 4987;
            case SPEC_PRIEST_DISCIPLINE:
            case SPEC_PRIEST_HOLY: return 527;
            case SPEC_SHAMAN_RESTORATION: return 77130;
            case SPEC_MONK_MISTWEAVER: return 115450;
            case SPEC_DRUID_RESTORATION: return 88423;
            default: return 0;
        }
    }
}

#endif
