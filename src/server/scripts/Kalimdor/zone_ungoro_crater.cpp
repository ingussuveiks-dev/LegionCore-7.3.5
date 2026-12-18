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
#include "GameObject.h"
#include "Item.h"
#include "Map.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedGossip.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "SpellScript.h"
#include "WorldSession.h"
#include "UnGoroObservations.h"
#include "UnGoroPylons.h"
#include "../Spells/QuestCorpseGathering.h"

namespace
{
constexpr uint32 CarriedOnTheWaves = 24686;
constexpr uint32 GarlsNet = 50441;
constexpr uint32 BloodpetalSeedCreature = 38202;
constexpr uint32 BloodpetalSeed = 50253;
constexpr uint32 CreateSeed = 71353;
constexpr uint32 TerraceQuest = 24694;
constexpr uint32 Examinant = 38504;
constexpr uint32 ExaminantSpawn = 178058;
constexpr uint32 Nablya = 38502;
constexpr uint32 NablyaSpawn = 108573;
constexpr uint32 TerracePrerequisites[] = {24720, 24721, 24722, 24723};

bool HasTerraceAccess(Player const& player)
{
    return player.GetQuestRewardStatus(TerraceQuest) ||
        std::all_of(std::begin(TerracePrerequisites), std::end(TerracePrerequisites),
            [&player](uint32 quest) { return player.GetQuestRewardStatus(quest); });
}

bool IsTerraceGuide(Creature const& guide, uint32 entry, uint32 spawn)
{
    return guide.GetEntry() == entry && guide.GetDBTableGUIDLow() == spawn &&
        guide.GetMapId() == UnGoroPylons::MapId && guide.GetZoneId() == UnGoroPylons::ZoneId;
}

struct TerraceGuideAI : ScriptedAI
{
    explicit TerraceGuideAI(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (!IsTerraceGuide(*me, Examinant, ExaminantSpawn))
            return ScriptedAI::CanBeVisibleFor(viewer);

        auto* unit = viewer ? viewer->ToUnit() : nullptr;
        auto* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && HasTerraceAccess(*player) && ScriptedAI::CanBeVisibleFor(viewer);
    }
};

class npc_ungoro_terrace_guide : public CreatureScript
{
public:
    npc_ungoro_terrace_guide() : CreatureScript("npc_ungoro_terrace_guide") { }

    CreatureAI* GetAI(Creature* creature) const override { return new TerraceGuideAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!GetPortalSpell(*player, *creature))
            return false;

        bool const outbound = creature->GetEntry() == Examinant;
        player->PrepareQuestMenu(creature->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, outbound ? "I'm ready to go to the Shaper's Terrace." :
            "I'd like to return to Marshal's Stand.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != GOSSIP_ACTION_INFO_DEF)
            return false;
        uint32 const spell = GetPortalSpell(*player, *creature);
        if (!spell)
            return false;
        if (creature->CastSpell(player, spell, true) == SPELL_CAST_OK)
            player->CLOSE_GOSSIP_MENU();
        return true;
    }

private:
    static uint32 GetPortalSpell(Player const& player, Creature const& guide)
    {
        if (!player.IsAlive() || !guide.IsAlive() || !player.InSamePhase(&guide) || player.IsBeingTeleported() ||
            !guide.IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !guide.IsWithinLOSInMap(&player))
            return 0;
        QuestStatus const status = player.GetQuestStatus(TerraceQuest);
        bool const accepted = (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
            player.FindQuestSlot(TerraceQuest) < MAX_QUEST_LOG_SIZE;
        if (!accepted && !player.GetQuestRewardStatus(TerraceQuest))
            return 0;
        if (IsTerraceGuide(guide, Examinant, ExaminantSpawn) && HasTerraceAccess(player))
            return 72159;
        if (IsTerraceGuide(guide, Nablya, NablyaSpawn))
            return 72161;
        return 0;
    }
};

class ungoro_terrace_rewards : public PlayerScript
{
public:
    ungoro_terrace_rewards() : PlayerScript("ungoro_terrace_rewards") { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (player->GetMapId() == UnGoroPylons::MapId && player->GetZoneId() == UnGoroPylons::ZoneId &&
            std::find(std::begin(TerracePrerequisites), std::end(TerracePrerequisites), quest->GetQuestId()) != std::end(TerracePrerequisites) &&
            HasTerraceAccess(*player))
            player->UpdateObjectVisibility(true);
    }
};

namespace Observations
{
using namespace UnGoroObservations;

constexpr uint32 Pterrordax = 72174;
constexpr uint32 PterrordaxCredit = 72193;
constexpr uint32 Gorilla = 72181;
constexpr uint32 GorillaCredit = 72186;
constexpr uint32 DiemetradonCredit = 72192;
constexpr uint32 Bites = 72190;
constexpr uint32 BitesRequired = 5;

struct Route
{
    uint32 Lever;
    uint32 Spawn;
    uint32 Credit;
    uint32 Area;
    uint32 Form;
    uint32 FormCast;
    uint32 Travel;
    char const* Instruction;
};

constexpr Route Routes[] =
{
    {202187, 13693, BloodpetalCredit, BloodpetalArea, Bloodpetal, 72168, BloodpetalTravel,
        "Defeat a Bloodpetal in the Roiling Gardens."},
    {202195, 13692, 38520, 4884, Pterrordax, 72179, PterrordaxTravel,
        "Fly high above the Screaming Reaches."},
    {202196, 13694, 38519, 542, Gorilla, 72187, GorillaTravel,
        "Speak to a Gorilla, a Stomper and a Thunderer in Fungal Rock."},
    {202197, 13691, 38521, 4882, DiemetradonForm, 72197, DiemetradonTravel,
        "Land five bites on humanoids in Marshal's Stand."}
};

struct GorillaKnowledge
{
    uint32 Entry;
    uint32 Aura;
};

constexpr GorillaKnowledge Knowledge[] = {{6514, 72183}, {6513, 72184}, {6516, 72185}};

Route const* CurrentForm(Player const& player)
{
    auto const* route = std::find_if(std::begin(Routes), std::end(Routes),
        [&player](Route const& candidate) { return player.HasAura(candidate.Form); });
    return route == std::end(Routes) ? nullptr : route;
}

void Clear(Player& player)
{
    for (Route const& route : Routes)
    {
        player.RemoveAurasDueToSpell(route.Form);
        player.RemoveAurasDueToSpell(route.Travel);
    }
    for (GorillaKnowledge const& knowledge : Knowledge)
        player.RemoveAurasDueToSpell(knowledge.Aura);
    player.RemoveAurasDueToSpell(Bites);
    player.RemoveAurasDueToSpell(72177); // Pterrordash
    player.RemoveAurasDueToSpell(72210); // Bony Armor
}

bool QuestInLog(Player const& player)
{
    QuestStatus const status = player.GetQuestStatus(QuestId);
    return (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
        player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE;
}

bool CanObserve(Player const& player, Route const& route)
{
    return player.IsAlive() && !player.IsBeingTeleported() && player.GetMapId() == UnGoroPylons::MapId &&
        player.GetZoneId() == UnGoroPylons::ZoneId && player.GetAreaId() == route.Area &&
        player.HasAura(route.Form) && player.HasAura(route.Travel) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(QuestId, route.Credit);
}

bool AboveCanopy(Player const& player)
{
    if (!player.IsFlying())
        return false;
    float const ground = player.GetMap()->GetHeight(player.GetPositionX(), player.GetPositionY(),
        player.GetPositionZ(), true, MAX_FALL_DISTANCE);
    return ground > INVALID_HEIGHT && player.GetPositionZ() - ground >= 60.0f;
}

GorillaKnowledge const* FindGorillaKnowledge(Creature const& creature)
{
    auto const* knowledge = std::find_if(std::begin(Knowledge), std::end(Knowledge),
        [&creature](GorillaKnowledge const& candidate) { return creature.GetEntry() == candidate.Entry; });
    return knowledge == std::end(Knowledge) ? nullptr : knowledge;
}
}

class go_ungoro_observation_lever : public GameObjectScript
{
public:
    go_ungoro_observation_lever() : GameObjectScript("go_ungoro_observation_lever") { }

    bool OnGossipHello(Player* player, GameObject* lever) override
    {
        using namespace Observations;
        if (!player->IsAlive() || player->IsBeingTeleported() || player->isInFlight() || player->GetVehicle() ||
            player->GetMapId() != UnGoroPylons::MapId || player->GetAreaId() != Terrace ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || CurrentForm(*player) ||
            !lever->isSpawned() || lever->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !player->canSeeOrDetect(lever) ||
            !player->InSamePhase(lever) || !player->IsWithinDistInMap(lever, lever->GetInteractionDistance()) ||
            !player->IsWithinLOSInMap(lever))
            return true;

        auto const* route = std::find_if(std::begin(Routes), std::end(Routes), [lever](Route const& candidate)
        {
            return lever->GetEntry() == candidate.Lever && lever->GetDBTableGUIDLow() == candidate.Spawn;
        });
        if (route == std::end(Routes) || !QuestInLog(*player) || player->GetQuestObjectiveData(QuestId, route->Credit))
            return true;

        Creature* guide = player->FindNearestCreature(Nablya, 45.0f);
        if (!guide || !IsTerraceGuide(*guide, Nablya, NablyaSpawn) || !guide->InSamePhase(player))
            return true;

        Clear(*player);
        if (guide->CastSpell(player, route->FormCast, true) != SPELL_CAST_OK || !player->HasAura(route->Form) ||
            player->CastSpell(player, route->Travel, true) != SPELL_CAST_OK || !player->IsBeingTeleportedNear())
        {
            Clear(*player);
            return true;
        }

        if (player->GetSession())
            player->GetSession()->SendNotification("%s", route->Instruction);
        return true;
    }
};

class npc_ungoro_observation_gorilla : public CreatureScript
{
public:
    npc_ungoro_observation_gorilla() : CreatureScript("npc_ungoro_observation_gorilla") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanListen(*player, *creature))
            return false;

        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Listen to the gorilla.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        using namespace Observations;
        if (sender != GOSSIP_SENDER_MAIN || action != GOSSIP_ACTION_INFO_DEF || !CanListen(*player, *creature))
            return false;

        if (auto const* knowledge = FindGorillaKnowledge(*creature); knowledge && !player->HasAura(knowledge->Aura))
        {
            creature->CastSpell(player, knowledge->Aura, true);
            if (std::all_of(std::begin(Knowledge), std::end(Knowledge),
                [player](GorillaKnowledge const& learned) { return player->HasAura(learned.Aura); }))
                player->CastSpell(player, GorillaCredit, true);
        }

        player->CLOSE_GOSSIP_MENU();
        return true;
    }

private:
    static bool CanListen(Player& player, Creature& creature)
    {
        using namespace Observations;
        return FindGorillaKnowledge(creature) && creature.GetDBTableGUIDLow() && creature.GetAreaId() == Routes[2].Area &&
            creature.IsAlive() && player.InSamePhase(&creature) && player.IsWithinLOSInMap(&creature) &&
            CanObserve(player, Routes[2]) && player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &creature;
    }
};

class spell_ungoro_observation_bite : public SpellScript
{
    PrepareSpellScript(spell_ungoro_observation_bite);

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({Observations::Bites, Observations::DiemetradonCredit}); }

    SpellCastResult CheckTarget()
    {
        using namespace Observations;
        Player const* player = GetCaster()->ToPlayer();
        Unit const* target = GetExplTargetUnit();
        auto const* creature = target ? target->ToCreature() : nullptr;
        if (!player || !CanObserve(*player, Routes[3]) || !creature || !creature->IsAlive() ||
            !creature->GetDBTableGUIDLow() || creature->GetCreatureType() != CREATURE_TYPE_HUMANOID ||
            creature->GetAreaId() != Routes[3].Area)
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void CountBite()
    {
        using namespace Observations;
        Player* player = GetCaster()->ToPlayer();
        Unit const* target = GetHitUnit();
        if (!player || !target || target != GetExplTargetUnit() || !GetHitDamage() || !CanObserve(*player, Routes[3]))
            return;

        player->CastSpell(player, Bites, true);
        if (Aura const* bites = player->GetAura(Bites); bites && bites->GetStackAmount() >= BitesRequired)
            player->CastSpell(player, DiemetradonCredit, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ungoro_observation_bite::CheckTarget);
        OnHit += SpellHitFn(spell_ungoro_observation_bite::CountBite);
    }
};

class spell_ungoro_observation_return : public SpellScript
{
    PrepareSpellScript(spell_ungoro_observation_return);

    SpellCastResult CheckReturn()
    {
        using namespace Observations;
        Player const* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || player->IsBeingTeleported() || player->GetMapId() != UnGoroPylons::MapId ||
            player->GetZoneId() != UnGoroPylons::ZoneId || !QuestInLog(*player) || !CurrentForm(*player))
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Returned()
    {
        if (Player* player = GetCaster()->ToPlayer(); player && player->IsBeingTeleportedNear())
            Observations::Clear(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ungoro_observation_return::CheckReturn);
        AfterCast += SpellCastFn(spell_ungoro_observation_return::Returned);
    }
};

class spell_ungoro_observation_credit : public SpellScript
{
    PrepareSpellScript(spell_ungoro_observation_credit);

    void GrantCredit(SpellEffIndex effect)
    {
        using namespace Observations;
        PreventHitDefaultEffect(effect);
        Player* player = GetHitPlayer();
        Route const* route = player ? CurrentForm(*player) : nullptr;
        if (!route || player != GetCaster() || !CanObserve(*player, *route))
            return;

        uint32 const spell = GetSpellInfo()->Id;
        bool const learned = spell == GorillaCredit && route->Form == Gorilla &&
            std::all_of(std::begin(Knowledge), std::end(Knowledge),
                [player](GorillaKnowledge const& knowledge) { return player->HasAura(knowledge.Aura); });
        Aura const* bites = player->GetAura(Bites);
        if ((spell == PterrordaxCredit && route->Form == Pterrordax && AboveCanopy(*player)) || learned ||
            (spell == DiemetradonCredit && route->Form == DiemetradonForm && bites && bites->GetStackAmount() >= BitesRequired))
            player->KilledMonsterCredit(route->Credit);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ungoro_observation_credit::GrantCredit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT2);
    }
};

class ungoro_observation_cleanup : public PlayerScript
{
public:
    ungoro_observation_cleanup() : PlayerScript("ungoro_observation_cleanup") { }

    void OnLogin(Player* player) override { Observations::Clear(*player); }
    void OnBeforeLogout(Player* player) override { Observations::Clear(*player); }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace Observations;
        auto const* route = CurrentForm(*player);
        if (!route)
        {
            if (std::any_of(std::begin(Routes), std::end(Routes),
                [player](Route const& candidate) { return player->HasAura(candidate.Travel); }))
                Clear(*player);
            return;
        }

        if (!player->IsAlive() || !QuestInLog(*player) || player->GetMapId() != UnGoroPylons::MapId ||
            player->GetZoneId() != UnGoroPylons::ZoneId)
        {
            Clear(*player);
            return;
        }

        if (route->Form == Pterrordax && CanObserve(*player, *route) && AboveCanopy(*player))
            player->CastSpell(player, PterrordaxCredit, true);
    }
};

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
    new npc_ungoro_terrace_guide();
    new ungoro_terrace_rewards();
    new go_ungoro_observation_lever();
    new npc_ungoro_observation_gorilla();
    new ungoro_observation_cleanup();
    RegisterSpellScript(spell_ungoro_observation_bite);
    RegisterSpellScript(spell_ungoro_observation_return);
    RegisterSpellScript(spell_ungoro_observation_credit);
    RegisterSpellScript(spell_ungoro_larkorwi_bait);
    RegisterSpellScript(spell_garls_net);
    RegisterCreatureAI(npc_ungoro_tar_source);
    RegisterSpellScript(spell_taras_tar_scraper);
}
