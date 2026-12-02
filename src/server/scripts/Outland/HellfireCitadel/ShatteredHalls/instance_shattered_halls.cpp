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
SDName: Instance_Shattered_Halls
SD%Complete: 50
SDComment: currently missing info about door. instance not complete
SDCategory: Hellfire Citadel, Shattered Halls
EndScriptData */

#include "ScriptMgr.h"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "InstanceScript.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "TemporarySummon.h"
#include "shattered_halls.h"

#define MAX_ENCOUNTER  2

#define DOOR_NETHEKURSE     1

namespace
{
constexpr std::array<uint32, 3> ExecutionAuras{39288, 39289, 39290};
constexpr std::array<uint32, 3> ExecutionIntervals{55 * MINUTE * IN_MILLISECONDS, 10 * MINUTE * IN_MILLISECONDS, 15 * MINUTE * IN_MILLISECONDS};
Position const ExecutionerPosition{152.8524f, -83.63912f, 2.021005f, 0.06981317f};
struct Prisoner
{
    uint32 Alliance;
    uint32 Horde;
    Position Location;
};
std::array<Prisoner, 3> const Prisoners{{
    {17290, 17296, {138.8807f, -84.22707f, 1.992269f, 0.06981317f}},
    {17289, 17295, {151.2411f, -91.02930f, 2.019741f, 1.57079600f}},
    {17292, 17297, {151.0459f, -77.51981f, 2.021008f, 4.74729500f}}
}};

void ClearCountdown(Player& player)
{
    for (uint32 spell : ExecutionAuras)
        player.RemoveAurasDueToSpell(spell);
}
}

class instance_shattered_halls : public InstanceMapScript
{
    public:
        instance_shattered_halls()
            : InstanceMapScript("instance_shattered_halls", 540)
        {
        }
        struct instance_shattered_halls_InstanceMapScript : public InstanceScript
        {
            instance_shattered_halls_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

            uint32 m_auiEncounter[MAX_ENCOUNTER];
            ObjectGuid nethekurseGUID;
            ObjectGuid nethekurseDoorGUID;

            void Initialize() override
            {
                SetHeaders(DataHeader);
                memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));

                nethekurseGUID.Clear();
                nethekurseDoorGUID.Clear();
            }

            void OnGameObjectCreate(GameObject* go) override
            {
                switch (go->GetEntry())
                {
                    case DOOR_NETHEKURSE:
                        nethekurseDoorGUID = go->GetGUID();
                        break;
                }
            }

            void OnCreatureCreate(Creature* creature) override
            {
                switch (creature->GetEntry())
                {
                    case 16807:
                        nethekurseGUID = creature->GetGUID();
                        break;
                    case NPC_KARGATH:
                        _kargath = creature->GetGUID();
                        break;
                }
            }

            void SetData(uint32 type, uint32 data) override
            {
                switch (type)
                {
                    case TYPE_NETHEKURSE:
                        m_auiEncounter[0] = data;
                        break;
                    case TYPE_OMROGG:
                        m_auiEncounter[1] = data;
                        break;
                    case DATA_KARGATH_DEFEATED:
                        if (data == DONE)
                        {
                            _kargathDefeated = true;
                            if (Creature* executioner = instance->GetCreature(_executioner))
                                executioner->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NON_ATTACKABLE);
                        }
                        break;
                    case DATA_EXECUTIONER_DEFEATED:
                        if (data == DONE && _kargathDefeated && !_finished)
                        {
                            _finished = true;
                            _remaining = 0;
                            RefreshCountdown();
                        }
                        break;
                }
            }

            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case TYPE_NETHEKURSE:
                        return m_auiEncounter[0];
                    case TYPE_OMROGG:
                        return m_auiEncounter[1];
                    case DATA_KARGATH_DEFEATED:
                        return _kargathDefeated ? DONE : NOT_STARTED;
                    case DATA_UNUSED_AXE:
                        return _executioner && _kargathDefeated && _executed < _prisoners.size();
                }
                return 0;
            }

            ObjectGuid GetGuidData(uint32 data) const override
            {
                switch (data)
                {
                    case DATA_NETHEKURSE:
                        return nethekurseGUID;
                    case DATA_NETHEKURSE_DOOR:
                        return nethekurseDoorGUID;
                    case NPC_EXECUTIONER:
                        return _executioner;
                }
                return ObjectGuid::Empty;
            }

            void OnPlayerEnter(Player* player) override
            {
                if (instance->IsHeroic())
                    SendCountdown(*player);
            }

            void OnPlayerLeave(Player* player) override
            {
                if (instance->IsHeroic())
                    ClearCountdown(*player);
            }

            void Update(uint32 diff) override
            {
                bool stageChanged = false;
                while (_remaining && diff >= _remaining)
                {
                    Creature* executioner = instance->GetCreature(_executioner);
                    Creature* prisoner = instance->GetCreature(_prisoners[_executed]);
                    if (!executioner || !executioner->IsAlive() || !prisoner)
                    {
                        TC_LOG_WARN("scripts.ai", "Shattered Halls: missing actor during Executioner stage %u", uint32(_executed + 1));
                        _remaining = 0;
                        _executed = _prisoners.size();
                        RefreshCountdown();
                        return;
                    }

                    diff -= _remaining;
                    executioner->Kill(prisoner, false);
                    ++_executed;
                    _remaining = _executed < ExecutionIntervals.size() ? ExecutionIntervals[_executed] : 0;
                    stageChanged = true;
                }
                if (_remaining)
                    _remaining -= diff;
                if (stageChanged)
                    RefreshCountdown();
            }

            void EnterExecution(Player& player)
            {
                if (!instance->IsHeroic())
                    return;
                StartExecution(player.GetTeam() == ALLIANCE);
                if (_remaining && !player.HasAura(ExecutionAuras[_executed]))
                    SendCountdown(player);
            }

        private:
            void SendCountdown(Player& player) const
            {
                ClearCountdown(player);
                if (!_remaining)
                    return;
                uint32 const spell = ExecutionAuras[_executed];
                player.CastSpell(&player, spell, true);
                if (Aura* aura = player.GetAura(spell))
                    aura->SetDuration(int32(_remaining));
            }

            void RefreshCountdown()
            {
                for (auto const& reference : instance->GetPlayers())
                    if (Player* player = reference.getSource())
                        SendCountdown(*player);
            }

            void StartExecution(bool alliance)
            {
                if (!instance->IsHeroic() || _executioner)
                    return;

                instance->LoadGrid(ExecutionerPosition.GetPositionX(), ExecutionerPosition.GetPositionY());
                Creature* kargath = instance->GetCreature(_kargath);
                if (!kargath)
                    return;
                TempSummon* executioner = kargath->SummonCreature(NPC_EXECUTIONER, ExecutionerPosition, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10 * MINUTE * IN_MILLISECONDS);
                if (!executioner)
                {
                    TC_LOG_ERROR("scripts.ai", "Shattered Halls: unable to summon the heroic Executioner");
                    return;
                }

                std::array<TempSummon*, Prisoners.size()> captives{};
                for (size_t index = 0; index < Prisoners.size(); ++index)
                {
                    auto const& prisoner = Prisoners[index];
                    captives[index] = executioner->SummonCreature(alliance ? prisoner.Alliance : prisoner.Horde, prisoner.Location);
                    if (!captives[index])
                    {
                        for (TempSummon* captive : captives)
                            if (captive)
                                captive->DespawnOrUnsummon();
                        executioner->DespawnOrUnsummon();
                        TC_LOG_ERROR("scripts.ai", "Shattered Halls: unable to summon heroic prisoner %u", uint32(index + 1));
                        return;
                    }
                    captives[index]->SetReactState(REACT_PASSIVE);
                    captives[index]->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    captives[index]->setActive(true);
                }

                _executioner = executioner->GetGUID();
                executioner->setActive(true);
                for (size_t index = 0; index < captives.size(); ++index)
                    _prisoners[index] = captives[index]->GetGUID();
                sCreatureTextMgr->SendChat(kargath, alliance ? 3 : 4, ObjectGuid::Empty, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_MAP);
                _remaining = ExecutionIntervals[0];
                RefreshCountdown();
            }

            ObjectGuid _kargath;
            ObjectGuid _executioner;
            std::array<ObjectGuid, Prisoners.size()> _prisoners;
            uint32 _remaining = 0;
            size_t _executed = 0;
            bool _kargathDefeated = false;
            bool _finished = false;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const
        {
            return new instance_shattered_halls_InstanceMapScript(map);
        }
};

namespace
{
class at_shattered_execution : public AreaTriggerScript
{
public:
    at_shattered_execution() : AreaTriggerScript("at_shattered_execution") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool enter) override
    {
        if (enter && trigger->ID == NETHEKURSE_EXIT && player->IsAlive() && player->GetMapId() == SHATTERED_HALLS)
            if (auto* instance = dynamic_cast<instance_shattered_halls::instance_shattered_halls_InstanceMapScript*>(player->GetInstanceScript()))
                instance->EnterExecution(*player);
        return false;
    }
};

struct npc_shattered_executioner : SmartAI
{
    explicit npc_shattered_executioner(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        if (InstanceScript* instance = me->GetInstanceScript(); instance && instance->GetData(DATA_KARGATH_DEFEATED) != DONE)
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NON_ATTACKABLE);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (InstanceScript* instance = me->GetInstanceScript(); instance && instance->GetData(DATA_KARGATH_DEFEATED) != DONE)
            damage = 0;
        SmartAI::DamageTaken(attacker, damage, type);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (InstanceScript* instance = me->GetInstanceScript(); instance && instance->GetGuidData(NPC_EXECUTIONER) == me->GetGUID())
            instance->SetData(DATA_EXECUTIONER_DEFEATED, DONE);
    }
};

class condition_shattered_unused_axe : public ConditionScript
{
public:
    condition_shattered_unused_axe() : ConditionScript("condition_shattered_unused_axe") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto* player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        if (!player || player->GetMapId() != SHATTERED_HALLS || !player->GetMap()->IsHeroic())
            return false;
        auto* instance = player->GetInstanceScript();
        return instance && instance->GetData(DATA_UNUSED_AXE);
    }
};
}

void AddSC_instance_shattered_halls()
{
    new instance_shattered_halls();
    new at_shattered_execution();
    RegisterCreatureAI(npc_shattered_executioner);
    new condition_shattered_unused_axe();
}

