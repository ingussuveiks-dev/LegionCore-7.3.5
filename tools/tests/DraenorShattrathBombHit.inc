#include "PassiveAI.h"

struct ShattrathBombHitChance
{
    using Type = float Unit::*;
    friend Type Access(ShattrathBombHitChance);
};
template struct FixtureAccess<ShattrathBombHitChance, &Unit::m_modSpellHitChance>;

class ShattrathBombHitObserver : public PassiveAI
{
public:
    explicit ShattrathBombHitObserver(Creature* bomb) : PassiveAI(bomb) { }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell->Id == 168118 && target->IsPlayer())
            Last = SPELL_MISS_NONE;
    }

    void SpellMissTarget(Unit* target, SpellInfo const* spell, SpellMissInfo miss) override
    {
        if (spell->Id == 168118 && target->IsPlayer())
            Last = miss;
    }

    std::optional<SpellMissInfo> Last;
};

void CheckShattrathBombHitOutcomes(Creature& bomb, DungeonPlayer& rider, ShattrathBombHitObserver& observer)
{
    auto* accuracySource = bomb.GetAnyOwner();
    if (!accuracySource)
        accuracySource = &bomb;
    auto& hitChance = accuracySource->*Access(ShattrathBombHitChance{});
    float const originalHitChance = hitChance;
    auto const* explosion = sSpellMgr->GetSpellInfo(168118);
    Require(explosion && explosion->Categories.DefenseType == SPELL_DAMAGE_CLASS_MAGIC &&
        !explosion->HasAttribute(SPELL_ATTR3_IGNORE_HIT_RESULT), "Explosion no longer uses the native magic hit roll");

    auto castWithAccuracy = [&](float accuracy)
    {
        SpellCastTargets targets;
        targets.SetCaster(&bomb);
        targets.SetSrc(bomb);
        observer.Last.reset();
        hitChance = accuracy;
        auto const result = bomb.CastSpell(targets, explosion, nullptr, TRIGGERED_FULL_MASK);
        hitChance = originalHitChance;
        Require(result == SPELL_CAST_OK && observer.Last.has_value(), "The registered explosion did not resolve the boarded target");
    };

    uint64 const healthBefore = rider.GetHealth();
    castWithAccuracy(-100.f);
    Require(observer.Last == SPELL_MISS_MISS && rider.GetHealth() == healthBefore,
        "A native miss must resolve without bomb damage");
    castWithAccuracy(100.f);
    Require(observer.Last == SPELL_MISS_NONE && rider.GetHealth() < healthBefore,
        "A native hit from the same bomb must damage the boarded target");
    std::cout << "PASS registered explosion resolves both a native miss and a damaging hit in the same position\n";
}
