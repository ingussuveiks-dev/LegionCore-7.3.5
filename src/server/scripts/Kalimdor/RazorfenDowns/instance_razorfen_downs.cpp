/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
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

#include "ScriptMgr.h"
#include "CreatureTextMgr.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "razorfen_downs.h"

#define    MAX_ENCOUNTER  1

namespace
{
constexpr uint32 Blackthorn = 74875;
constexpr uint32 BlackthornSpawn = 378961;
constexpr uint32 BlackthornEncounter = 1665;
constexpr uint32 Phylactery = 74876;
constexpr uint32 PhylacterySpawn = 378979;
constexpr uint32 Amnennar = 74434;
constexpr uint32 AmnennarEncounter = 1666;
constexpr uint32 SummonAmnennar = 150637;
constexpr uint32 Koristrasza = 74888;
constexpr uint32 KoristraszaDragon = 74889;
constexpr uint32 KoristraszaFlightTimeout = 12000;
Position const KoristraszaApproach{2399.0f, 972.0f, 68.0f, 5.497787f};
Position const KoristraszaLanding{2403.0f, 968.0f, 55.396f, 5.497787f};

struct npc_razorfen_koristrasza_landing : ScriptedAI
{
    explicit npc_razorfen_koristrasza_landing(Creature* creature) : ScriptedAI(creature) { }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == DATA_KORISTRASZA_LANDED)
            if (InstanceScript* script = me->GetInstanceScript())
                script->SetGuidData(DATA_KORISTRASZA_LANDED, me->GetGUID());
    }
};
}

class instance_razorfen_downs : public InstanceMapScript
{
public:
    instance_razorfen_downs() : InstanceMapScript("instance_razorfen_downs", 129) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_razorfen_downs_InstanceMapScript(map);
    }

    struct instance_razorfen_downs_InstanceMapScript : public InstanceScript
    {
        instance_razorfen_downs_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
        }

        ObjectGuid uiGongGUID;

        uint32 m_auiEncounter[MAX_ENCOUNTER];

        uint16 uiGongWaves;

        std::string str_data;

        ObjectGuid amnennarGuid;
        ObjectGuid phylacteryGuid;
        ObjectGuid koristraszaFlightGuid;
        ObjectGuid koristraszaReceiverGuid;
        bool amnennarDefeated = false;
        bool restoringAmnennar = false;
        uint32 koristraszaFlightTimer = 0;

        void Initialize()
        {
            uiGongGUID.Clear();

            uiGongWaves = 0;

            memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));
        }

        void WriteSaveDataMore(std::ostringstream& data) override
        {
            data << uiGongWaves << ' ' << amnennarDefeated;
        }

        void ReadSaveDataMore(std::istringstream& data) override
        {
            data >> uiGongWaves;
            uint32 defeated = 0;
            if (data >> defeated)
                amnennarDefeated = defeated == 1;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            if (instance->GetDifficultyID() != DIFFICULTY_NORMAL)
                return;
            if (creature->GetEntry() == Phylactery && creature->GetDBTableGUIDLow() == PhylacterySpawn)
                phylacteryGuid = creature->GetGUID();
            if (creature->GetEntry() != Amnennar || amnennarDefeated)
                return;

            TempSummon* summon = creature->ToTempSummon();
            Unit* summoner = summon ? summon->GetSummoner() : nullptr;
            Creature* blackthorn = summoner ? summoner->ToCreature() : nullptr;
            if (blackthorn && blackthorn->GetEntry() == Blackthorn && blackthorn->GetDBTableGUIDLow() == BlackthornSpawn && !blackthorn->IsAlive())
                amnennarGuid = creature->GetGUID();
            else if (restoringAmnennar && summoner && summoner->GetGUID() == phylacteryGuid &&
                creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonAmnennar)
                amnennarGuid = creature->GetGUID();
        }

        uint32 GetCreatureEntry(uint32 guid, CreatureData const* data) override
        {
            if (data && data->guid == BlackthornSpawn && data->id == Blackthorn &&
                instance->GetDifficultyID() == DIFFICULTY_NORMAL && HasEncounter(BlackthornEncounter))
                return 0;
            return InstanceScript::GetCreatureEntry(guid, data);
        }

        bool HasEncounter(uint32 id) const
        {
            auto encounter = sDungeonEncounterStore.LookupEntry(id);
            return encounter && (GetCompletedEncounterMask() & (1u << encounter->Bit));
        }

        void CreatureDies(Creature* creature, Unit* killer) override
        {
            if (instance->GetDifficultyID() != DIFFICULTY_NORMAL || amnennarDefeated || creature->GetGUID() != amnennarGuid ||
                !killer || (!killer->IsPlayer() && !killer->IsControlledByPlayer()) || !HasEncounter(AmnennarEncounter))
                return;

            amnennarDefeated = true;
            SaveToDB();
            if (TempSummon* dragon = instance->SummonCreature(KoristraszaDragon, KoristraszaApproach))
            {
                koristraszaFlightGuid = dragon->GetGUID();
                koristraszaFlightTimer = KoristraszaFlightTimeout;
                dragon->setActive(true);
                dragon->SetReactState(REACT_PASSIVE);
                dragon->SetCanFly(true);
                dragon->SetDisableGravity(true);
                dragon->GetMotionMaster()->MoveLand(DATA_KORISTRASZA_LANDED, KoristraszaLanding);
            }
            else
                PublishKoristrasza(true);
        }

        void OnPlayerEnter(Player* /*player*/) override
        {
            if (instance->GetDifficultyID() != DIFFICULTY_NORMAL)
                return;
            if (amnennarDefeated)
            {
                if (!koristraszaFlightTimer)
                    PublishKoristrasza(false);
                return;
            }
            if (!HasEncounter(BlackthornEncounter) || instance->GetCreature(amnennarGuid))
                return;

            auto placement = sObjectMgr->GetCreatureData(PhylacterySpawn);
            if (!placement || placement->id != Phylactery || placement->mapid != instance->GetId())
                return;
            instance->LoadGrid(placement->posX, placement->posY);
            if (Creature* vessel = instance->GetCreature(phylacteryGuid); vessel && vessel->IsAlive())
            {
                restoringAmnennar = true;
                vessel->CastSpell(vessel, SummonAmnennar, true);
                restoringAmnennar = false;
            }
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            if (type != DATA_KORISTRASZA_LANDED || guid != koristraszaFlightGuid || !koristraszaFlightTimer)
                return;
            Creature* dragon = instance->GetCreature(guid);
            if (dragon && dragon->GetExactDist(&KoristraszaLanding) < 2.0f)
                FinishKoristraszaFlight();
        }

        void Update(uint32 diff) override
        {
            InstanceScript::Update(diff);
            if (!koristraszaFlightTimer)
                return;
            if (koristraszaFlightTimer <= diff)
                FinishKoristraszaFlight();
            else
                koristraszaFlightTimer -= diff;
        }

        void FinishKoristraszaFlight()
        {
            koristraszaFlightTimer = 0;
            if (Creature* dragon = instance->GetCreature(koristraszaFlightGuid))
                dragon->DespawnOrUnsummon();
            koristraszaFlightGuid.Clear();
            PublishKoristrasza(true);
        }

        void PublishKoristrasza(bool announce)
        {
            if (instance->GetCreature(koristraszaReceiverGuid))
                return;
            if (TempSummon* receiver = instance->SummonCreature(Koristrasza, KoristraszaLanding))
            {
                koristraszaReceiverGuid = receiver->GetGUID();
                receiver->setActive(true);
                if (announce)
                    sCreatureTextMgr->SendChat(receiver, 0);
            }
        }

        void OnGameObjectCreate(GameObject* go)
        {
            switch (go->GetEntry())
            {
                case GO_GONG:
                    uiGongGUID = go->GetGUID();
                    if (m_auiEncounter[0] == DONE)
                        go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
                    break;
                default:
                    break;
            }
        }

        void SetData(uint32 uiType, uint32 uiData)
        {
            if (uiType == DATA_GONG_WAVES)
            {
                uiGongWaves = uiData;

                switch (uiGongWaves)
                {
                    case 9:
                    case 14:
                        if (GameObject* go = instance->GetGameObject(uiGongGUID))
                            go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
                        break;
                    case 1:
                    case 10:
                    case 16:
                    {
                        GameObject* go = instance->GetGameObject(uiGongGUID);

                        if (!go)
                            return;

                        go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);

                        uint32 uiCreature = 0;
                        uint8 uiSummonTimes = 0;

                        switch (uiGongWaves)
                        {
                            case 1:
                                uiCreature = CREATURE_TOMB_FIEND;
                                uiSummonTimes = 7;
                                break;
                            case 10:
                                uiCreature = CREATURE_TOMB_REAVER;
                                uiSummonTimes = 3;
                                break;
                            case 16:
                                uiCreature = CREATURE_TUTEN_KASH;
                                break;
                            default:
                                break;
                        }

                        if (Creature* creature = go->SummonCreature(uiCreature, 2502.635f, 844.140f, 46.896f, 0.633f))
                        {
                            if (uiGongWaves == 10 || uiGongWaves == 1)
                            {
                                for (uint8 i = 0; i < uiSummonTimes; ++i)
                                {
                                    if (Creature* summon = go->SummonCreature(uiCreature, 2502.635f + float(irand(-5, 5)), 844.140f + float(irand(-5, 5)), 46.896f, 0.633f))
                                        summon->GetMotionMaster()->MovePoint(0, 2533.479f + float(irand(-5, 5)), 870.020f + float(irand(-5, 5)), 47.678f);
                                }
                            }
                            creature->GetMotionMaster()->MovePoint(0, 2533.479f + float(irand(-5, 5)), 870.020f + float(irand(-5, 5)), 47.678f);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            if (uiType == BOSS_TUTEN_KASH)
            {
                m_auiEncounter[0] = uiData;

                if (uiData == DONE)
                    SaveToDB();
            }
        }

        uint32 GetData(uint32 uiType) const
        {
            switch (uiType)
            {
                case DATA_GONG_WAVES:
                    return uiGongWaves;
            }

            return 0;
        }

        ObjectGuid GetGuidData(uint32 uiType) const
        {
            switch (uiType)
            {
                case DATA_GONG: return uiGongGUID;
            }

            return ObjectGuid::Empty;
        }
    };

};

void AddSC_instance_razorfen_downs()
{
    new instance_razorfen_downs();
    RegisterCreatureAI(npc_razorfen_koristrasza_landing);
}
