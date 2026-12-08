/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "noodle_time.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 ACTION_START_NOODLE_TUTORIAL = GOSSIP_ACTION_INFO_DEF + 1;
constexpr uint32 ACTION_QUEUE_NOODLE_TUTORIAL = GOSSIP_ACTION_INFO_DEF + 2;
constexpr uint32 ACTION_QUEUE_NOODLE_SHIFT = GOSSIP_ACTION_INFO_DEF + 3;

bool ControlsNoodleStand(Player* player, InstanceScript* instance)
{
    if (!player || !player->IsAlive() || !instance || player->GetMapId() != MAP_NOODLE_TIME ||
        player->GetGUID() != instance->GetGuidData(DATA_NOODLE_OWNER))
        return false;
    auto* stand = player->GetVehicleCreatureBase();
    return stand && stand->GetEntry() == NPC_NOODLE_STAND;
}
}

class npc_halfhill_noodle_queue final : public CreatureScript
{
public:
    npc_halfhill_noodle_queue() : CreatureScript("npc_halfhill_noodle_queue") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanQueue(*player, *creature))
            return false;
        bool const tutorial = Active(*player, HalfhillNoodles::TutorialQuest);
        bool const shift = CanStartShift(*player);
        if (!tutorial && !shift)
            return false;

        player->PrepareQuestMenu(creature->GetGUID());
        if (tutorial)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Show me how to run the noodle stand.",
                GOSSIP_SENDER_MAIN, ACTION_QUEUE_NOODLE_TUTORIAL);
        if (shift)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I'm ready for my noodle stand shift.",
                GOSSIP_SENDER_MAIN, ACTION_QUEUE_NOODLE_SHIFT);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || !CanQueue(*player, *creature))
            return false;

        lfg::LfgDungeonSet dungeons;
        if (action == ACTION_QUEUE_NOODLE_TUTORIAL && Active(*player, HalfhillNoodles::TutorialQuest))
            dungeons.insert(HalfhillNoodles::TutorialDungeon);
        else if (action == ACTION_QUEUE_NOODLE_SHIFT && CanStartShift(*player))
            dungeons.insert(HalfhillNoodles::ShiftDungeon);
        else
            return false;

        player->CLOSE_GOSSIP_MENU();
        sLFGMgr->JoinLfg(player, lfg::PLAYER_ROLE_DAMAGE, dungeons);
        return true;
    }

private:
    static bool Active(Player& player, uint32 quest)
    {
        return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
    }

    static bool CanStartShift(Player& player)
    {
        return player.GetQuestRewardStatus(HalfhillNoodles::TutorialQuest) &&
            (Active(player, HalfhillNoodles::ShiftQuest) || Active(player, HalfhillNoodles::BonusQuest));
    }

    static bool CanQueue(Player& player, Creature& creature)
    {
        if (creature.GetEntry() != HalfhillNoodles::Sungshin || player.GetMapId() != HalfhillNoodles::ValleyMap ||
            !player.IsAlive() || player.isInCombat() ||
            player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) != &creature)
            return false;

        if (Group* group = player.GetGroup(); group && group->isLFGGroup())
        {
            uint32 const dungeon = sLFGMgr->GetDungeon(group->GetGUID());
            if (dungeon == HalfhillNoodles::TutorialDungeon || dungeon == HalfhillNoodles::ShiftDungeon)
                sLFGMgr->CleanupFinishedSoloScenario(&player);
        }
        return !player.GetGroup() && sLFGMgr->GetPlayerQueueIds(player.GetGUID()).empty();
    }
};

class npc_noodle_time_interaction : public CreatureScript
{
public:
    npc_noodle_time_interaction() : CreatureScript("npc_noodle_time_interaction") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->GetEntry() != NPC_SUNGSHIN_IRONPAW)
            return true;

        InstanceScript* instance = creature->GetInstanceScript();
        if (!ControlsNoodleStand(player, instance) || instance->getScenarionStep() != 0)
            return true;

        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I'm ready to discover the secret ingredient.",
            GOSSIP_SENDER_MAIN, ACTION_START_NOODLE_TUTORIAL);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        player->CLOSE_GOSSIP_MENU();
        if (sender == GOSSIP_SENDER_MAIN && action == ACTION_START_NOODLE_TUTORIAL &&
            creature->GetEntry() == NPC_SUNGSHIN_IRONPAW)
            if (InstanceScript* instance = creature->GetInstanceScript(); ControlsNoodleStand(player, instance))
                instance->SetData(DATA_START_TUTORIAL, 1);
        return true;
    }

    struct npc_noodle_time_interactionAI : ScriptedAI
    {
        npc_noodle_time_interactionAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void OnSpellClick(Unit* clicker) override
        {
            InstanceScript* instance = me->GetInstanceScript();
            if (!ControlsNoodleStand(clicker->ToPlayer(), instance))
                return;

            switch (me->GetEntry())
            {
                case NPC_SEAT:
                    instance->SetGuidData(DATA_SELECT_SEAT, me->GetGUID());
                    break;
                case NPC_NOODLE_SOUP:
                case NPC_DRAGONS_NEST_NOODLE_SOUP:
                case NPC_PANDAREN_TREASURES_NOODLE_SOUP:
                    instance->SetGuidData(DATA_SELECT_FOOD, me->GetGUID());
                    break;
                default:
                    if (me->GetEntry() >= NPC_MERCHANT_MALE && me->GetEntry() <= NPC_HUNGRY_MERCHANT_FEMALE)
                        instance->SetGuidData(DATA_SELECT_CUSTOMER, me->GetGUID());
                    else if (me->GetEntry() >= NPC_HUNGRY_SCHOLAR_MALE && me->GetEntry() <= NPC_HUNGRY_FARMHAND_FEMALE)
                        instance->SetGuidData(DATA_SELECT_CUSTOMER, me->GetGUID());
                    break;
            }

            if (me->GetEntry() >= NPC_MERCHANT_MALE && me->GetEntry() <= NPC_HUNGRY_MERCHANT_FEMALE)
                instance->SetGuidData(DATA_SERVE_CUSTOMER, me->GetGUID());
            else if (me->GetEntry() >= NPC_HUNGRY_SCHOLAR_MALE && me->GetEntry() <= NPC_HUNGRY_FARMHAND_FEMALE)
                instance->SetGuidData(DATA_SERVE_CUSTOMER, me->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_noodle_time_interactionAI(creature);
    }
};

class spell_noodle_time_cook : public SpellScriptLoader
{
public:
    spell_noodle_time_cook() : SpellScriptLoader("spell_noodle_time_cook") { }

    class spell_noodle_time_cook_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_noodle_time_cook_SpellScript);

        void HandleDummy(SpellEffIndex /*effectIndex*/)
        {
            Unit* caster = GetCaster();
            InstanceScript* instance = caster ? caster->GetInstanceScript() : nullptr;
            if (!caster || !ControlsNoodleStand(caster->GetCharmerOrOwnerPlayerOrPlayerItself(), instance))
                return;

            switch (GetSpellInfo()->Id)
            {
                case SPELL_MAKE_NOODLE_SOUP:
                    instance->SetData(DATA_COOK_NOODLE_SOUP, 1);
                    break;
                case SPELL_MAKE_DRAGONS_NEST_SOUP:
                    instance->SetData(DATA_COOK_DRAGONS_NEST_SOUP, 1);
                    break;
                case SPELL_MAKE_PANDAREN_TREASURES_SOUP:
                    instance->SetData(DATA_COOK_PANDAREN_TREASURES_SOUP, 1);
                    break;
                default:
                    break;
            }
        }

        void Register() override
        {
            OnEffectHit += SpellEffectFn(spell_noodle_time_cook_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_noodle_time_cook_SpellScript();
    }
};

class spell_noodle_time_clear : public SpellScriptLoader
{
public:
    spell_noodle_time_clear() : SpellScriptLoader("spell_noodle_time_clear") { }

    class spell_noodle_time_clear_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_noodle_time_clear_SpellScript);

        void HandleScript(SpellEffIndex /*effectIndex*/)
        {
            Unit* caster = GetCaster();
            InstanceScript* instance = caster ? caster->GetInstanceScript() : nullptr;
            if (!caster || !ControlsNoodleStand(caster->GetCharmerOrOwnerPlayerOrPlayerItself(), instance))
                return;

            if (GetSpellInfo()->Id == SPELL_DESELECT_CUSTOMER)
                instance->SetData(DATA_DESELECT_CUSTOMER, 1);
            else if (GetSpellInfo()->Id == SPELL_CLEAR_FOOD)
                instance->SetData(DATA_CLEAR_FOOD, 1);
        }

        void Register() override
        {
            OnEffectHit += SpellEffectFn(spell_noodle_time_clear_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_noodle_time_clear_SpellScript();
    }
};

void AddSC_noodle_time()
{
    new npc_halfhill_noodle_queue();
    new npc_noodle_time_interaction();
    new spell_noodle_time_cook();
    new spell_noodle_time_clear();
}
