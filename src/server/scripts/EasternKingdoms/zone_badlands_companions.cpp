#include "BadlandsCompanions.h"
#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
using namespace BadlandsCompanions;

enum class Action { Attack, Support, Shout };

struct Ability
{
    uint32 Button;
    uint32 Spell;
    uint32 Actor;
    uint32 Credit;
    Action Kind;
};

constexpr Ability Abilities[] = {
    {87278, 87278, 46855, 46862, Action::Attack},
    {87279, 87279, 46855, 46863, Action::Support},
    {87281, 87276, 46856, 46864, Action::Attack},
    {87280, 87277, 46856, 46865, Action::Support},
    {87282, 87275, 46857, 46866, Action::Support},
    {87283, 87274, 46857, 46867, Action::Shout},
    {87608, 87608, 47021, 46862, Action::Attack},
    {87609, 87609, 47021, 46863, Action::Support},
    {87611, 87596, 47024, 46864, Action::Support},
    {87612, 87593, 47024, 46865, Action::Attack},
    {87613, 87607, 47022, 46866, Action::Support},
    {87614, 87606, 47022, 46867, Action::Shout}
};

Creature* GetCompanion(Player& owner, Member const& member)
{
    for (auto guid : *owner.GetSummonList(member.Actor))
        if (auto actor = owner.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == member.Summon)
            return actor;
    return nullptr;
}

Player* CompanionOwner(Unit* unit)
{
    auto summon = unit ? unit->ToTempSummon() : nullptr;
    auto summoner = summon ? summon->GetSummoner() : nullptr;
    auto player = summoner ? summoner->ToPlayer() : nullptr;
    if (!player || !CanAccompany(*player, GetRoute(*player)) || summon->IsDespawn() ||
        !FindMember(GetRoute(*player), summon->GetEntry(), summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL)))
        return nullptr;
    return player;
}

void RemoveCompanions(Player& player)
{
    auto const& route = GetRoute(player);
    for (auto const& member : route.Members)
        if (auto actor = GetCompanion(player, member))
            actor->ToTempSummon()->UnSummon();
    player.RemoveAurasDueToSpell(route.Marker);
    player.RemoveAurasDueToSpell(route.Members[0].Summon);
}

void UpdateCompanions(Player& player)
{
    auto const& route = GetRoute(player);
    if (!CanAccompany(player, route))
    {
        RemoveCompanions(player);
        return;
    }
    if (player.IsBeingTeleported() || player.isInCombat() || player.GetCharm())
        return;
    if (!player.HasAura(route.Marker))
        player.AddAura(route.Marker, &player);
    for (auto const& member : route.Members)
        if (!GetCompanion(player, member))
            player.CastSpell(&player, member.Summon, true);
}

class player_badlands_companions : public PlayerScript
{
public:
    player_badlands_companions() : PlayerScript("player_badlands_companions") { }

    void OnLogin(Player* player) override { UpdateCompanions(*player); }
    void OnBeforeLogout(Player* player) override { RemoveCompanions(*player); }
    void OnMapChanged(Player* player) override { UpdateCompanions(*player); }

    void OnUpdateZone(Player* player, uint32 zone, uint32) override
    {
        if (zone == ZoneId || player->HasAura(GetRoute(*player).Marker))
            UpdateCompanions(*player);
    }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        auto const& route = GetRoute(*player);
        if (quest->Id == route.Intro || quest->Id == route.Clutch)
            UpdateCompanions(*player);
    }
};

struct npc_badlands_companion : ScriptedAI
{
    explicit npc_badlands_companion(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (summoner->ToPlayer())
            me->SetReactState(REACT_DEFENSIVE);
    }

    void UpdateAI(uint32 diff) override
    {
        auto owner = CompanionOwner(me);
        if (!owner || !me->CanTargetQuestObject(owner))
        {
            me->ToTempSummon()->UnSummon();
            return;
        }
        if (_check <= diff)
        {
            _check = 1500;
            Unit* enemy = owner->getVictim();
            if (enemy && !enemy->GetCharmerOrOwnerPlayerOrPlayerItself() && enemy->IsAlive() &&
                me->IsWithinDistInMap(enemy, 28.0f) && me->IsValidAttackTarget(enemy))
                AttackStart(enemy);
            else if (!me->getVictim() && !me->HasUnitState(UNIT_STATE_FOLLOW))
                me->GetMotionMaster()->MoveFollow(owner, me->GetFollowDistance(), me->GetFollowAngle());
        }
        else
            _check -= diff;
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    uint32 _check = 1000;
};

class spell_badlands_companion_action : public SpellScript
{
    PrepareSpellScript(spell_badlands_companion_action);

    Ability const* Definition() const
    {
        for (auto const& ability : Abilities)
            if (ability.Button == m_scriptSpellId || ability.Spell == m_scriptSpellId)
                return &ability;
        return nullptr;
    }

    Creature* ActualActor(Player& player, Ability const& ability) const
    {
        auto const& route = GetRoute(player);
        for (auto const& member : route.Members)
            if (member.Actor == ability.Actor)
                return GetCompanion(player, member);
        return nullptr;
    }

    bool CanAttack(Creature const& actor, Unit const* enemy, float range) const
    {
        return enemy && enemy->IsAlive() && !enemy->GetCharmerOrOwnerPlayerOrPlayerItself() &&
            actor.IsWithinDistInMap(enemy, range) && actor.IsWithinLOSInMap(enemy) && actor.IsValidAttackTarget(enemy);
    }

    Unit* Enemy(Player& player, Creature const& actor, Ability const& ability)
    {
        auto info = sSpellMgr->GetSpellInfo(ability.Spell);
        if (!info)
            return nullptr;
        float const range = info->GetMaxRange(false);
        auto target = GetExplTargetUnit();
        if (!CanAttack(actor, target, range))
            target = player.GetSelectedUnit();
        return CanAttack(actor, target, range) ? target : nullptr;
    }

    bool IsRelay(Ability const& ability) const { return ability.Button != ability.Spell && m_scriptSpellId == ability.Button; }

    SpellCastResult CheckAction()
    {
        auto owner = CompanionOwner(GetCaster());
        auto ability = Definition();
        if (!owner || !ability)
            return SPELL_FAILED_BAD_TARGETS;
        auto actor = ActualActor(*owner, *ability);
        auto const& route = GetRoute(*owner);
        bool const matches = IsRelay(*ability) ? GetCaster()->GetEntry() == route.Members[0].Actor : GetCaster() == actor;
        if (!actor || !matches)
            return SPELL_FAILED_BAD_TARGETS;
        if (ability->Kind == Action::Attack && !Enemy(*owner, *actor, *ability))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Relay()
    {
        auto ability = Definition();
        auto owner = CompanionOwner(GetCaster());
        if (!ability || !owner || !IsRelay(*ability))
            return;
        auto actor = ActualActor(*owner, *ability);
        if (!actor)
            return;
        if (Unit* target = ability->Kind == Action::Attack ? Enemy(*owner, *actor, *ability) : actor)
            actor->CastSpell(target, ability->Spell, false);
    }

    void CreditActualHit()
    {
        auto ability = Definition();
        auto owner = CompanionOwner(GetCaster());
        auto target = GetHitUnit();
        if (!ability || !owner || !target || IsRelay(*ability) || !GetCaster()->ToCreature() || GetCaster()->GetEntry() != ability->Actor)
            return;
        auto actor = GetCaster()->ToCreature();
        bool const applied = ability->Kind == Action::Support ? (target == actor || target == owner) && GetHitAura() :
            !target->GetCharmerOrOwnerPlayerOrPlayerItself() && actor->IsValidAttackTarget(target);
        if (!applied)
            return;
        for (auto const& member : GetRoute(*owner).Members)
            if (member.Actor == ability->Actor && owner->GetQuestStatus(member.Quest) == QUEST_STATUS_INCOMPLETE &&
                !owner->GetQuestObjectiveData(member.Quest, ability->Credit))
                owner->KilledMonsterCredit(ability->Credit);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_badlands_companion_action::CheckAction);
        auto ability = Definition();
        if (ability && IsRelay(*ability))
            AfterCast += SpellCastFn(spell_badlands_companion_action::Relay);
        else
            AfterHit += SpellHitFn(spell_badlands_companion_action::CreditActualHit);
    }
};
}

void AddSC_badlands_companions()
{
    new player_badlands_companions();
    RegisterCreatureAI(npc_badlands_companion);
    RegisterSpellScript(spell_badlands_companion_action);
}
