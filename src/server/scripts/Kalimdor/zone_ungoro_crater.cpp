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
SDName: Ungoro Crater
SD%Complete: 0
SDComment: Support for Quest:
SDCategory: Ungoro Crater
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "Creature.h"
#include "Item.h"
#include "Player.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "UnGoroPylons.h"
#include "../Spells/QuestCorpseGathering.h"

namespace
{
constexpr uint32 CarriedOnTheWaves = 24686;
constexpr uint32 GarlsNet = 50441;
constexpr uint32 BloodpetalSeedCreature = 38202;
constexpr uint32 BloodpetalSeed = 50253;
constexpr uint32 CreateSeed = 71353;

class npc_ithis_pylon_guide : public CreatureScript
{
public:
    npc_ithis_pylon_guide() : CreatureScript("npc_ithis_pylon_guide") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanGuide(player, creature))
            return false;

        player->PrepareQuestMenu(creature->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Send me to the eastern pylon.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != GOSSIP_ACTION_INFO_DEF || !CanGuide(player, creature))
            return false;

        if (creature->CastSpell(player, 72244, true) == SPELL_CAST_OK) // Ithis' Twister
            player->CLOSE_GOSSIP_MENU();
        return true;
    }

private:
    static bool CanGuide(Player const* player, Creature const* creature)
    {
        return creature->GetEntry() == 38263 && creature->GetDBTableGUIDLow() == 239968 &&
            creature->GetMapId() == UnGoroPylons::MapId && creature->GetZoneId() == UnGoroPylons::ZoneId &&
            creature->IsAlive() && player->IsAlive() && player->InSamePhase(creature) &&
            creature->IsWithinDistInMap(player, INTERACTION_DISTANCE) &&
            player->GetQuestStatus(UnGoroPylons::EasternQuest) == QUEST_STATUS_INCOMPLETE &&
            player->FindQuestSlot(UnGoroPylons::EasternQuest) < MAX_QUEST_LOG_SIZE;
    }
};

class spell_garls_net : public SpellScript
{
    PrepareSpellScript(spell_garls_net);

    bool Validate(SpellInfo const* spell) override
    {
        SpellEffectInfo const* capture = spell->GetEffect(EFFECT_0);
        if (!capture || capture->Effect != SPELL_EFFECT_DUMMY || !ValidateSpellInfo({CreateSeed}))
            return false;
        SpellEffectInfo const* creation = sSpellMgr->GetSpellInfo(CreateSeed)->GetEffect(EFFECT_0);
        return creation && creation->Effect == SPELL_EFFECT_CREATE_ITEM && creation->ItemType == BloodpetalSeed;
    }

    void CollectSeed(SpellEffIndex /*effect*/)
    {
        Item* net = GetCastItem();
        Player* player = GetCaster()->ToPlayer();
        Creature* seed = GetHitCreature();
        if (!net || net->GetEntry() != GarlsNet || !player || !player->IsAlive() ||
            !seed || seed->GetEntry() != BloodpetalSeedCreature || !seed->GetDBTableGUIDLow() ||
            seed->GetMapId() != 1 || seed->GetZoneId() != 490 || !seed->IsInWorld() || !seed->IsAlive() ||
            seed->IsDespawn() || !seed->IsInMap(player) || !seed->InSamePhase(player) ||
            player->GetQuestStatus(CarriedOnTheWaves) != QUEST_STATUS_INCOMPLETE ||
            player->FindQuestSlot(CarriedOnTheWaves) >= MAX_QUEST_LOG_SIZE || !player->HasQuestForItem(BloodpetalSeed))
            return;

        ItemPosCountVec destination;
        InventoryResult const result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, BloodpetalSeed, 1);
        if (result != EQUIP_ERR_OK)
        {
            player->SendEquipError(result, nullptr, nullptr, BloodpetalSeed);
            return;
        }

        uint32 const before = player->GetItemCount(BloodpetalSeed);
        if (seed->CastSpell(player, CreateSeed, true) == SPELL_CAST_OK && player->GetItemCount(BloodpetalSeed) > before)
            seed->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garls_net::CollectSeed, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class npc_ungoro_tar_source : public QuestCorpseGathering::SourceAI
{
public:
    explicit npc_ungoro_tar_source(Creature* creature) : SourceAI(creature, 1, 490) { }
};

class spell_taras_tar_scraper : public QuestCorpseGathering::GatherSpell
{
    PrepareSpellScript(spell_taras_tar_scraper);

    QuestCorpseGathering::Collection const& GetCollection(uint32 spell) const override
    {
        static constexpr QuestCorpseGathering::Collection normal{71969, SPELL_EFFECT_DUMMY, 50742, 11834, 24737, 0, {6517, 6518, 6519, 6527}};
        static constexpr QuestCorpseGathering::Collection gormashh{71978, SPELL_EFFECT_DUMMY, 50746, 50374, 24699, 0, {38307}};
        return spell == gormashh.Spell ? gormashh : normal;
    }
};
}

void AddSC_ungoro_crater()
{
    new npc_ithis_pylon_guide();
    RegisterSpellScript(spell_garls_net);
    RegisterCreatureAI(npc_ungoro_tar_source);
    RegisterSpellScript(spell_taras_tar_scraper);
}
