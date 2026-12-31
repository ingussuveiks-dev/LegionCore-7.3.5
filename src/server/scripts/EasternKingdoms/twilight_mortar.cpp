#include "Creature.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 BlastHim = 27606, HethJatar = 46009, MortarMarker = 46015;
constexpr uint32 SummonMortarMarker = 85778, MortarWarning = 85862, MortarImpact = 85774;
Position const Encounter{-3608.64f, -6238.02f, 1.17154f, 1.99376f};

Player* GetConchUser(Creature* boss)
{
    auto* summon = boss ? boss->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != HethJatar || summon->GetMapId() != 0 ||
        summon->GetHomePosition().GetExactDist(&Encounter) > 2.0f)
        return nullptr;

    auto* owner = summon->GetSummoner();
    auto* player = owner ? owner->ToPlayer() : nullptr;
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->GetTeam() != HORDE ||
        player->GetQuestStatus(BlastHim) != QUEST_STATUS_INCOMPLETE || !player->IsWithinDistInMap(boss, 80.0f) ||
        !player->InSamePhase(boss))
        return nullptr;

    return player;
}

Creature* GetMarkedBoss(Creature* marker)
{
    auto* summon = marker ? marker->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != MortarMarker ||
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonMortarMarker)
        return nullptr;

    auto* owner = summon->GetSummoner();
    return owner ? owner->ToCreature() : nullptr;
}

struct npc_heth_jatar_mortar : ScriptedAI
{
    explicit npc_heth_jatar_mortar(Creature* creature) : ScriptedAI(creature) { }

    void ClearMarker()
    {
        if (auto* marker = me->GetMap()->GetCreature(_marker))
            marker->DespawnOrUnsummon();
        _marker.Clear();
    }

    void Reset() override
    {
        ClearMarker();
        _nextWarning = 4000;
        _impact = 0;
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != MortarMarker || GetMarkedBoss(summon) != me)
            return;

        ClearMarker();
        summon->SetReactState(REACT_PASSIVE);
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        if (summon->CastSpell(summon, MortarWarning, true) != SPELL_CAST_OK)
        {
            summon->DespawnOrUnsummon();
            return;
        }

        _marker = summon->GetGUID();
        _impact = 2500;
    }

    void JustDied(Unit*) override { ClearMarker(); }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            ClearMarker();
            return;
        }

        Player* user = GetConchUser(me);
        if (!_marker.IsEmpty())
        {
            if (!user)
                ClearMarker();
            else if (_impact <= diff)
            {
                if (auto* marker = me->GetMap()->GetCreature(_marker))
                {
                    if (me->GetLootRecipient())
                        marker->CastSpell(marker, MortarImpact, true, nullptr, nullptr, user->GetGUID());
                    marker->DespawnOrUnsummon(2000);
                }
                _marker.Clear();
            }
            else
                _impact -= diff;
        }

        if (_nextWarning <= diff)
        {
            if (user && _marker.IsEmpty())
                me->CastSpell(me, SummonMortarMarker, true);
            _nextWarning = 8000;
        }
        else
            _nextWarning -= diff;

        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _marker;
    uint32 _nextWarning = 4000;
    uint32 _impact = 0;
};

class spell_heth_jatar_mortar : public SpellScript
{
    PrepareSpellScript(spell_heth_jatar_mortar);

    void SelectBoss(std::list<WorldObject*>& targets)
    {
        auto* marker = GetCaster()->ToCreature();
        if (!marker || marker->GetEntry() != MortarMarker)
            return;

        auto* boss = GetMarkedBoss(marker);
        if (!boss || !boss->IsAlive() || !GetConchUser(boss) || !boss->GetLootRecipient())
        {
            targets.clear();
            return;
        }

        targets.remove_if([boss](WorldObject const* target) { return target != boss; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_heth_jatar_mortar::SelectBoss, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};
}

void AddSC_twilight_mortar()
{
    RegisterCreatureAI(npc_heth_jatar_mortar);
    RegisterSpellScript(spell_heth_jatar_mortar);
}
