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
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SmartAI.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 PushTheButton = 14477;
constexpr uint32 GoblinDetonator = 196870;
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

void AddSC_azshara()
{
    new go_azshara_goblin_detonator();
    RegisterCreatureAI(npc_ice_cold_sable_drake);
    RegisterSpellScript(spell_ice_cold_cryomatic);
}
