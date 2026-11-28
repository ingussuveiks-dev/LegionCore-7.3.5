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
SDName: Loch_Modan
SD%Complete: 0
SDComment:
SDCategory: Loch Modan
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

#include <array>

namespace
{
constexpr uint32 ProtectingTheShipment = 309;
constexpr uint32 HuldarSpawn = 96065;
constexpr uint32 Miran = 1379;
constexpr uint32 MiranSpawn = 96066;
constexpr uint32 MiranDeparturePoint = 1;
constexpr uint32 Saean = 1380;
constexpr uint32 DarkIronAmbusher = 1981;
constexpr uint32 DarkIronFaction = 54;
constexpr float CampRange = 45.0f;
Position const AttackApproaches[] = {
    {-5718.39f, -3567.68f, 309.99f, 0.0f},
    {-5719.45f, -3560.61f, 308.28f, 0.0f}
};
// Use the road east of the camp. The defense still takes place at the cart.
Position const MiranDeparture{-5678.61f, -3587.17f, 310.607f};

struct npc_huldar_shipment_defense : SmartAI
{
    explicit npc_huldar_shipment_defense(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() != ProtectingTheShipment)
            return;

        if (_stage == Stage::Idle)
            TryStart(*player);
        else if (Player* owner = GetOwner(); owner && owner->IsInSameGroupWith(player))
            RememberParticipant(*player);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);
        if (_stage == Stage::Idle)
            if (Player* player = who->ToPlayer())
                TryStart(*player);
    }

    void JustDied(Unit* killer) override
    {
        StopAttempt();
        SmartAI::JustDied(killer);
    }

    void SummonedCreatureDies(Creature* attacker, Unit* /*killer*/) override
    {
        if (attacker->IsAlive())
            return;
        for (ObjectGuid& guid : _attackers)
            if (guid == attacker->GetGUID())
            {
                // Defender, player and player-controlled unit kills all resolve here.
                guid.Clear();
                break;
            }
    }

    void SummonedCreatureDespawn(Creature* attacker) override
    {
        SmartAI::SummonedCreatureDespawn(attacker);
        if (attacker->GetGUID() == _departingMiran)
        {
            _departingMiran.Clear();
            RestoreMiran();
            return;
        }
        for (ObjectGuid& guid : _attackers)
            if (guid == attacker->GetGUID())
            {
                guid.Clear();
                return StopAttempt();
            }
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_stage == Stage::Idle)
            return;

        Player* owner = GetOwner();
        if (!owner || _timeLeft <= diff)
            return StopAttempt();
        _timeLeft -= diff;

        UpdateMiranDeparture(*owner);

        if (_delay > diff)
        {
            _delay -= diff;
            return;
        }
        _delay = 0;

        switch (_stage)
        {
            case Stage::Introduction:
                Talk(0, owner->GetGUID());
                _stage = Stage::Opening;
                _delay = 5000;
                break;
            case Stage::Opening:
                _stage = Stage::FirstWave;
                _delay = 35000;
                SpawnWave(DarkIronAmbusher);
                break;
            case Stage::FirstWave:
                if (WaveDefeated())
                {
                    _stage = Stage::SecondWave;
                    SpawnWave(Saean);
                }
                break;
            case Stage::SecondWave:
                if (WaveDefeated())
                    CompleteDefense(*owner);
                break;
            case Stage::Idle:
                break;
        }
    }

private:
    enum class Stage { Idle, Introduction, Opening, FirstWave, SecondWave };

    bool IsEligible(Player const& player) const
    {
        return player.IsAlive() && player.IsInWorld() && player.GetQuestStatus(ProtectingTheShipment) == QUEST_STATUS_INCOMPLETE &&
            player.FindQuestSlot(ProtectingTheShipment) < MAX_QUEST_LOG_SIZE && me->IsWithinDistInMap(&player, CampRange);
    }

    void RememberParticipant(Player& player)
    {
        if (IsEligible(player))
            _participants.emplace(player.GetGUID(), player.GetQuestCancellationReceipt(ProtectingTheShipment));
    }

    bool IsSameAttempt(Player& player)
    {
        if (!IsEligible(player))
            return false;
        auto const entry = _participants.find(player.GetGUID());
        if (entry == _participants.end())
            return false;
        auto const receipt = entry->second.lock();
        return receipt && !receipt->load() && receipt == player.GetQuestCancellationReceipt(ProtectingTheShipment);
    }

    Player* GetOwner()
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        return player && IsSameAttempt(*player) ? player : nullptr;
    }

    void TryStart(Player& player)
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(ProtectingTheShipment);
        if (me->GetDBTableGUIDLow() != HuldarSpawn || me->GetMapId() != 0 || !me->IsAlive() || me->isInCombat() ||
            !quest || !quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) || !quest->GetObjectives().empty() ||
            !IsEligible(player) || !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(&player))
            return;

        _owner = player.GetGUID();
        RememberParticipant(player);
        if (Group* group = player.GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->getSource(); member && member->IsAtGroupRewardDistance(me))
                    RememberParticipant(*member);

        _stage = Stage::Introduction;
        _delay = 5000;
        _timeLeft = 180000;
        StartMiranDeparture(player);
    }

    void StartMiranDeparture(Player& owner)
    {
        Creature* miran = me->FindNearestCreature(Miran, INTERACTION_DISTANCE);
        if (!miran || miran->GetDBTableGUIDLow() != MiranSpawn)
            return;

        miran->Talk(33534, CHAT_MSG_MONSTER_SAY, 25.0f, &owner);
        GuidUnorderedSet viewers;
        for (auto const& participant : _participants)
            if (!miran->ShouldHideFor(participant.first))
                if (Player* player = ObjectAccessor::GetPlayer(*me, participant.first); player && IsSameAttempt(*player))
                    viewers.insert(player->GetGUID());

        if (viewers.empty())
            return;
        TempSummon* departure = me->SummonCreature(Miran, miran->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 15000,
            0, ObjectGuid::Empty, &viewers);
        if (!departure)
            return;

        departure->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
        departure->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        departure->SetReactState(REACT_PASSIVE);
        departure->SetWalk(false);
        _departingMiran = departure->GetGUID();
        _originalMiran = miran->GetGUID();
        _miranViewers = std::move(viewers);
        for (ObjectGuid const& guid : _miranViewers)
        {
            miran->AddToHideList(guid);
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                player->UpdateVisibilityOf(miran);
        }
        departure->GetMotionMaster()->MovePoint(MiranDeparturePoint, MiranDeparture);
    }

    void UpdateMiranDeparture(Player& owner)
    {
        if (_originalMiran.IsEmpty())
            return;

        Creature* departure = _departingMiran.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, _departingMiran);
        Creature* miran = ObjectAccessor::GetCreature(*me, _originalMiran);
        for (auto viewer = _miranViewers.begin(); viewer != _miranViewers.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, *viewer);
            if (player && IsSameAttempt(*player) && (player == &owner || owner.IsInSameGroupWith(player)))
            {
                ++viewer;
                continue;
            }
            if (departure)
            {
                // An empty visibility list means public. Despawn before removing its last viewer.
                if (_miranViewers.size() == 1)
                    return RestoreMiran();
                departure->RemovePlayerFromPersonnalVisibilityList(*viewer);
                if (player)
                    player->UpdateVisibilityOf(departure);
            }
            if (miran)
            {
                miran->RemoveFromHideList(*viewer);
                if (player)
                    player->UpdateVisibilityOf(miran);
            }
            viewer = _miranViewers.erase(viewer);
        }

        if (!_departingMiran.IsEmpty() && !departure)
            return RestoreMiran();
        if (departure && departure->GetExactDist(&MiranDeparture) <= 2.0f)
        {
            _departingMiran.Clear();
            departure->DespawnOrUnsummon();
        }
    }

    void RestoreMiran()
    {
        ObjectGuid const departure = _departingMiran;
        _departingMiran.Clear();
        if (!departure.IsEmpty())
            if (Creature* actor = ObjectAccessor::GetCreature(*me, departure); actor && !actor->IsDespawn())
                actor->DespawnOrUnsummon();

        if (!_originalMiran.IsEmpty())
            if (Creature* miran = ObjectAccessor::GetCreature(*me, _originalMiran))
                for (ObjectGuid const& guid : _miranViewers)
                {
                    miran->RemoveFromHideList(guid);
                    if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                        player->UpdateVisibilityOf(miran);
                }
        _originalMiran.Clear();
        _miranViewers.clear();
    }

    void SpawnWave(uint32 lead)
    {
        std::array<uint32, 2> const entries{lead, DarkIronAmbusher};
        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            TempSummon* attacker = me->SummonCreature(entries[i], AttackApproaches[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30000);
            if (!attacker || !attacker->AI())
            {
                if (attacker)
                    attacker->UnSummon();
                return StopAttempt();
            }

            _attackers[i] = attacker->GetGUID();
            if (entries[i] == Saean)
            {
                attacker->setFaction(DarkIronFaction);
                attacker->Talk(192, CHAT_MSG_MONSTER_SAY, 45.0f, me);
            }
            attacker->AI()->AttackStart(me);
        }
    }

    bool WaveDefeated() const { return _attackers[0].IsEmpty() && _attackers[1].IsEmpty(); }

    void CompleteDefense(Player& owner)
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(ProtectingTheShipment);
        Talk(1, owner.GetGUID());
        for (auto const& participant : _participants)
            if (Player* player = ObjectAccessor::GetPlayer(*me, participant.first); player && IsSameAttempt(*player) &&
                (player == &owner || (owner.IsInSameGroupWith(player) && player->IsAtGroupRewardDistance(me))))
            {
                player->CompleteQuest(ProtectingTheShipment);
                if (player->GetQuestStatus(ProtectingTheShipment) == QUEST_STATUS_COMPLETE)
                    player->SendQuestComplete(quest);
            }
        StopAttempt();
    }

    void StopAttempt()
    {
        RestoreMiran();
        auto const remaining = _attackers;
        _attackers = {};
        _owner.Clear();
        _participants.clear();
        _stage = Stage::Idle;
        for (ObjectGuid const& guid : remaining)
            if (auto* attacker = guid.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, guid);
                attacker && attacker->ToTempSummon() && !attacker->IsDespawn())
                attacker->ToTempSummon()->UnSummon();
    }

    std::map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> _participants;
    std::array<ObjectGuid, 2> _attackers{};
    ObjectGuid _owner;
    ObjectGuid _originalMiran;
    ObjectGuid _departingMiran;
    GuidUnorderedSet _miranViewers;
    Stage _stage = Stage::Idle;
    uint32 _delay = 0;
    uint32 _timeLeft = 0;
};
}

void AddSC_loch_modan()
{
    RegisterCreatureAI(npc_huldar_shipment_defense);
}
