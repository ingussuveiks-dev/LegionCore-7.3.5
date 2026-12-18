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
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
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
constexpr uint32 BaitQuest = 24733;
constexpr uint32 LegacyBaitQuest = 4292;
constexpr uint32 FlatRock = 169217;
constexpr uint32 FlatRockSpawn = 55283;
constexpr uint32 BaitCarcass = 169216;
constexpr uint32 Larkorwi = 9684;
constexpr uint32 PlaceCarcass = 15118;
constexpr uint32 ApplyPheromones = 15119;
constexpr float BaitRange = 7.0f;
Position const CarcassPosition(-6976.77f, -2060.63f, -271.289f, 3.7001f);
Position const LarkorwiPosition(-6976.94f, -2055.98f, -272.052f, 4.5768f);

uint32 ActiveBaitQuest(Player const& player)
{
    for (uint32 quest : {BaitQuest, LegacyBaitQuest})
        if (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE)
            return quest;
    return 0;
}

GameObject* FindPlacedCarcass(Player& player, uint32 quest)
{
    auto const attempt = player.GetQuestCancellationReceipt(quest);
    std::list<GameObject*> carcasses;
    player.GetGameObjectListWithEntryInGrid(carcasses, BaitCarcass, BaitRange);
    for (GameObject* carcass : carcasses)
        if (auto scope = carcass->GetQuestObjectScope().lock(); carcass->GetSpellId() == PlaceCarcass &&
            carcass->isSpawned() && scope && scope->Owner == player.GetGUID() && !scope->Cancelled &&
            scope->CancellationReceipt() == attempt && player.InSamePhase(carcass))
            return carcass;
    return nullptr;
}

bool PublishCarcass(Player& player, uint32 quest)
{
    auto carcass = std::make_unique<GameObject>();
    auto rotation = G3D::Quat(0.f, 0.f, -0.961261f, 0.27564f);
    if (!carcass->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), BaitCarcass,
        player.GetMap(), player.GetPhaseMask(), CarcassPosition, rotation, 100, GO_STATE_READY))
        return false;

    carcass->SetPhaseId(player.GetPhases(), false);
    player.BindQuestObject(quest, carcass.get());
    if (!carcass->EnableQuestScopedCollision())
        return false;

    carcass->SetSpellId(PlaceCarcass);
    carcass->SetSummonerGUID(player.GetGUID());
    carcass->SetRespawnTime(180);
    carcass->SetSpawnedByDefault(false);
    if (!player.GetMap()->AddToMap(carcass.get()))
        return false;
    carcass.release();
    return true;
}

class spell_ungoro_larkorwi_bait : public SpellScript
{
    PrepareSpellScript(spell_ungoro_larkorwi_bait);

    bool Validate(SpellInfo const* info) override
    {
        SpellEffectInfo const* effect = info->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_SEND_EVENT &&
            ((info->Id == PlaceCarcass && effect->MiscValue == 3980) ||
             (info->Id == ApplyPheromones && effect->MiscValue == 3981));
    }

    SpellCastResult CheckBait()
    {
        Player* player = GetCaster()->ToPlayer();
        bool const placing = GetSpellInfo()->Id == PlaceCarcass;
        Item const* item = GetCastItem();
        if (!player || !player->IsAlive() || !player->IsInWorld() || player->GetMapId() != UnGoroPylons::MapId ||
            player->GetZoneId() != UnGoroPylons::ZoneId || !item ||
            item->GetEntry() != (placing ? 11569u : 11570u) || item->GetOwnerGUID() != player->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        uint32 const quest = ActiveBaitQuest(*player);
        if (!quest)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        GameObject* rock = player->FindNearestGameObject(FlatRock, BaitRange);
        if (!rock || rock->GetDBTableGUIDLow() != FlatRockSpawn || !rock->isSpawned() || !player->InSamePhase(rock))
            return SPELL_FAILED_NOT_HERE;

        bool const hasCarcass = FindPlacedCarcass(*player, quest);
        if (placing == hasCarcass || (!placing && player->FindNearestCreature(Larkorwi, 40.f)))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void UseBait(SpellEffIndex index)
    {
        if (CheckBait() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(index);
            return;
        }

        Player& player = *GetCaster()->ToPlayer();
        if (GetSpellInfo()->Id == PlaceCarcass)
        {
            if (!PublishCarcass(player, ActiveBaitQuest(player)))
                PreventHitDefaultEffect(index);
            return;
        }

        if (TempSummon* larkorwi = player.SummonCreature(Larkorwi, LarkorwiPosition, TEMPSUMMON_TIMED_DESPAWN, 180000))
        {
            if (larkorwi->AI())
                larkorwi->AI()->AttackStart(&player);
        }
        else
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ungoro_larkorwi_bait::CheckBait);
        OnEffectHit += SpellEffectFn(spell_ungoro_larkorwi_bait::UseBait, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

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
    RegisterSpellScript(spell_ungoro_larkorwi_bait);
    RegisterSpellScript(spell_garls_net);
    RegisterCreatureAI(npc_ungoro_tar_source);
    RegisterSpellScript(spell_taras_tar_scraper);
}
