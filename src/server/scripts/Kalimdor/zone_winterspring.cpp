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
SDName: Winterspring
SD%Complete: Almost Completely Emptied
SDComment: Vendor Rivern Frostwind.
SDCategory: Winterspring
EndScriptData */

/* ContentData
npc_rivern_frostwind
EndContentData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "SpellScript.h"

/*######
## npc_rivern_frostwind
######*/

class npc_rivern_frostwind : public CreatureScript
{
public:
    npc_rivern_frostwind() : CreatureScript("npc_rivern_frostwind") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_TRADE)
            player->GetSession()->SendListInventory(creature->GetGUID());

        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (creature->isVendor() && player->GetReputationRank(589) == REP_EXALTED)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::Vendor, GOSSIP_TEXT_BROWSE_GOODS, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());

        return true;
    }

};

namespace
{
constexpr uint32 TurningTheEarth = 28615;
constexpr uint32 TanrirsTotem = 64637;
constexpr uint32 WinterfallEarthTotem = 49177;
constexpr uint32 WinterfallShaman = 7439;
constexpr uint32 TotemOvercharge = 91647;
constexpr uint32 Earthsurge = 91633;

bool CanOvercharge(Player const& player, Creature const& totem)
{
    return player.IsAlive() && totem.IsAlive() && totem.GetEntry() == WinterfallEarthTotem && totem.GetDBTableGUIDLow() &&
        totem.GetMapId() == 1 && totem.GetZoneId() == 618 && totem.GetAreaId() == 2244 && totem.IsInMap(&player) && totem.InSamePhase(&player) &&
        player.GetQuestStatus(TurningTheEarth) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(TurningTheEarth) < MAX_QUEST_LOG_SIZE;
}

class npc_winterspring_earth_totem : public SmartAI
{
public:
    explicit npc_winterspring_earth_totem(Creature* creature) : SmartAI(creature) { }

    bool IsAvailable() const { return Activator.IsEmpty() && !Completed; }

    bool BeginOverload(Player& player)
    {
        if (!IsAvailable() || !CanOvercharge(player, *me))
            return false;

        Attempt = player.GetQuestCancellationReceipt(TurningTheEarth);
        if (!Attempt)
            return false;

        Activator = player.GetGUID();
        Timeout = 6000;
        if (me->CastSpell(me, Earthsurge, false) == SPELL_CAST_OK)
            return true;

        ClearOverload();
        return false;
    }

    Player* GetActivator() const
    {
        if (!Attempt || Attempt->load(std::memory_order_acquire))
            return nullptr;
        Player* player = ObjectAccessor::GetPlayer(*me, Activator);
        return player && CanOvercharge(*player, *me) ? player : nullptr;
    }

    void FinishOverload()
    {
        Player* player = GetActivator();
        ClearOverload();
        if (!player || Completed)
            return;

        Completed = true;
        SmartAI::SpellHit(player, sSpellMgr->GetSpellInfo(TotemOvercharge));
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        // The original linked credit/despawn runs after the actual Earthsurge.
        if (spell && spell->Id != TotemOvercharge)
            SmartAI::SpellHit(caster, spell);
    }

    void JustRespawned() override
    {
        ClearOverload();
        Completed = false;
        SmartAI::JustRespawned();
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (Activator.IsEmpty())
            return;

        if (Timeout <= diff || !GetActivator())
        {
            ClearOverload();
            me->InterruptNonMeleeSpells(false, Earthsurge);
        }
        else
            Timeout -= diff;
    }

private:
    void ClearOverload()
    {
        Attempt.reset();
        Activator.Clear();
        Timeout = 0;
    }

    ObjectGuid Activator;
    std::shared_ptr<QuestCancellationReceipt const> Attempt;
    uint32 Timeout = 0;
    bool Completed = false;
};

class spell_winterspring_totem_overcharge : public SpellScript
{
    PrepareSpellScript(spell_winterspring_totem_overcharge);

    bool Validate(SpellInfo const* spell) override
    {
        auto const* effect = spell->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_DUMMY && ValidateSpellInfo({Earthsurge});
    }

    SpellCastResult CheckTarget()
    {
        Player* player = GetCaster()->ToPlayer();
        Item* tool = GetCastItem();
        Unit* target = GetExplTargetUnit();
        Creature* totem = target ? target->ToCreature() : nullptr;
        if (!player || !tool || tool->GetEntry() != TanrirsTotem || !Player::IsInventoryPos(tool->GetBagSlot(), tool->GetSlot()) ||
            !totem || !CanOvercharge(*player, *totem))
            return SPELL_FAILED_BAD_TARGETS;

        auto const* ai = CAST_AI(npc_winterspring_earth_totem, totem->AI());
        return ai && ai->IsAvailable() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Overcharge(SpellEffIndex /*effect*/)
    {
        if (CheckTarget() == SPELL_CAST_OK && GetHitUnit() == GetExplTargetUnit())
            if (auto* ai = CAST_AI(npc_winterspring_earth_totem, GetHitCreature()->AI()))
                ai->BeginOverload(*GetCaster()->ToPlayer());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_winterspring_totem_overcharge::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_winterspring_totem_overcharge::Overcharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_winterspring_earthsurge : public SpellScript
{
    PrepareSpellScript(spell_winterspring_earthsurge);

    npc_winterspring_earth_totem* GetTotem()
    {
        Creature* caster = GetCaster()->ToCreature();
        return caster ? CAST_AI(npc_winterspring_earth_totem, caster->AI()) : nullptr;
    }

    bool Load() override { return GetTotem() != nullptr; }

    SpellCastResult CheckArmed()
    {
        auto* totem = GetTotem();
        return totem && totem->GetActivator() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectShamans(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Creature const* shaman = target ? target->ToCreature() : nullptr;
            return !shaman || shaman->GetEntry() != WinterfallShaman || !shaman->GetDBTableGUIDLow() || shaman->IsControlledByPlayer();
        });
    }

    void CompleteOverload()
    {
        if (auto* totem = GetTotem())
            totem->FinishOverload();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_winterspring_earthsurge::CheckArmed);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_winterspring_earthsurge::SelectShamans, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_winterspring_earthsurge::SelectShamans, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_winterspring_earthsurge::CompleteOverload);
    }
};
}

void AddSC_winterspring()
{
    new npc_rivern_frostwind();
    RegisterCreatureAI(npc_winterspring_earth_totem);
    RegisterSpellScript(spell_winterspring_totem_overcharge);
    RegisterSpellScript(spell_winterspring_earthsurge);
}
