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
SDName: Stormwind_City
SD%Complete: 0
SDComment:
SDCategory: Stormwind City
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "AreaTriggerAI.h"
#include "CombatAI.h"
#include "Containers.h"
#include "Conversation.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "GossipDef.h"
#include "Group.h"
#include "ModelIgnoreFlags.h"
#include "MoveSpline.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "StormwindImposterHay.h"
#include "StormwindImposterSniper.h"
#include "TemporarySummon.h"
#include <mutex>

namespace
{
constexpr uint32 ImposterQuest = 37689;
constexpr uint32 LionRestPhase = 7434;
constexpr uint32 FirstGrapple = 111183;
constexpr uint32 SecondGrapple = 111189;
constexpr uint64 FirstGrappleSpawn = 11711853;
constexpr uint64 SecondGrappleSpawn = 11711854;
constexpr uint32 FirstGrappleJump = 221316;
constexpr uint32 SecondGrappleJump = 221506;
constexpr uint32 ImposterCourtyard = 111190;
constexpr uint32 ImposterDisguise = 111307;
constexpr uint32 Detheroc = 111192;
constexpr uint32 DetherocCredit = 114369;
constexpr uint32 MathiasShaw = 111313;
constexpr uint64 ImposterSpawn = 11711850;
constexpr uint64 MathiasShawSpawn = 11711851;
constexpr uint32 DisguisedShawSprint = 66060;
constexpr uint32 LegionAegis = 221754;
constexpr uint32 DemonicTeleport = 221758;
constexpr uint32 DemonicTeleportLanding = 221760;
constexpr uint32 RevealHealthPercent = 70;
constexpr uint32 RevealWindupMs = 3500;
constexpr uint32 RevealSpeechDelayMs = 1500;
constexpr uint32 RevealTimeoutMs = 4500;
constexpr uint32 SlumberCloud = 109134;
constexpr uint32 SummonSlumberCloud = 217012;
constexpr uint32 SlumberCloudAura = 217018;
constexpr uint32 ImposterReturn = 221776;
constexpr uint32 ShawMenu = 20161;
constexpr uint32 ImposterVictoryConversationId = 3183;
constexpr uint32 ImposterVictorySmartEvent = 3;
constexpr uint32 DalaranMap = 1220;
constexpr uint32 Taoshi = 98100;
constexpr uint64 TaoshiSpawn = 272985;
constexpr uint32 TaoshiDepartureMenu = 20090;
constexpr uint32 TaoshiDepartureOption = 1;
constexpr uint32 TaoshiDepartureSpell = 221088;
constexpr uint32 TaoshiCredit = 112266;
constexpr uint32 TaoshiRewardConversationId = 3186;
constexpr uint32 BarracksTaoshi = 111321;
constexpr uint32 BarracksRomano = 111322;
constexpr uint32 BarracksJasper = 106000;
constexpr uint32 BarracksArthur = 106075;
constexpr uint32 BarracksSloan = 1326;
constexpr uint64 BarracksTaoshiSpawn = 11711849;
constexpr uint64 BarracksRomanoSpawn = 11712101;
constexpr uint64 BarracksJasperSpawn = 11711852;
constexpr uint64 BarracksArthurSpawn = 11712102;
constexpr uint64 BarracksSloanSpawn = 11712103;
constexpr uint32 BarracksArea = 8361;
constexpr uint32 TaoshiSap = 6770;
constexpr uint32 IncapacitatedSapVisual = 210539;
constexpr uint32 ArthurConversation = 3179;
constexpr uint32 TaoshiVictoryDialogueMs = 18413;
constexpr uint32 TaoshiApproachTimeoutMs = 10000;
constexpr uint32 TaoshiAssistRetryMs = 1000;
constexpr uint32 TaoshiAssistAttempts = 6;

bool IsBarracksDuelActor(Creature const* actor, uint32 entry, uint64 spawn)
{
    return actor && actor->GetMapId() == 0 && actor->GetEntry() == entry &&
        actor->GetDBTableGUIDLow() == spawn && actor->HasPhaseId(LionRestPhase);
}

ObjectGuid TaoshiSapCasterGuid()
{
    return ObjectGuid::Create<HighGuid::Creature>(0, BarracksTaoshi, BarracksTaoshiSpawn);
}

struct npc_stormwind_imposter_entrance_duel final : ScriptedAI
{
    explicit npc_stormwind_imposter_entrance_duel(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { ClearRomanoSap(false); }
    void MoveInLineOfSight(Unit*) override { }

    bool CanAIAttack(Unit const* target) const override
    {
        if (_romanoSapped)
            return false;
        Creature const* actor = target ? target->ToCreature() : nullptr;
        if (_assistedImposter)
            return actor && actor->GetGUID() == _assistedImposter && me->InSamePhase(actor) &&
                IsBarracksDuelActor(actor, Detheroc, ImposterSpawn);
        if (me->GetEntry() == BarracksTaoshi)
        {
            if (!IsBarracksDuelActor(actor, BarracksRomano, BarracksRomanoSpawn))
                return false;
            auto* partnerAI = CAST_AI(npc_stormwind_imposter_entrance_duel, actor->AI());
            return !partnerAI || !partnerAI->_romanoSapped;
        }
        if (!IsBarracksDuelActor(actor, BarracksTaoshi, BarracksTaoshiSpawn))
            return false;
        auto* partnerAI = CAST_AI(npc_stormwind_imposter_entrance_duel, actor->AI());
        return partnerAI && !partnerAI->_assistedImposter && !partnerAI->_victoryDialogueRemaining;
    }

    void AttackStart(Unit* target) override
    {
        if (!CanAIAttack(target))
            return;

        ScriptedAI::AttackStart(target);
        // Entering combat normally removes this flag. These two actors fight each other.
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
    }

    void DamageTakenAfterScaling(Unit*, uint32& damage, DamageEffectType) override { damage = 0; }
    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        if (!_assistedImposter || !CanAIAttack(victim))
            damage = 0;
    }

    bool JoinRevealedImposter(Creature& imposter)
    {
        if (!IsBarracksDuelActor(me, BarracksTaoshi, BarracksTaoshiSpawn) || !me->IsInWorld() ||
            !me->IsAlive() || me->IsInEvadeMode() || _victoryDialogueRemaining ||
            !me->IsWithinDistInMap(&imposter, 35.f) || !IsBarracksDuelActor(&imposter, Detheroc, ImposterSpawn))
            return false;

        if (me->getVictim() == &imposter && _assistedImposter == imposter.GetGUID())
            return true;

        me->CombatStop(true);
        _assistedImposter = imposter.GetGUID();
        _approachRemaining = TaoshiApproachTimeoutMs;
        AttackStart(&imposter);
        if (me->getVictim() == &imposter)
        {
            if (auto* romano = FindRomanoAI(); romano && IsBarracksDuelActor(romano->me, BarracksRomano, BarracksRomanoSpawn) &&
                romano->me->IsAlive() && me->InSamePhase(romano->me))
                romano->IncapacitateRomano(*me);
            return true;
        }

        ReturnFromImposter(false);
        return false;
    }

    void ReturnFromImposter(bool victory)
    {
        if (!_assistedImposter && !_victoryDialogueRemaining)
            return;
        if (victory && !_assistedImposter)
            return;

        if (!victory && _assistedImposter)
            if (auto* romano = FindRomanoAI())
                romano->ClearRomanoSap(true);
        _assistedImposter.Clear();
        _approachRemaining = 0;
        _victoryDialogueRemaining = victory ? TaoshiVictoryDialogueMs : 0;
        if (!victory)
        {
            EnterEvadeMode();
            return;
        }

        me->CombatStop(true);
        me->GetMotionMaster()->Clear(false);
        me->StopMoving();
        me->GetMotionMaster()->MoveIdle();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_romanoSapped)
        {
            if (_checkRemaining > diff)
            {
                _checkRemaining -= diff;
                return;
            }
            _checkRemaining = 1000;

            Creature* taoshi = me->GetMap()->GetCreature(TaoshiSapCasterGuid());
            if (!IsBarracksDuelActor(me, BarracksRomano, BarracksRomanoSpawn) ||
                !IsBarracksDuelActor(taoshi, BarracksTaoshi, BarracksTaoshiSpawn) || !taoshi->IsAlive() ||
                !me->InSamePhase(taoshi) || !HasRomanoSapWitness())
                ClearRomanoSap(true);
            else
                MaintainRomanoSap(*taoshi);
            return;
        }

        if (_victoryDialogueRemaining)
        {
            if (diff >= _victoryDialogueRemaining)
                ReturnFromImposter(false);
            else
                _victoryDialogueRemaining -= diff;
            return;
        }

        if (_assistedImposter)
        {
            Unit* imposter = me->getVictim();
            if (!CanAIAttack(imposter) || !imposter->IsAlive() || !imposter->isInCombat() ||
                !me->IsWithinDistInMap(imposter, 35.f))
            {
                ReturnFromImposter(false);
                return;
            }

            if (me->IsWithinMeleeRange(imposter) && me->IsWithinLOSInMap(imposter))
            {
                _approachRemaining = TaoshiApproachTimeoutMs;
                DoMeleeAttackIfReady();
                // This assistance must never replace a player on the boss's threat list.
                me->getHostileRefManager().deleteReference(imposter);
            }
            else if (_approachRemaining)
            {
                if (diff >= _approachRemaining)
                    ReturnFromImposter(false);
                else
                    _approachRemaining -= diff;
            }
            return;
        }

        if (_checkRemaining <= diff)
        {
            _checkRemaining = 1000;
            bool const taoshi = me->GetEntry() == BarracksTaoshi;
            uint32 const partnerEntry = taoshi ? BarracksRomano : BarracksTaoshi;
            auto const partnerGuid = ObjectGuid::Create<HighGuid::Creature>(0, partnerEntry,
                taoshi ? BarracksRomanoSpawn : BarracksTaoshiSpawn);
            Creature* partner = me->GetMap()->GetCreature(partnerGuid);
            auto const* actions = sObjectMgr->GetCreatureActionData(me->GetEntry());
            bool const authoredPair = actions && std::any_of(actions->begin(), actions->end(),
                [partnerEntry](CreatureActionData const& action) { return action.target == partnerEntry; });
            if (authoredPair && CanAIAttack(partner) && partner->IsAlive() && !partner->IsInEvadeMode() &&
                HasWitness(taoshi ? me : partner) && me->IsWithinDistInMap(partner, 11.f))
            {
                if (!me->getVictim() && me->IsWithinLOSInMap(partner))
                    AttackStart(partner);
            }
            else if (me->getVictim() || me->isInCombat())
                EnterEvadeMode();
        }
        else
            _checkRemaining -= diff;

        if (CanAIAttack(me->getVictim()))
            DoMeleeAttackIfReady();
    }

private:
    npc_stormwind_imposter_entrance_duel* FindRomanoAI() const
    {
        auto const guid = ObjectGuid::Create<HighGuid::Creature>(0, BarracksRomano, BarracksRomanoSpawn);
        Creature* romano = me->GetMap()->GetCreature(guid);
        return romano ? CAST_AI(npc_stormwind_imposter_entrance_duel, romano->AI()) : nullptr;
    }

    void IncapacitateRomano(Creature& taoshi)
    {
        _romanoSapped = true;
        me->CombatStop(true);
        me->GetMotionMaster()->Clear(false);
        me->StopMoving();
        me->GetMotionMaster()->MoveIdle();
        MaintainRomanoSap(taoshi);
    }

    void MaintainRomanoSap(Creature& taoshi)
    {
        // The scene controls Romano independently of the combat Sap already on Jasper.
        if (!me->HasAura(IncapacitatedSapVisual) && !me->HasAura(TaoshiSap))
            taoshi.AddAura(IncapacitatedSapVisual, me);
        me->SetControlled(true, UNIT_STATE_STUNNED);
    }

    void ClearRomanoSap(bool returnHome)
    {
        if (!_romanoSapped)
            return;

        _romanoSapped = false;
        me->RemoveAura(IncapacitatedSapVisual, TaoshiSapCasterGuid());
        me->SetControlled(false, UNIT_STATE_STUNNED);
        if (returnHome && !me->IsInEvadeMode())
            me->GetMotionMaster()->MoveTargetedHome();
    }

    bool HasRomanoSapWitness() const
    {
        std::list<Player*> visitors;
        me->GetPlayerListInGrid(visitors, 42.f);
        return std::any_of(visitors.begin(), visitors.end(), [this](Player const* player)
        {
            return player->getClass() == CLASS_ROGUE && !player->IsSpectator() && !player->HasPendingTeleport() &&
                player->HasPhaseId(LionRestPhase) && me->InSamePhase(player) && player->GetAreaId() == BarracksArea &&
                player->GetQuestStatus(ImposterQuest) == QUEST_STATUS_INCOMPLETE &&
                player->GetQuestObjectiveData(ImposterQuest, SecondGrapple) &&
                player->GetQuestObjectiveData(ImposterQuest, ImposterCourtyard);
        });
    }

    static bool HasWitness(Creature const* taoshi)
    {
        std::list<Player*> visitors;
        taoshi->GetPlayerListInGrid(visitors, 25.f);
        return std::any_of(visitors.begin(), visitors.end(), [taoshi](Player const* player)
        {
            return player->IsAlive() && !player->IsSpectator() && player->getClass() == CLASS_ROGUE &&
                player->GetQuestStatus(ImposterQuest) == QUEST_STATUS_INCOMPLETE &&
                !player->GetQuestObjectiveData(ImposterQuest, DetherocCredit) && taoshi->InSamePhase(player) &&
                taoshi->IsWithinLOSInMap(player);
        });
    }

    uint32 _checkRemaining = 0;
    bool _romanoSapped = false;
    ObjectGuid _assistedImposter;
    uint32 _approachRemaining = 0;
    uint32 _victoryDialogueRemaining = 0;
};

npc_stormwind_imposter_entrance_duel* CreateImposterEntranceDuel(Creature* creature)
{
    if (IsBarracksDuelActor(creature, BarracksTaoshi, BarracksTaoshiSpawn) ||
        IsBarracksDuelActor(creature, BarracksRomano, BarracksRomanoSpawn))
        return new npc_stormwind_imposter_entrance_duel(creature);
    return nullptr;
}

struct npc_stormwind_imposter_jasper final : AggressorAI
{
    explicit npc_stormwind_imposter_jasper(Creature* creature) : AggressorAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        AggressorAI::UpdateAI(diff);
        if (_checkRemaining > diff)
        {
            _checkRemaining -= diff;
            return;
        }
        _checkRemaining = 1000;

        auto const caster = TaoshiSapCasterGuid();
        Creature* taoshi = me->GetMap()->GetCreature(caster);
        Aura* sap = me->GetAura(TaoshiSap, caster);
        if (!IsBarracksDuelActor(me, BarracksJasper, BarracksJasperSpawn) ||
            !IsBarracksDuelActor(taoshi, BarracksTaoshi, BarracksTaoshiSpawn) || !taoshi->IsAlive() ||
            !HasWitness(sap != nullptr))
        {
            if (sap)
                me->RemoveAura(sap);
            return;
        }

        if (sap)
        {
            if (sap->GetDuration() < 2000)
                sap->RefreshDuration();
        }
        else if (!me->HasAura(TaoshiSap))
        {
            // Taoshi remains the caster of the staged Sap while she fights or returns home.
            taoshi->AddAura(TaoshiSap, me);
        }
    }

private:
    bool HasWitness(bool alreadySapped) const
    {
        std::list<Player*> visitors;
        me->GetPlayerListInGrid(visitors, 42.f);
        return std::any_of(visitors.begin(), visitors.end(), [this, alreadySapped](Player const* player)
        {
            return player->getClass() == CLASS_ROGUE && !player->IsSpectator() && player->HasPhaseId(LionRestPhase) &&
                me->InSamePhase(player) && player->GetAreaId() == BarracksArea &&
                player->GetQuestStatus(ImposterQuest) == QUEST_STATUS_INCOMPLETE &&
                player->GetQuestObjectiveData(ImposterQuest, SecondGrapple) &&
                player->GetQuestObjectiveData(ImposterQuest, ImposterCourtyard) &&
                (alreadySapped || (me->IsWithinDistInMap(player, 22.f) && me->IsWithinLOSInMap(player)));
        });
    }

    uint32 _checkRemaining = 0;
};

npc_stormwind_imposter_jasper* CreateImposterJasper(Creature* creature)
{
    if (IsBarracksDuelActor(creature, BarracksJasper, BarracksJasperSpawn))
        return new npc_stormwind_imposter_jasper(creature);
    return nullptr;
}

class ImposterArthurConversation final : public Conversation
{
public:
    explicit ImposterArthurConversation(ObjectGuid speaker) : _speaker(speaker) { }

    void AddToWorld() override
    {
        if (IsInWorld())
            return;

        // CreateConversation has initialized the GUID before the map publishes it.
        if (Player* player = ObjectAccessor::GetPlayer(*this, GetCasterGUID()))
            player->BindQuestObject(ImposterQuest, this);
        Conversation::AddToWorld();
    }

    bool CanNeverSee2(WorldObject const* seer) const override
    {
        return seer->GetGUID() != GetCasterGUID() || Conversation::CanNeverSee2(seer);
    }

protected:
    Creature* FindCreatureActor(uint32 index, uint32 entry, WorldObject* searcher) override
    {
        if (index != 0 || entry != BarracksArthur)
            return nullptr;

        Creature* actor = searcher->GetMap()->GetCreature(_speaker);
        return IsBarracksDuelActor(actor, BarracksArthur, BarracksArthurSpawn) && actor->IsAlive() &&
            actor->InSamePhase(searcher) ? actor : nullptr;
    }

private:
    ObjectGuid _speaker;
};

struct npc_stormwind_imposter_arthur final : PassiveAI
{
    explicit npc_stormwind_imposter_arthur(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        PassiveAI::UpdateAI(diff);
        if (_checkRemaining > diff)
        {
            _checkRemaining -= diff;
            return;
        }
        _checkRemaining = 1000;

        if (!IsBarracksDuelActor(me, BarracksArthur, BarracksArthurSpawn) || !me->IsAlive())
            return;

        std::erase_if(_spoken, [](auto const& entry)
        {
            auto const attempt = entry.second.lock();
            return !attempt || attempt->load(std::memory_order_acquire);
        });

        std::list<Player*> visitors;
        me->GetPlayerListInGrid(visitors, 11.f);
        for (Player* player : visitors)
        {
            if (player->IsSpectator() || player->GetSession()->PlayerLogout() || player->HasPendingTeleport() ||
                player->getClass() != CLASS_ROGUE || !player->HasPhaseId(LionRestPhase) || !me->InSamePhase(player) ||
                player->GetAreaId() != BarracksArea || player->GetPositionZ() < me->GetPositionZ() - 4.f ||
                player->GetQuestStatus(ImposterQuest) != QUEST_STATUS_INCOMPLETE ||
                !player->GetQuestObjectiveData(ImposterQuest, SecondGrapple) ||
                !player->GetQuestObjectiveData(ImposterQuest, ImposterCourtyard) ||
                player->GetQuestObjectiveData(ImposterQuest, DetherocCredit) || !me->IsWithinLOSInMap(player))
                continue;

            auto const attempt = player->GetQuestCancellationReceipt(ImposterQuest);
            ObjectGuid const guid = player->GetGUID();
            auto const previous = _spoken.find(guid);
            if (!attempt || attempt->load(std::memory_order_acquire) ||
                (previous != _spoken.end() && previous->second.lock() == attempt))
                continue;

            auto conversation = std::make_unique<ImposterArthurConversation>(me->GetGUID());
            if (conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
                ArthurConversation, player, nullptr, *player))
            {
                conversation.release();
                _spoken[guid] = attempt;
            }
        }
    }

private:
    uint32 _checkRemaining = 0;
    std::unordered_map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> _spoken;
};

npc_stormwind_imposter_arthur* CreateImposterArthur(Creature* creature)
{
    if (IsBarracksDuelActor(creature, BarracksArthur, BarracksArthurSpawn))
        return new npc_stormwind_imposter_arthur(creature);
    return nullptr;
}

struct npc_stormwind_imposter_sloan final : PassiveAI
{
    explicit npc_stormwind_imposter_sloan(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        // The phased tableau uses the same model as the ordinary vendor.
        me->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
        me->SetUInt32Value(UNIT_FIELD_NPC_FLAGS2, 0);
        me->setFaction(2789);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        if (!me->HasAura(IncapacitatedSapVisual))
            me->AddAura(IncapacitatedSapVisual, me);
    }
};

npc_stormwind_imposter_sloan* CreateImposterSloan(Creature* creature)
{
    if (IsBarracksDuelActor(creature, BarracksSloan, BarracksSloanSpawn))
        return new npc_stormwind_imposter_sloan(creature);
    return nullptr;
}

bool HasDefeatedImposter(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.getClass() == CLASS_ROGUE &&
        player.GetQuestStatus(ImposterQuest) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(ImposterQuest, DetherocCredit);
}

bool IsReturnShaw(Creature const* shaw)
{
    return shaw && shaw->GetMapId() == 0 && shaw->GetEntry() == MathiasShaw &&
        shaw->GetDBTableGUIDLow() == MathiasShawSpawn && shaw->HasPhaseId(LionRestPhase);
}

bool CanReturnWithShaw(Player& player, Creature const* shaw)
{
    return IsReturnShaw(shaw) && HasDefeatedImposter(player) && player.HasPhaseId(LionRestPhase) &&
        player.GetMap() == shaw->GetMap() && !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        player.InSamePhase(shaw) && player.IsWithinLOSInMap(shaw) &&
        player.GetNPCIfCanInteractWith(shaw->GetGUID(), UNIT_NPC_FLAG_GOSSIP) == shaw;
}

struct ImposterReturnReceipt
{
    std::shared_ptr<QuestCancellationReceipt const> Attempt;
    Position Landing;
};

std::mutex imposterReturnsMutex;
std::unordered_map<ObjectGuid, std::shared_ptr<ImposterReturnReceipt const>> imposterReturns;

void RememberImposterReturn(Player& player, SpellTargetPosition const& landing)
{
    auto const attempt = player.GetQuestCancellationReceipt(ImposterQuest);
    if (!attempt || attempt->load(std::memory_order_acquire))
        return;

    ObjectGuid const guid = player.GetGUID();
    auto const receipt = std::make_shared<ImposterReturnReceipt const>(ImposterReturnReceipt{
        attempt, {landing.target_X, landing.target_Y, landing.target_Z, landing.target_Orientation}});
    {
        std::lock_guard<std::mutex> lock(imposterReturnsMutex);
        imposterReturns[guid] = receipt;
    }

    player.AddDelayedEvent(60000, [guid, receipt]
    {
        std::lock_guard<std::mutex> lock(imposterReturnsMutex);
        auto const found = imposterReturns.find(guid);
        if (found != imposterReturns.end() && found->second == receipt)
            imposterReturns.erase(found);
    });
}

class player_stormwind_imposter_return final : public PlayerScript
{
public:
    player_stormwind_imposter_return() : PlayerScript("player_stormwind_imposter_return") { }

    void OnMapChanged(Player* player) override
    {
        std::shared_ptr<ImposterReturnReceipt const> receipt;
        {
            std::lock_guard<std::mutex> lock(imposterReturnsMutex);
            auto const found = imposterReturns.find(player->GetGUID());
            if (found == imposterReturns.end())
                return;
            receipt = found->second;
            imposterReturns.erase(found);
        }

        if (player->GetMapId() == DalaranMap && player->IsChangeMap() &&
            player->GetTeleportDest().GetMapId() == DalaranMap &&
            player->GetExactDist(&receipt->Landing) < 1.f && player->GetTeleportDest().GetExactDist(&receipt->Landing) < 0.1f &&
            !receipt->Attempt->load(std::memory_order_acquire) && HasDefeatedImposter(*player) &&
            player->GetQuestCancellationReceipt(ImposterQuest) == receipt->Attempt &&
            !player->GetQuestObjectiveData(ImposterQuest, MathiasShaw))
            player->KilledMonsterCredit(MathiasShaw, ObjectGuid::Empty, ImposterReturn);
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard<std::mutex> lock(imposterReturnsMutex);
        imposterReturns.erase(player->GetGUID());
    }
};

class spell_stormwind_imposter_return final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_return);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* original = GetOriginalCaster();
        auto const* landing = sSpellMgr->GetSpellTargetPosition(ImposterReturn);
        return player && original && CanReturnWithShaw(*player, original->ToCreature()) &&
            landing && landing->target_mapId == DalaranMap ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SuppressDepartureCredit(SpellEffIndex effect)
    {
        // The optional Shaw objective is acknowledged only on the accepted worldport.
        PreventHitDefaultEffect(effect);
    }

    void TrackTransfer()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* landing = sSpellMgr->GetSpellTargetPosition(ImposterReturn);
        if (player && landing && landing->target_mapId == DalaranMap && player->GetMapId() == 0 &&
            player->HasPendingTeleport() && player->GetTeleportDest().GetMapId() == landing->target_mapId &&
            player->GetTeleportDest().GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.1f)
            RememberImposterReturn(*player, *landing);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_return::Check);
        OnEffectHitTarget += SpellEffectFn(spell_stormwind_imposter_return::SuppressDepartureCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
        AfterCast += SpellCastFn(spell_stormwind_imposter_return::TrackTransfer);
    }
};

struct npc_stormwind_imposter_shaw final : SmartAI
{
    explicit npc_stormwind_imposter_shaw(Creature* creature) : SmartAI(creature) { }

    bool JoinRevealedDuel(Creature& imposter)
    {
        if (!IsReturnShaw(me) || !me->IsAlive() || me->isInCombat() || me->IsInEvadeMode() ||
            !IsBarracksDuelActor(&imposter, Detheroc, ImposterSpawn) || !me->InSamePhase(&imposter) ||
            !me->IsWithinMeleeRange(&imposter) || !me->IsWithinLOSInMap(&imposter) || !me->Attack(&imposter, true))
            return false;

        _revealedImposter = imposter.GetGUID();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        me->GetMotionMaster()->MoveChase(&imposter);
        return true;
    }

    void StopRevealedDuel()
    {
        if (!_revealedImposter)
            return;

        if (Creature* imposter = me->GetMap()->GetCreature(_revealedImposter))
        {
            imposter->getHostileRefManager().deleteReference(me);
            me->getHostileRefManager().deleteReference(imposter);
        }
        _revealedImposter.Clear();
        me->AttackStop();
        me->ClearInCombat();
        me->GetMotionMaster()->Clear(false);
        me->StopMoving();
        me->GetMotionMaster()->MoveIdle();
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        SmartAI::DamageTakenAfterScaling(attacker, damage, type);
        if (IsReturnShaw(me) && attacker &&
            (IsBarracksDuelActor(attacker->ToCreature(), ImposterDisguise, ImposterSpawn) ||
             IsBarracksDuelActor(attacker->ToCreature(), Detheroc, ImposterSpawn)))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_revealedImposter)
        {
            Unit* imposter = me->getVictim();
            if (!imposter || imposter->GetGUID() != _revealedImposter || !imposter->IsAlive() || !imposter->isInCombat() ||
                !IsReturnShaw(me) || !IsBarracksDuelActor(imposter->ToCreature(), Detheroc, ImposterSpawn) ||
                !me->InSamePhase(imposter) || !me->IsWithinDistInMap(imposter, 15.f) ||
                std::abs(me->GetPositionZ() - imposter->GetPositionZ()) > 3.f)
                StopRevealedDuel();
            else
                DoMeleeAttackIfReady();
            return;
        }

        if (IsReturnShaw(me) && me->getVictim() &&
            IsBarracksDuelActor(me->getVictim()->ToCreature(), ImposterDisguise, ImposterSpawn))
        {
            DoMeleeAttackIfReady();
            return;
        }

        SmartAI::UpdateAI(diff);
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (!IsReturnShaw(me) || menuId != ShawMenu || option != 0)
        {
            SmartAI::sGossipSelect(player, menuId, option);
            return;
        }

        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        auto const* item = menu.GetItem(option);
        if (menu.GetMenuId() != ShawMenu || !item || item->OptionNpc != GossipOptionNpc::None ||
            item->IsCoded || item->BoxMoney || !CanReturnWithShaw(*player, me))
            return;

        if (player->CastSpell(player, ImposterReturn, true, nullptr, nullptr, me->GetGUID()) == SPELL_CAST_OK &&
            player->HasPendingTeleport())
        {
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->SendCloseGossip();
        }
    }

private:
    ObjectGuid _revealedImposter;
};

class ImposterShawScript final : public GenericCreatureScript<npc_stormwind_imposter_shaw>
{
public:
    ImposterShawScript() : GenericCreatureScript("npc_stormwind_imposter_shaw") { }

    bool OnGossipHello(Player* player, Creature* shaw) override
    {
        if (!IsReturnShaw(shaw) || CanReturnWithShaw(*player, shaw))
            return false;

        // The unfiltered menu title already refers to Detheroc's defeat.
        // Defer to the native menu only after this player can actually leave.
        player->PlayerTalkClass->SendCloseGossip();
        return true;
    }
};

class ImposterPrivateConversation final : public Conversation
{
public:
    explicit ImposterPrivateConversation(std::array<ObjectGuid, 3> actors) : _actors(actors) { }

    bool CanNeverSee2(WorldObject const* seer) const override
    {
        return seer->GetGUID() != GetCasterGUID() || Conversation::CanNeverSee2(seer);
    }

protected:
    Creature* FindCreatureActor(uint32 index, uint32 entry, WorldObject* viewer) override
    {
        if (index >= _actors.size())
            return nullptr;
        Creature* actor = viewer->GetMap()->GetCreature(_actors[index]);
        return actor && actor->GetEntry() == entry && actor->InSamePhase(viewer) ? actor : nullptr;
    }

private:
    std::array<ObjectGuid, 3> _actors;
};

struct npc_dalaran_imposter_taoshi final : SmartAI
{
    explicit npc_dalaran_imposter_taoshi(Creature* creature) : SmartAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (auto* player = who ? who->ToPlayer() : nullptr; player &&
            IsImposterReceiver() &&
            me->IsAlive() && HasDefeatedImposter(*player) && !player->HasPendingTeleport() &&
            !player->GetQuestObjectiveData(ImposterQuest, TaoshiCredit) && player->InSamePhase(me) &&
            me->IsWithinDistInMap(player, 10.f) && me->IsWithinLOSInMap(player))
            player->KilledMonsterCredit(TaoshiCredit);

        SmartAI::MoveInLineOfSight(who);
    }

    void sQuestReward(Player* player, Quest const* quest, uint32 option) override
    {
        if (quest->GetQuestId() != ImposterQuest || !IsImposterReceiver())
        {
            SmartAI::sQuestReward(player, quest, option);
            return;
        }

        if (!player->GetQuestRewardStatus(ImposterQuest) || !me->IsAlive() || !me->InSamePhase(player))
            return;

        // The native reward packet already granted the quest. Speak to its
        // recipient only, even when other Rogues are present in the party.
        auto conversation = std::make_unique<ImposterPrivateConversation>(std::array<ObjectGuid, 3>{me->GetGUID()});
        if (conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
            TaoshiRewardConversationId, player, nullptr, *player))
            conversation.release();
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != TaoshiDepartureMenu || option != TaoshiDepartureOption || !IsImposterReceiver())
        {
            SmartAI::sGossipSelect(player, menuId, option);
            return;
        }

        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        auto const* item = menu.GetItem(option);
        if (menu.GetMenuId() != menuId || !item || item->OptionNpc != GossipOptionNpc::None ||
            item->IsCoded || item->BoxMoney || !CanDepart(*player, *me))
            return;

        // Keep the 200 ms delay of INVOKER_CAST on this quest attempt.
        // The player can abandon, restart or leave Taoshi during the delay.
        ObjectGuid const source = me->GetGUID();
        player->AddQuestDelayedEvent(StormwindImposterSniper::UnderCover, 200, [player, source]
        {
            Creature* taoshi = ObjectAccessor::GetCreature(*player, source);
            if (taoshi && CanDepart(*player, *taoshi))
                player->CastSpell(player, TaoshiDepartureSpell, false);
        });
    }

private:
    static bool CanDepart(Player& player, Creature const& taoshi)
    {
        return player.GetQuestStatus(StormwindImposterSniper::UnderCover) == QUEST_STATUS_INCOMPLETE &&
            player.IsAlive() && !player.IsSpectator() && player.getClass() == CLASS_ROGUE &&
            !player.HasPendingTeleport() && !player.GetVehicle() && player.InSamePhase(&taoshi) &&
            player.IsWithinLOSInMap(&taoshi) && player.GetNPCIfCanInteractWith(taoshi.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &taoshi;
    }

    bool IsImposterReceiver() const
    {
        return me->GetMapId() == DalaranMap && me->GetEntry() == Taoshi && me->GetDBTableGUIDLow() == TaoshiSpawn;
    }
};

struct npc_stormwind_imposter_detheroc final : SmartAI
{
    explicit npc_stormwind_imposter_detheroc(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        StopOpeningDuel();
        if (IsImposter())
        {
            CancelTransition();
            if (me->IsAlive() && me->GetEntry() == Detheroc)
                me->UpdateEntry(ImposterDisguise, ALLIANCE, me->GetCreatureData());
            if (Creature* shaw = me->GetMap()->GetCreature(_shaw))
            {
                // Combat movement can move Shaw's home to the lower floor.
                // A failed attempt puts him back at the original DB spawn.
                float x, y, z, orientation;
                shaw->GetRespawnPosition(x, y, z, &orientation);
                shaw->SetHomePosition(x, y, z, orientation);
                shaw->NearTeleportTo(x, y, z, orientation);
            }
            _shaw.Clear();
            SetCombatMove(true);
        }
        SmartAI::Reset();
        if (IsImposter())
            SetData(ImposterQuest, 1);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!IsImposter())
        {
            SmartAI::MoveInLineOfSight(who);
            return;
        }

        Player const* participant = who ? who->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!CanParticipate(participant, true))
            return;

        if (IsOpeningDuelWitness(participant))
            TryStartOpeningDuel();
        if (!_openingDuelShaw || !me->getVictim() || me->getVictim()->GetGUID() != _openingDuelShaw)
            SmartAI::MoveInLineOfSight(who);
    }

    void AttackStart(Unit* target) override
    {
        if (IsImposter() && !CanParticipate(target ? target->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr, true))
            return;

        if (_openingDuelShaw && me->getVictim() && me->getVictim()->GetGUID() == _openingDuelShaw)
        {
            me->getVictim()->getHostileRefManager().deleteReference(me);
            me->AttackStop();
            me->ClearInCombat();
        }
        SmartAI::AttackStart(target);
    }

    void EnterEvadeMode() override
    {
        StopOpeningDuel();
        if (IsImposter())
            CancelTransition();
        SmartAI::EnterEvadeMode();
    }

    void JustReachedHome() override
    {
        SmartAI::JustReachedHome();
        // SmartAI's home path clears evade without calling the encounter reset.
        if (IsImposter())
            Reset();
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        SmartAI::DamageTakenAfterScaling(attacker, damage, type);
        if (!damage || !IsImposter())
            return;

        if (attacker && IsBarracksDuelActor(attacker->ToCreature(), BarracksTaoshi, BarracksTaoshiSpawn))
        {
            // The player or their pet must still cross the existing 5% finale threshold.
            uint64 const health = std::min(me->GetHealth(), me->GetHealth(attacker));
            uint64 const floor = me->CountPctFromMaxHealth(5) + 1;
            uint64 const supportHit = std::max<uint64>(1, me->CountPctFromMaxHealth(1));
            damage = _taoshi == attacker->GetGUID() && CanReceiveBarracksHelp() && attacker->getVictim() == me && health > floor
                ? uint32(std::min<uint64>({damage, supportHit, health - floor})) : 0;
            return;
        }

        Player const* participant = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (me->IsInEvadeMode() || _revealWindupRemaining || _transitionRemaining || _beginTransition || !CanParticipate(participant, true))
        {
            damage = 0;
            return;
        }

        if (me->GetEntry() != ImposterDisguise)
            return;

        // A spell or a controlled unit can land the first hit while the facing
        // and native melee victim still belong to the scripted duel.
        if (_openingDuelShaw && me->getVictim() && me->getVictim()->GetGUID() == _openingDuelShaw)
            AttackStart(attacker);

        uint64 const health = std::min(me->GetHealth(), me->GetHealth(attacker));
        uint64 const threshold = std::max<uint64>(1, std::min(me->CountPctFromMaxHealth(RevealHealthPercent),
            me->CountPctFromMaxHealth(RevealHealthPercent, attacker)));
        if (health > threshold && damage < health - threshold)
            return;

        // Clamp the crossing hit before native damage application. Even a
        // lethal opening hit must expose the real opponent before it can die.
        damage = health > threshold ? uint32(health - threshold) : 0;
        _transitionOwner = participant->GetGUID();
        _beginTransition = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_transitionOwner && !HasParticipant())
        {
            EnterEvadeMode();
            return;
        }

        if (_beginTransition)
        {
            StopOpeningDuel();
            _beginTransition = false;
            _revealWindupRemaining = RevealWindupMs;
            me->RemoveAura(DisguisedShawSprint, me->GetGUID());
            SetCombatMove(false);
            me->CastStop();
            if (me->CastSpell(me, LegionAegis, true) != SPELL_CAST_OK || !me->HasAura(LegionAegis))
                AbortTransition();
            return;
        }

        if (_revealWindupRemaining)
        {
            uint32 const previous = _revealWindupRemaining;
            _revealWindupRemaining = diff < previous ? previous - diff : 0;
            constexpr uint32 speechTimeRemaining = RevealWindupMs - RevealSpeechDelayMs;
            if (previous > speechTimeRemaining && _revealWindupRemaining <= speechTimeRemaining)
                Talk(0);

            if (!_revealWindupRemaining)
            {
                _transitionRemaining = RevealTimeoutMs;
                if (me->CastSpell(me, DemonicTeleport, true) != SPELL_CAST_OK || !me->HasAura(DemonicTeleport))
                    AbortTransition();
            }
            return;
        }

        if (_transitionRemaining)
        {
            auto const* landing = sSpellMgr->GetSpellTargetPosition(DemonicTeleportLanding);
            if (landing && landing->target_mapId == me->GetMapId() &&
                me->GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.75f &&
                !me->HasAura(DemonicTeleport) && !me->HasAura(DemonicTeleportLanding))
            {
                if (!Reveal(*landing))
                {
                    AbortTransition();
                    return;
                }
                RemoveRevealShield();
                _transitionRemaining = 0;
                if (CanReceiveBarracksHelp())
                    if (auto* shaw = GetRevealedShawAI())
                        shaw->JoinRevealedDuel(*me);
                _taoshiAttemptsRemaining = TaoshiAssistAttempts;
                TryJoinTaoshi();
                return;
            }

            if (diff >= _transitionRemaining)
                AbortTransition();
            else
                _transitionRemaining -= diff;
            return;
        }

        if (_taoshiAttemptsRemaining)
        {
            if (_taoshiRetryRemaining <= diff)
                TryJoinTaoshi();
            else
                _taoshiRetryRemaining -= diff;
        }
        if (UpdateOpeningDuel(diff))
            return;
        TryDisguisedSprint();
        SmartAI::UpdateAI(diff);
    }

    void JustDied(Unit* killer) override
    {
        StopOpeningDuel();
        SmartAI::JustDied(killer);
        if (!IsImposter() || me->GetEntry() != Detheroc || me->IsAlive())
            return;
        ClearSlumberClouds();
        if (auto* shaw = GetRevealedShawAI())
            shaw->StopRevealedDuel();
        FinishTaoshiHelp(true);

        // The native tap supplies the reward group regardless of which pet or
        // player landed the last blow. Use the actual killer only without a tap.
        Player* owner = me->GetLootRecipient();
        if (!owner && killer)
            owner = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner)
            return;

        // The native health event plays the start of the finale before death.
        // A finishing hit can skip that update, including on a pet kill.
        bool const missedFinale = !GetScript()->HasRunEvent(ImposterVictorySmartEvent, SMART_EVENT_HEALTH_PCT);
        if (Group* group = owner->GetGroup())
        {
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->getSource(); CanParticipate(member, false) && member->IsAtGroupRewardDistance(me))
                    CreditVictory(*member, missedFinale);
        }
        else if (CanParticipate(owner, false) && owner->IsAtGroupRewardDistance(me))
            CreditVictory(*owner, missedFinale);
    }

    bool IsImposter() const
    {
        return me->GetMapId() == 0 && me->GetDBTableGUIDLow() == ImposterSpawn &&
            (me->GetEntry() == ImposterDisguise || me->GetEntry() == Detheroc) && me->HasPhaseId(LionRestPhase);
    }

    bool CanCastSlumber() const
    {
        return IsImposter() && me->GetEntry() == Detheroc && me->IsAlive() && me->isInCombat() &&
            !me->IsInEvadeMode() && !_transitionRemaining && HasParticipant();
    }

    bool IsSlumberTarget(Player const* target) const
    {
        return CanParticipate(target, true) && !target->HasPendingTeleport() &&
            me->IsWithinDistInMap(target, 30.f) && me->IsWithinLOSInMap(target);
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        auto* cloud = summon->ToTempSummon();
        if (!IsImposter() || !cloud || !IsOwnSlumberCloud(*cloud))
            return;

        // The ambient SmartAI row looks for a victim. This cloud is a stationary
        // hazard, so have it use the same aura at its own position after the authored delay.
        cloud->SetReactState(REACT_PASSIVE);
        cloud->AddDelayedEvent(1000, [cloud]
        {
            Unit* summoner = cloud->GetSummoner();
            auto* encounter = summoner && summoner->IsCreature() ?
                CAST_AI(npc_stormwind_imposter_detheroc, summoner->ToCreature()->AI()) : nullptr;
            if (encounter && encounter->CanCastSlumber() && cloud->IsInWorld() && !cloud->IsDespawn())
                cloud->CastSpell(cloud, SlumberCloudAura, false);
        });
    }

private:
    void CreditVictory(Player& player, bool missedFinale)
    {
        player.KilledMonsterCredit(DetherocCredit);
        if (!missedFinale || !HasDefeatedImposter(player) || !me->IsWithinDistInMap(&player, 30.f))
            return;

        ObjectGuid const taoshiGuid = ObjectGuid::Create<HighGuid::Creature>(0, BarracksTaoshi, BarracksTaoshiSpawn);
        Creature const* taoshi = me->GetMap()->GetCreature(taoshiGuid);
        Creature const* shaw = me->GetMap()->GetCreature(_shaw);
        if (!IsBarracksDuelActor(taoshi, BarracksTaoshi, BarracksTaoshiSpawn) || !taoshi->IsAlive() ||
            !IsReturnShaw(shaw) || !shaw->IsAlive())
            return;

        auto conversation = std::make_unique<ImposterPrivateConversation>(std::array<ObjectGuid, 3>{me->GetGUID(), taoshiGuid, _shaw});
        if (conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
            ImposterVictoryConversationId, &player, nullptr, player))
            conversation.release();
    }

    bool IsOpeningDuelWitness(Player const* player) const
    {
        return CanParticipate(player, true) && !player->HasPendingTeleport() && player->GetAreaId() == BarracksArea &&
            std::abs(me->GetPositionZ() - player->GetPositionZ()) < 2.5f &&
            me->IsWithinDistInMap(player, 16.f) && me->IsWithinLOSInMap(player);
    }

    void TryStartOpeningDuel()
    {
        if (_openingDuelShaw || !IsImposter() || me->GetEntry() != ImposterDisguise || me->isInCombat() ||
            me->hasLootRecipient() || me->IsInEvadeMode() || me->GetAreaId() != BarracksArea ||
            me->GetExactDist(me->GetHomePosition()) > 1.f)
            return;

        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Creature>(0, MathiasShaw, MathiasShawSpawn);
        Creature* shaw = me->GetMap()->GetCreature(guid);
        if (!IsReturnShaw(shaw) || !shaw->IsAlive() || shaw->IsInEvadeMode() || shaw->isInCombat() ||
            !me->InSamePhase(shaw) || !me->IsWithinMeleeRange(shaw) || !me->IsWithinLOSInMap(shaw))
            return;

        auto hasMeleeLink = [](uint32 source, uint32 target)
        {
            auto const* actions = sObjectMgr->GetCreatureActionData(source);
            return actions && std::any_of(actions->begin(), actions->end(), [target](CreatureActionData const& action)
            {
                return action.target == target && !action.type && !action.spellId && !action.action;
            });
        };
        if (!hasMeleeLink(ImposterDisguise, MathiasShaw) || !hasMeleeLink(MathiasShaw, ImposterDisguise))
            return;

        if (me->Attack(shaw, true))
        {
            _openingDuelShaw = guid;
            bool const responded = shaw->Attack(me, true);
            shaw->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            if (!responded)
                StopOpeningDuel();
        }
    }

    bool UpdateOpeningDuel(uint32 diff)
    {
        if (_openingDuelCheck <= diff)
        {
            _openingDuelCheck = 500;
            if (_openingDuelShaw || (IsImposter() && me->GetEntry() == ImposterDisguise &&
                !me->isInCombat() && !me->IsInEvadeMode()))
            {
                std::list<Player*> nearby;
                me->GetPlayerListInGrid(nearby, 16.f);
                bool const witnessed = std::any_of(nearby.begin(), nearby.end(),
                    [this](Player const* player) { return IsOpeningDuelWitness(player); });
                if (_openingDuelShaw)
                {
                    Creature* shaw = me->GetMap()->GetCreature(_openingDuelShaw);
                    if (!witnessed || !IsImposter() || !IsReturnShaw(shaw) || !shaw->IsAlive() ||
                        !me->InSamePhase(shaw) || !me->getVictim() || shaw->getVictim() != me ||
                        !me->IsWithinMeleeRange(shaw) || !me->IsWithinLOSInMap(shaw))
                        StopOpeningDuel();
                }
                else if (witnessed)
                    TryStartOpeningDuel();
            }
        }
        else
            _openingDuelCheck -= diff;

        if (!_openingDuelShaw || !me->getVictim() || me->getVictim()->GetGUID() != _openingDuelShaw)
            return false;

        // The disguise's combat spells and pursuit start with the actual pull.
        DoMeleeAttackIfReady();
        return true;
    }

    void StopOpeningDuel()
    {
        if (!_openingDuelShaw)
            return;

        if (Creature* shaw = me->GetMap()->GetCreature(_openingDuelShaw))
        {
            if (shaw->getVictim() == me)
            {
                shaw->AttackStop();
                shaw->ClearInCombat();
            }
            me->getHostileRefManager().deleteReference(shaw);
            shaw->getHostileRefManager().deleteReference(me);
        }
        if (me->getVictim() && me->getVictim()->GetGUID() == _openingDuelShaw)
        {
            me->AttackStop();
            me->ClearInCombat();
        }
        _openingDuelShaw.Clear();
    }

    void TryDisguisedSprint()
    {
        if (_sprinted || me->GetEntry() != ImposterDisguise || !IsImposter() || !me->isInCombat() || me->IsInEvadeMode() ||
            !me->HasUnitState(UNIT_STATE_CHASE_MOVE) || me->HasUnitState(UNIT_STATE_NOT_MOVE | UNIT_STATE_CASTING) ||
            me->GetAreaId() != BarracksArea)
            return;

        // Use the short self-buff to close an actual gap on the same floor.
        Unit* victim = me->getVictim();
        if (!victim || !victim->IsAlive() || victim->GetAreaId() != BarracksArea || !victim->InSamePhase(me) ||
            !CanParticipate(victim->GetCharmerOrOwnerPlayerOrPlayerItself(), true) || me->GetExactDist2d(victim) < 8.f ||
            std::abs(me->GetPositionZ() - victim->GetPositionZ()) > 2.f || !me->IsWithinLOSInMap(victim))
            return;

        _sprinted = me->CastSpell(me, DisguisedShawSprint, false) == SPELL_CAST_OK &&
            me->HasAura(DisguisedShawSprint, me->GetGUID());
    }

    npc_stormwind_imposter_shaw* GetRevealedShawAI() const
    {
        if (Creature* shaw = me->GetMap()->GetCreature(_shaw))
            return CAST_AI(npc_stormwind_imposter_shaw, shaw->AI());
        return nullptr;
    }

    bool CanReceiveBarracksHelp() const
    {
        return me->GetEntry() == Detheroc && me->IsAlive() && me->isInCombat() && !me->IsInEvadeMode() &&
            !_transitionRemaining && !_revealWindupRemaining && !_beginTransition && me->GetLootRecipient() && HasParticipant();
    }

    void TryJoinTaoshi()
    {
        --_taoshiAttemptsRemaining;
        _taoshiRetryRemaining = TaoshiAssistRetryMs;
        if (!CanReceiveBarracksHelp())
            return;

        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Creature>(0, BarracksTaoshi, BarracksTaoshiSpawn);
        if (Creature* actor = me->GetMap()->GetCreature(guid))
            if (auto* ai = CAST_AI(npc_stormwind_imposter_entrance_duel, actor->AI()); ai && ai->JoinRevealedImposter(*me))
            {
                _taoshi = guid;
                _taoshiAttemptsRemaining = 0;
            }
    }

    void FinishTaoshiHelp(bool victory)
    {
        _taoshiAttemptsRemaining = 0;
        if (Creature* actor = me->GetMap()->GetCreature(_taoshi))
            if (auto* ai = CAST_AI(npc_stormwind_imposter_entrance_duel, actor->AI()))
                ai->ReturnFromImposter(victory);
        if (!victory)
            _taoshi.Clear();
    }

    bool IsOwnSlumberCloud(TempSummon const& cloud) const
    {
        return cloud.GetEntry() == SlumberCloud && cloud.GetSummonerGUID() == me->GetGUID() &&
            cloud.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSlumberCloud;
    }

    void ClearSlumberClouds()
    {
        GuidList const clouds = *me->GetSummonList(SlumberCloud);
        for (auto const& guid : clouds)
            if (Creature* creature = me->GetMap()->GetCreature(guid))
                if (auto* cloud = creature->ToTempSummon(); cloud && IsOwnSlumberCloud(*cloud) && !cloud->IsDespawn())
                {
                    cloud->RemoveAreaObject(SlumberCloudAura);
                    cloud->UnSummon();
                }
    }

    bool CanParticipate(Player const* player, bool requireAlive) const
    {
        return player && player->IsInWorld() && player->GetMap() == me->GetMap() && player->InSamePhase(me) &&
            player->HasPhaseId(LionRestPhase) && !player->IsSpectator() && player->getClass() == CLASS_ROGUE &&
            (player->IsAlive() || (!requireAlive && !player->GetCorpse())) &&
            player->GetQuestStatus(ImposterQuest) == QUEST_STATUS_INCOMPLETE &&
            player->GetQuestObjectiveData(ImposterQuest, SecondGrapple) &&
            player->GetQuestObjectiveData(ImposterQuest, ImposterCourtyard) &&
            !player->GetQuestObjectiveData(ImposterQuest, DetherocCredit);
    }

    bool Reveal(SpellTargetPosition const& landing)
    {
        uint64 const health = me->GetHealth();
        uint32 const taggedDamage = me->m_PlayerDamageReq;
        bool const inCombat = me->isInCombat();
        if (!me->UpdateEntry(Detheroc, ALLIANCE))
            return false;

        me->SetHealth(std::min(health, me->GetMaxHealth()));
        me->LowerPlayerDamageReq(taggedDamage);
        if (inCombat)
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
        SetData(ImposterQuest, 2);

        ObjectGuid const shawGuid = ObjectGuid::Create<HighGuid::Creature>(0, MathiasShaw, MathiasShawSpawn);
        if (Creature* shaw = me->GetMap()->GetCreature(shawGuid); IsReturnShaw(shaw) && shaw->IsAlive() && shaw->InSamePhase(me))
        {
            _shaw = shawGuid;
            shaw->NearTeleportTo(landing.target_X - 1.0f, landing.target_Y + 1.0f, landing.target_Z, landing.target_Orientation);
        }
        return true;
    }

    bool HasParticipant() const
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _transitionOwner);
        if (CanParticipate(player, true) && player->IsAtGroupRewardDistance(me))
            return true;

        Player* tap = me->GetLootRecipient();
        Group* group = tap ? tap->GetGroup() : nullptr;
        if (!group)
            return false;

        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* member = ref->getSource(); CanParticipate(member, true) && member->IsAtGroupRewardDistance(me))
                return true;

        return false;
    }

    void AbortTransition()
    {
        TC_LOG_WARN("scripts.ai", "The Imposter Detheroc spawn %llu did not complete its native barracks transition",
            static_cast<unsigned long long>(me->GetDBTableGUIDLow()));
        SetCombatMove(true);
        EnterEvadeMode();
    }

    void CancelTransition()
    {
        ClearSlumberClouds();
        if (auto* shaw = GetRevealedShawAI())
            shaw->StopRevealedDuel();
        FinishTaoshiHelp(false);
        _revealWindupRemaining = 0;
        _transitionRemaining = 0;
        _beginTransition = false;
        _sprinted = false;
        _transitionOwner.Clear();
        me->RemoveAura(DisguisedShawSprint, me->GetGUID());
        me->RemoveAurasDueToSpell(DemonicTeleport);
        me->RemoveAurasDueToSpell(DemonicTeleportLanding);
        RemoveRevealShield();
    }

    void RemoveRevealShield()
    {
        me->RemoveAurasDueToSpell(LegionAegis);
        me->RemoveAreaObject(LegionAegis);
    }

    uint32 _revealWindupRemaining = 0;
    uint32 _transitionRemaining = 0;
    bool _beginTransition = false;
    bool _sprinted = false;
    uint32 _openingDuelCheck = 0;
    ObjectGuid _openingDuelShaw;
    ObjectGuid _transitionOwner;
    ObjectGuid _shaw;
    ObjectGuid _taoshi;
    uint32 _taoshiAttemptsRemaining = 0;
    uint32 _taoshiRetryRemaining = 0;
};

class spell_stormwind_imposter_slumber final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_slumber);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({SummonSlumberCloud, SlumberCloudAura});
    }

    bool Load() override
    {
        auto* caster = GetCaster()->ToCreature();
        _encounter = caster ? CAST_AI(npc_stormwind_imposter_detheroc, caster->AI()) : nullptr;
        return _encounter && _encounter->IsImposter();
    }

    SpellCastResult CheckSlumber()
    {
        return _encounter->CanCastSlumber() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* target) { return !_encounter->IsSlumberTarget(target->ToPlayer()); });
        Trinity::Containers::RandomResizeList(targets, 3);
    }

    void SummonCloud(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* target = GetHitPlayer();
        if (_encounter->CanCastSlumber() && _encounter->IsSlumberTarget(target))
            target->CastSpell(target, SummonSlumberCloud, true, nullptr, nullptr, GetCaster()->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_slumber::CheckSlumber);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_stormwind_imposter_slumber::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_stormwind_imposter_slumber::SummonCloud, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }

    npc_stormwind_imposter_detheroc* _encounter = nullptr;
};

class spell_stormwind_imposter_grapple final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_grapple);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({FirstGrappleJump, SecondGrappleJump});
    }

    Creature const* GetGrapple(Player const& player)
    {
        auto* target = GetExplTargetUnit();
        auto* grapple = target ? target->ToCreature() : nullptr;
        if (!grapple || grapple->GetGUID() != GetOriginalTargetGUID() || !grapple->IsAlive() ||
            !grapple->IsInMap(&player) || !grapple->InSamePhase(&player) || !grapple->HasPhaseId(LionRestPhase) ||
            !grapple->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
            return nullptr;

        uint32 const entry = grapple->GetEntry();
        if ((entry == FirstGrapple && grapple->GetDBTableGUIDLow() == FirstGrappleSpawn) ||
            (entry == SecondGrapple && grapple->GetDBTableGUIDLow() == SecondGrappleSpawn))
            return grapple;

        return nullptr;
    }

    SpellCastResult CheckGrapple()
    {
        Player const* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || player->GetMapId() != 0 || player->getClass() != CLASS_ROGUE ||
            !player->HasPhaseId(LionRestPhase) || player->GetQuestStatus(ImposterQuest) != QUEST_STATUS_INCOMPLETE ||
            player->IsSpectator() || player->HasPendingTeleport() || player->GetVehicle() || player->isInFlight() ||
            !player->movespline->Finalized())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return GetGrapple(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void LaunchGrapple()
    {
        if (CheckGrapple() != SPELL_CAST_OK)
            return;

        auto* player = GetCaster()->ToPlayer();
        auto const* grapple = GetGrapple(*player);
        bool const isSecond = grapple->GetEntry() == SecondGrapple;
        uint32 const jump = isSecond ? SecondGrappleJump : FirstGrappleJump;
        auto const* landing = sSpellMgr->GetSpellTargetPosition(jump);
        if (!landing || landing->target_mapId != player->GetMapId() ||
            player->IsWithinDist3d(landing->target_X, landing->target_Y, landing->target_Z, 1.0f, false))
            return;

        uint32 const previousSpline = player->movespline->GetId();
        if (player->CastSpell(player, jump, true) != SPELL_CAST_OK || !isSecond ||
            player->movespline->Finalized() || player->movespline->GetId() == previousSpline)
            return;

        auto const& destination = player->movespline->FinalDestination();
        if (destination.fuzzyEq(G3D::Vector3(landing->target_X, landing->target_Y, landing->target_Z)) &&
            !player->GetQuestObjectiveData(ImposterQuest, SecondGrapple))
            player->KilledMonsterCredit(SecondGrapple, grapple->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_grapple::CheckGrapple);
        AfterCast += SpellCastFn(spell_stormwind_imposter_grapple::LaunchGrapple);
    }
};

using namespace StormwindImposterHay;

struct npc_stormwind_imposter_hay_bale final : ScriptedAI
{
    explicit npc_stormwind_imposter_hay_bale(Creature* bale) : ScriptedAI(bale) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        uint32 const bit = BaleBit(*me);
        if (!bit)
            return true;

        auto* player = seer ? seer->ToPlayer() : nullptr;
        if (!player || !IsOnRoute(*player))
            return false;

        return HasAvailableBale(*const_cast<Player*>(player), bit);
    }
};

struct at_stormwind_imposter_hay_shelter final : AreaTriggerAI
{
    explicit at_stormwind_imposter_hay_shelter(AreaTrigger* area) : AreaTriggerAI(area) { }

    void OnCreate() override
    {
        auto* player = GetOwner();
        if (!player || !GetBale(*player) || player->CastSpell(player, Hidden, true) != SPELL_CAST_OK)
            at->SetDuration(1);
    }

    void OnUpdate(uint32 diff) override
    {
        auto* player = GetOwner();
        if (!player || !CanHide(*player) || !at->HasQuestObjectScope() || at->IsQuestObjectExpired() || !player->InSamePhase(at))
        {
            at->SetDuration(1);
            return;
        }

        if (!_entered)
        {
            auto* bale = GetBale(*player);
            if (bale && player->HasAura(Hidden) && Credit(*player, *bale))
            {
                _entered = true;
                EndPatrolPursuit(*player);
                return;
            }
            if (bale && !player->HasAura(Hidden) && diff < _waitingForProtection)
            {
                _waitingForProtection -= diff;
                return;
            }
            at->SetDuration(1);
            return;
        }

        if (player->HasAura(Hidden))
        {
            if (player->GetExactDist(at) <= Radius)
                return;
            _leftShelter = true;
        }

        at->SetDuration(1);
    }

    void OnRemove() override
    {
        if (auto* player = GetOwner(); player && player->HasAura(Hidden))
        {
            player->RemoveAurasDueToSpell(Hidden);
            if (_leftShelter && CanHide(*player) && !at->IsQuestObjectExpired())
                player->CastSpell(player, Protected, true);
        }
    }

private:
    Player* GetOwner() const
    {
        auto* caster = at->GetCaster();
        return at->GetSpellId() == Shelter && at->GetRealEntry() == ShelterEntry && caster ? caster->ToPlayer() : nullptr;
    }

    Creature* GetBale(Player& player) const
    {
        auto* target = at->GetTarget();
        auto* bale = target ? target->ToCreature() : nullptr;
        return bale && at->GetExactDist(bale) < 0.1f && CanUse(player, *bale, Radius) ? bale : nullptr;
    }

    bool Credit(Player& player, Creature const& bale)
    {
        auto* status = player.getQuestStatus(QuestId);
        if (!status)
            return false;

        uint32 const previous = status->SavedScriptData;
        auto const count = player.GetQuestObjectiveData(QuestId, Bale);
        status->SavedScriptData |= BaleBit(bale);
        player.KilledMonsterCredit(Bale, bale.GetGUID(), Shelter);
        if (player.GetQuestObjectiveData(QuestId, Bale) > count)
        {
            player.UpdateVisibilityForPlayer();
            return true;
        }

        if (player.getQuestStatus(QuestId) == status)
            status->SavedScriptData = previous;
        return false;
    }

    static void EndPatrolPursuit(Player& player)
    {
        player.AttackStop();
        UnitSet const attackers = *player.getAttackers();
        for (auto* attacker : attackers)
        {
            if (!IsStormwindPatroller(*attacker) || !attacker->IsInMap(&player) || !attacker->InSamePhase(&player))
                continue;

            player.getHostileRefManager().deleteReference(attacker);
            if (attacker->getVictim() == &player)
                attacker->AttackStop();
        }
    }

    uint32 _waitingForProtection = 500;
    bool _entered = false;
    bool _leftShelter = false;
};

class spell_stormwind_imposter_hay_shelter final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_hay_shelter);

    SpellCastResult CheckShelter()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* bale = player ? player->GetMap()->GetCreature(GetOriginalTargetGUID()) : nullptr;
        if (!player || !bale || !GetSpell()->IsTriggered() || !CanUse(*player, *bale, Radius) ||
            player->GetAreaObject(Shelter))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_hay_shelter::CheckShelter);
    }
};

class spell_stormwind_imposter_hay_charge final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_hay_charge);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Shelter, Hidden, Protected});
    }

    SpellCastResult CheckCharge()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* bale = player ? player->GetMap()->GetCreature(GetOriginalTargetGUID()) : nullptr;
        if (!player || !bale || !CanUse(*player, *bale, ChargeRange) || !player->movespline->Finalized() ||
            player->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED) || player->GetAreaObject(Shelter))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void RememberSpline(SpellEffIndex)
    {
        _priorSpline = GetCaster()->movespline->GetId();
    }

    void DelayShelter(SpellEffIndex effect)
    {
        // The default hit runs when the charge starts. A shelter belongs to the actual arrival.
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        if (!player || player->movespline->Finalized() || player->movespline->GetId() == _priorSpline)
            return;

        auto* bale = player->GetMap()->GetCreature(GetOriginalTargetGUID());
        auto const& destination = player->movespline->FinalDestination();
        if (!bale || !CanUse(*player, *bale, ChargeRange) ||
            bale->GetExactDist(destination.x, destination.y, destination.z) > Radius)
            return;

        ObjectGuid const baleGuid = bale->GetGUID();
        uint32 const spline = player->movespline->GetId();
        uint64 const delay = std::max<int32>(player->movespline->Duration(), 1) + 100u;
        player->AddQuestDelayedEvent(QuestId, delay, [player, baleGuid, spline]
        {
            if (!CanHide(*player) || !player->movespline->Finalized() || player->movespline->GetId() != spline)
                return;

            auto* bale = player->GetMap()->GetCreature(baleGuid);
            if (bale && CanUse(*player, *bale, Radius))
                player->CastSpell(bale, Shelter, true);
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_hay_charge::CheckCharge);
        OnEffectLaunch += SpellEffectFn(spell_stormwind_imposter_hay_charge::RememberSpline, EFFECT_1, SPELL_EFFECT_CHARGE_DEST);
        OnEffectHit += SpellEffectFn(spell_stormwind_imposter_hay_charge::DelayShelter, EFFECT_1, SPELL_EFFECT_CHARGE_DEST);
    }

    uint32 _priorSpline = 0;
};

class player_stormwind_imposter_hay_shelter final : public PlayerScript
{
public:
    player_stormwind_imposter_hay_shelter() : PlayerScript("player_stormwind_imposter_hay_shelter") { }

    void OnLogin(Player* player) override { ClearShelter(*player); }
    void OnBeforeLogout(Player* player) override { ClearShelter(*player); }

private:
    static void ClearShelter(Player& player)
    {
        player.RemoveAurasDueToSpell(Hidden);
        player.RemoveAurasDueToSpell(Protected);
        player.RemoveAreaObject(Shelter);
    }
};

bool FindSniperRoof(Player const& rider, Position& roof)
{
    using namespace StormwindImposterSniper;
    Map const* map = rider.GetMap();
    float bestDistance = ShotDistance;
    constexpr float offsets[]{0.0f, -8.0f, 8.0f, -16.0f, 16.0f};
    for (float dx : offsets)
        for (float dy : offsets)
        {
            float const x = rider.GetPositionX() + dx;
            float const y = rider.GetPositionY() + dy;
            float const z = rider.GetPositionZ();
            float const roofZ = map->GetHeight(x, y, z - 1.0f, true, ShotDistance);
            float const terrainZ = map->GetHeight(x, y, z, false);
            // A sniper needs an elevated static surface, with room below the rider to stand and shoot.
            if (terrainZ <= INVALID_HEIGHT || roofZ - terrainZ < 4.0f || z - roofZ < 2.0f || z - roofZ >= ShotDistance)
                continue;
            float const distance = rider.GetExactDist(x, y, roofZ);
            if (distance >= bestDistance || map->GetZoneId(x, y, roofZ) != StormwindImposterHay::StormwindZone ||
                !map->isInLineOfSight(x, y, roofZ + 1.5f, rider.GetPositionX(), rider.GetPositionY(), z + 1.0f,
                    rider.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, nullptr, &rider))
                continue;
            bestDistance = distance;
            roof.Relocate(x, y, roofZ + 0.1f, std::atan2(rider.GetPositionY() - y, rider.GetPositionX() - x));
        }
    return bestDistance < ShotDistance;
}

bool CanSniperShoot(Creature const* actor, Player* rider)
{
    using namespace StormwindImposterSniper;
    auto const* sniper = actor ? actor->ToTempSummon() : nullptr;
    if (!sniper || !rider || sniper->GetEntry() != Sniper || !sniper->IsAlive() ||
        sniper->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Summon || sniper->GetSummonerGUID() != rider->GetGUID() ||
        !IsAirborne(*rider) || !sniper->IsInMap(rider) || !sniper->InSamePhase(rider))
        return false;
    auto const scope = sniper->GetQuestObjectScope().lock();
    uint32 const quest = ActiveQuest(*rider);
    auto const* status = quest ? rider->getQuestStatus(quest) : nullptr;
    return status && scope && !scope->Cancelled && scope == status->ScriptObjects &&
        sniper->GetExactDist(rider) < ShotDistance && sniper->IsWithinLOSInMap(rider);
}

class player_stormwind_imposter_snipers final : public PlayerScript
{
public:
    player_stormwind_imposter_snipers() : PlayerScript("player_stormwind_imposter_snipers") { }

    void OnUpdate(Player* rider, uint32 /*diff*/) override
    {
        using namespace StormwindImposterSniper;
        if (!IsAirborne(*rider) || !ActiveQuest(*rider) || rider->HasSpellCooldown(Summon) ||
            !rider->GetSummonList(Sniper)->empty())
            return;

        rider->AddSpellCooldown(Summon, 0, getPreciseTime() + 1.0);
        rider->CastSpell(rider, Summon, true);
    }
};

struct npc_stormwind_imposter_sniper final : ScriptedAI
{
    explicit npc_stormwind_imposter_sniper(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override { me->SetReactState(REACT_PASSIVE); }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* summon = me->ToTempSummon();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        Player* rider = owner ? owner->ToPlayer() : nullptr;
        if (!rider || !StormwindImposterSniper::ActiveQuest(*rider) || me->IsQuestObjectExpired())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!_fired && CanSniperShoot(me, rider))
            _fired = me->CastSpell(rider, StormwindImposterSniper::Shot, true) == SPELL_CAST_OK;
    }

private:
    bool _fired = false;
};

class spell_stormwind_imposter_summon_sniper final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_summon_sniper);

    void PlaceSniper(SpellEffIndex index)
    {
        using namespace StormwindImposterSniper;
        auto* rider = GetCaster()->ToPlayer();
        auto* destination = GetHitDest();
        Position roof;
        if (!rider || !destination || !ActiveQuest(*rider) || !IsAirborne(*rider) ||
            !rider->GetSummonList(Sniper)->empty() || !FindSniperRoof(*rider, roof))
        {
            PreventHitDefaultEffect(index);
            return;
        }
        destination->Relocate(roof);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_stormwind_imposter_summon_sniper::PlaceSniper, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_stormwind_imposter_sniper_shot final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_sniper_shot);

    void CheckRider(SpellEffIndex index)
    {
        if (!CanSniperShoot(GetCaster()->ToCreature(), GetHitPlayer()))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_stormwind_imposter_sniper_shot::CheckRider, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};
}

class npc_102585_jace_for_dh_questline : public CreatureScript
{
public:
    npc_102585_jace_for_dh_questline() : CreatureScript("npc_102585_jace_for_dh_questline") { }

    struct npc_102585_jace_for_dh_questlineAI : ScriptedAI
    {
        npc_102585_jace_for_dh_questlineAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;

        void MoveInLineOfSight(Unit* who) override
        {
            if (events.Empty())
                events.ScheduleEvent(EVENT_1, 2000);

            if (who->GetTypeId() != TYPEID_PLAYER)
                return;

            Player* player = who->ToPlayer();

            if (player->GetQuestStatus(39691) != QUEST_STATUS_INCOMPLETE)
                return;

            player->KilledMonsterCredit(102585);
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case EVENT_1:
                    events.ScheduleEvent(EVENT_1, 2000);

                    std::list<Player*> list;
                    me->GetPlayerListInGrid(list, 20.0f);
                    for (Player* player : list)
                        if (player->HasAura(188501) && player->GetQuestStatus(44471) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(102563);

                    break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_102585_jace_for_dh_questlineAI(creature);
    }
};

void AddSC_stormwind_imposter_snipers()
{
    RegisterSpellScript(spell_stormwind_imposter_summon_sniper);
    RegisterSpellScript(spell_stormwind_imposter_sniper_shot);
    RegisterCreatureAI(npc_stormwind_imposter_sniper);
    new player_stormwind_imposter_snipers();
}

void AddSC_stormwind_imposter_entrance_duel()
{
    RegisterCreatureAIWithFactory(npc_stormwind_imposter_entrance_duel, CreateImposterEntranceDuel);
}

void AddSC_stormwind_city()
{
    new npc_102585_jace_for_dh_questline();
    RegisterSpellScript(spell_stormwind_imposter_grapple);
    RegisterCreatureAI(npc_stormwind_imposter_hay_bale);
    RegisterAreaTriggerAI(at_stormwind_imposter_hay_shelter);
    RegisterSpellScript(spell_stormwind_imposter_hay_charge);
    RegisterSpellScript(spell_stormwind_imposter_hay_shelter);
    new player_stormwind_imposter_hay_shelter();
    AddSC_stormwind_imposter_snipers();
    AddSC_stormwind_imposter_entrance_duel();
    RegisterCreatureAIWithFactory(npc_stormwind_imposter_jasper, CreateImposterJasper);
    RegisterCreatureAIWithFactory(npc_stormwind_imposter_arthur, CreateImposterArthur);
    RegisterCreatureAIWithFactory(npc_stormwind_imposter_sloan, CreateImposterSloan);
    RegisterSpellScript(spell_stormwind_imposter_slumber);
    RegisterCreatureAI(npc_stormwind_imposter_detheroc);
    new ImposterShawScript();
    RegisterCreatureAI(npc_dalaran_imposter_taoshi);
    RegisterSpellScript(spell_stormwind_imposter_return);
    new player_stormwind_imposter_return();
}
