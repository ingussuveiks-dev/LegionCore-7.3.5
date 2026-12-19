#ifndef LEGIONCORE_VASHJIR_TORRENT_SCRIPT_H
#define LEGIONCORE_VASHJIR_TORRENT_SCRIPT_H

#include "Item.h"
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
            _owner = summon->GetSummonerGUID();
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

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* player = passenger->ToPlayer();
        auto* vehicle = me->GetVehicleKit();
        if (!player || player->GetGUID() != _owner || seat != 0 || !vehicle)
            return;
        if (!apply)
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        auto* source = me->GetMap()->GetCreature(_source);
        uint32 const quest = QuestFor(source, *player);
        auto const scope = me->GetQuestObjectScope().lock();
        if (_quest || !quest || !source->IsAlive() || source->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ||
            !source->InSamePhase(player) || vehicle->GetPassenger(0) != player ||
            player->GetVehicleCreatureBase() != me || !scope || scope->Cancelled || scope->Owner != _owner ||
            scope->CancellationReceipt() != player->GetQuestCancellationReceipt(quest))
            return;

        _quest = quest;
        source->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        source->DespawnOrUnsummon(1);
        if (_quest == Extermination && player->GetQuestStatus(Extermination) == QUEST_STATUS_INCOMPLETE &&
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
        if (!player || !player->IsAlive() || !player->IsActiveQuest(_quest) || player->GetVehicleCreatureBase() != me ||
            me->GetAreaId() != Temple || me->IsQuestObjectExpired())
            me->DespawnOrUnsummon(1);
    }

private:
    ObjectGuid _owner;
    ObjectGuid _source;
    uint32 _quest = 0;
    uint32 _boardingTime = 5000;
};
}

#endif
