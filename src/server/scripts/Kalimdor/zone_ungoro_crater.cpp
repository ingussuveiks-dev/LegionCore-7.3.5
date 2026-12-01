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
#include "SmartAI.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 CarriedOnTheWaves = 24686;
constexpr uint32 GarlsNet = 50441;
constexpr uint32 BloodpetalSeedCreature = 38202;
constexpr uint32 BloodpetalSeed = 50253;
constexpr uint32 CreateSeed = 71353;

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

constexpr uint32 SuperStickyTar = 11834;
constexpr uint32 UnbelievablyStickyTar = 50374;

class npc_ungoro_tar_source : public SmartAI
{
public:
    explicit npc_ungoro_tar_source(Creature* creature) : SmartAI(creature) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        SmartAI::DamageTakenAfterScaling(attacker, damage, type);
        if (damage && attacker && !attacker->IsPlayer() && attacker->IsControlledByPlayer() &&
            !me->hasLootRecipient() && me->GetDBTableGUIDLow() && me->GetMapId() == 1 && me->GetZoneId() == 490)
            if (Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
                me->SetLootRecipient(owner);
    }

    void JustDied(Unit* killer) override
    {
        Collectors.clear();
        SmartAI::JustDied(killer);
    }

    GuidUnorderedSet Collectors;
};

class spell_taras_tar_scraper : public SpellScript
{
    PrepareSpellScript(spell_taras_tar_scraper);

    bool Validate(SpellInfo const* spell) override
    {
        auto const* scrape = spell->GetEffect(EFFECT_0);
        auto const* creation = spell->GetEffect(EFFECT_1);
        uint32 const tar = spell->Id == 71978 ? UnbelievablyStickyTar : SuperStickyTar;
        return (spell->Id == 71969 || spell->Id == 71978) && scrape && scrape->Effect == SPELL_EFFECT_DUMMY &&
            creation && creation->Effect == SPELL_EFFECT_CREATE_ITEM && creation->ItemType == tar;
    }

    bool IsGormashhScraper() { return GetSpellInfo()->Id == 71978; }
    uint32 Tar() { return IsGormashhScraper() ? UnbelievablyStickyTar : SuperStickyTar; }

    npc_ungoro_tar_source* GetSource(Player const& player)
    {
        Unit* target = GetExplTargetUnit();
        Creature* corpse = target ? target->ToCreature() : nullptr;
        if (!corpse || corpse->getDeathState() != CORPSE || !corpse->GetDBTableGUIDLow() ||
            corpse->GetMapId() != 1 || corpse->GetZoneId() != 490 || !corpse->IsInMap(&player) ||
            !corpse->InSamePhase(&player) || !corpse->isTappedBy(&player))
            return nullptr;

        uint32 const entry = corpse->GetEntry();
        if (IsGormashhScraper() ? entry != 38307 : entry != 6517 && entry != 6518 && entry != 6519 && entry != 6527)
            return nullptr;

        return CAST_AI(npc_ungoro_tar_source, corpse->AI());
    }

    SpellCastResult CheckScrape()
    {
        Player const* player = GetCaster()->ToPlayer();
        Item const* scraper = GetCastItem();
        uint32 const quest = IsGormashhScraper() ? 24699 : 24737;
        if (!player || !player->IsAlive() || !scraper || scraper->GetEntry() != (IsGormashhScraper() ? 50746 : 50742) ||
            player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->FindQuestSlot(quest) >= MAX_QUEST_LOG_SIZE ||
            !player->HasQuestForItem(Tar()))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto const* source = GetSource(*player);
        if (!source || source->Collectors.find(player->GetGUID()) != source->Collectors.end())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void BeforeStorage(SpellEffIndex effect)
    {
        if (GetHitUnit() != GetCaster() || CheckScrape() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        CountBefore = GetCaster()->ToPlayer()->GetItemCount(Tar());
        AwaitingStorage = true;
    }

    void ConfirmStorage()
    {
        if (!AwaitingStorage || GetHitUnit() != GetCaster())
            return;

        AwaitingStorage = false;
        Player const& player = *GetCaster()->ToPlayer();
        if (player.GetItemCount(Tar()) > CountBefore)
            if (auto* source = GetSource(player))
                source->Collectors.insert(player.GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_taras_tar_scraper::CheckScrape);
        OnEffectHitTarget += SpellEffectFn(spell_taras_tar_scraper::BeforeStorage, EFFECT_1, SPELL_EFFECT_CREATE_ITEM);
        AfterHit += SpellHitFn(spell_taras_tar_scraper::ConfirmStorage);
    }

    uint32 CountBefore = 0;
    bool AwaitingStorage = false;
};
}

void AddSC_ungoro_crater()
{
    RegisterSpellScript(spell_garls_net);
    RegisterCreatureAI(npc_ungoro_tar_source);
    RegisterSpellScript(spell_taras_tar_scraper);
}
