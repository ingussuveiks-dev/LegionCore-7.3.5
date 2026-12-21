/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* ScriptData
SDName: Azshara
SD%Complete: 0
SDComment: Quest support:
SDCategory: Azshara
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "AchievementMgr.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "DynamicTree.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Containers.h"
#include "Group.h"
#include "Item.h"
#include "LakeshoreSurvey.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 CommandoDrop = 24434;
constexpr uint32 CommandoStone = 36918;
constexpr uint32 CommandoStoneSpawn = 97978;
constexpr uint32 AndorelImage = 36924;

namespace FadeToBlack
{
constexpr uint32 Quest = 24467;
constexpr uint32 Katrana = 36638;
constexpr uint32 KatranaSpawn = 99556;
constexpr uint32 Malicion = 36649;
constexpr uint32 MalicionSpawn = 99550;
constexpr uint32 Kalecgos = 36689;
constexpr uint32 Finisher = 69841;

bool IsActor(Creature const& creature, uint32 entry, uint32 spawn)
{
    return creature.GetEntry() == entry && creature.GetMapId() == 1 && creature.GetDBTableGUIDLow() == spawn;
}
}

struct npc_azshara_fade_malicion : SmartAI
{
    explicit npc_azshara_fade_malicion(Creature* creature) : SmartAI(creature) { }

    void RememberParticipant(Player& player)
    {
        if (Eligible(player))
        {
            _participant = player.GetGUID();
            _attempt = player.GetQuestCancellationReceipt(FadeToBlack::Quest);
        }
    }

    void Reset() override
    {
        ClearParticipant();
        SmartAI::Reset();
    }

    void JustDied(Unit* killer) override
    {
        ClearParticipant();
        SmartAI::JustDied(killer);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        using namespace FadeToBlack;
        if (!spell || spell->Id != Finisher || !IsActor(*me, Malicion, MalicionSpawn))
        {
            SmartAI::SpellHit(caster, spell);
            return;
        }

        auto* summon = caster ? caster->ToTempSummon() : nullptr;
        if (!me->IsAlive() || !summon || summon->GetEntry() != Kalecgos || summon->GetSummonerGUID() != me->GetGUID())
            return;

        ObjectGuid const participant = _participant;
        auto const attempt = _attempt.lock();
        bool const nativeTap = me->IsDamageEnoughForLootingAndReward() && me->GetLootRecipient();
        SmartAI::SpellHit(caster, spell);

        // A genuine player tap already dispatches the normal death credit.
        if (me->IsAlive() || nativeTap || !attempt || attempt->load(std::memory_order_acquire))
            return;

        auto* player = ObjectAccessor::GetPlayer(*me, participant);
        if (!player || !Eligible(*player) || player->GetQuestCancellationReceipt(Quest) != attempt)
            return;

        auto const reward = [this](Player* member)
        {
            if (member && member->IsInWorld() && (member->IsAlive() || !member->GetCorpse()) && me->InSamePhase(member) &&
                member->IsAtGroupRewardDistance(me))
                member->KilledMonsterCredit(FadeToBlack::Malicion, me->GetGUID());
        };
        if (auto* party = player->GetGroup())
            party->BroadcastWorker(reward);
        else
            reward(player);
    }

private:
    ObjectGuid _participant;
    std::weak_ptr<QuestCancellationReceipt const> _attempt;

    bool Eligible(Player const& player) const
    {
        return player.IsInWorld() && player.IsAlive() && me->InSamePhase(&player) && me->IsWithinDistInMap(&player, 30.0f) &&
            player.GetQuestStatus(FadeToBlack::Quest) == QUEST_STATUS_INCOMPLETE;
    }

    void ClearParticipant()
    {
        _participant.Clear();
        _attempt.reset();
    }
};

struct npc_azshara_fade_katrana : SmartAI
{
    explicit npc_azshara_fade_katrana(Creature* creature) : SmartAI(creature) { }

    void JustDied(Unit* killer) override
    {
        using namespace FadeToBlack;
        if (IsActor(*me, Katrana, KatranaSpawn))
        {
            auto* participant = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!participant && me->IsDamageEnoughForLootingAndReward())
                participant = me->GetLootRecipient();
            auto* malicion = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Malicion, MalicionSpawn));
            if (participant && malicion && malicion->IsAlive() && me->InSamePhase(malicion))
                if (auto* ai = dynamic_cast<npc_azshara_fade_malicion*>(malicion->AI()))
                    ai->RememberParticipant(*participant);
        }

        SmartAI::JustDied(killer);
    }
};
constexpr uint32 SummonAndorelImage = 69589;
constexpr uint32 CommandoSceneLifetime = 40000;
constexpr uint32 CommandoSquadSpells[] = {69594, 69595, 69596, 69597, 69598};
constexpr uint32 CommandoSquadEntries[] = {36926, 36927, 36928, 36929, 36930};

Creature* FindCommandoStone(WorldObject const& actor)
{
    return actor.GetMapId() == 1
        ? actor.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, CommandoStone, CommandoStoneSpawn)) : nullptr;
}

bool CanUseCommandoStone(Creature const* stone, Player const* player)
{
    return stone && player && player->IsAlive() && !player->IsSpectator() &&
        player->GetQuestRewardStatus(CommandoDrop) && FindCommandoStone(*player) == stone &&
        player->InSamePhase(stone) && player->IsWithinDistInMap(stone, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(stone);
}

Player* GetCommandoSceneOwner(Creature* image)
{
    auto* summon = image ? image->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != AndorelImage ||
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonAndorelImage)
        return nullptr;
    auto* owner = summon->GetSummoner();
    return owner ? owner->ToPlayer() : nullptr;
}

class npc_azshara_commando_image : public ScriptedAI
{
public:
    explicit npc_azshara_commando_image(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(Welcome, 1500);
        _events.ScheduleEvent(Assemble, 9500);
        _events.ScheduleEvent(Ticker, 11400);
        _events.ScheduleEvent(Patch, 13600);
        _events.ScheduleEvent(Grit, 16700);
        _events.ScheduleEvent(Advance, 19400);
        _events.ScheduleEvent(Remind, 23100);
        _events.ScheduleEvent(Finish, 34000);
    }

    void JustSummoned(Creature* summon) override
    {
        if (std::find(std::begin(CommandoSquadEntries), std::end(CommandoSquadEntries), summon->GetEntry()) != std::end(CommandoSquadEntries))
            summon->SetReactState(REACT_PASSIVE);
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }

    void UpdateAI(uint32 diff) override
    {
        auto* owner = GetCommandoSceneOwner(me);
        if (!owner || !owner->IsAlive() || !owner->GetQuestRewardStatus(CommandoDrop) ||
            !owner->InSamePhase(me) || !owner->IsWithinDistInMap(me, 65.0f))
        {
            FinishScene();
            return;
        }

        _events.Update(diff);
        while (auto eventId = _events.ExecuteEvent())
            switch (eventId)
            {
                case Welcome: Say(*me, 0, *owner); break;
                case Assemble:
                    for (auto spell : CommandoSquadSpells)
                        me->CastSpell(me, spell, true);
                    break;
                case Ticker: SaySquad(36926, *owner); break;
                case Patch: SaySquad(36928, *owner); break;
                case Grit: SaySquad(36930, *owner); break;
                case Advance:
                    Say(*me, 1, *owner);
                    StartAttack(*owner);
                    break;
                case Remind: Say(*me, 2, *owner); break;
                case Finish: FinishScene(); return;
            }
    }

private:
    enum Event { Welcome = 1, Assemble, Ticker, Patch, Grit, Advance, Remind, Finish };

    static void Say(Creature& speaker, uint8 group, Player const& owner)
    {
        sCreatureTextMgr->SendChat(&speaker, group, owner.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    void SaySquad(uint32 entry, Player const& owner)
    {
        if (auto* fighter = _summons.GetCreature(entry))
            Say(*fighter, 0, owner);
    }

    void StartAttack(Player& owner)
    {
        for (auto entry : CommandoSquadEntries)
            if (auto* fighter = _summons.GetCreature(entry))
            {
                fighter->SetReactState(REACT_DEFENSIVE);
                if (auto* lorekeeper = fighter->FindNearestCreature(36849, 24.0f);
                    lorekeeper && fighter->IsValidAttackTarget(lorekeeper) && fighter->IsWithinLOSInMap(lorekeeper))
                    fighter->AI()->AttackStart(lorekeeper);
            }

        // The camp fire uses a private, finite copy at the authored scene's nearby visual anchor.
        auto* anchor = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 34346, 97983));
        if (anchor && me->IsWithinDistInMap(anchor, 25.0f))
            if (auto* fire = me->GetMap()->SummonCreature(34346, anchor->GetPosition(), sSummonPropertiesStore.LookupEntry(64),
                14000, me, ObjectGuid::Empty, 0, 0, owner.GetGUID()))
                fire->CastSpell(fire, 52855, true);
    }

    void FinishScene()
    {
        _summons.DespawnAll();
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    SummonList _summons{me};
};

class spell_azshara_commando_summon : public SpellScript
{
    PrepareSpellScript(spell_azshara_commando_summon);

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* caster = GetCaster();
        bool const summonImage = GetSpellInfo()->Id == SummonAndorelImage;
        auto* owner = summonImage ? caster->ToPlayer() : GetCommandoSceneOwner(caster->ToCreature());
        auto const* stone = FindCommandoStone(*caster);
        if (!owner || !stone || !owner->GetQuestRewardStatus(CommandoDrop) || !owner->IsAlive() ||
            owner->IsSpectator() || !owner->InSamePhase(stone))
            return;
        if (summonImage ? !CanUseCommandoStone(stone, owner) : !owner->IsWithinDistInMap(caster, 65.0f))
            return;

        auto const* effect = GetSpellInfo()->GetEffect(index, DIFFICULTY_NONE);
        auto const* properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
        auto const* destination = GetExplTargetDest();
        if (!properties || !destination)
            return;
        if (summonImage)
            for (auto const& guid : *owner->GetSummonList(AndorelImage))
                if (auto* existing = ObjectAccessor::GetCreature(*owner, guid); GetCommandoSceneOwner(existing) == owner && existing->IsAlive())
                    return;

        if (auto* actor = owner->GetMap()->SummonCreature(effect->MiscValue, *destination, properties, CommandoSceneLifetime,
            caster, stone->GetGUID(), GetSpellInfo()->Id, 0, owner->GetGUID()))
            actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        else
            TC_LOG_WARN("scripts.ai", "Commando Drop: spell %u could not publish actor %u", GetSpellInfo()->Id, effect->MiscValue);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azshara_commando_summon::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_azshara_commando_return : public SpellScript
{
    PrepareSpellScript(spell_azshara_commando_return);

    SpellCastResult CheckReturn()
    {
        auto* target = GetExplTargetUnit();
        auto* player = target ? target->ToPlayer() : nullptr;
        if (!CanUseCommandoStone(GetCaster()->ToCreature(), player) || player->GetVehicle() || player->GetTransport())
            return SPELL_FAILED_BAD_TARGETS;
        return player->isInCombat() ? SPELL_FAILED_AFFECTING_COMBAT : SPELL_CAST_OK;
    }

    void CheckArrivalTarget(SpellEffIndex index)
    {
        if (CheckReturn() != SPELL_CAST_OK)
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_azshara_commando_return::CheckReturn);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_commando_return::CheckArrivalTarget, EFFECT_0, SPELL_EFFECT_TELEPORT_L);
    }
};

class spell_azshara_jarrodenus_hadouken : public SpellScript
{
    PrepareSpellScript(spell_azshara_jarrodenus_hadouken);

    bool Load() override
    {
        auto const* commander = GetCaster()->ToCreature();
        return commander && commander->GetMapId() == 1 && commander->GetEntry() == 36884 && commander->GetDBTableGUIDLow() == 97961;
    }

    void AnnounceCharge()
    {
        sCreatureTextMgr->SendChat(GetCaster()->ToCreature(), 2);
    }

    void AnnounceRelease()
    {
        sCreatureTextMgr->SendChat(GetCaster()->ToCreature(), 3);
    }

    void Register() override
    {
        BeforeStartCast += SpellCastFn(spell_azshara_jarrodenus_hadouken::AnnounceCharge);
        AfterCast += SpellCastFn(spell_azshara_jarrodenus_hadouken::AnnounceRelease);
    }
};

struct RavencrestSister
{
    uint32 Entry;
    uint32 Spawn;
    uint32 StoneEntry;
    uint32 StoneSpawn;
    uint32 ClickSpell;
    uint32 Empowerment;
    uint32 Shield;
    uint32 NormalTemplate;
};

constexpr uint32 SistersOfTheSea = 14295;
constexpr RavencrestSister RavencrestSisters[] = {
    {35880, 98786, 35892, 98785, 68259, 68255, 46933, 35884},
    {35881, 98782, 35968, 98798, 68262, 68266, 68268, 35883}
};

bool IsRavencrestActor(Creature const* actor, uint32 entry, uint32 spawn)
{
    return actor && actor->IsInWorld() && actor->GetMapId() == 1 && actor->GetEntry() == entry && actor->GetDBTableGUIDLow() == spawn;
}

class npc_azshara_ravencrest_sister : public SmartAI
{
public:
    explicit npc_azshara_ravencrest_sister(Creature* creature) : SmartAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_disrupted || !me->IsAlive() || me->IsInEvadeMode())
            return;
        if (_channelCheck > diff)
        {
            _channelCheck -= diff;
            return;
        }
        _channelCheck = 1000;
        for (auto const& route : RavencrestSisters)
            if (IsRavencrestActor(me, route.Entry, route.Spawn))
                if (auto* stone = FindStone(route); stone && stone->IsAlive() && me->InSamePhase(stone) &&
                    !me->HasAura(route.Empowerment, stone->GetGUID()) && !stone->HasUnitState(UNIT_STATE_CASTING))
                    stone->CastSpell(me, route.Empowerment, true);
    }

    void Reset() override
    {
        SmartAI::Reset();
        RestoreStone();
    }

    void JustReachedHome() override
    {
        SmartAI::JustReachedHome();
        RestoreStone();
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override
    {
        if (_disrupted)
            damage = uint32(damage * _damageScale);
        SmartAI::DamageDealt(victim, damage, type);
    }

    void Disrupt(RavencrestSister const& route, Creature& stone, Player& player)
    {
        if (_disrupted || !me->IsAlive() || me->IsInEvadeMode() || !me->InSamePhase(&player) || !me->IsValidAttackTarget(&player))
            return;
        auto const* normal = sObjectMgr->GetCreatureTemplate(route.NormalTemplate);
        auto const* empowered = me->GetCreatureTemplate();
        if (!normal || empowered->HpMulti <= 0.0f || empowered->dmg_multiplier <= 0.0f)
            return;

        _disrupted = true;
        stone.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        stone.InterruptNonMeleeSpells(false, route.Empowerment);
        me->RemoveAurasDueToSpell(route.Empowerment);
        me->RemoveAurasDueToSpell(route.Shield);
        _healthReduction = 100.0f * (std::min(1.0f, normal->HpMulti / empowered->HpMulti) - 1.0f);
        _damageScale = std::min(1.0f, normal->dmg_multiplier / empowered->dmg_multiplier);
        ApplyHealthChange(true);
        Talk(1);
        if (!me->isInCombat())
            AttackStart(&player);
    }

private:
    Creature* FindStone(RavencrestSister const& route) const
    {
        return me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.StoneEntry, route.StoneSpawn));
    }

    void ApplyHealthChange(bool apply)
    {
        double const health = me->GetHealthPct() / 100.0;
        me->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_PCT, _healthReduction, apply);
        if (me->IsAlive())
            me->SetHealth(std::max<uint64>(1, uint64(std::round(me->GetMaxHealth() * health))));
    }

    void RestoreStone()
    {
        if (!_disrupted)
            return;
        ApplyHealthChange(false);
        _disrupted = false;
        _channelCheck = 0;
        for (auto const& route : RavencrestSisters)
            if (IsRavencrestActor(me, route.Entry, route.Spawn))
            {
                if (auto* stone = FindStone(route))
                    stone->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                if (!me->HasAura(route.Shield))
                    me->CastSpell(me, route.Shield, true);
            }
    }

    float _healthReduction = 0.0f;
    float _damageScale = 1.0f;
    uint32 _channelCheck = 0;
    bool _disrupted = false;
};

class spell_azshara_disrupt_ravencrest_stone : public SpellScript
{
    PrepareSpellScript(spell_azshara_disrupt_ravencrest_stone);

    RavencrestSister const* FindRoute()
    {
        for (auto const& route : RavencrestSisters)
            if (GetSpellInfo()->Id == route.ClickSpell)
                return &route;
        return nullptr;
    }

    bool CanClick(RavencrestSister const& route, Player* player, Creature* stone) const
    {
        return player && player->IsAlive() && player->GetQuestStatus(SistersOfTheSea) == QUEST_STATUS_INCOMPLETE &&
            IsRavencrestActor(stone, route.StoneEntry, route.StoneSpawn) && stone->IsAlive() &&
            stone->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && player->InSamePhase(stone) &&
            player->IsWithinDistInMap(stone, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(stone);
    }

    SpellCastResult CheckCast()
    {
        auto const* route = FindRoute();
        auto* stone = ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
        return route && CanClick(*route, GetCaster()->ToPlayer(), stone) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Disrupt(SpellEffIndex)
    {
        auto const* route = FindRoute();
        auto* player = GetCaster()->ToPlayer();
        auto* stone = ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
        auto* sister = GetHitCreature();
        if (route && CanClick(*route, player, stone) && IsRavencrestActor(sister, route->Entry, route->Spawn))
            if (auto* ai = dynamic_cast<npc_azshara_ravencrest_sister*>(sister->AI()))
                ai->Disrupt(*route, *stone, *player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_azshara_disrupt_ravencrest_stone::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_disrupt_ravencrest_stone::Disrupt, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

struct npc_lakeshore_surveyor : SmartAI
{
    explicit npc_lakeshore_surveyor(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !me->HasQuestObjectScope() || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != LakeshoreSurvey::SummonSurveyor)
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        // A newly called surveyor replaces this player's previous attempt at a station.
        GuidList const surveyors = *player->GetSummonList(LakeshoreSurvey::Surveyor);
        for (auto const& guid : surveyors)
            if (guid != me->GetGUID())
                if (auto* previous = me->GetMap()->GetCreature(guid); previous && previous->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
                {
                    GuidList const shades = *previous->GetSummonList(LakeshoreSurvey::Shade);
                    for (auto const& shadeGuid : shades)
                        if (auto* shade = me->GetMap()->GetCreature(shadeGuid); shade && shade->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
                            shade->DespawnOrUnsummon();
                    previous->DespawnOrUnsummon();
                }
        SmartAI::IsSummonedBy(summoner);
    }

    bool CanStartStation()
    {
        Player* owner = ActiveOwner();
        if (!owner || me->HasUnitState(UNIT_STATE_CASTING))
            return false;
        for (uint32 textGroup = 0; textGroup < 4; ++textGroup)
            if (GetScript()->IsTextPending(textGroup, LakeshoreSurvey::Surveyor))
                return false;

        Creature const* equipment = me->FindNearestCreature(LakeshoreSurvey::Equipment, 10.0f);
        uint32 const marker = MarkFor(equipment);
        return marker && !owner->GetQuestObjectiveData(LakeshoreSurvey::Quest, marker);
    }

    bool CanRecordStation(uint32 marker) const
    {
        Player* owner = ActiveOwner();
        return owner && _marker == marker && _measurementFinished && StationInRange() &&
            !owner->GetQuestObjectiveData(LakeshoreSurvey::Quest, marker);
    }

    void FinishMeasurement(Unit const* equipment)
    {
        _measurementFinished = equipment && equipment->GetGUID() == _equipment && ActiveOwner() && StationInRange();
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell && spell->Id == LakeshoreSurvey::Surveying)
        {
            _equipment.Clear();
            _marker = 0;
            _pulses = 0;
            _measurementFinished = false;
            auto const* equipment = target ? target->ToCreature() : nullptr;
            uint32 const marker = MarkFor(equipment);
            if (Player* owner = ActiveOwner(); owner && marker && !owner->GetQuestObjectiveData(LakeshoreSurvey::Quest, marker))
            {
                _equipment = equipment->GetGUID();
                _marker = marker;
            }
        }
        else if (spell && spell->Id == LakeshoreSurvey::SurveyPulse && target && target->GetGUID() == _equipment)
        {
            if (!ActiveOwner() || !StationInRange())
                _equipment.Clear();
            else if (++_pulses == 2 || _pulses == 6 || _pulses == 10)
                me->CastSpell(me, LakeshoreSurvey::SummonShade, true);
        }
        SmartAI::SpellHitTarget(target, spell);
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (summon->GetEntry() == LakeshoreSurvey::Shade && summon->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
            summon->AI()->AttackStart(me);
    }

private:
    uint32 MarkFor(Creature const* equipment) const
    {
        if (!equipment || !equipment->IsAlive() || equipment->GetEntry() != LakeshoreSurvey::Equipment ||
            equipment->GetMapId() != LakeshoreSurvey::MapId || equipment->GetAreaId() != LakeshoreSurvey::Area)
            return 0;
        switch (equipment->GetDBTableGUIDLow())
        {
            case 98228: return 35488;
            case 98625: return 35487;
            case 98370: return 35489;
            default: return 0;
        }
    }

    Player* ActiveOwner() const
    {
        Unit* summoner = me->GetAnyOwner();
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        auto const scope = me->GetQuestObjectScope().lock();
        return owner && owner->IsAlive() && owner->GetQuestStatus(LakeshoreSurvey::Quest) == QUEST_STATUS_INCOMPLETE &&
            scope && !scope->Cancelled && scope->Owner == owner->GetGUID() && me->IsWithinDistInMap(owner, 20.0f) ? owner : nullptr;
    }

    bool StationInRange() const
    {
        Creature const* equipment = me->GetMap()->GetCreature(_equipment);
        return equipment && equipment->IsAlive() && me->IsWithinDistInMap(equipment, 10.0f) && me->IsWithinLOSInMap(equipment);
    }

    ObjectGuid _equipment;
    uint32 _marker = 0;
    uint32 _pulses = 0;
    bool _measurementFinished = false;
};

class condition_lakeshore_survey_station : public ConditionScript
{
public:
    condition_lakeshore_survey_station() : ConditionScript("condition_lakeshore_survey_station") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* base = source.mConditionTargets[1];
        auto* creature = base ? base->ToCreature() : nullptr;
        auto* surveyor = creature ? dynamic_cast<npc_lakeshore_surveyor*>(creature->AI()) : nullptr;
        return surveyor && (condition->ConditionValue1 == LakeshoreSurvey::Equipment
            ? surveyor->CanStartStation() : surveyor->CanRecordStation(condition->ConditionValue1));
    }
};

class spell_lakeshore_surveying : public AuraScript
{
    PrepareAuraScript(spell_lakeshore_surveying);

    void Finish(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        auto* surveyor = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (auto* ai = surveyor ? dynamic_cast<npc_lakeshore_surveyor*>(surveyor->AI()) : nullptr)
            ai->FinishMeasurement(GetTarget());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_lakeshore_surveying::Finish, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

constexpr uint32 TrialOfFire = 14300;
constexpr uint32 TrialOfFireObjective = 266688;
constexpr uint32 TrialOfFireCredit = 34773;
constexpr uint32 TrialFireRune = 34774;
constexpr uint32 TrialFireController = 146770988;
constexpr uint32 FireWarning = 66189;
constexpr uint32 FlameStrike = 66190;
constexpr uint32 FireDancing = 66212;
constexpr uint32 FireFizzle = 66222;
constexpr uint32 FirePuzzleCredit = 68648;
constexpr uint32 FireTrialArea = 4799;
constexpr uint32 FireTrialAchievement = 5448;
constexpr uint32 FireTrialAchievementLeaf = 15063;
constexpr float FireRuneRadius = 5.0f;

bool HasFireTrialAchievement(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(FireTrialAchievement, player.GetGUIDLow());
}

void ResetFireTrialProgress(Player& player)
{
    if (!HasFireTrialAchievement(player))
        if (auto const* criterion = sAchievementMgr->GetCriteriaTree(FireTrialAchievementLeaf))
            player.GetAchievementMgr()->RemoveCriteriaProgress(criterion);

    if (player.GetQuestStatus(TrialOfFire) != QUEST_STATUS_INCOMPLETE)
        return;

    Quest const* quest = sQuestDataStore->GetQuestTemplate(TrialOfFire);
    if (!quest)
        return;

    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.ID == TrialOfFireObjective && player.GetQuestObjectiveData(quest, objective.StorageIndex))
        {
            player.SetQuestObjectiveData(quest, &objective, 0);
            player.SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 0);
            return;
        }
}

bool IsFireTrialRune(Creature const& rune)
{
    return rune.GetEntry() == TrialFireRune && rune.GetMapId() == 1 && rune.GetAreaId() == FireTrialArea && rune.GetCreatureData();
}

bool CanDanceInFireTrial(Player& player)
{
    return player.IsInWorld() && player.GetMapId() == 1 && player.GetAreaId() == FireTrialArea &&
        player.IsAlive() && player.CanContact() && !player.isGameMaster() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.IsFlying() && !player.isInFlight() && !player.GetVehicle();
}

void ClearFireTrialStreak(Player& player)
{
    if (player.HasAura(FireDancing, player.GetGUID()))
        player.RemoveAurasDueToSpell(FireDancing, player.GetGUID());
    else
        ResetFireTrialProgress(player);
}

struct npc_azshara_trial_of_fire : ScriptedAI
{
    explicit npc_azshara_trial_of_fire(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _runes.clear();
        _timer = 2000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetDBTableGUIDLow() != TrialFireController || !IsFireTrialRune(*me))
            return;

        if (diff < _timer)
        {
            _timer -= diff;
            return;
        }

        if (_runes.empty())
            Warn();
        else
            ResolveBurst();
    }

private:
    std::vector<Creature*> FindRunes()
    {
        std::list<Creature*> nearby;
        GetCreatureListWithEntryInGrid(nearby, me, TrialFireRune, 55.0f);
        std::vector<Creature*> runes;
        for (Creature* rune : nearby)
            if (IsFireTrialRune(*rune) && rune->IsAlive() && rune->InSamePhase(me))
                runes.push_back(rune);
        if (std::find(runes.begin(), runes.end(), me) == runes.end())
            runes.push_back(me);
        return runes;
    }

    void Warn()
    {
        auto runes = FindRunes();
        // Wait until the original rune field is loaded so none can be
        // misclassified as safe while its actual warning is missing.
        if (runes.size() != 13)
        {
            _timer = 2000;
            return;
        }

        Trinity::Containers::RandomShuffle(runes);
        for (Creature* rune : runes)
        {
            if (_runes.size() < BurningRunes)
                rune->CastSpell(rune, FireWarning, true);
            _runes.push_back(rune->GetGUID());
        }
        _timer = 4000;
    }

    void ResolveBurst()
    {
        auto nearby = FindRunes();
        std::vector<Creature*> runes;
        for (ObjectGuid guid : _runes)
        {
            auto rune = std::find_if(nearby.begin(), nearby.end(), [guid](Creature const* candidate) { return candidate->GetGUID() == guid; });
            if (rune == nearby.end())
            {
                _runes.clear();
                _timer = 2000;
                return;
            }
            runes.push_back(*rune);
        }

        for (size_t i = 0; i < runes.size(); ++i)
        {
            Creature* rune = runes[i];
            if (i < BurningRunes)
                rune->CastSpell(rune->GetPositionX(), rune->GetPositionY(), rune->GetPositionZ(), FlameStrike, true);
            else
                rune->CastSpell(rune, FireFizzle, true);
        }

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 55.0f);
        for (Player* player : players)
        {
            bool const needsQuest = player->GetQuestStatus(TrialOfFire) == QUEST_STATUS_INCOMPLETE;
            bool const needsMedal = !HasFireTrialAchievement(*player);
            Aura const* dancing = player->GetAura(FireDancing, player->GetGUID());
            if (!dancing && ((!needsQuest && !needsMedal) || player->GetAreaId() != FireTrialArea))
                continue;

            bool inFlame = false;
            Creature* safeRune = nullptr;
            for (size_t i = 0; i < runes.size(); ++i)
            {
                Creature* rune = runes[i];
                if (!rune->InSamePhase(player) || player->GetExactDist(rune) > FireRuneRadius)
                    continue;
                if (i < BurningRunes)
                    inFlame = true;
                else if (!safeRune)
                    safeRune = rune;
            }

            // Check the whole burst before credit so overlapping runes never
            // grant stacks for standing inside a flame, or two for one pulse.
            if (!CanDanceInFireTrial(*player) || inFlame || !safeRune)
            {
                ClearFireTrialStreak(*player);
                continue;
            }

            if (!needsQuest && !needsMedal)
                continue;

            uint8 stacks = dancing ? dancing->GetStackAmount() : 0;
            if (!dancing || (needsQuest && stacks != player->GetQuestObjectiveData(TrialOfFire, TrialOfFireCredit)))
            {
                ClearFireTrialStreak(*player);
                stacks = 0;
            }

            // Use an actual Fire Dancing hit for the native achievement criteria.
            safeRune->CastSpell(player, FireDancing, true, nullptr, nullptr, player->GetGUID());
            dancing = player->GetAura(FireDancing, player->GetGUID());
            if (!dancing || dancing->GetStackAmount() != stacks + 1)
            {
                ClearFireTrialStreak(*player);
                continue;
            }
            if (needsQuest)
                player->CastSpell(player, FirePuzzleCredit, true);
        }

        _runes.clear();
        _timer = 2000;
    }

    static constexpr size_t BurningRunes = 8;
    std::vector<ObjectGuid> _runes;
    uint32 _timer = 2000;
};

class spell_azshara_trial_fire_fizzle : public SpellScript
{
    PrepareSpellScript(spell_azshara_trial_fire_fizzle);

    void PreventDuplicateDancing(SpellEffIndex effIndex)
    {
        if (Creature* rune = GetCaster()->ToCreature())
            if (IsFireTrialRune(*rune))
                PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_azshara_trial_fire_fizzle::PreventDuplicateDancing, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_azshara_trial_fire_fizzle::PreventDuplicateDancing, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

class spell_azshara_trial_fire_dancing : public AuraScript
{
    PrepareAuraScript(spell_azshara_trial_fire_dancing);

    void ResetStreak(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (GetCasterGUID() == player->GetGUID())
                ResetFireTrialProgress(*player);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azshara_trial_fire_dancing::ResetStreak, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_azshara_trial_fire_safe_wave : public SpellScript
{
    PrepareSpellScript(spell_azshara_trial_fire_safe_wave);

    void SelectDancer(std::list<WorldObject*>& targets)
    {
        Creature const* rune = GetCaster()->ToCreature();
        if (!rune || !IsFireTrialRune(*rune))
            return;

        Unit* original = GetOriginalCaster();
        Player* player = original ? original->ToPlayer() : nullptr;
        // The controller already resolves overlap for the full rune field.
        // Keep this native hit on the participant it selected.
        targets.remove_if([rune, player](WorldObject const* target)
        {
            return !player || target != player || !CanDanceInFireTrial(*player) ||
                !rune->InSamePhase(player) || rune->GetExactDist(player) > FireRuneRadius;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_trial_fire_safe_wave::SelectDancer, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_azshara_trial_flame_strike : public SpellScript
{
    PrepareSpellScript(spell_azshara_trial_flame_strike);

    void InterruptDancer()
    {
        Creature const* rune = GetCaster()->ToCreature();
        Player* player = GetHitPlayer();
        if (rune && IsFireTrialRune(*rune) && player && player->GetAreaId() == FireTrialArea)
            ClearFireTrialStreak(*player);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_azshara_trial_flame_strike::InterruptDancer);
    }
};

namespace FrostTrial
{
constexpr uint32 Area = 5333, QuestId = 24478, Objective = 267612, Credit = 35076;
constexpr uint32 Achievement = 5546, CriterionTree = 18395;
constexpr uint32 Orb = 195651, Rune = 195345, Eye = 35064;
constexpr uint32 Essence = 68189, PuzzleCredit = 68649, RemoveEssence = 69888;
constexpr uint32 Frostburn = 66731, FrostburnAura = 66748, ChilledGround = 66757, BreathVisual = 47842;
constexpr uint32 SummonBurst = 66746, Burst = 66743;
constexpr float TrapReach = 2.0f;

bool IsEye(Creature const* creature)
{
    if (!creature || creature->GetEntry() != Eye || creature->GetMapId() != 1)
        return false;
    uint32 const spawn = creature->GetDBTableGUIDLow();
    return spawn >= 770420 && spawn <= 770422;
}

bool CanParticipate(Player* player)
{
    // The original challenge allows mounted and airborne players who pass
    // within reach of an orb. A taxi or vehicle cannot take part in the trial.
    return player && player->IsInWorld() && player->IsAlive() && player->CanContact() && player->GetMapId() == 1 &&
        player->GetAreaId() == Area && !player->isGameMaster() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && !player->isInFlight() && !player->GetVehicle();
}

bool HasAchievement(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(Achievement, player.GetGUIDLow());
}

void ResetCleanStreak(Player& player)
{
    if (HasAchievement(player))
        return;
    auto achievements = player.GetAchievementMgr();
    auto const* progress = achievements->GetCriteriaProgressMap();
    auto const streak = progress->find(CriterionTree);
    if (streak != progress->end() && streak->second.Counter)
        if (auto const* criterion = sAchievementMgr->GetCriteriaTree(CriterionTree))
            achievements->RemoveCriteriaProgress(criterion);
}

void SetQuestEssences(Player& player, uint8 count)
{
    if (player.GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
        return;
    Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    if (!quest)
        return;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.ID == Objective && player.GetQuestObjectiveData(quest, objective.StorageIndex) != count)
        {
            player.SetQuestObjectiveData(quest, &objective, count);
            player.SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, count);
            return;
        }
}

void ClearEssences(Player& player)
{
    if (player.HasAura(Essence, player.GetGUID()))
    {
        player.RemoveAurasDueToSpell(Essence, player.GetGUID());
        return;
    }
    ResetCleanStreak(player);
    SetQuestEssences(player, 0);
}

bool IsTrialTrap(GameObject const& object)
{
    auto const* placement = object.GetGOData();
    return placement && placement->mapid == 1 && placement->areaId == Area && object.GetGoType() == GAMEOBJECT_TYPE_TRAP &&
        ((object.GetEntry() == Orb && object.GetGOInfo()->trap.spell == Essence) ||
            (object.GetEntry() == Rune && object.GetGOInfo()->trap.spell == SummonBurst));
}

struct go_azshara_frost_trial_trap : GameObjectAI
{
    explicit go_azshara_frost_trial_trap(GameObject* object) : GameObjectAI(object) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!IsTrialTrap(*go) || go->getLootState() != GO_READY || !go->isSpawned())
            return;
        std::list<Player*> nearby;
        go->GetPlayerListInGrid(nearby, TrapReach);
        nearby.sort([this](Player const* left, Player const* right)
        {
            return go->GetExactDist(left) < go->GetExactDist(right);
        });
        for (Player* player : nearby)
            if (Activate(*player))
                return;
    }

    bool GossipUse(Player* player) override
    {
        if (!IsTrialTrap(*go))
            return false;
        if (player)
            Activate(*player);
        return true;
    }

private:
    bool Activate(Player& player)
    {
        if (!CanParticipate(&player) || go->getLootState() != GO_READY || !go->isSpawned() || !go->InSamePhase(&player) ||
            go->GetExactDist(&player) > TrapReach || !player.canSeeOrDetect(go))
            return false;

        if (go->GetEntry() == Rune)
        {
            if (player.IsFalling() || player.IsFlying() || player.GetKnockBackTime() || player.HasUnitState(UNIT_STATE_ROOT) ||
                go->CastSpell(&player, SummonBurst) != SPELL_CAST_OK)
                return false;
            go->SetLootState(GO_JUST_DEACTIVATED, &player);
            return true;
        }

        bool const needsQuest = player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
        if (!needsQuest && HasAchievement(player))
            return false;

        Aura const* aura = player.GetAura(Essence, player.GetGUID());
        uint8 stacks = aura ? aura->GetStackAmount() : 0;
        if (!aura || (needsQuest && player.GetQuestObjectiveData(QuestId, Credit) != stacks))
        {
            ClearEssences(player);
            stacks = 0;
        }
        if (go->CastSpell(&player, Essence) != SPELL_CAST_OK)
            return false;
        aura = player.GetAura(Essence, player.GetGUID());
        if (!aura || aura->GetStackAmount() < stacks || (aura->GetStackAmount() == stacks && stacks < 20))
            return false;

        // A hit still counts for the uninterrupted criterion when a prior
        // Frostburn reset that criterion without removing every aura stack.
        if (needsQuest && aura->GetStackAmount() > stacks)
            player.CastSpell(&player, PuzzleCredit, true);
        go->SetLootState(GO_JUST_DEACTIVATED, &player);
        return true;
    }
};

struct npc_azshara_frost_eye : PassiveAI
{
    explicit npc_azshara_frost_eye(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (!IsEye(me))
            return;
        if (!me->HasAura(FrostburnAura) && me->CastSpell(me, FrostburnAura, true) == SPELL_CAST_OK)
            me->CastSpell(me, BreathVisual, true);
        if (!me->GetDynObject(ChilledGround))
            me->CastSpell(me, ChilledGround, true);

        // The placed Eyes' old timed list advanced one radian every two
        // seconds. Interpolate the same rate so the cone sweeps the field.
        _elapsed += diff;
        if (_elapsed >= 200)
        {
            me->SetFacingTo(Position::NormalizeOrientation(me->GetOrientation() + float(_elapsed) / 2000.0f));
            _elapsed = 0;
        }
    }

    uint32 _elapsed = 0;
};

struct npc_azshara_frost_burst : PassiveAI
{
    explicit npc_azshara_frost_burst(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonBurst && CanParticipate(player))
            me->CastSpell(player, Burst, true);
    }
};

class spell_azshara_frost_burst : public SpellScript
{
    PrepareSpellScript(spell_azshara_frost_burst);

    void ChooseJumper(std::list<WorldObject*>& targets)
    {
        auto* bunny = GetCaster()->ToTempSummon();
        if (!bunny || bunny->GetEntry() != Credit || bunny->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonBurst)
            return;
        Unit* owner = bunny->GetSummoner();
        targets.remove_if([owner](WorldObject const* target) { return !owner || target != owner; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_frost_burst::ChooseJumper, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_azshara_frost_essence : public AuraScript
{
    PrepareAuraScript(spell_azshara_frost_essence);

    void LoseStreak(AuraEffect const*, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (player && player->GetGUID() == GetCasterGUID())
        {
            ResetCleanStreak(*player);
            SetQuestEssences(*player, 0);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azshara_frost_essence::LoseStreak, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_azshara_frost_pickup : public SpellScript
{
    PrepareSpellScript(spell_azshara_frost_pickup);

    void ChooseRecipient(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->GetMapId() != 1 || GetCaster()->GetAreaId() != Area)
            return;
        Unit* original = GetOriginalCaster();
        Player* player = original ? original->ToPlayer() : nullptr;
        targets.remove_if([player](WorldObject const* target)
        {
            return !CanParticipate(player) || target != player;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_frost_pickup::ChooseRecipient, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_azshara_frostburn : public SpellScript
{
    PrepareSpellScript(spell_azshara_frostburn);

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({RemoveEssence}); }

    void ChooseTargets(std::list<WorldObject*>& targets)
    {
        if (IsEye(GetCaster()->ToCreature()))
            targets.remove_if([](WorldObject* target) { return !CanParticipate(target->ToPlayer()); });
    }

    void TriggerLoss(SpellEffIndex effect)
    {
        auto* eye = GetCaster()->ToCreature();
        if (!IsEye(eye))
            return;
        PreventHitDefaultEffect(effect);
        if (Player* player = GetHitPlayer(); CanParticipate(player))
            player->CastSpell(player, RemoveEssence, true, nullptr, nullptr, eye->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_frostburn::ChooseTargets, EFFECT_0, TARGET_UNIT_CONE_ENEMY_24);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_frostburn::ChooseTargets, EFFECT_1, TARGET_UNIT_CONE_ENEMY_24);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_frostburn::TriggerLoss, EFFECT_1, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_azshara_frost_essence_loss : public SpellScript
{
    PrepareSpellScript(spell_azshara_frost_essence_loss);

    void LoseOne(SpellEffIndex)
    {
        Unit* original = GetOriginalCaster();
        Player* player = GetHitPlayer();
        if (!CanParticipate(player) || player != GetCaster() || !original || !IsEye(original->ToCreature()))
            return;
        ResetCleanStreak(*player);
        if (Aura* aura = player->GetAura(Essence, player->GetGUID()))
        {
            uint8 const remaining = aura->GetStackAmount() - 1;
            aura->ModStackAmount(-1, AURA_REMOVE_BY_ENEMY_SPELL);
            SetQuestEssences(*player, remaining);
        }
        else
            SetQuestEssences(*player, 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azshara_frost_essence_loss::LoseOne, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
}

namespace ShadowTrial
{
constexpr uint32 Area = 4800, QuestId = 24479, Objective = 267457, Credit = 36345;
constexpr uint32 Achievement = 5547, CriterionTree = 18642, Required = 20;
constexpr uint32 Crystal = 201597, CrystalSpawn = 25663459, Rune = 195661, Soul = 35913;
constexpr uint32 Start = 69872, Pursuit = 69863, Missile = 69881, SummonSoul = 68233, Properties = 66;
constexpr uint32 Trap = 68242, Bait = 69862, Consume = 69883, PuzzleCredit = 68651;
constexpr float RuneReach = 2.0f;
constexpr float SoulReach = 1.5f;

// Original perimeter positions from the local 3633700 spawn sequence.
Position const SoulOrigins[] =
{
    {4338.77f, -5107.39f, 335.514f, 0.5702f}, {4341.06f, -5039.91f, 335.514f, 5.4445f},
    {4357.00f, -5116.00f, 335.514f, 0.8120f}, {4323.13f, -5067.88f, 335.514f, 5.9350f},
    {4346.39f, -5111.60f, 335.514f, 0.5040f}, {4327.33f, -5081.81f, 335.514f, 0.4306f},
    {4330.53f, -5054.19f, 335.514f, 5.8810f}, {4334.97f, -5099.77f, 335.514f, 0.2890f},
    {4321.73f, -5077.54f, 335.514f, 0.0025f},
};

struct Attempt
{
    std::shared_ptr<QuestObjectScope> Scope = std::make_shared<QuestObjectScope>();
    std::shared_ptr<QuestCancellationReceipt const> Quest;
    std::size_t NextOrigin = 0;
    bool Finished = false;
};

bool CanPlay(Player* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->CanContact() && player->GetMapId() == 1 &&
        player->GetAreaId() == Area && !player->isGameMaster() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && !player->isInFlight() && !player->GetVehicle();
}

bool HasMedal(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(Achievement, player.GetGUIDLow());
}

void ResetCleanStreak(Player& player)
{
    if (HasMedal(player))
        return;
    auto achievements = player.GetAchievementMgr();
    auto const* progress = achievements->GetCriteriaProgressMap();
    auto const streak = progress->find(CriterionTree);
    if (streak != progress->end() && streak->second.Counter)
        if (auto const* criterion = sAchievementMgr->GetCriteriaTree(CriterionTree))
            achievements->RemoveCriteriaProgress(criterion);
}

bool IsCurrent(Player* player, std::shared_ptr<Attempt> const& attempt)
{
    return attempt && !attempt->Scope->Cancelled && CanPlay(player) && attempt->Scope->Owner == player->GetGUID() &&
        (!attempt->Quest || (!attempt->Quest->load(std::memory_order_acquire) &&
            player->GetQuestCancellationReceipt(QuestId) == attempt->Quest));
}

bool IsRune(GameObject const* rune)
{
    if (!rune || rune->GetMapId() != 1 || rune->GetEntry() != Rune || !rune->isSpawned())
        return false;
    uint32 const spawn = rune->GetDBTableGUIDLow();
    return spawn >= 25663664 && spawn <= 25663694;
}

class spell_azshara_shadow_pursuit : public AuraScript
{
    PrepareAuraScript(spell_azshara_shadow_pursuit);

public:
    std::shared_ptr<Attempt> Run;

private:
    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({Missile, SummonSoul}); }

    void Launch(const AuraEffect*)
    {
        PreventDefaultAction();
        Player* player = GetTarget()->ToPlayer();
        if (!IsCurrent(player, Run))
        {
            Remove(AURA_REMOVE_BY_CANCEL);
            return;
        }

        for (std::size_t n = 0; n < std::size(SoulOrigins); ++n)
        {
            Position const& origin = SoulOrigins[Run->NextOrigin++ % std::size(SoulOrigins)];
            if (player->GetExactDist(&origin) > 80.0f)
                continue;
            SpellCastTargets targets;
            targets.SetDst(origin);
            TriggerCastData trigger;
            trigger.triggerFlags = TRIGGERED_FULL_MASK;
            player->CastSpell(targets, sSpellMgr->GetSpellInfo(Missile), nullptr, trigger);
            return;
        }
    }

    void CloseRun(AuraEffect const*, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!Run || !player)
            return;
        auto const souls = Run->Scope->Cancel();
        if (Map* map = player->FindMap())
            for (ObjectGuid const& guid : souls)
                if (Creature* soul = map->GetCreature(guid))
                    if (auto* summon = soul->ToTempSummon())
                        summon->UnSummon();
        if (!Run->Finished)
        {
            player->RemoveAurasDueToSpell(Bait, player->GetGUID());
            ResetCleanStreak(*player);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_azshara_shadow_pursuit::Launch, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_azshara_shadow_pursuit::CloseRun, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

spell_azshara_shadow_pursuit* PursuitScript(Player& player)
{
    if (Aura* aura = player.GetAura(Pursuit, player.GetGUID()))
        for (AuraScript* script : aura->m_loadedScripts)
            if (auto* pursuit = dynamic_cast<spell_azshara_shadow_pursuit*>(script))
                return pursuit;
    return nullptr;
}

std::shared_ptr<Attempt> CurrentRun(Player* player)
{
    if (player)
        if (auto const* script = PursuitScript(*player); script && IsCurrent(player, script->Run))
            return script->Run;
    return {};
}

bool CanTouchCrystal(GameObject const& crystal, Player* player)
{
    return CanPlay(player) && crystal.GetMapId() == 1 && crystal.GetEntry() == Crystal && crystal.GetDBTableGUIDLow() == CrystalSpawn &&
        crystal.isSpawned() && !crystal.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        player->canSeeOrDetect(&crystal) && crystal.IsWithinDistInMap(player, crystal.GetInteractionDistance()) &&
        crystal.IsWithinLOSInMap(player);
}

struct go_azshara_shadow_trial : GameObjectAI
{
    explicit go_azshara_shadow_trial(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (IsRune(go))
            return true;
        if (go->GetMapId() != 1 || go->GetEntry() != Crystal || go->GetDBTableGUIDLow() != CrystalSpawn)
            return false;
        if (CanTouchCrystal(*go, player) && !CurrentRun(player))
            player->CastSpell(player, Start, true);
        return true;
    }

    bool GossipHello(Player* player, bool isUse) override { return !isUse && GossipUse(player); }
};

class spell_azshara_shadow_begin : public SpellScript
{
    PrepareSpellScript(spell_azshara_shadow_begin);

    void Begin(SpellEffIndex effect)
    {
        auto* player = GetHitPlayer();
        if (!player || player != GetCaster() || player->GetMapId() != 1)
            return;
        auto const* crystal = player->GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Crystal, CrystalSpawn));
        if (player->GetAreaId() != Area)
            return;
        PreventHitDefaultEffect(effect);
        if (!crystal || !CanTouchCrystal(*crystal, player) || CurrentRun(player) ||
            (player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE && HasMedal(*player)))
            return;

        player->RemoveAurasDueToSpell(Pursuit, player->GetGUID());
        player->RemoveAurasDueToSpell(Bait, player->GetGUID());
        ResetCleanStreak(*player);
        if (player->CastSpell(player, Pursuit, true) != SPELL_CAST_OK)
            return;
        if (auto* script = PursuitScript(*player))
        {
            auto attempt = std::make_shared<Attempt>();
            attempt->Scope->Owner = player->GetGUID();
            if (player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
                attempt->Quest = player->GetQuestCancellationReceipt(QuestId);
            script->Run = std::move(attempt);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azshara_shadow_begin::Begin, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_azshara_shadow_missile : public SpellScript
{
    PrepareSpellScript(spell_azshara_shadow_missile);

    void RememberRun() { _attempt = CurrentRun(GetCaster()->ToPlayer()); }

    void CheckImpact(SpellEffIndex effect)
    {
        Player* player = GetCaster()->ToPlayer();
        auto const attempt = _attempt.lock();
        if (!attempt || CurrentRun(player) != attempt)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_azshara_shadow_missile::RememberRun);
        OnEffectHit += SpellEffectFn(spell_azshara_shadow_missile::CheckImpact, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }

    std::weak_ptr<Attempt> _attempt;
};

class spell_azshara_shadow_summon : public SpellScript
{
    PrepareSpellScript(spell_azshara_shadow_summon);

    bool Validate(SpellInfo const*) override { return sSummonPropertiesStore.LookupEntry(Properties) != nullptr; }

    void Publish(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Player* player = GetCaster()->ToPlayer();
        auto const attempt = CurrentRun(player);
        auto const* position = GetExplTargetDest();
        if (!attempt || !position || std::ranges::none_of(SoulOrigins, [position](Position const& origin)
            { return origin.GetExactDist(position) < 0.6f; }))
            return;

        auto* map = player->GetMap();
        auto soul = std::make_unique<TempSummon>(sSummonPropertiesStore.LookupEntry(Properties), player, false);
        if (!soul->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), Soul, 0,
                player->GetTeam(), position->GetPositionX(), position->GetPositionY(), position->GetPositionZ(), position->GetOrientation()))
            return;
        soul->BindQuestObjectScope(attempt->Scope);
        soul->SetPhaseId(player->GetPhases(), false);
        soul->SetHomePosition(*position);
        soul->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonSoul);
        soul->InitStats(GetSpellInfo()->GetDuration());
        soul->SetTempSummonType(TEMPSUMMON_TIMED_OR_DEAD_DESPAWN);
        soul->SetReactState(REACT_PASSIVE);
        if (map->AddToMap(static_cast<Creature*>(soul.get())))
            soul.release()->InitSummon();
        else
        {
            player->GetSummonList(Soul)->remove(soul->GetGUID());
            TC_LOG_ERROR("scripts", "Trial of Shadow: failed to publish a Weeping Soul");
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azshara_shadow_summon::Publish, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

Player* SoulOwner(Creature const* soul)
{
    if (!soul || soul->GetEntry() != Soul || soul->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonSoul ||
        soul->IsDespawn() || soul->IsQuestObjectExpired())
        return nullptr;
    auto const* summon = soul->ToTempSummon();
    Unit* owner = summon ? summon->GetSummoner() : nullptr;
    Player* player = owner ? owner->ToPlayer() : nullptr;
    auto const run = CurrentRun(player);
    return run && soul->GetQuestObjectScope().lock() == run->Scope && soul->InSamePhase(player) ? player : nullptr;
}

GameObject* RuneAt(WorldObject const& object, float reach)
{
    std::list<GameObject*> nearby;
    object.GetGameObjectListWithEntryInGrid(nearby, Rune, reach);
    auto const found = std::ranges::find_if(nearby, [&object, reach](GameObject const* rune)
    {
        return IsRune(rune) && rune->InSamePhase(&object) && rune->GetExactDist(&object) <= reach;
    });
    return found == nearby.end() ? nullptr : *found;
}

bool ReachedOwner(Creature const& soul, Player const& player)
{
    return soul.GetExactDist(&player) <= std::max(SoulReach, soul.GetCombatReach() + 0.5f) && soul.IsWithinLOSInMap(&player);
}

struct npc_azshara_weeping_soul : PassiveAI
{
    explicit npc_azshara_weeping_soul(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* /*owner*/) override
    {
        if (Player* player = SoulOwner(me))
            me->GetMotionMaster()->MoveFollow(player, 0.0f, 0.0f);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || !me->IsAlive())
            return;
        Player* player = SoulOwner(me);
        if (!player || player->GetExactDist(me) > 100.0f)
        {
            summon->UnSummon();
            return;
        }
        // A soul entering a rune is captured before a contact strike at the same instant.
        if (GameObject* rune = RuneAt(*me, RuneReach))
        {
            rune->CastSpell(me, Trap);
            return;
        }
        if (ReachedOwner(*me, *player) && me->CastSpell(player, Consume, true) == SPELL_CAST_OK)
            summon->UnSummon();
    }
};

class spell_azshara_shadow_rune : public SpellScript
{
    PrepareSpellScript(spell_azshara_shadow_rune);

    Creature* IntendedSoul()
    {
        Unit* original = GetOriginalCaster();
        return original ? original->ToCreature() : nullptr;
    }

    bool CanCapture(Creature const* soul)
    {
        return SoulOwner(soul) && soul->IsAlive() && GetCaster()->GetEntry() == WORLD_TRIGGER &&
            RuneAt(*GetCaster(), 0.5f) && GetCaster()->GetExactDist(soul) <= RuneReach;
    }

    void SelectSoul(std::list<WorldObject*>& targets)
    {
        Creature const* soul = IntendedSoul();
        if (!CanCapture(soul))
            targets.clear();
        else
            targets.remove_if([soul](WorldObject const* target) { return soul != target; });
    }

    void Capture(SpellEffIndex effect)
    {
        Creature* soul = GetHitCreature();
        if (soul != IntendedSoul() || !CanCapture(soul))
            PreventHitDefaultEffect(effect);
        else
            _captured = soul->GetGUID();
    }

    void RewardCapture()
    {
        Creature* soul = GetHitCreature();
        Player* player = SoulOwner(soul);
        if (!player || soul->GetGUID() != _captured || soul->IsAlive())
            return;
        _captured.Clear();
        if (player->CastSpell(player, Bait, true) != SPELL_CAST_OK)
            return;
        if (Aura const* bait = player->GetAura(Bait, player->GetGUID()); bait && bait->GetStackAmount() == Required &&
            player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, PuzzleCredit, true);

        if (player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE && HasMedal(*player))
            if (auto run = CurrentRun(player))
            {
                run->Finished = true;
                player->RemoveAurasDueToSpell(Pursuit, player->GetGUID());
            }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_shadow_rune::SelectSoul, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_shadow_rune::Capture, EFFECT_0, SPELL_EFFECT_INSTAKILL);
        AfterHit += SpellHitFn(spell_azshara_shadow_rune::RewardCapture);
    }

    ObjectGuid _captured;
};

class spell_azshara_shadow_consume : public SpellScript
{
    PrepareSpellScript(spell_azshara_shadow_consume);

    void ConsumeBait(SpellEffIndex effect)
    {
        Creature* soul = GetCaster()->ToCreature();
        Player* player = GetHitPlayer();
        if (!soul || soul->GetEntry() != Soul || soul->GetMapId() != 1)
            return;
        PreventHitDefaultEffect(effect);
        if (!player || player != SoulOwner(soul) || !ReachedOwner(*soul, *player) || RuneAt(*soul, RuneReach))
            return;
        ResetCleanStreak(*player);
        if (Aura* bait = player->GetAura(Bait, player->GetGUID()))
            bait->ModStackAmount(-1, AURA_REMOVE_BY_ENEMY_SPELL);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azshara_shadow_consume::ConsumeBait, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_azshara_shadow_bait : public AuraScript
{
    PrepareAuraScript(spell_azshara_shadow_bait);

    void LoseStreak(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer(); player && GetCasterGUID() == player->GetGUID())
            ResetCleanStreak(*player);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azshara_shadow_bait::LoseStreak, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_azshara_shadow_trial : public PlayerScript
{
public:
    player_azshara_shadow_trial() : PlayerScript("player_azshara_shadow_trial") { }

    void OnLogin(Player* player) override
    {
        player->RemoveAurasDueToSpell(Pursuit, player->GetGUID());
        player->RemoveAurasDueToSpell(Bait, player->GetGUID());
        // An incomplete legacy run could have saved individual kills
        // under the old twenty-count objective. It has no completion receipt.
        if (player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player->GetQuestObjectiveData(QuestId, Credit))
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.ID == Objective)
                        player->SetQuestObjectiveData(quest, &objective, 0);
    }

    void OnBeforeLogout(Player* player) override
    {
        player->RemoveAurasDueToSpell(Pursuit, player->GetGUID());
        player->RemoveAurasDueToSpell(Bait, player->GetGUID());
    }
};
}

constexpr uint32 CoreDelivery = 14310;
constexpr uint32 CoreDeliveryCredit = 36096;
constexpr uint32 ReactorConsoleSpawn = 34713;
constexpr uint32 ReactorEvent = 22314;
constexpr uint32 CoreWorker = 36958;
constexpr uint32 CoreWorkerSpawn = 98279;
constexpr uint32 CoreCart = 393410;
constexpr uint32 AzshariteCore = 36105;
constexpr uint32 Fireliminator = 49132;
constexpr uint32 Extinguish = 68283;
constexpr uint32 Overheating = 68380;
constexpr uint32 CosmeticFire = 52855;
Position const CoreRailStart{2546.94f, -5796.91f, 77.2754f};
Position const CoreRailEnd{2650.93f, -6101.66f, 100.98f};

bool NeedsCoreDelivery(Player const& player)
{
    return player.IsInWorld() && player.GetQuestStatus(CoreDelivery) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(CoreDelivery) < MAX_QUEST_LOG_SIZE &&
        !player.GetQuestObjectiveData(CoreDelivery, CoreDeliveryCredit) &&
        player.HasItemCount(Fireliminator);
}

// This reactor has one shared physical worker. Keep its current quest
// attempt and cart together so nearby players or a later use cannot finish it.
struct npc_azsharite_core_worker : SmartAI
{
    explicit npc_azsharite_core_worker(Creature* creature) : SmartAI(creature) { }

    bool CanBegin() const
    {
        return !_owner && me->GetMapId() == 1 && me->GetDBTableGUIDLow() == CoreWorkerSpawn &&
            me->IsAlive() && !me->IsDespawn() && !me->isInCombat();
    }

    void Begin(Player& owner)
    {
        if (!CanBegin() || !NeedsCoreDelivery(owner) || !owner.IsAlive() || !me->InSamePhase(&owner))
            return;

        auto attempt = owner.GetQuestCancellationReceipt(CoreDelivery);
        if (!attempt || attempt->load())
            return;

        TempSummon* cart = me->SummonCreature(CoreCart, CoreRailStart, TEMPSUMMON_TIMED_DESPAWN, 305000);
        if (!cart)
            return;

        _owner = owner.GetGUID();
        _attempt = std::move(attempt);
        _cart = cart->GetGUID();
        _boardingTime = 5000;
        _remainingTime = 300000;
        _awayTime = 0;
    }

    void MovementInform(uint32 type, uint32 point) override;
    void UpdateAI(uint32 diff) override;
    void CartArrived(Creature& cart);
    void ExtinguishCore(Unit* caster);

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell && spell->Id == Extinguish)
        {
            ExtinguishCore(caster);
            return;
        }
        SmartAI::SpellHit(caster, spell);
    }

    void JustDied(Unit* killer) override
    {
        ClearDelivery();
        SmartAI::JustDied(killer);
    }

private:
    Player* GetOwner() const
    {
        Player* owner = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _owner) : nullptr;
        return owner && owner->IsAlive() && NeedsCoreDelivery(*owner) && me->InSamePhase(owner) ? owner : nullptr;
    }

    Creature* GetCart() const
    {
        Creature* cart = _cart ? me->GetMap()->GetCreature(_cart) : nullptr;
        return cart && cart->IsInWorld() && !cart->IsDespawn() ? cart : nullptr;
    }

    static Creature* GetCore(Creature const& cart)
    {
        Vehicle const* vehicle = cart.GetVehicleKit();
        Unit* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
        TempSummon* core = passenger ? passenger->ToTempSummon() : nullptr;
        return core && core->GetEntry() == AzshariteCore && core->GetSummonerGUID() == cart.GetGUID() ? core : nullptr;
    }

    void ClearDelivery()
    {
        if (Creature* cart = GetCart())
            cart->DespawnOrUnsummon();
        _cart.Clear();
        _owner.Clear();
        _attempt.reset();
        _workerArrived = false;
        _cartArrived = false;
        _warned = false;
        me->RemoveAurasDueToSpell(CosmeticFire);
    }

    void EndDelivery()
    {
        ClearDelivery();
        StopPath();
        me->DespawnOrUnsummon(0, Seconds(1));
    }

    void Deliver(Creature& cart);

    ObjectGuid _owner;
    ObjectGuid _cart;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _boardingTime = 0;
    uint32 _remainingTime = 0;
    uint32 _awayTime = 0;
    bool _workerArrived = false;
    bool _cartArrived = false;
    bool _warned = false;
};

struct npc_azsharite_core_cart : SmartAI
{
    explicit npc_azsharite_core_cart(Creature* creature) : SmartAI(creature) { }

    void MovementInform(uint32 type, uint32 point) override
    {
        bool const arrived = type == POINT_MOTION_TYPE && point == 16 &&
            HasEscortState(SMART_ESCORT_ESCORTING) && GetScript()->GetPathId() == CoreCart &&
            me->GetExactDist(CoreRailEnd) < 2.0f;
        SmartAI::MovementInform(type, point);
        if (arrived)
            if (auto* worker = GetWorker())
                worker->CartArrived(*me);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        if (spell && spell->Id == Extinguish)
            if (auto* worker = GetWorker())
                worker->ExtinguishCore(caster);
    }

private:
    npc_azsharite_core_worker* GetWorker() const
    {
        auto* summon = me->ToTempSummon();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        return owner && owner->IsAIEnabled ? CAST_AI(npc_azsharite_core_worker, owner->GetAI()) : nullptr;
    }
};

void npc_azsharite_core_worker::MovementInform(uint32 type, uint32 point)
{
    bool const onRoute = _owner && type == POINT_MOTION_TYPE && HasEscortState(SMART_ESCORT_ESCORTING) &&
        GetScript()->GetPathId() == CoreWorker;
    SmartAI::MovementInform(type, point);
    if (!onRoute)
        return;

    if (point == 1)
    {
        Creature* cart = GetCart();
        auto* ai = cart && cart->IsAIEnabled ? CAST_AI(npc_azsharite_core_cart, cart->AI()) : nullptr;
        if (!ai || !ai->StartPath(false, CoreCart))
            _remainingTime = 0;
    }
    else if (point == 17 && me->GetExactDist(CoreRailEnd) < 2.0f)
    {
        _workerArrived = true;
        if (Creature* cart = GetCart())
            Deliver(*cart);
    }
}

void npc_azsharite_core_worker::CartArrived(Creature& cart)
{
    if (_cart != cart.GetGUID())
        return;
    _cartArrived = true;
    Deliver(cart);
}

void npc_azsharite_core_worker::Deliver(Creature& cart)
{
    if (!_workerArrived || !_cartArrived)
        return;

    Creature* core = GetCore(cart);
    if (Player* owner = GetOwner(); core && core->IsAlive() && owner && cart.IsWithinDistInMap(owner, 30.0f))
    {
        auto reward = [&cart](Player* member)
        {
            if (member && NeedsCoreDelivery(*member) && (member->IsAlive() || !member->GetCorpse()) &&
                cart.IsInMap(member) && cart.InSamePhase(member) && member->IsAtGroupRewardDistance(&cart))
                member->KilledMonsterCredit(CoreDeliveryCredit);
        };
        if (Group* group = owner->GetGroup())
            group->BroadcastWorker(reward);
        else
            reward(owner);
    }
    // Defer cleanup to UpdateAI so the current waypoint callback can return
    // before either actor's movement and vehicle are dismantled.
}

void npc_azsharite_core_worker::ExtinguishCore(Unit* caster)
{
    Player* player = caster ? caster->ToPlayer() : nullptr;
    Player* owner = GetOwner();
    Creature* cart = GetCart();
    Creature* core = cart ? GetCore(*cart) : nullptr;
    if (!player || !owner || !core || !core->IsAlive() || !player->IsAlive() ||
        !player->HasItemCount(Fireliminator) || !cart->InSamePhase(player) ||
        (player != owner && (!owner->GetGroup() || player->GetGroup() != owner->GetGroup())))
        return;

    if (!core->HasAura(Overheating))
        return;

    core->RemoveAurasDueToSpell(Overheating);
    if (me->HasAura(CosmeticFire))
        Talk(2);
    me->RemoveAurasDueToSpell(CosmeticFire);
}

void npc_azsharite_core_worker::UpdateAI(uint32 diff)
{
    SmartAI::UpdateAI(diff);
    if (!_owner)
        return;

    Player* owner = GetOwner();
    Creature* cart = GetCart();
    if (!owner || !cart || !cart->IsAlive() || diff >= _remainingTime || (_workerArrived && _cartArrived))
    {
        EndDelivery();
        return;
    }
    _remainingTime -= diff;
    _awayTime = me->IsWithinDistInMap(owner, 65.0f) || cart->IsWithinDistInMap(owner, 65.0f) ? 0 : _awayTime + diff;
    if (_awayTime >= 12000)
    {
        EndDelivery();
        return;
    }

    Creature* core = GetCore(*cart);
    if (_boardingTime)
    {
        if (core && core->IsAlive())
        {
            _boardingTime = 0;
            SetData(1, 1); // start the retained warning, speech and worker path
        }
        else if (diff >= _boardingTime)
            EndDelivery();
        else
            _boardingTime -= diff;
        return;
    }

    if (!core || !core->IsAlive() || core->IsDespawn())
    {
        EndDelivery();
        return;
    }
    if (core->HasAura(Overheating) && !me->HasAura(CosmeticFire))
    {
        me->CastSpell(me, CosmeticFire, true);
        if (cart->IsAIEnabled)
            cart->AI()->Talk(0);
    }
    if (!_warned && core->GetHealthPct() <= 60.0f)
    {
        _warned = true;
        if (cart->IsAIEnabled)
            cart->AI()->Talk(1);
    }
}

struct go_azsharite_reactor_console : GameObjectAI
{
    explicit go_azsharite_reactor_console(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        _user.Clear();
        auto* worker = GetWorker();
        if (!player || !player->IsAlive() || !NeedsCoreDelivery(*player) ||
            !go->isSpawned() || go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !CanReachConsole(*player) ||
            !worker || !worker->CanBegin())
            return true;
        _user = player->GetGUID();
        return false;
    }

    void EventInform(uint32 eventId) override
    {
        if (eventId != ReactorEvent || !_user)
            return;
        Player* player = ObjectAccessor::GetPlayer(*go, _user);
        _user.Clear();
        if (auto* worker = GetWorker(); player && worker)
            worker->Begin(*player);
    }

private:
    bool CanReachConsole(Player const& player) const
    {
        // The lever's own model encloses the interaction point.
        DynamicTreeCallback filter;
        filter.filter = [console = go](GameObject const* obstruction) { return obstruction != console; };
        Position const target = go->GetHitSpherePointFor(player.GetPosition());
        return go->GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
            target.GetPositionX(), target.GetPositionY(), target.GetPositionZ() + 2.0f,
            player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &filter, &player);
    }

    npc_azsharite_core_worker* GetWorker() const
    {
        Creature* worker = go->GetMapId() == 1 && go->GetDBTableGUIDLow() == ReactorConsoleSpawn ?
            go->FindNearestCreature(CoreWorker, 30.0f) : nullptr;
        return worker && worker->IsAIEnabled ? CAST_AI(npc_azsharite_core_worker, worker->AI()) : nullptr;
    }

    ObjectGuid _user;
};

constexpr uint32 RatExperiment = 14388;
constexpr uint32 GormunganSpawn = 250495;
constexpr uint32 GormunganMenu = 10780;
constexpr uint32 SqueakOption = 2;
constexpr uint32 RocketwayRat = 36437;
constexpr uint32 RatVehicle = 519;
constexpr uint32 Shrunkified = 68710;
constexpr uint32 ScareStun = 68749;
constexpr uint32 ScaredCredit = 36438;

bool HasRatExperiment(Player const& player)
{
    return player.IsAlive() && player.HasAura(Shrunkified) &&
        player.GetQuestStatus(RatExperiment) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(RatExperiment) < MAX_QUEST_LOG_SIZE;
}

struct npc_azsharite_rocketway_rat : SmartAI
{
    explicit npc_azsharite_rocketway_rat(Creature* creature) : SmartAI(creature) { }

    bool HasExperimentRider(Player const& player) const
    {
        Vehicle const* vehicle = me->GetVehicleKit();
        return _attempt && !_attempt->load() && _driver == player.GetGUID() &&
            HasRatExperiment(player) && me->IsAlive() && !me->IsDespawn() &&
            vehicle && vehicle->GetVehicleInfo()->ID == RatVehicle &&
            player.GetVehicle() == vehicle && vehicle->GetPassenger(0) == &player;
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        SmartAI::PassengerBoarded(passenger, seat, apply);
        if (seat != 0)
            return;

        _driver.Clear();
        _attempt.reset();
        if (Player* player = apply && passenger ? passenger->ToPlayer() : nullptr)
            if (me->GetMapId() == 1 && me->GetDBTableGUIDLow() && HasRatExperiment(*player))
            {
                _driver = player->GetGUID();
                _attempt = player->GetQuestCancellationReceipt(RatExperiment);
            }
    }

    void UpdateLifecycle(uint32 /*diff*/) override
    {
        // A controlled vehicle can temporarily run PossessedAI. Its original
        // AI still receives lifecycle updates from Creature::Update.
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(0))
            {
                Player* player = passenger->ToPlayer();
                if (!player || !HasExperimentRider(*player))
                    passenger->ExitVehicle();
            }
    }

private:
    ObjectGuid _driver;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

Creature* GetRiddenExperimentRat(Player* player)
{
    Creature* rat = player ? player->GetVehicleCreatureBase() : nullptr;
    if (!rat || rat->GetEntry() != RocketwayRat)
        return nullptr;

    auto* ai = CAST_AI(npc_azsharite_rocketway_rat, rat->GetDisabledAI() ? rat->GetDisabledAI() : rat->AI());
    return ai && ai->HasExperimentRider(*player) ? rat : nullptr;
}

class condition_azsharite_rider : public ConditionScript
{
public:
    condition_azsharite_rider() : ConditionScript("condition_azsharite_rider") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        WorldObject* player = source.mConditionTargets[0];
        return player && GetRiddenExperimentRat(player->ToPlayer());
    }
};

struct npc_azsharite_gormungan : SmartAI
{
    explicit npc_azsharite_gormungan(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != GormunganMenu || option != SqueakOption)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        Creature* rat = GetRiddenExperimentRat(player);
        if (!rat || !me->IsAlive() || me->GetDBTableGUIDLow() != GormunganSpawn || me->GetMapId() != 1 ||
            player->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != me ||
            !me->IsWithinDistInMap(rat, INTERACTION_DISTANCE) || player->GetQuestObjectiveData(RatExperiment, ScaredCredit))
            return;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        Quest const* quest = sQuestDataStore->GetQuestTemplate(RatExperiment);
        Group const* group = player->GetGroup();
        if (shown.GetMenuId() != menu || !shown.GetItem(option) || !quest ||
            (group && group->isRaidGroup() && !quest->IsAllowedInRaid(me->GetMap()->GetDifficultyID())))
            return;

        // The native stun targets seat zero of its caster. Cast it while the
        // player still occupies the seat and let the real death eject the rider.
        if (rat->CastSpell(rat, ScareStun, true) != SPELL_CAST_OK ||
            !player->HasAura(ScareStun, rat->GetGUID()) || GetRiddenExperimentRat(player) != rat)
            return;

        rat->Kill(rat);
        if (!rat->IsAlive())
            SmartAI::sGossipSelect(player, menu, option);
    }
};

constexpr uint32 StoneCold = 14165;
constexpr uint32 Miner = 35257;
constexpr uint32 Horzak = 35091;
constexpr uint32 Stonified = 67023;
constexpr uint32 Lugging = 67032;
constexpr uint32 Refleshification = 67362;
constexpr uint32 RideVehicle = 46598;
constexpr uint32 CarryVehicle = 464;
constexpr uint32 DeliveryObjective = 267630;

QuestObjective const* StoneColdDelivery(Quest const* quest)
{
    if (!quest || quest->GetObjectives().size() != 1)
        return nullptr;
    QuestObjective const& objective = quest->GetObjectives().front();
    return objective.ID == DeliveryObjective && objective.Type == QUEST_OBJECTIVE_AREATRIGGER && objective.StorageIndex == 0
        ? &objective : nullptr;
}

bool NeedsStoneColdDelivery(Player const& player)
{
    Quest const* quest = sQuestDataStore->GetQuestTemplate(StoneCold);
    QuestObjective const* objective = StoneColdDelivery(quest);
    QuestStatus status = player.GetQuestStatus(StoneCold);
    return objective && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
        !player.GetQuestRewardStatus(StoneCold) && player.FindQuestSlot(StoneCold) < MAX_QUEST_LOG_SIZE &&
        !player.GetQuestObjectiveData(quest, objective->StorageIndex);
}

bool HasMinerVehicle(Vehicle const* vehicle)
{
    return vehicle && vehicle->GetVehicleInfo()->ID == CarryVehicle;
}

struct npc_stone_cold_miner : SmartAI
{
    explicit npc_stone_cold_miner(Creature* creature) : SmartAI(creature) { }

    bool CanStartCarry(Player const& player) const
    {
        return CanUseMiner(player) && !player.GetVehicleKit() && !player.HasAura(Lugging);
    }

    bool BeginCarry(Player& player, Aura* aura)
    {
        if (!CanUseMiner(player) || !HasMinerVehicle(player.GetVehicleKit()) || !aura)
            return false;
        _attempt = player.GetQuestCancellationReceipt(StoneCold);
        if (!_attempt || _attempt->load())
        {
            _attempt.reset();
            return false;
        }

        _carrier = player.GetGUID();
        _carryAura = aura;
        _auraApplied = aura->GetApplyMSTime();
        _boardWindow = 2000;
        if (me->CastSpell(&player, RideVehicle, true) != SPELL_CAST_OK)
            EndCarry(&player, false);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _carrier);
            if (!player || !player->IsAlive() || _attempt->load() || !NeedsStoneColdDelivery(*player) ||
                !FindCarryAura(*player) || !HasMinerVehicle(player->GetVehicleKit()))
                EndCarry(player, false);
            else if (IsCarriedBy(*player))
            {
                if (!_boarded)
                {
                    _boarded = true;
                    me->RemoveAurasDueToSpell(Stonified);
                }
            }
            else if (_boarded || _boardWindow <= diff)
                EndCarry(player, false);
            else
                _boardWindow -= diff;
        }
        if (me->IsAlive() && !me->IsDespawn())
            SmartAI::UpdateAI(diff);
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != 0 || value != 1)
        {
            SmartAI::SetData(id, value);
            return;
        }

        Player* player = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _carrier) : nullptr;
        if (!player || !player->IsAlive() || !me->IsAlive() || !NeedsStoneColdDelivery(*player) ||
            !FindCarryAura(*player) || !IsCarriedBy(*player))
            return;

        Creature* horzak = me->FindNearestCreature(Horzak, 6.0f);
        if (!horzak || (horzak->GetDBTableGUIDLow() != 201881 && horzak->GetDBTableGUIDLow() != 250493) ||
            !horzak->IsWithinDistInMap(player, 6.0f))
            return;

        Quest const* quest = sQuestDataStore->GetQuestTemplate(StoneCold);
        player->SetQuestObjectiveData(quest, StoneColdDelivery(quest), 1);
        // The native event flag represents this explicit delivery. CanCompleteQuest
        // requires event quests to have received CompleteQuest already.
        player->CompleteQuest(StoneCold);
        EndCarry(player, true);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (!_attempt || !spell || spell->Id != Refleshification)
            SmartAI::SpellHit(caster, spell);
    }

    void JustDied(Unit* killer) override
    {
        if (_attempt)
            EndCarry(ObjectAccessor::GetPlayer(*me, _carrier), false);
        SmartAI::JustDied(killer);
    }

private:
    bool CanUseMiner(Player const& player) const
    {
        return !_attempt && me->GetEntry() == Miner && me->GetDBTableGUIDLow() && me->GetMapId() == 1 &&
            me->GetZoneId() == 16 && me->IsAlive() && !me->IsDespawn() && !me->GetVehicle() && me->HasAura(Stonified) &&
            player.IsAlive() && !player.GetVehicle() && NeedsStoneColdDelivery(player) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(&player);
    }

    bool IsCarriedBy(Player const& player) const
    {
        Vehicle const* vehicle = player.GetVehicleKit();
        return HasMinerVehicle(vehicle) && me->GetVehicle() == vehicle && vehicle->GetPassenger(0) == me;
    }

    Aura* FindCarryAura(Player& player) const
    {
        Aura* aura = player.GetAura(Lugging, player.GetGUID());
        return aura && aura == _carryAura && aura->GetApplyMSTime() == _auraApplied ? aura : nullptr;
    }

    void EndCarry(Player* player, bool delivered)
    {
        bool const wasCarried = _boarded || (player && IsCarriedBy(*player));
        Aura* aura = player ? FindCarryAura(*player) : nullptr;
        _attempt.reset();
        _carrier.Clear();
        _carryAura = nullptr;
        _boarded = false;

        if (aura)
        {
            Vehicle const* vehicle = player->GetVehicleKit();
            if (!vehicle || (HasMinerVehicle(vehicle) && (!vehicle->GetPassenger(0) || vehicle->GetPassenger(0) == me)))
                player->RemoveAura(aura);
        }
        if (me->IsAlive() && (delivered || wasCarried))
            me->DespawnOrUnsummon(0, delivered ? Seconds::zero() : Seconds(1));
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _carrier;
    Aura const* _carryAura = nullptr;
    uint32 _auraApplied = 0;
    uint32 _boardWindow = 0;
    bool _boarded = false;
};

class spell_stone_cold_lugging : public SpellScript
{
    PrepareSpellScript(spell_stone_cold_lugging);

    npc_stone_cold_miner* GetMiner() const
    {
        Creature* miner = ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
        return miner && miner->IsAIEnabled ? CAST_AI(npc_stone_cold_miner, miner->AI()) : nullptr;
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        auto* miner = GetMiner();
        return player && miner && miner->CanStartCarry(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BoardMiner()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;
        auto* miner = GetMiner();
        Aura* aura = player->GetAura(Lugging, player->GetGUID());
        if (aura && (!miner || !miner->BeginCarry(*player, aura)) &&
            (!player->GetVehicleKit() || HasMinerVehicle(player->GetVehicleKit())))
            player->RemoveAura(aura);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stone_cold_lugging::CheckCast);
        AfterCast += SpellCastFn(spell_stone_cold_lugging::BoardMiner);
    }
};

class player_stone_cold_recovery : public PlayerScript
{
public:
    player_stone_cold_recovery() : PlayerScript("player_stone_cold_recovery") { }

    void OnLogin(Player* player) override
    {
        RemoveCarryAura(*player);
        if (player->GetQuestStatus(StoneCold) == QUEST_STATUS_COMPLETE && NeedsStoneColdDelivery(*player))
            player->IncompleteQuest(StoneCold);
    }

    void OnBeforeLogout(Player* player) override { RemoveCarryAura(*player); }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != 1)
            RemoveCarryAura(*player);
    }

private:
    static void RemoveCarryAura(Player& player)
    {
        if (!player.GetVehicleKit() || HasMinerVehicle(player.GetVehicleKit()))
            player.RemoveAurasDueToSpell(Lugging, player.GetGUID());
    }
};

constexpr uint32 HackingTheConstruct = 14430;
constexpr uint32 ArcaneConstruct = 36599;
constexpr uint32 ArcaneConstructSpawn = 99403;
constexpr uint32 ArcaneChaos = 68998;
constexpr uint32 ConstructVolley = 1;

struct npc_hacking_arcane_construct : SmartAI
{
    explicit npc_hacking_arcane_construct(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != ArcaneConstruct || option != 0)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        if (!player || _attempt || !IsQuestConstruct() || !me->IsAlive() || me->isInCombat() ||
            HasEscortState(SMART_ESCORT_ESCORTING) || !CanParticipate(*player) ||
            player->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != me)
            return;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        auto attempt = player->GetQuestCancellationReceipt(HackingTheConstruct);
        if (shown.GetMenuId() != menu || !shown.GetItem(option) || !attempt || attempt->load())
            return;

        _attempt = std::move(attempt);
        _owner = player->GetGUID();
        _startWindow = 10000;
        _routeWindow = 150000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        player->PlayerTalkClass->SendCloseGossip();
        SmartAI::sGossipSelect(player, menu, option);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_attempt && type == POINT_MOTION_TYPE && GetScript()->GetPathId() == ArcaneConstruct &&
            id == _reachedPoint + 1 && id <= 4)
            _reachedPoint = id;
        SmartAI::MovementInform(type, id);
    }

    void SetData(uint32 id, uint32 point) override
    {
        if (id != ConstructVolley)
        {
            SmartAI::SetData(id, point);
            return;
        }

        if (!FindOwner() || !me->IsAlive() || GetScript()->GetPathId() != ArcaneConstruct ||
            !HasEscortState(SMART_ESCORT_PAUSED) || (point != 2 && point != 4) ||
            point != _reachedPoint || point != _lastVolley + 2 || _pendingVolley)
            return;

        _pendingVolley = point;
        _castWindow = 2000;
        if (me->CastSpell(me, ArcaneChaos, true) != SPELL_CAST_OK)
            _castWindow = 0;
    }

    bool HasPendingVolley() const { return _pendingVolley && FindOwner() && me->IsAlive(); }

    void AcknowledgeVolley()
    {
        if (HasPendingVolley())
        {
            _lastVolley = _pendingVolley;
            _pendingVolley = 0;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt && (!FindOwner() || _routeWindow <= diff || (_pendingVolley && _castWindow <= diff)))
        {
            CancelRoute();
            return;
        }

        if (_attempt)
        {
            _routeWindow -= diff;
            if (_pendingVolley)
                _castWindow -= diff;
        }

        SmartAI::UpdateAI(diff);
        if (!_attempt)
            return;

        if (GetScript()->GetPathId() == ArcaneConstruct)
        {
            _startWindow = 0;
            return;
        }

        if (_startWindow > diff)
        {
            _startWindow -= diff;
            return;
        }

        Player* owner = FindOwner();
        if (owner && _reachedPoint == 4 && _lastVolley == 4)
            FinishRoute(*owner);
        else if (!owner || _pendingVolley != 4)
            CancelRoute();
    }

    void JustDied(Unit* killer) override
    {
        if (_attempt)
            ClearRoute();
        SmartAI::JustDied(killer);
    }

    bool IsQuestConstruct() const
    {
        return me->GetEntry() == ArcaneConstruct && me->GetDBTableGUIDLow() == ArcaneConstructSpawn && me->GetMapId() == 1;
    }

private:
    bool CanParticipate(Player const& player) const
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(HackingTheConstruct);
        Group const* group = player.GetGroup();
        return quest && quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) && quest->GetObjectives().empty() &&
            player.IsAlive() && player.GetQuestStatus(HackingTheConstruct) == QUEST_STATUS_INCOMPLETE &&
            player.FindQuestSlot(HackingTheConstruct) < MAX_QUEST_LOG_SIZE &&
            (!group || !group->isRaidGroup() || quest->IsAllowedInRaid(me->GetMap()->GetDifficultyID()));
    }

    Player* FindOwner() const
    {
        Player* player = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _owner) : nullptr;
        return player && CanParticipate(*player) && me->IsWithinDistInMap(player, 100.0f) ? player : nullptr;
    }

    void FinishRoute(Player& owner)
    {
        ClearRoute();
        Quest const* quest = sQuestDataStore->GetQuestTemplate(HackingTheConstruct);
        auto complete = [quest](Player& player)
        {
            player.CompleteQuest(HackingTheConstruct);
            if (player.GetQuestStatus(HackingTheConstruct) == QUEST_STATUS_COMPLETE)
                player.SendQuestComplete(quest);
        };
        if (Group* group = owner.GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* member = ref->getSource())
                    if (member != &owner && member->GetMap() == me->GetMap() && me->InSamePhase(member) &&
                        member->IsAtGroupRewardDistance(me) && CanParticipate(*member))
                        complete(*member);

        complete(owner);
        me->Kill(me);
    }

    void ClearRoute()
    {
        _attempt.reset();
        _owner.Clear();
        _reachedPoint = 0;
        _lastVolley = 0;
        _pendingVolley = 0;
        GetScript()->CancelPendingActions();
        GetScript()->SetPathId(0);
        StopPath(0, 0, true);
    }

    void CancelRoute()
    {
        ClearRoute();
        me->DespawnOrUnsummon(0, Seconds(1));
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _owner;
    uint32 _startWindow = 0;
    uint32 _routeWindow = 0;
    uint32 _castWindow = 0;
    uint32 _reachedPoint = 0;
    uint32 _lastVolley = 0;
    uint32 _pendingVolley = 0;
};

class spell_hacking_construct_arcane_chaos : public SpellScript
{
    PrepareSpellScript(spell_hacking_construct_arcane_chaos);

    npc_hacking_arcane_construct* GetConstruct()
    {
        Creature* construct = GetCaster()->ToCreature();
        return construct && construct->IsAIEnabled ? CAST_AI(npc_hacking_arcane_construct, construct->AI()) : nullptr;
    }

    bool Load() override
    {
        auto* construct = GetConstruct();
        return construct && construct->IsQuestConstruct();
    }

    SpellCastResult CheckCast()
    {
        auto* construct = GetConstruct();
        return construct && construct->HasPendingVolley() ? SPELL_CAST_OK : SPELL_FAILED_NOT_READY;
    }

    void SelectInvestigators(std::list<WorldObject*>& targets)
    {
        // Arcane Chaos searches around its caster regardless of its explicit target.
        // Keep the two original investigator types in the native area selection.
        targets.remove_if([](WorldObject* target)
        {
            Creature* creature = target->ToCreature();
            return !creature || !creature->IsAlive() || (creature->GetEntry() != 36592 && creature->GetEntry() != 36593);
        });
    }

    void AfterVolley()
    {
        if (auto* construct = GetConstruct())
            construct->AcknowledgeVolley();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hacking_construct_arcane_chaos::CheckCast);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hacking_construct_arcane_chaos::SelectInvestigators, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_hacking_construct_arcane_chaos::AfterVolley);
    }

};

class spell_hand_me_downs_supplies : public SpellScript
{
    PrepareSpellScript(spell_hand_me_downs_supplies);

    static constexpr uint32 Quest = 14469;
    static constexpr uint32 DeadSoldier = 36756;
    static constexpr uint32 CreatePack = 69261;
    static constexpr uint32 Pack = 49599;

    bool Validate(SpellInfo const*) override
    {
        if (!ValidateSpellInfo({CreatePack}))
            return false;
        SpellEffectInfo const* effect = sSpellMgr->GetSpellInfo(CreatePack)->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_CREATE_ITEM && effect->ItemType == Pack;
    }

    static bool CanCollect(Player const& player, Creature const& source)
    {
        return source.GetDBTableGUIDLow() && source.GetMapId() == 1 && source.GetZoneId() == 16 &&
            source.IsInWorld() && !source.IsDespawn() && source.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
            player.IsAlive() && player.IsWithinDistInMap(&source, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&source) &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(Quest) < MAX_QUEST_LOG_SIZE &&
            player.HasQuestForItem(Pack);
    }

    SpellCastResult CheckCast()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target->GetEntry() != DeadSoldier)
            return SPELL_CAST_OK;

        Creature* source = target->ToCreature();
        Player* player = GetCaster()->ToPlayer();
        return source && player && CanCollect(*player, *source) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Collect()
    {
        Creature* source = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        if (!source || source->GetEntry() != DeadSoldier || !player || !CanCollect(*player, *source))
            return;

        ItemPosCountVec destination;
        InventoryResult result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Pack, 1);
        if (result != EQUIP_ERR_OK)
        {
            player->SendEquipError(result, nullptr, nullptr, Pack);
            return;
        }

        // The cover spell is still executing. Run the instant item effect now
        // and acknowledge only the pack actually stored by the native spell.
        uint32 const before = player->GetItemCount(Pack);
        if (player->CastSpell(player, CreatePack, true) == SPELL_CAST_OK && player->GetItemCount(Pack) > before)
            source->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hand_me_downs_supplies::CheckCast);
        AfterHit += SpellHitFn(spell_hand_me_downs_supplies::Collect);
    }
};

constexpr uint32 WingsOfSteel = 37139;
constexpr uint32 WingsOfSteelVehicle = 490;
constexpr uint32 WingsLandingPoint = 17;
constexpr uint32 WingsSlowFall = 12438;
constexpr uint32 WingsEject = 68576;
constexpr uint8 MaxWingsLandingAttempts = 4;

struct npc_wings_of_steel : SmartAI
{
    explicit npc_wings_of_steel(Creature* creature) : SmartAI(creature) { }

    bool CanBoard() const
    {
        Vehicle const* vehicle = GetWingsVehicle();
        return vehicle && !_arrived && me->IsAlive() && !me->IsDespawn() && !vehicle->GetPassenger(0);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (_arrived && seat == 0 && apply)
        {
            // A native join queued before arrival may complete after it.
            // Let the join finish before running the protected exit again.
            SetDespawnTime(0);
            _returnScheduled = false;
            _landingAttempts = 0;
            _retryDelay = 1;
            return;
        }

        SmartAI::PassengerBoarded(passenger, seat, apply);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        bool const landing = !_arrived && type == POINT_MOTION_TYPE && point == WingsLandingPoint &&
            HasEscortState(SMART_ESCORT_ESCORTING) && GetScript()->GetPathId() == WingsOfSteel && GetWingsVehicle();
        SmartAI::MovementInform(type, point);
        if (landing)
        {
            _arrived = true;
            LandPassenger();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!_arrived || _returnScheduled || me->IsDespawn())
            return;

        Vehicle const* vehicle = GetWingsVehicle();
        if (vehicle && !vehicle->GetPassenger(0))
            ScheduleReturn();
        else if (_retryDelay)
        {
            if (_retryDelay > diff)
                _retryDelay -= diff;
            else
                LandPassenger();
        }
    }

    void JustRespawned() override
    {
        _arrived = false;
        _returnScheduled = false;
        _landingAttempts = 0;
        _retryDelay = 0;
        SmartAI::JustRespawned();
    }

private:
    Vehicle* GetWingsVehicle() const
    {
        Vehicle* vehicle = me->GetVehicleKit();
        return me->GetEntry() == WingsOfSteel && me->GetMapId() == 1 && me->GetDBTableGUIDLow() && vehicle &&
            vehicle->GetVehicleInfo()->ID == WingsOfSteelVehicle ? vehicle : nullptr;
    }

    void LandPassenger()
    {
        _retryDelay = 0;
        Vehicle* vehicle = GetWingsVehicle();
        if (!vehicle)
            return;

        Unit* occupant = vehicle->GetPassenger(0);
        if (!occupant)
        {
            ScheduleReturn();
            return;
        }

        ++_landingAttempts;
        if (Player* rider = occupant->ToPlayer(); rider && rider->IsAlive() && rider->GetVehicle() == vehicle)
        {
            if (_landingAttempts == 1 || !rider->HasAura(WingsSlowFall, rider->GetGUID()))
                rider->CastSpell(rider, WingsSlowFall, true);

            if (rider->HasAura(WingsSlowFall, rider->GetGUID()) && vehicle->GetPassenger(0) == rider)
            {
                me->CastSpell(me, WingsEject, true);
                if (!vehicle->GetPassenger(0) && rider->GetVehicle() != vehicle)
                {
                    ScheduleReturn();
                    return;
                }
            }
        }

        if (_landingAttempts < MaxWingsLandingAttempts)
            _retryDelay = 250;
        else
            TC_LOG_WARN("scripts", "Wings of Steel: landing could not safely detach the passenger of spawn " UI64FMTD ".", me->GetDBTableGUIDLow());
    }

    void ScheduleReturn()
    {
        _returnScheduled = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        SetDespawnTime(2001);
        StartDespawn();
    }

    uint32 _retryDelay = 0;
    uint8 _landingAttempts = 0;
    bool _arrived = false;
    bool _returnScheduled = false;
};

class condition_wings_of_steel_boarding : public ConditionScript
{
public:
    condition_wings_of_steel_boarding() : ConditionScript("condition_wings_of_steel_boarding") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        WorldObject* clicker = source.mConditionTargets[0];
        WorldObject* clicked = source.mConditionTargets[1];
        Creature* wings = clicked ? clicked->ToCreature() : nullptr;
        auto* ai = wings && wings->IsAIEnabled ? CAST_AI(npc_wings_of_steel, wings->AI()) : nullptr;
        return clicker && clicker->IsPlayer() && ai && ai->CanBoard();
    }
};

constexpr uint32 PushTheButton = 14477;
constexpr uint32 GoblinDetonator = 196870;
constexpr uint32 RiggedToBlow = 14476;
constexpr uint32 TalrendisMarksman = 36660;
constexpr uint32 TalrendisLookout = 98074;
constexpr uint32 TalrendisRunner = 98058;
constexpr uint32 TalrendisExplosionBunny = 36654;
constexpr uint32 TalrendisWarningText = 4;
constexpr std::array<std::pair<uint32, uint32>, 5> TowerExplosions{{
    {98078, 69118}, {98079, 69122}, {98081, 69119}, {98083, 69120}, {98085, 69120}
}};
constexpr std::array<uint32, 3> TalrendisCharges{197344, 197345, 197346};
constexpr std::array<uint32, 3> TalrendisChargeSpawns{34634, 34635, 34637};

uint32 TalrendisArmedCharges(Player const& player)
{
    return std::count_if(TalrendisCharges.begin(), TalrendisCharges.end(),
        [&player](uint32 charge) { return player.GetQuestObjectiveData(RiggedToBlow, charge) > 0; });
}

struct go_azshara_talrendis_charge : GameObjectAI
{
    explicit go_azshara_talrendis_charge(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        _armingPlayer.Clear();
        auto charge = std::find(TalrendisCharges.begin(), TalrendisCharges.end(), go->GetEntry());
        if (charge != TalrendisCharges.end() && go->GetMapId() == 1 &&
            go->GetDBTableGUIDLow() == TalrendisChargeSpawns[charge - TalrendisCharges.begin()] &&
            player->IsAlive() && player->GetQuestStatus(RiggedToBlow) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(RiggedToBlow, *charge) && TalrendisArmedCharges(*player) == 1)
            _armingPlayer = player->GetGUID();

        return false;
    }

    void OnStateChanged(uint32 state, Unit* unit) override
    {
        Player* player = unit ? unit->ToPlayer() : nullptr;
        if (state != GO_ACTIVATED || !player || player->GetGUID() != _armingPlayer)
            return;
        _armingPlayer.Clear();
        if (!player->GetQuestObjectiveData(RiggedToBlow, go->GetEntry()) || TalrendisArmedCharges(*player) != 2)
            return;

        std::list<Creature*> guards;
        GetCreatureListWithEntryInGrid(guards, go, TalrendisMarksman, 65.0f);
        for (Creature* guard : guards)
        {
            if (!guard->IsAlive() || !guard->InSamePhase(player))
                continue;
            if (guard->GetDBTableGUIDLow() == TalrendisLookout)
                sCreatureTextMgr->SendChat(guard, TalrendisWarningText, player->GetGUID(), CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL);
            else if (guard->GetDBTableGUIDLow() == TalrendisRunner && !guard->isInCombat())
            {
                guard->SetWalk(false);
                guard->GetMotionMaster()->MovePoint(RiggedToBlow, 2642.44f, -4240.83f, 162.304f);
                guard->AddDelayedEvent(9000, [guard]
                {
                    if (guard->IsAlive() && !guard->isInCombat())
                        guard->GetMotionMaster()->MoveTargetedHome();
                });
            }
        }
    }

private:
    ObjectGuid _armingPlayer;
};

void ShowTalrendisTowerBlast(GameObject& button, Player const& player)
{
    std::list<Creature*> effects;
    GetCreatureListWithEntryInGrid(effects, &button, TalrendisExplosionBunny, 115.0f);
    for (Creature* actor : effects)
    {
        auto blast = std::find_if(TowerExplosions.begin(), TowerExplosions.end(),
            [actor](auto const& entry) { return entry.first == actor->GetDBTableGUIDLow(); });
        if (blast != TowerExplosions.end() && actor->IsAlive() && actor->InSamePhase(&player))
            actor->CastSpell(actor, blast->second, true);
    }
}

struct npc_azshara_blacken_blast : SmartAI
{
    explicit npc_azshara_blacken_blast(Creature* creature) : SmartAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        constexpr uint32 BlackenTheSkies = 24430;
        constexpr uint32 CommandPostCredit = 36906;
        constexpr uint32 BombExplosion = 69370;
        constexpr uint32 ValormokWindRider = 36793;
        // These placements surround the Command Post objective shown on the Legion quest map.
        // The same creature template also marks the Talrendis tower and another building.
        constexpr std::array<uint64, 7> CommandPostActors{97950, 97951, 97952, 97956, 97958, 97959, 97985};
        if (spell && spell->Id == BombExplosion && caster && me->GetMapId() == 1 &&
            std::find(CommandPostActors.begin(), CommandPostActors.end(), me->GetDBTableGUIDLow()) != CommandPostActors.end())
        {
            Player* pilot = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
            Unit* rider = pilot ? pilot->GetVehicleBase() : nullptr;
            if (rider && rider->GetEntry() == ValormokWindRider && (caster == rider || caster == pilot) &&
                pilot->GetQuestStatus(BlackenTheSkies) == QUEST_STATUS_INCOMPLETE &&
                !pilot->GetQuestObjectiveData(BlackenTheSkies, CommandPostCredit))
                pilot->RewardPlayerAndGroupAtEvent(CommandPostCredit, pilot);
        }

        SmartAI::SpellHit(caster, spell);
    }
};

constexpr uint64 DetonatorSpawn = 181401;
constexpr uint32 Gorek = 36662;
constexpr uint64 GorekSpawn = 3101072;

constexpr uint32 IceCold = 14261;
constexpr uint32 SableDrake = 36640;
constexpr uint32 Cryomatic = 49596;
constexpr uint32 FreezeLens = 69230;
constexpr uint32 Frozen = 69202;
constexpr uint32 FrozenStun = 163091;

struct npc_ice_cold_sable_drake : SmartAI
{
    explicit npc_ice_cold_sable_drake(Creature* creature) : SmartAI(creature) { }

    bool CanFreeze(Player const& player) const
    {
        return !_freezer && me->IsAlive() && me->GetEntry() == SableDrake && me->GetDBTableGUIDLow() &&
            me->GetMapId() == 1 && me->GetZoneId() == 16 && Eligible(player);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        if (!spell || spell->Id != FreezeLens)
            return;

        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !CanFreeze(*player) || !me->HasAura(FreezeLens, player->GetGUID()))
            return;

        _freezer = player->GetGUID();
        _attempt = player->GetQuestCancellationReceipt(IceCold);
        _timer = 7000;
        me->AddAura(Frozen, me);
        me->AddAura(FrozenStun, me);
    }

    void Reset() override
    {
        CancelFreeze();
        SmartAI::Reset();
    }

    void JustDied(Unit* killer) override
    {
        ClearFreeze();
        SmartAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!_freezer || !me->IsAlive())
            return;

        auto attempt = _attempt.lock();
        auto* player = ObjectAccessor::GetPlayer(*me, _freezer);
        if (!attempt || attempt->load(std::memory_order_acquire) || !player || !Eligible(*player))
        {
            CancelFreeze();
            return;
        }

        if (diff < _timer)
        {
            _timer -= diff;
            return;
        }

        // A normal tap already supplies its player and group through Unit::Kill.
        // Untapped Cryomatic deaths use the quest event credit without adding combat loot.
        bool const nativeTap = me->IsDamageEnoughForLootingAndReward() && me->GetLootRecipient();
        ClearFreeze();
        me->Kill(me);
        if (!me->IsAlive() && !nativeTap && !attempt->load(std::memory_order_acquire) && Eligible(*player))
        {
            // The generic creature-event helper tries talk credit for the owner first.
            // Use the real corpse for kill attribution and native group range instead.
            auto const reward = [this](Player* member)
            {
                if (member && member->IsInWorld() && (member->IsAlive() || !member->GetCorpse()) &&
                    me->InSamePhase(member) && member->IsAtGroupRewardDistance(me))
                    member->KilledMonsterCredit(SableDrake, me->GetGUID());
            };
            if (auto* group = player->GetGroup())
                group->BroadcastWorker(reward);
            else
                reward(player);
        }
    }

private:
    ObjectGuid _freezer;
    std::weak_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _timer = 0;

    bool Eligible(Player const& player) const
    {
        return player.IsInWorld() && player.IsAlive() && me->IsInMap(&player) && me->InSamePhase(&player) &&
            player.GetQuestStatus(IceCold) == QUEST_STATUS_INCOMPLETE;
    }

    void ClearFreeze()
    {
        _freezer.Clear();
        _attempt.reset();
        _timer = 0;
    }

    void CancelFreeze()
    {
        if (!_freezer)
            return;

        ObjectGuid const caster = _freezer;
        ClearFreeze();
        me->RemoveAurasDueToSpell(FreezeLens, caster);
        me->RemoveAurasDueToSpell(Frozen, me->GetGUID());
        me->RemoveAurasDueToSpell(Frozen, caster);
        me->RemoveAurasDueToSpell(FrozenStun, me->GetGUID());
    }
};

class spell_ice_cold_cryomatic : public SpellScript
{
    PrepareSpellScript(spell_ice_cold_cryomatic);

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        auto* target = GetExplTargetUnit();
        auto* creature = target ? target->ToCreature() : nullptr;
        auto* drake = creature && creature->IsAIEnabled ? CAST_AI(npc_ice_cold_sable_drake, creature->AI()) : nullptr;
        return player && item && item->GetEntry() == Cryomatic && drake && drake->CanFreeze(*player)
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ice_cold_cryomatic::CheckCast);
    }
};

namespace ArcanePinnacle
{
constexpr uint32 Kalimdor = 1, Area = 4801;
constexpr uint32 WatchYourStep = 14296, ArcaneTrial = 35171, Energized = 68613;
constexpr uint32 SummitImage = 36361, SummitSpawn = 146770234, LatentEnergy = 196407;
constexpr uint8 RequiredCharges = 6;
constexpr uint32 Asylum = 14299, Retreat = 201606, SeeTower = 69952, TowerPortal = 69953;
constexpr uint32 SharedPortal = 195364, SharedPortalSpawn = 665941;
constexpr uint32 TrialReturnPortal = 195681, TrialReturnSpell = 66827;
constexpr uint32 DetonationOrb = 36295, DetonationProperties = 64, DetonationFaction = 14;
constexpr uint32 DetonationSummon = 68601, DetonationBlast = 68602, DetonationAura = 68603, DetonationMissile = 68606;

bool IsDetonationLauncher(Unit const* unit)
{
    auto const* launcher = unit ? unit->ToCreature() : nullptr;
    if (!launcher || launcher->GetMapId() != Kalimdor || launcher->GetEntry() != ArcaneTrial ||
        !launcher->IsInWorld() || !launcher->IsAlive() || !launcher->HasAura(DetonationAura))
        return false;
    uint32 const spawn = launcher->GetDBTableGUIDLow();
    return spawn == 99832 || spawn == 99836 || spawn == 99848;
}

bool CanFaceDetonation(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->GetMapId() == Kalimdor &&
        player->GetAreaId() == Area && player->GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE &&
        !player->IsSpectator() && !player->isGameMaster() && !player->HasPendingTeleport() &&
        !player->isInFlight() && !player->GetVehicle();
}

bool CanLaunchDetonation(Unit const& launcher, Player const* player)
{
    return CanFaceDetonation(player) && !player->IsFalling() &&
        launcher.IsWithinDistInMap(player, 30.0f) && launcher.IsWithinLOSInMap(player);
}

bool IsNearestDetonationLauncher(Unit const& launcher, Player const& player)
{
    std::list<Creature*> launchers;
    player.GetCreatureListWithEntryInGrid(launchers, ArcaneTrial, 30.0f);
    auto const distance = launcher.GetExactDist(&player);
    return std::ranges::none_of(launchers, [&launcher, &player, distance](Creature const* other)
    {
        if (other == &launcher || !IsDetonationLauncher(other) || !CanLaunchDetonation(*other, &player))
            return false;
        auto const otherDistance = other->GetExactDist(&player);
        return otherDistance < distance || (otherDistance == distance && other->GetGUID() < launcher.GetGUID());
    });
}

bool HasDetonationAttempt(Player& player, std::shared_ptr<QuestCancellationReceipt const> const& attempt)
{
    return attempt && !attempt->load(std::memory_order_acquire) && attempt == player.GetQuestCancellationReceipt(WatchYourStep);
}

class spell_azshara_detonation_targeting : public SpellScript
{
    PrepareSpellScript(spell_azshara_detonation_targeting);

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({DetonationMissile}); }

    void Select(std::list<WorldObject*>& targets)
    {
        Unit* launcher = GetCaster();
        if (!IsDetonationLauncher(launcher))
        {
            targets.clear();
            return;
        }
        targets.remove_if([this, launcher](WorldObject* object)
        {
            Player* player = object->ToPlayer();
            if (!CanLaunchDetonation(*launcher, player) || !IsNearestDetonationLauncher(*launcher, *player))
                return true;
            auto attempt = player->GetQuestCancellationReceipt(WatchYourStep);
            if (!attempt)
                return true;
            _attempts.try_emplace(player->GetGUID(), std::move(attempt));
            return false;
        });
    }

    void Fire(SpellEffIndex)
    {
        Unit* launcher = GetCaster();
        Player* player = GetHitPlayer();
        if (!IsDetonationLauncher(launcher) || !CanLaunchDetonation(*launcher, player))
            return;
        auto const attempt = _attempts.find(player->GetGUID());
        if (attempt != _attempts.end() && HasDetonationAttempt(*player, attempt->second))
            launcher->CastSpell(player, DetonationMissile, true, nullptr, nullptr, player->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_detonation_targeting::Select, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_detonation_targeting::Fire, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _attempts;
};

class spell_azshara_detonation_missile : public SpellScript
{
    PrepareSpellScript(spell_azshara_detonation_missile);

    void RememberAttempt()
    {
        if (Unit* original = GetOriginalCaster())
            if (Player* player = original->ToPlayer(); IsDetonationLauncher(GetCaster()) && player == GetExplTargetUnit() && CanFaceDetonation(player))
                _attempt = player->GetQuestCancellationReceipt(WatchYourStep);
    }

    void CheckImpact(SpellEffIndex effect)
    {
        Unit* original = GetOriginalCaster();
        Player* player = original ? original->ToPlayer() : nullptr;
        if (!IsDetonationLauncher(GetCaster()) || !CanFaceDetonation(player) || !HasDetonationAttempt(*player, _attempt))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_azshara_detonation_missile::RememberAttempt);
        OnEffectHit += SpellEffectFn(spell_azshara_detonation_missile::CheckImpact, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_azshara_detonation_summon : public SpellScript
{
    PrepareSpellScript(spell_azshara_detonation_summon);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({DetonationBlast}) && sSummonPropertiesStore.LookupEntry(DetonationProperties);
    }

    void RememberAttempt()
    {
        if (Unit* original = GetOriginalCaster())
            if (Player* player = original->ToPlayer(); IsDetonationLauncher(GetCaster()) && CanFaceDetonation(player))
                _attempt = player->GetQuestCancellationReceipt(WatchYourStep);
    }

    void Publish(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Creature* launcher = GetCaster()->ToCreature();
        Unit* original = GetOriginalCaster();
        Player* player = original ? original->ToPlayer() : nullptr;
        auto const* destination = GetExplTargetDest();
        if (!destination || !IsDetonationLauncher(launcher) || !CanFaceDetonation(player) ||
            !launcher->InSamePhase(player) || !HasDetonationAttempt(*player, _attempt))
            return;

        Position const& point = *destination;
        auto* map = launcher->GetMap();
        auto orb = std::make_unique<TempSummon>(sSummonPropertiesStore.LookupEntry(DetonationProperties), launcher, false);
        if (!orb->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(),
                DetonationOrb, 0, TEAM_OTHER, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation()))
        {
            TC_LOG_ERROR("scripts", "Arcane Pinnacle: failed to create detonation orb for launcher %u", launcher->GetDBTableGUIDLow());
            return;
        }
        player->BindQuestObject(WatchYourStep, orb.get());
        if (!orb->HasQuestObjectScope())
            return;
        orb->SetPhaseId(player->GetPhases(), false);
        orb->SetHomePosition(point);
        orb->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, DetonationSummon);
        orb->InitStats(GetSpellInfo()->GetDuration());
        orb->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        orb->SetReactState(REACT_PASSIVE);
        orb->setFaction(DetonationFaction);
        if (map->AddToMap(static_cast<Creature*>(orb.get())))
            orb.release()->InitSummon();
        else
        {
            launcher->GetSummonList(DetonationOrb)->remove(orb->GetGUID());
            TC_LOG_ERROR("scripts", "Arcane Pinnacle: failed to publish detonation orb for launcher %u", launcher->GetDBTableGUIDLow());
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_azshara_detonation_summon::RememberAttempt);
        OnEffectHit += SpellEffectFn(spell_azshara_detonation_summon::Publish, EFFECT_0, SPELL_EFFECT_SUMMON);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

Player* DetonationParticipant(Creature const* orb)
{
    if (!orb || orb->GetEntry() != DetonationOrb || !orb->ToTempSummon() ||
        orb->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != DetonationSummon || orb->IsQuestObjectExpired())
        return nullptr;
    auto const scope = orb->GetQuestObjectScope().lock();
    Player* player = scope ? ObjectAccessor::GetPlayer(*orb, scope->Owner) : nullptr;
    return CanFaceDetonation(player) && orb->InSamePhase(player) && HasDetonationAttempt(*player, scope->CancellationReceipt()) ?
        player : nullptr;
}

struct npc_azshara_detonation_orb : PassiveAI
{
    explicit npc_azshara_detonation_orb(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        auto* orb = me->ToTempSummon();
        if (!orb || _detonated)
            return;
        if (!DetonationParticipant(me))
        {
            orb->UnSummon();
            return;
        }
        if (_warning > diff)
        {
            _warning -= diff;
            return;
        }
        _detonated = true;
        me->CastSpell(me, DetonationBlast, true);
        orb->UnSummon(500);
    }

    // The period and missile travel are native. Leave a short warning after the orb arrives.
    uint32 _warning = 1500;
    bool _detonated = false;
};

class spell_azshara_detonation_blast : public SpellScript
{
    PrepareSpellScript(spell_azshara_detonation_blast);

    void Select(std::list<WorldObject*>& targets)
    {
        Player* player = DetonationParticipant(GetCaster()->ToCreature());
        targets.remove_if([player](WorldObject const* target) { return !player || target != player; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_detonation_blast::Select, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_detonation_blast::Select, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azshara_detonation_blast::Select, EFFECT_2, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

bool IsSummitImage(Creature const& creature)
{
    return creature.GetEntry() == SummitImage && creature.GetDBTableGUIDLow() == SummitSpawn && creature.GetMapId() == Kalimdor;
}

bool HasAsylum(Player const& player)
{
    QuestStatus const status = player.GetQuestStatus(Asylum);
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

bool CanRevealRetreat(Creature const& image, Player const& player)
{
    return IsSummitImage(image) && HasAsylum(player) && player.IsAlive() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && image.IsWithinDistInMap(&player, 22.0f) && image.IsWithinLOSInMap(&player);
}

bool IsOwnedRetreat(GameObject const& portal, Player& player)
{
    if (portal.GetEntry() != Retreat || portal.GetMapId() != Kalimdor || portal.GetDBTableGUIDLow() ||
        portal.GetSpellId() != SeeTower || portal.GetSummonerGUID() != ObjectGuid::Create<HighGuid::Creature>(Kalimdor, SummitImage, SummitSpawn) ||
        !portal.IsInWorld() || !portal.isSpawned() || portal.IsQuestObjectExpired())
        return false;

    auto const scope = portal.GetQuestObjectScope().lock();
    return scope && scope->Owner == player.GetGUID() && scope->CancellationReceipt() == player.GetQuestCancellationReceipt(Asylum);
}

GameObject* FindRetreat(Creature const& image, Player& player)
{
    std::list<GameObject*> portals;
    image.GetGameObjectListWithEntryInGrid(portals, Retreat, 20.0f);
    auto const found = std::ranges::find_if(portals, [&player](GameObject const* portal)
    {
        return IsOwnedRetreat(*portal, player);
    });
    return found == portals.end() ? nullptr : *found;
}

class spell_azshara_reveal_retreat : public SpellScript
{
    PrepareSpellScript(spell_azshara_reveal_retreat);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({TowerPortal});
    }

    void PublishRetreat()
    {
        Creature* image = GetCaster()->ToCreature();
        Player* player = GetHitPlayer();
        if (!image || !player || !CanRevealRetreat(*image, *player) || !player->HasAura(SeeTower, image->GetGUID()) ||
            FindRetreat(*image, *player))
            return;

        Map* map = image->GetMap();
        auto const* site = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Kalimdor, SharedPortal, SharedPortalSpawn));
        if (!site || !site->IsInWorld())
        {
            player->RemoveAurasDueToSpell(SeeTower, image->GetGUID());
            return;
        }

        Position const position = site->GetPosition();
        G3D::Quat const rotation(G3D::Matrix3::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f));
        auto portal = std::make_unique<GameObject>();
        if (!portal->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Retreat, map,
                image->GetPhaseMask(), position, rotation, 100, GO_STATE_READY))
        {
            player->RemoveAurasDueToSpell(SeeTower, image->GetGUID());
            return;
        }

        portal->SetPhaseId(image->GetPhases(), false);
        portal->SetSummonerGUID(image->GetGUID());
        portal->SetSpellId(SeeTower);
        portal->SetRespawnTime(5 * MINUTE);
        portal->m_invisibility.AddFlag(INVISIBILITY_UNK5);
        portal->m_invisibility.AddValue(INVISIBILITY_UNK5, 1);
        player->BindQuestObject(Asylum, portal.get());
        if (!portal->EnableQuestScopedCollision() || !map->AddToMap(portal.get()))
        {
            portal->CleanupsBeforeDelete();
            player->RemoveAurasDueToSpell(SeeTower, image->GetGUID());
            return;
        }

        portal.release();
        player->UpdateObjectVisibility();
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_azshara_reveal_retreat::PublishRetreat);
    }
};

struct TrialPortal
{
    uint32 Area;
    uint32 Stone;
    uint32 StoneSpawn;
    uint32 Reveal;
    uint32 Gate;
    uint32 GateSpawn;
    uint32 Travel;
    uint32 ReturnSpawn;
};

constexpr TrialPortal TrialPortals[] =
{
    {4799, 196460, 665731, 68695, 195678, 665942, 68698, 665944},
    {5333, 196459, 665730, 68696, 195680, 665943, 68697, 665945},
    {4800, 196461, 665733, 68694, SharedPortal, SharedPortalSpawn, 68699, 665946},
};

TrialPortal const* TrialForObject(GameObject const& object)
{
    if (object.GetMapId() != Kalimdor)
        return nullptr;
    auto const found = std::ranges::find_if(TrialPortals, [&object](TrialPortal const& trial)
    {
        uint32 const entry = object.GetEntry();
        uint32 const spawn = object.GetDBTableGUIDLow();
        return (entry == trial.Stone && spawn == trial.StoneSpawn) ||
            (entry == trial.Gate && spawn == trial.GateSpawn) ||
            (entry == TrialReturnPortal && spawn == trial.ReturnSpawn);
    });
    return found == std::end(TrialPortals) ? nullptr : found;
}

bool RetreatHasPriority(Player const& player)
{
    return HasAsylum(player) && player.HasAura(SeeTower);
}

TrialPortal const* SelectedTrial(Player const& player)
{
    auto const found = std::ranges::find_if(TrialPortals, [&player](TrialPortal const& trial)
    {
        return player.HasAura(trial.Reveal, player.GetGUID());
    });
    return found == std::end(TrialPortals) ? nullptr : found;
}

void ClearTrialSelection(Player& player, uint32 keep = 0)
{
    for (auto const& trial : TrialPortals)
        if (trial.Reveal != keep)
            player.RemoveAurasDueToSpell(trial.Reveal, player.GetGUID());
}

struct go_azshara_pinnacle_trial_portal : GameObjectAI
{
    explicit go_azshara_pinnacle_trial_portal(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto const* trial = TrialForObject(*go);
        auto const* player = seer ? seer->ToPlayer() : nullptr;
        if (!trial || go->GetEntry() != trial->Gate)
            return true;
        if (!player || RetreatHasPriority(*player))
            return false;
        auto const* selected = SelectedTrial(*player);
        return selected ? selected == trial : trial->Gate == SharedPortal;
    }

    bool GossipUse(Player* player) override
    {
        auto const* trial = TrialForObject(*go);
        if (!trial)
            return false;
        bool const returning = go->GetEntry() == TrialReturnPortal;
        if (!player || !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetVehicle() || player->isInFlight() || player->GetAreaId() != (returning ? trial->Area : Area) ||
            !go->isSpawned() || go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !player->canSeeOrDetect(go) || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) ||
            !go->IsWithinLOSInMap(player))
            return true;

        if (returning)
        {
            go->CastSpell(player, TrialReturnSpell);
            return true;
        }

        if (RetreatHasPriority(*player))
            return true;
        if (go->GetEntry() == trial->Stone)
        {
            if (!player->HasAura(trial->Reveal, player->GetGUID()))
                player->CastSpell(player, trial->Reveal, true);
            if (player->HasAura(trial->Reveal, player->GetGUID()))
            {
                ClearTrialSelection(*player, trial->Reveal);
                player->UpdateObjectVisibility();
            }
        }
        else if (SelectedTrial(*player) == trial)
        {
            go->CastSpell(player, trial->Travel);
            if (player->HasPendingTeleport())
                ClearTrialSelection(*player);
        }
        return true;
    }

    bool GossipHello(Player* player, bool isUse) override
    {
        return !isUse && GossipUse(player);
    }
};

struct go_azshara_xylem_retreat : GameObjectAI
{
    explicit go_azshara_xylem_retreat(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (HasAsylum(*player) && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
            !player->GetVehicle() && !player->isInFlight() && player->HasAura(SeeTower, go->GetSummonerGUID()) &&
            IsOwnedRetreat(*go, *player) && !go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
            go->InSamePhase(player) &&
            go->IsWithinDistInMap(player, go->GetInteractionDistance()) && go->IsWithinLOSInMap(player))
            go->CastSpell(player, TowerPortal);
        return true;
    }
};

struct PadLanding
{
    uint32 Spawn;
    Position Landing;
};

// Positions reconstructed from the placed pads, conduits and 26972 terrain.
// Each landing leaves space to walk to a conduit or the next trigger circle.
PadLanding const PadLandings[] =
{
    {35183,  {4840.222f, -6444.590f, 19.601f, 3.338f}},
    {665096, {4855.308f, -6510.675f, 25.991f, 2.749f}},
    {665101, {4904.043f, -6545.442f, 31.745f, 5.694f}},
    {665102, {4949.756f, -6546.106f, 37.776f, 5.498f}},
    {665522, {4995.035f, -6481.774f, 62.948f, 1.767f}},
    {665307, {4992.755f, -6435.618f, 83.049f, 1.178f}},
    {665308, {4917.806f, -6409.864f, 88.872f, 3.927f}},
    {665310, {4885.015f, -6475.092f, 108.325f, 4.320f}},
    {665312, {4940.016f, -6505.485f, 121.283f, 6.087f}},
    {665313, {4972.959f, -6472.013f, 134.056f, 0.982f}},
    {665526, {4972.656f, -6468.936f, 134.165f, 5.498f}},
    {665314, {4936.822f, -6460.640f, 160.730f, 3.338f}},
};

class spell_azshara_pinnacle_jump : public SpellScript
{
    PrepareSpellScript(spell_azshara_pinnacle_jump);

    void SetLanding(SpellEffIndex effect)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* trigger = GetExplTargetUnit();
        WorldLocation* destination = GetHitDest();
        if (!player || player->GetMapId() != Kalimdor ||
            !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetVehicle() || player->isInFlight() || player->IsFlying() || !player->IsSplineFinished() ||
            !destination || !trigger || trigger == player || trigger->GetEntry() != WORLD_TRIGGER ||
            !player->IsWithinDistInMap(trigger, 4.0f))
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        GameObject const* pad = trigger->FindNearestGameObject(LatentEnergy, 0.5f);
        auto const landing = std::ranges::find(PadLandings, pad ? pad->GetDBTableGUIDLow() : 0, &PadLanding::Spawn);
        if (landing == std::end(PadLandings) || pad->GetAreaId() != Area || !pad->isSpawned() || !pad->InSamePhase(player))
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        destination->Relocate(landing->Landing);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_azshara_pinnacle_jump::SetLanding, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

struct npc_azshara_pinnacle_xylem : SmartAI
{
    explicit npc_azshara_pinnacle_xylem(Creature* creature) : SmartAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);
        if (Player* player = who->ToPlayer())
        {
            CheckArrival(*player);
            RevealRetreat(*player);
        }
    }

    void sGossipHello(Player* player) override
    {
        CheckArrival(*player);
        RevealRetreat(*player);
        SmartAI::sGossipHello(player);
    }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() == Asylum)
            RevealRetreat(*player);
    }

    void sQuestReward(Player* player, Quest const* quest, uint32 option) override
    {
        if (IsSummit() && quest->GetQuestId() == WatchYourStep)
            player->RemoveAurasDueToSpell(Energized, player->GetGUID());
        SmartAI::sQuestReward(player, quest, option);
    }

private:
    bool IsSummit() const
    {
        return IsSummitImage(*me);
    }

    void RevealRetreat(Player& player)
    {
        if (!CanRevealRetreat(*me, player))
            return;
        if (!player.HasAura(SeeTower, me->GetGUID()) || !FindRetreat(*me, player))
            me->CastSpell(&player, SeeTower, true);
    }

    void CheckArrival(Player& player)
    {
        if (!IsSummit() || !player.IsAlive() || player.HasPendingTeleport() ||
            player.GetQuestStatus(WatchYourStep) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(&player))
            return;

        if (Aura const* charge = player.GetAura(Energized, player.GetGUID()); charge && charge->GetStackAmount() >= RequiredCharges)
            player.KilledMonsterCredit(ArcaneTrial);
    }
};
}

namespace AzuregosRefuge
{
constexpr uint32 Kalimdor = 1, Azshara = 16, Refuge = 1224;
constexpr uint32 Portal = 196474, PortalSpawn = 139715;
constexpr uint32 Anara = 37040, AnaraSpawn = 146771564, AnaraSpiritOption = 37040, Body = 37053;
constexpr uint32 Azuregos = 36436, AzuregosSpawn = 250501, FinalMenu = 36877;
constexpr uint32 RefugePhaseMask = 4;
constexpr uint32 FindAzuregos = 14389, ConvinceAzuregos = 14390, TurningTheTables = 14391;
constexpr uint32 ForceFall = 69814, Fall = 68744, SafeFall = 82655;
constexpr uint32 Landing = 75404, DeathIllusion = 69812, CancelDeath = 69825;

bool CanVisit(Player const& player)
{
    return player.IsAlive() && player.GetTeam() == HORDE && player.GetMapId() == Kalimdor &&
        !player.GetQuestRewardStatus(TurningTheTables) &&
        (player.IsActiveQuest(FindAzuregos) || player.GetQuestRewardStatus(FindAzuregos) ||
            player.IsActiveQuest(ConvinceAzuregos) || player.IsActiveQuest(TurningTheTables));
}

bool IsInRefuge(Player const& player)
{
    return player.GetMapId() == Kalimdor && player.GetZoneId() == Azshara && player.GetAreaId() == Refuge;
}

bool IsAnara(Creature const& creature)
{
    return creature.GetEntry() == Anara && creature.GetDBTableGUIDLow() == AnaraSpawn && creature.GetMapId() == Kalimdor;
}

struct npc_azshara_refuge_azuregos : SmartAI
{
    explicit npc_azshara_refuge_azuregos(Creature* creature) : SmartAI(creature) { }

    bool CanSpeakWith(Player const& player, float distance) const
    {
        return me->GetEntry() == Azuregos && me->GetDBTableGUIDLow() == AzuregosSpawn && me->GetMapId() == Kalimdor &&
            CanVisit(player) && player.HasAura(DeathIllusion, player.GetGUID()) &&
            me->IsWithinDistInMap(&player, distance) && me->IsWithinLOSInMap(&player);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);
        if (Player* player = who->ToPlayer())
            Discover(*player);
    }

    void sGossipHello(Player* player) override
    {
        Discover(*player);
        SmartAI::sGossipHello(player);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& shown = player->PlayerTalkClass->GetGossipMenu();
        if (menu == FinalMenu && option == 0 && shown.GetMenuId() == menu && shown.GetItem(option) &&
            CanSpeakWith(*player, INTERACTION_DISTANCE) && player->GetQuestStatus(ConvinceAzuregos) == QUEST_STATUS_INCOMPLETE)
            player->CompleteQuest(ConvinceAzuregos);
        SmartAI::sGossipSelect(player, menu, option);
    }

private:
    void Discover(Player& player)
    {
        if (CanSpeakWith(player, 50.0f) && player.GetQuestStatus(FindAzuregos) == QUEST_STATUS_INCOMPLETE)
            player.CompleteQuest(FindAzuregos);
    }
};

class go_azshara_ambitious_reach : public GameObjectScript
{
public:
    go_azshara_ambitious_reach() : GameObjectScript("go_azshara_ambitious_reach") { }

    bool OnGossipHello(Player* player, GameObject* portal) override
    {
        if (portal->GetEntry() != Portal || portal->GetDBTableGUIDLow() != PortalSpawn || portal->GetMapId() != Kalimdor)
            return false;

        if (CanVisit(*player) && !player->IsSpectator() && !player->GetVehicle() &&
            !player->GetTransport() && !player->isInFlight() && !player->HasPendingTeleport() &&
            !player->HasAura(Fall) && !player->HasAura(DeathIllusion) && portal->isSpawned() &&
            !portal->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) && portal->InSamePhase(player) &&
            portal->IsWithinDistInMap(player, portal->GetInteractionDistance()) && portal->IsWithinLOSInMap(player))
            portal->CastSpell(player, ForceFall);

        return true;
    }
};

class spell_azshara_fall_to_refuge : public AuraScript
{
    PrepareAuraScript(spell_azshara_fall_to_refuge);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Landing, DeathIllusion, SafeFall});
    }

    void CheckLanding(AuraEffect const* effect)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || player->HasPendingTeleport())
            return;

        SpellTargetPosition const* arrival = sSpellMgr->GetSpellTargetPosition(Fall);
        if (!arrival || !CanVisit(*player) || !IsInRefuge(*player) ||
            player->GetExactDist2d(arrival->target_X, arrival->target_Y) > 16.0f)
        {
            Remove(AURA_REMOVE_BY_DEFAULT);
            return;
        }

        if (player->IsFalling() || player->GetVehicle() || player->IsFlying() || player->IsInWater())
            return;

        float const z = player->GetPositionZ();
        float const ground = player->GetHeight(player->GetPositionX(), player->GetPositionY(), z + 1.0f, true, 3.0f);
        if (std::abs(z - ground) > 0.8f)
            return;

        if (!player->HasAura(DeathIllusion))
            player->CastSpell(player, DeathIllusion, true, nullptr, effect);
        if (player->HasAura(DeathIllusion))
            player->CastSpell(player, Landing, true, nullptr, effect);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_azshara_fall_to_refuge::CheckLanding, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_azshara_leave_spirit_refuge : public SpellScript
{
    PrepareSpellScript(spell_azshara_leave_spirit_refuge);

    void RemoveIllusion(SpellEffIndex)
    {
        if (Player* player = GetHitPlayer())
            if (Creature* healer = GetCaster()->ToCreature(); healer && IsAnara(*healer))
                player->RemoveAurasDueToSpell(DeathIllusion, player->GetGUID());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azshara_leave_spirit_refuge::RemoveIllusion, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class npc_azshara_refuge_anara : public CreatureScript
{
public:
    npc_azshara_refuge_anara() : CreatureScript("npc_azshara_refuge_anara") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!IsAnara(*creature) || !player->IsAlive() || !player->HasAura(DeathIllusion, player->GetGUID()))
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->ADD_GOSSIP_ITEM_DB(AnaraSpiritOption, 0, GOSSIP_SENDER_MAIN, CancelDeath);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != CancelDeath || !IsAnara(*creature))
            return false;

        player->PlayerTalkClass->SendCloseGossip();
        if (player->IsAlive() && player->HasAura(DeathIllusion, player->GetGUID()) &&
            creature->IsWithinDistInMap(player, INTERACTION_DISTANCE) && creature->IsWithinLOSInMap(player))
            creature->CastSpell(player, CancelDeath, true);
        return true;
    }
};

class spell_azshara_spirit_refuge : public AuraScript
{
    PrepareAuraScript(spell_azshara_spirit_refuge);

    void RemoveBody(AuraEffect const*, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        GuidList const bodies = *player->GetSummonList(Body);
        for (auto const& guid : bodies)
            if (auto* creature = player->GetMap()->GetCreature(guid))
                if (auto* body = creature->ToTempSummon(); body && body->GetSummonerGUID() == player->GetGUID() &&
                    body->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == DeathIllusion)
                    body->DespawnOrUnsummon();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azshara_spirit_refuge::RemoveBody, EFFECT_0,
            SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_azshara_refuge_body : NullCreatureAI
{
    explicit npc_azshara_refuge_body(Creature* creature) : NullCreatureAI(creature) { }

    void InitializeAI() override
    {
        auto* body = me->ToTempSummon();
        if (!body || !body->GetSummonerGUID().IsPlayer() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != DeathIllusion)
            return;

        // The summon is created before the player's pending phase update.
        me->SetPhaseMask(me->GetPhaseMask() | RefugePhaseMask, false);
        me->SetStandState(UNIT_STAND_STATE_DEAD);
    }
};

class player_azshara_spirit_refuge : public PlayerScript
{
public:
    player_azshara_spirit_refuge() : PlayerScript("player_azshara_spirit_refuge") { }

    void OnBeforeLogout(Player* player) override
    {
        if (player->HasAura(DeathIllusion, player->GetGUID()))
            player->RemoveAurasDueToSpell(DeathIllusion, player->GetGUID());
    }
};
}

class go_azshara_goblin_detonator : public GameObjectScript
{
public:
    go_azshara_goblin_detonator() : GameObjectScript("go_azshara_goblin_detonator") { }

    bool OnGossipHello(Player* player, GameObject* button) override
    {
        if (button->GetEntry() != GoblinDetonator || button->GetDBTableGUIDLow() != DetonatorSpawn ||
            button->GetMapId() != 1)
            return false;

        QuestStatus const status = player->GetQuestStatus(PushTheButton);
        if ((status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE) ||
            player->FindQuestSlot(PushTheButton) >= MAX_QUEST_LOG_SIZE ||
            player->GetQuestObjectiveData(PushTheButton, GoblinDetonator) ||
            !player->IsAlive() || !button->isSpawned() || button->getLootState() != GO_READY ||
            !button->IsWithinDistInMap(player, button->GetInteractionDistance()) ||
            !button->IsWithinLOSInMap(player) ||
            button->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
            return true;

        // Older logs could reach COMPLETE on acceptance with no detonation.
        if (status == QUEST_STATUS_COMPLETE)
            player->IncompleteQuest(PushTheButton);

        button->UseDoorOrButton(0, false, player);
        player->KillCreditGO(GoblinDetonator, button->GetGUID());
        if (player->GetQuestObjectiveData(PushTheButton, GoblinDetonator))
            ShowTalrendisTowerBlast(*button, *player);

        ObjectGuid const speaker = ObjectGuid::Create<HighGuid::Creature>(1, Gorek, GorekSpawn);
        if (Creature* gorek = button->GetMap()->GetCreature(speaker))
            if (gorek->IsAlive() && gorek->IsWithinDistInMap(player, 15.0f))
                sCreatureTextMgr->SendChat(gorek, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);

        player->AddQuestDelayedEvent(PushTheButton, 5500, [player, speaker]
        {
            if (!player->IsInWorld() || !player->IsAlive() || player->GetMapId() != 1 ||
                player->GetQuestStatus(PushTheButton) != QUEST_STATUS_COMPLETE ||
                !player->GetQuestObjectiveData(PushTheButton, GoblinDetonator))
                return;

            if (Creature* gorek = player->GetMap()->GetCreature(speaker))
                if (gorek->IsAlive() && gorek->IsWithinDistInMap(player, 15.0f))
                    sCreatureTextMgr->SendChat(gorek, 1, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        });
        return true;
    }
};
}

void AddSC_azshara_lakeshore_survey()
{
    RegisterCreatureAI(npc_lakeshore_surveyor);
    new condition_lakeshore_survey_station();
    RegisterAuraScript(spell_lakeshore_surveying);
}

void AddSC_azshara_ravencrest_stones()
{
    RegisterCreatureAI(npc_azshara_ravencrest_sister);
    RegisterSpellScript(spell_azshara_disrupt_ravencrest_stone);
}

void AddSC_azshara_jarrodenus_combat()
{
    RegisterSpellScript(spell_azshara_jarrodenus_hadouken);
}

void AddSC_azshara_blacken_command_post()
{
    RegisterCreatureAI(npc_azshara_blacken_blast);
}

void AddSC_azshara_commando_drop()
{
    RegisterCreatureAI(npc_azshara_commando_image);
    RegisterSpellScript(spell_azshara_commando_summon);
    RegisterSpellScript(spell_azshara_commando_return);
}

void AddSC_azshara_grunwald_tower();

void AddSC_azshara_fade()
{
    RegisterCreatureAI(npc_azshara_fade_katrana);
    RegisterCreatureAI(npc_azshara_fade_malicion);
}

void AddSC_azshara_spirit_refuge()
{
    using namespace AzuregosRefuge;
    new go_azshara_ambitious_reach();
    new npc_azshara_refuge_anara();
    new player_azshara_spirit_refuge();
    RegisterCreatureAI(npc_azshara_refuge_azuregos);
    RegisterCreatureAI(npc_azshara_refuge_body);
    RegisterAuraScript(spell_azshara_fall_to_refuge);
    RegisterAuraScript(spell_azshara_spirit_refuge);
    RegisterSpellScript(spell_azshara_leave_spirit_refuge);
}

void AddSC_azshara_pinnacle()
{
    using namespace ArcanePinnacle;
    RegisterSpellScript(spell_azshara_detonation_targeting);
    RegisterSpellScript(spell_azshara_detonation_missile);
    RegisterSpellScript(spell_azshara_detonation_summon);
    RegisterSpellScript(spell_azshara_detonation_blast);
    RegisterCreatureAI(npc_azshara_detonation_orb);
    RegisterSpellScript(spell_azshara_pinnacle_jump);
    RegisterSpellScript(spell_azshara_reveal_retreat);
    RegisterGameObjectAI(go_azshara_pinnacle_trial_portal);
    RegisterGameObjectAI(go_azshara_xylem_retreat);
    RegisterCreatureAI(npc_azshara_pinnacle_xylem);
}

void AddSC_azshara()
{
    AddSC_azshara_grunwald_tower();
    AddSC_azshara_commando_drop();
    AddSC_azshara_jarrodenus_combat();
    AddSC_azshara_ravencrest_stones();
    AddSC_azshara_lakeshore_survey();
    AddSC_azshara_fade();
    AddSC_azshara_spirit_refuge();
    AddSC_azshara_pinnacle();
    new go_azshara_goblin_detonator();
    new condition_azsharite_rider();
    new condition_wings_of_steel_boarding();
    new player_stone_cold_recovery();
    RegisterCreatureAI(npc_azsharite_gormungan);
    RegisterCreatureAI(npc_azsharite_rocketway_rat);
    RegisterCreatureAI(npc_hacking_arcane_construct);
    RegisterCreatureAI(npc_wings_of_steel);
    RegisterCreatureAI(npc_azsharite_core_worker);
    RegisterCreatureAI(npc_azsharite_core_cart);
    RegisterGameObjectAI(go_azsharite_reactor_console);
    RegisterGameObjectAI(go_azshara_talrendis_charge);
    RegisterCreatureAI(npc_stone_cold_miner);
    RegisterCreatureAI(npc_ice_cold_sable_drake);
    RegisterCreatureAI(npc_azshara_trial_of_fire);
    RegisterSpellScript(spell_azshara_trial_fire_safe_wave);
    RegisterSpellScript(spell_azshara_trial_flame_strike);
    using namespace FrostTrial;
    RegisterGameObjectAI(go_azshara_frost_trial_trap);
    RegisterCreatureAI(npc_azshara_frost_eye);
    RegisterCreatureAI(npc_azshara_frost_burst);
    RegisterSpellScript(spell_azshara_frost_burst);
    RegisterSpellScript(spell_azshara_frost_pickup);
    RegisterSpellScript(spell_azshara_frostburn);
    RegisterSpellScript(spell_azshara_frost_essence_loss);
    RegisterAuraScript(spell_azshara_frost_essence);
    using namespace ShadowTrial;
    new player_azshara_shadow_trial();
    RegisterGameObjectAI(go_azshara_shadow_trial);
    RegisterCreatureAI(npc_azshara_weeping_soul);
    RegisterAuraScript(spell_azshara_shadow_pursuit);
    RegisterAuraScript(spell_azshara_shadow_bait);
    RegisterSpellScript(spell_azshara_shadow_begin);
    RegisterSpellScript(spell_azshara_shadow_missile);
    RegisterSpellScript(spell_azshara_shadow_summon);
    RegisterSpellScript(spell_azshara_shadow_rune);
    RegisterSpellScript(spell_azshara_shadow_consume);
    AddSC_azshara_blacken_command_post();
    RegisterSpellScript(spell_azshara_trial_fire_fizzle);
    RegisterAuraScript(spell_azshara_trial_fire_dancing);
    RegisterSpellScript(spell_stone_cold_lugging);
    RegisterSpellScript(spell_hacking_construct_arcane_chaos);
    RegisterSpellScript(spell_hand_me_downs_supplies);
    RegisterSpellScript(spell_ice_cold_cryomatic);
}
