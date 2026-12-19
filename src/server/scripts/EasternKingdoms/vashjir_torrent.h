#ifndef LEGIONCORE_VASHJIR_TORRENT_SCRIPT_H
#define LEGIONCORE_VASHJIR_TORRENT_SCRIPT_H

#include "Item.h"
#include "Map.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "VashjirTorrent.h"
#include "Vehicle.h"

namespace VashjirTorrent
{
class spell_vashjir_attuned_runestone : public SpellScript
{
    PrepareSpellScript(spell_vashjir_attuned_runestone);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Summon, Board}) && sSummonPropertiesStore.LookupEntry(Properties);
    }

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        auto* target = GetExplTargetUnit();
        return player && item && item->GetEntry() == Rune && item->GetOwnerGUID() == player->GetGUID() &&
            Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) && CanBind(target ? target->ToCreature() : nullptr, *player)
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_vashjir_attuned_runestone::CheckCast); }
};

struct npc_vashjir_possessed_torrent : ScriptedAI
{
    explicit npc_vashjir_possessed_torrent(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        _source = me->GetTargetGUID();
        auto* summon = me->ToTempSummon();
        if (summon)
        {
            _owner = summon->GetSummonerGUID();
            if (me->GetEntry() == Vengeful)
                if (auto* player = ObjectAccessor::GetPlayer(*me, _owner))
                    _fromPreviousRide = CanContinue(me->GetMap()->GetCreature(_source), *player);
        }
        ScriptedAI::InitializeAI();
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    // Keep the seat acknowledgement and attempt lifetime active during vehicle charm.
    void OnCharmed(bool apply) override
    {
        if (!me->IsVehicle())
            ScriptedAI::OnCharmed(apply);
    }

    void DoAction(int32 action) override
    {
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (action != PrepareHallazealOffer || _offerScope || _quest != Extermination || !player || !OwnsTorrent(me, *player) ||
            player->GetVehicleCreatureBase() != me || player->GetQuestStatus(Extermination) != QUEST_STATUS_COMPLETE ||
            !player->GetQuestRewardStatus(Extermination))
            return;

        auto scope = me->GetQuestObjectScope().lock();
        if (!scope || scope->CancellationReceipt() != player->GetQuestCancellationReceipt(Extermination) ||
            !scope->Unregister(me->GetGUID()))
            return;
        // Carry only the already boarded vehicle across the reward. The old
        // attempt still cancels its own scope and all of its other objects.
        _offerScope = std::make_shared<QuestObjectScope>();
        _offerScope->Owner = _owner;
        me->BindQuestObjectScope(_offerScope, false);
        me->SetCustomData(Hallazeal);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* player = passenger->ToPlayer();
        auto* vehicle = me->GetVehicleKit();
        if (!player || player->GetGUID() != _owner || seat != 0 || !vehicle)
            return;
        if (!apply)
        {
            LeaveTempleCombat(*player);
            me->DespawnOrUnsummon(1);
            return;
        }

        auto* source = me->GetMap()->GetCreature(_source);
        uint32 const quest = _fromPreviousRide ? Hallazeal : QuestFor(source, *player);
        auto const scope = me->GetQuestObjectScope().lock();
        if (_quest || !quest || (me->GetEntry() == Vengeful) != (quest == Hallazeal) ||
            (!_fromPreviousRide && (!source || !source->IsAlive() || source->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ||
            !source->InSamePhase(player))) || vehicle->GetPassenger(0) != player ||
            player->GetVehicleCreatureBase() != me || !scope || scope->Cancelled || scope->Owner != _owner ||
            scope->CancellationReceipt() != player->GetQuestCancellationReceipt(quest))
            return;

        _quest = quest;
        if (!_fromPreviousRide)
        {
            source->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            source->DespawnOrUnsummon(1);
        }
        if (_quest == Hallazeal)
        {
            _addedTemplePhase = !player->InSamePhase(TempleCombatPhase);
            player->SetPhaseMask(player->GetPhaseMask() | TempleCombatPhase, true);
            me->SetPhaseMask(player->GetPhaseMask(), true);
        }
        else if (player->GetQuestStatus(Extermination) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(Extermination, Possession))
            player->KilledMonsterCredit(Possession);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_quest)
        {
            if (_boardingTime <= diff)
                me->DespawnOrUnsummon(1);
            else
                _boardingTime -= diff;
            return;
        }
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->GetVehicleCreatureBase() != me || me->GetAreaId() != Temple ||
            me->IsQuestObjectExpired())
        {
            if (player)
                LeaveTempleCombat(*player);
            me->DespawnOrUnsummon(1);
            return;
        }

        if (_offerScope)
        {
            if (_offerTime <= diff || (player->GetPopupQuestId() != Hallazeal && !player->IsActiveQuest(Hallazeal)))
            {
                me->DespawnOrUnsummon(1);
                return;
            }
            _offerTime -= diff;
            if (CanContinue(me, *player) && _transferRetry <= diff)
                TransferRider(*player);
            else if (_transferRetry > diff)
                _transferRetry -= diff;
            return;
        }

        if (!player->IsActiveQuest(_quest) || (_quest == Hallazeal && player->GetQuestStatus(Hallazeal) == QUEST_STATUS_COMPLETE))
        {
            LeaveTempleCombat(*player);
            me->DespawnOrUnsummon(1);
        }
    }

private:
    void LeaveTempleCombat(Player& player)
    {
        if (!_addedTemplePhase)
            return;
        _addedTemplePhase = false;
        player.SetPhaseMask(player.GetPhaseMask() & ~TempleCombatPhase, true);
    }

    void TransferRider(Player& player)
    {
        auto* upgraded = me->GetMap()->SummonCreature(Vengeful, me->GetPosition(), sSummonPropertiesStore.LookupEntry(Properties), 0,
            &player, me->GetGUID(), Summon);
        if (!upgraded)
        {
            _transferRetry = 500;
            if (++_transferAttempts < 3)
                return;
            TC_LOG_WARN("scripts", "Vashj'ir: unable to publish Vengeful Torrent for the accepted Hallazeal follow-up");
            me->DespawnOrUnsummon(1);
            return;
        }

        upgraded->setFaction(player.getFaction());
        upgraded->SetCreatorGUID(player.GetGUID());
        player.ExitVehicle();
        player.CastSpell(upgraded, Board, true);
    }

    ObjectGuid _owner;
    ObjectGuid _source;
    std::shared_ptr<QuestObjectScope> _offerScope;
    uint32 _quest = 0;
    uint32 _boardingTime = 5000;
    uint32 _offerTime = 30000;
    uint32 _transferRetry = 0;
    uint8 _transferAttempts = 0;
    bool _fromPreviousRide = false;
    bool _addedTemplePhase = false;
};
}

#endif
