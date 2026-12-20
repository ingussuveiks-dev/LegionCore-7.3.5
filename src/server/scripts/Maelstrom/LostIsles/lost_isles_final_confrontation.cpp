#include "ScriptPCH.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "QuestData.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 LostIsles = 648, Zone = 4720, QuestId = 25251;
constexpr uint32 Uniform = 39592, Suit = 39598, SuitVehicle = 696, SuitProperties = 827;
constexpr uint32 SummonSuit = 73991, BoardSuit = 73989;
constexpr uint32 Prince = 39582, CombatPrince = 395820;
constexpr ObjectGuid::LowType UniformSpawn = 242893, CombatSpawn = 146736042;

bool HasConfrontation(Player const& player)
{
    QuestStatus const status = player.GetQuestStatus(QuestId);
    return player.GetMapId() == LostIsles && player.GetZoneId() == Zone &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

bool OwnsSuit(Player const& player, Creature const* suit)
{
    auto const* summon = suit ? suit->ToTempSummon() : nullptr;
    return summon && summon->GetEntry() == Suit && summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSuit &&
        summon->GetSummonerGUID() == player.GetGUID() && summon->IsAlive() && !summon->IsDespawn() &&
        summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && summon->CanTargetQuestObject(&player);
}

class FinalUniformAI : public ScriptedAI
{
public:
    explicit FinalUniformAI(Creature* creature) : ScriptedAI(creature) { }

    // The driving seat temporarily replaces the content AI with a controlled AI.
    void UpdateLifecycle(uint32 elapsed) override
    {
        auto* summon = me->ToTempSummon();
        Unit* summoner = summon ? summon->GetSummoner() : nullptr;
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !HasConfrontation(*owner))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (owner->GetVehicleBase() == me && me->GetVehicleKit() && me->GetVehicleKit()->GetPassenger(0) == owner)
        {
            if (!_boarded && OwnsSuit(*owner, me) && owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
                owner->KilledMonsterCredit(Uniform);
            _boarded = true;
            return;
        }

        if (_boarded || elapsed >= _boardingTime)
            me->DespawnOrUnsummon();
        else
            _boardingTime -= elapsed;
    }

private:
    uint32 _boardingTime = 5000;
    bool _boarded = false;
};

class spell_lost_isles_summon_final_uniform : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_summon_final_uniform);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({BoardSuit}) && sSummonPropertiesStore.LookupEntry(SuitProperties) && sVehicleStore.LookupEntry(SuitVehicle);
    }

    Creature* GetUniform(Player const& player)
    {
        Creature* source = player.GetMap()->GetCreature(GetOriginalTargetGUID());
        return source && source->GetEntry() == Uniform && source->GetDBTableGUIDLow() == UniformSpawn ? source : nullptr;
    }

    SpellCastResult CheckSelection()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || !HasConfrontation(*player) || player->GetVehicle())
            return SPELL_FAILED_BAD_TARGETS;
        Creature* source = GetUniform(*player);
        if (!source || !source->IsAlive() || !source->InSamePhase(player) ||
            !source->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !source->IsWithinLOSInMap(player))
            return SPELL_FAILED_BAD_TARGETS;

        for (auto const& guid : *player->GetSummonList(Suit))
            if (OwnsSuit(*player, player->GetMap()->GetCreature(guid)))
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Summon(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckSelection() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        Position const position = GetUniform(*player)->GetPosition();
        auto* map = player->GetMap();
        auto suit = std::make_unique<TempSummon>(sSummonPropertiesStore.LookupEntry(SuitProperties), player, false);
        if (!suit->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), Suit, SuitVehicle,
                player->GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()) ||
            !suit->GetVehicleKit())
        {
            TC_LOG_ERROR("scripts", "Final Confrontation: failed to create native Footbomb Uniform %u on map %u", Suit, LostIsles);
            return;
        }
        suit->SetPhaseId(player->GetPhases(), false);
        suit->SetHomePosition(position);
        suit->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        player->BindQuestObject(QuestId, suit.get());
        if (!suit->HasQuestObjectScope())
            return;
        suit->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonSuit);
        suit->SetCreatorGUID(player->GetGUID());
        suit->AddUnitTypeMask(UNIT_MASK_CREATED_BY_PLAYER);
        suit->setFaction(player->getFaction());
        suit->InitStats(0);
        suit->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(suit.get())))
        {
            TC_LOG_ERROR("scripts", "Final Confrontation: failed to publish native Footbomb Uniform %u on map %u", Suit, LostIsles);
            return;
        }
        auto* vehicle = suit.release();
        vehicle->InitSummon();
        if (player->CastSpell(vehicle, BoardSuit, true) != SPELL_CAST_OK)
            vehicle->UnSummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_summon_final_uniform::CheckSelection);
        OnEffectHit += SpellEffectFn(spell_lost_isles_summon_final_uniform::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_lost_isles_board_final_uniform : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_board_final_uniform);

    SpellCastResult CheckPassenger()
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetExplTargetUnit();
        return player && player->IsAlive() && HasConfrontation(*player) && !player->GetVehicle() &&
            OwnsSuit(*player, target ? target->ToCreature() : nullptr) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void DeferCredit(SpellEffIndex effect)
    {
        // The occupied driving seat is the receipt for the original effect 2.
        PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_board_final_uniform::CheckPassenger);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_board_final_uniform::DeferCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

bool CanReceiveVictory(Player& player, Creature const& combatant)
{
    auto const* group = player.GetGroup();
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    return player.IsAlive() && player.CanContact() && player.InSamePhase(&combatant) && player.IsAtGroupRewardDistance(&combatant) &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(QuestId, Uniform) == 1 &&
        (!group || !group->isRaidGroup() || (quest && quest->IsAllowedInRaid(combatant.GetMap()->GetDifficultyID())));
}

class FinalPrinceAI : public SmartAI
{
public:
    explicit FinalPrinceAI(Creature* creature) : SmartAI(creature) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (me->GetEntry() != CombatPrince || me->GetDBTableGUIDLow() != CombatSpawn || me->GetMapId() != LostIsles)
        {
            SmartAI::DamageTakenAfterScaling(attacker, damage, type);
            return;
        }
        if (_surrendered)
        {
            damage = 0;
            return;
        }
        Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (player && (!CanReceiveVictory(*player, *me) || !OwnsSuit(*player, player->GetVehicleCreatureBase())))
        {
            damage = 0;
            return;
        }
        uint64 const health = std::min(me->GetHealth(), me->GetHealth(attacker));
        if (damage < health)
            return;
        damage = 0;
        if (!player)
            return;

        _surrendered = true;
        // The native replies take 57 seconds, followed by SmartAI's five-second cleanup.
        if (!me->SummonCreature(Prince, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 70000))
        {
            _surrendered = false;
            if (!_reportedFailure)
            {
                TC_LOG_ERROR("scripts", "Final Confrontation: Gallywix %u could not publish his surrender actor", CombatSpawn);
                _reportedFailure = true;
            }
            return;
        }
        me->CombatStop(true);
        player->KilledMonsterCredit(Prince);
        if (Group* group = player->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (auto* member = reference->getSource(); member && member != player && CanReceiveVictory(*member, *me))
                    member->KilledMonsterCredit(Prince);
        me->DespawnOrUnsummon(1);
    }

    void JustRespawned() override
    {
        _surrendered = false;
        _reportedFailure = false;
        SmartAI::JustRespawned();
    }

private:
    bool _surrendered = false;
    bool _reportedFailure = false;
};
}

void AddSC_lost_isles_final_confrontation()
{
    RegisterCreatureAI(FinalUniformAI);
    RegisterCreatureAI(FinalPrinceAI);
    RegisterSpellScript(spell_lost_isles_summon_final_uniform);
    RegisterSpellScript(spell_lost_isles_board_final_uniform);
}
