////////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2015 Millenium-studio SARL
///  All Rights Reserved.
///
////////////////////////////////////////////////////////////////////////////////

#include "ScriptMgr.h"
#include "InstanceScript.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "auchindoun.hpp"

class instance_auchindoun : public InstanceMapScript
{
public:

    instance_auchindoun() : InstanceMapScript("instance_auchindoun", 1182) { }

    struct instance_auchindoun_InstanceMapScript : InstanceScript
    {
        instance_auchindoun_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            m_KaatharDied = false;
            m_TuulaniSummoned = true;
        }

        InstanceScript* m_Instance = this;
        uint32 m_auiEncounter[4];
        ObjectGuid m_NyamiGuid;
        ObjectGuid m_Tuulani02Guid;
        ObjectGuid m_UniqueGuardGuid;
        ObjectGuid m_TuulaniGuid;
        ObjectGuid m_WardenGuid;
        ObjectGuid m_GromtashGuid;
        ObjectGuid m_DuragGuid;
        ObjectGuid m_GulkoshGuid;
        ObjectGuid m_ElumGuid;
        ObjectGuid m_IruunGuid;
        ObjectGuid m_JoraGuid;
        ObjectGuid m_AssainatingGuardGuid;
        ObjectGuid m_AssainatedGuardGuid;
        ObjectGuid m_KaatharGuid;
        ObjectGuid m_NyamibossGuid;
        ObjectGuid m_AzzakelGuid;
        ObjectGuid m_TeronogorGuid;
        ObjectGuid m_HolyBarrierKathaarObjectGuid;
        ObjectGuid m_CrystalKaatharGuid;
        ObjectGuid m_WindowGuid;
        ObjectGuid m_FelBarrierAzzakelObjectGuid;
        ObjectGuid m_FelPortalGuid;
        std::array<ObjectGuid, AuchindounSoulTransportEntries.size()> m_SoulTransporters;
        uint32 m_SoulTransportKills = 0;
        struct SoulTransportFlight
        {
            Position Departure;
            Position Landing;
            uint32 SplineId;
            uint32 Remaining;
            bool AddedImmunity;
            bool AddedTurnLock;
        };
        std::unordered_map<ObjectGuid, SoulTransportFlight> m_SoulTransportFlights;
        ObjectGuid m_AuchindounCrystal;
        ObjectGuid m_TriggerBubbleMiddleNyamiGuid;
        ObjectGuid m_TriggerAzzakelFelPortalGuid;
        static constexpr uint32 HiddenTeronogorPlatformPhase = 2;
        GuidUnorderedSet m_TeronogorPlatformActors;
        bool m_KaatharDied;
        bool m_TuulaniSummoned;

        void Initialize() override
        {
            m_KaatharDied = false;

            //instance->SetObjectVisibility(150.0f);

            SetBossNumber(DataMaxBosses);
        }

        bool SetBossState(uint32 id, EncounterState state) override
        {
            bool const changed = InstanceScript::SetBossState(id, state);
            if (changed && id == DataBossAzzakael)
            {
                for (ObjectGuid const& guid : m_TeronogorPlatformActors)
                    if (Creature* actor = instance->GetCreature(guid))
                        UpdateTeronogorPlatformPhase(*actor);
                RefreshSoulTransporters();
            }
            return changed;
        }

        uint32 GetData(uint32 type) const override
        {
            return type == DataSoulTransportKills ? m_SoulTransportKills : InstanceScript::GetData(type);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            auto* player = ObjectAccessor::FindPlayer(guid);
            if (!player || player->FindMap() != instance)
                return;

            if (type == DataSoulTransportCancel)
                CancelSoulTransport(*player, true);
            else if (type >= DataSoulTransportStart && type <= DataSoulTransport3)
                BeginSoulTransport(*player, type - DataSoulTransportStart);
        }

        void BeginSoulTransport(Player& player, uint32 index)
        {
            if (m_SoulTransportFlights.count(player.GetGUID()) || !player.movespline->Finalized() ||
                player.HasUnitState(UNIT_STATE_NOT_MOVE | UNIT_STATE_CONTROLLED) || player.IsMovementPreventedByCasting() ||
                player.HasAura(AuchindounSoulTransportAura))
                return;

            static std::array<std::vector<Position>, 4> const paths{{
                {g_PositionFirstPlatformFirstMove, g_PositionFirstPlatormSecondMove, g_PositionFirstPlatformThirdMove},
                {g_PositionSecondPlatformFirstMove, g_PositionSecondPlatformSecondMove, g_PositionSecondPlatformThirdMove},
                {g_PositionThirdPlatformFirstMove, g_PositionThirdPlatformsSecondMove, g_PositionThirdPlatformThirdMove},
                {g_PositionFourthMovement}
            }};

            auto const& path = paths[index];
            Movement::PointsArray points{{player.GetPositionX(), player.GetPositionY(), player.GetPositionZ()}};
            for (Position const& point : path)
                points.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());

            Movement::MoveSplineInit spline(player);
            spline.MovebyPath(points);
            spline.SetFly();
            spline.SetUncompressed();
            spline.SetVelocity(60.f);
            int32 const duration = spline.Launch();
            if (duration <= 0)
                return;

            m_SoulTransportFlights.emplace(player.GetGUID(), SoulTransportFlight{player.GetPosition(), path.back(),
                player.movespline->GetId(), uint32(duration) + 2000, !player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC),
                !player.HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_DISABLE_TURN)});
            player.AddAura(AuchindounSoulTransportAura, &player);
            player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL | UNIT_FLAG_IMMUNE_TO_NPC);
            player.SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_DISABLE_TURN);
            player.SetClientControl(&player, false);
        }

        void ReleaseSoulTransport(Player& player, SoulTransportFlight const& flight, bool returnToDeparture)
        {
            if (player.movespline->GetId() == flight.SplineId && !player.movespline->Finalized())
                Movement::MoveSplineInit(player).Stop();

            if (returnToDeparture && player.IsAlive() && !player.HasPendingTeleport() &&
                player.GetExactDist(&flight.Landing) > 1.f)
            {
                Position const& start = flight.Departure;
                instance->PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
            }

            player.RemoveAura(AuchindounSoulTransportAura, player.GetGUID());
            player.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
            if (flight.AddedImmunity)
                player.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
            if (flight.AddedTurnLock)
                player.RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_DISABLE_TURN);
            if (player.GetUnitBeingMoved() == &player)
                player.SetClientControl(&player, true);
        }

        void CancelSoulTransport(Player& player, bool returnToDeparture)
        {
            auto const flight = m_SoulTransportFlights.find(player.GetGUID());
            if (flight == m_SoulTransportFlights.end())
                return;

            auto const state = flight->second;
            m_SoulTransportFlights.erase(flight);
            ReleaseSoulTransport(player, state, returnToDeparture);
        }

        void OnPlayerLeave(Player* player) override
        {
            CancelSoulTransport(*player, false);
        }

        void Update(uint32 diff) override
        {
            for (auto flight = m_SoulTransportFlights.begin(); flight != m_SoulTransportFlights.end();)
            {
                auto* player = ObjectAccessor::FindPlayer(flight->first);
                if (!player || player->FindMap() != instance)
                {
                    flight = m_SoulTransportFlights.erase(flight);
                    continue;
                }

                auto const& state = flight->second;
                bool const sameSpline = player->movespline->GetId() == state.SplineId;
                if (sameSpline && !player->movespline->Finalized() && player->IsAlive() &&
                    !player->HasPendingTeleport() && diff < state.Remaining)
                {
                    flight->second.Remaining -= diff;
                    ++flight;
                    continue;
                }

                auto const finished = state;
                flight = m_SoulTransportFlights.erase(flight);
                ReleaseSoulTransport(*player, finished, sameSpline);
            }
        }

        void WriteSaveDataMore(std::ostringstream& data) override
        {
            data << m_SoulTransportKills;
        }

        void ReadSaveDataMore(std::istringstream& data) override
        {
            uint32 kills = 0;
            if (data >> kills)
                m_SoulTransportKills = kills & 7;
            RefreshSoulTransporters();
        }

        void UpdateSoulTransporter(GameObject& transporter, uint32 index)
        {
            transporter.ApplyModFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE, !IsAuchindounSoulTransportOpen(*this, index));
        }

        void RefreshSoulTransporters()
        {
            for (uint32 index = 0; index < m_SoulTransporters.size(); ++index)
                if (GameObject* transporter = instance->GetGameObject(m_SoulTransporters[index]))
                    UpdateSoulTransporter(*transporter, index);
        }

        void RecordPlatformKill(Creature const& creature)
        {
            if (GetBossState(DataBossAzzakael) != DONE || !creature.GetDBTableGUIDLow())
                return;

            uint32 bit = 0;
            if (creature.GetGUID() == m_DuragGuid)
                bit = 1u << 0;
            else if (creature.GetGUID() == m_GulkoshGuid)
                bit = 1u << 1;
            else if (creature.GetGUID() == m_GromtashGuid)
                bit = 1u << 2;

            if (bit && !(m_SoulTransportKills & bit))
            {
                m_SoulTransportKills |= bit;
                RefreshSoulTransporters();
                SaveToDB();
            }
        }

        void UpdateTeronogorPlatformPhase(Creature& actor)
        {
            uint32 const phase = GetBossState(DataBossAzzakael) == DONE ? PHASEMASK_NORMAL : HiddenTeronogorPlatformPhase;
            if (actor.GetPhaseMask() != phase)
                actor.SetPhaseMask(phase, true);
        }

        void OnGameObjectCreate(GameObject* gameObject) override
        {
            if (gameObject)
            {
                for (uint32 index = 0; index < AuchindounSoulTransportEntries.size(); ++index)
                    if (gameObject->GetEntry() == AuchindounSoulTransportEntries[index] && gameObject->GetDBTableGUIDLow())
                    {
                        m_SoulTransporters[index] = gameObject->GetGUID();
                        UpdateSoulTransporter(*gameObject, index);
                        return;
                    }

                switch (gameObject->GetEntry())
                {
                    case GameObjectAuchindounCrystal:
                        m_AuchindounCrystal = gameObject->GetGUID();
                        break;
                    case GameobjectHolyBarrier:
                        m_HolyBarrierKathaarObjectGuid = gameObject->GetGUID();
                        gameObject->SetLootState(GO_READY);
                        gameObject->UseDoorOrButton(10 * IN_MILLISECONDS, false);
                        break;
                    case GameobjectAuchindounWindow:
                        m_WindowGuid = gameObject->GetGUID();
                        break;
                    case GameobjectFelBarrier:
                        m_FelBarrierAzzakelObjectGuid = gameObject->GetGUID();
                        break;
                    default:
                        break;
                }
            }
        }

        void OnCreatureCreate(Creature* creature) override
        {
            if (creature)
            {
                switch (creature->GetEntry())
                {
                    case BossTeronogor:
                    case CreatureZipteq:
                    case CreatureZashoo:
                    case CreatureShaadum:
                    case CreatureGulkosh:
                    case CreatureGromtashTheDestructor:
                    case CreatureDurem:
                        if (auto const* spawn = creature->GetCreatureData(); spawn && spawn->phaseMask == HiddenTeronogorPlatformPhase)
                        {
                            m_TeronogorPlatformActors.insert(creature->GetGUID());
                            UpdateTeronogorPlatformPhase(*creature);
                        }
                        break;
                    default:
                        break;
                }

                switch (creature->GetEntry())
                {
                    case CreatureIruun:
                        m_IruunGuid = creature->GetGUID();
                        break;
                    case CreatureJoraa:
                        m_JoraGuid = creature->GetGUID();
                        break;
                    case CreatureDurem:
                        m_ElumGuid = creature->GetGUID();
                        break;
                    case CreatureAuchenaiDefenderUnique:
                        m_UniqueGuardGuid = creature->GetGUID();
                        break;
                    case CreatureAucheniDefender:
                        // Retail data uses the ordinary defender template for the
                        // intro speaker instead of the obsolete unique entry.
                        if (creature->GetDistance2d(g_PositionTuulaniMovements[2].GetPositionX(),
                                g_PositionTuulaniMovements[2].GetPositionY()) < 8.0f)
                            m_UniqueGuardGuid = creature->GetGUID();
                        break;
                    case BossKaathar:
                        m_KaatharGuid = creature->GetGUID();
                        break;
                    case BossNyami:
                        m_NyamibossGuid = creature->GetGUID();
                        creature->SummonCreature(CreatureWardenAzzakael, 1661.218f, 2917.974f, 49.063f, 1.604011f, TEMPSUMMON_MANUAL_DESPAWN);
                        break;
                    case BossAzaakel:
                        m_AzzakelGuid = creature->GetGUID();
                        break;
                    case BossTeronogor:
                        m_TeronogorGuid = creature->GetGUID();
                        break;
                    case CreatureSoulBinderTuulani:
                        if (TempSummon const* summon = creature->ToTempSummon();
                            summon && !m_TeronogorGuid.IsEmpty() && summon->GetSummonerGUID() == m_TeronogorGuid)
                            m_Tuulani02Guid = creature->GetGUID();
                        else
                            m_TuulaniGuid = creature->GetGUID();
                        break;
                    case CreatureSoulBinderNyami:
                        m_NyamiGuid = creature->GetGUID();
                        break;
                    case CreatureShieldSpot:
                        m_TriggerBubbleMiddleNyamiGuid = creature->GetGUID();
                        break;
                    case CreatureWardenAzzakael:
                        m_WardenGuid = creature->GetGUID();
                        break;
                    case CreatureDemonsSummoner:
                        m_TriggerAzzakelFelPortalGuid = creature->GetGUID();
                        break;
                    case CreatureGulkosh:
                        m_GulkoshGuid = creature->GetGUID();
                        break;
                    case CreatureGromtashTheDestructor:
                        m_GromtashGuid = creature->GetGUID();
                        break;
                    case CreatureDuragTheDominator:
                        m_DuragGuid = creature->GetGUID();
                        break;
                    case CreatureSargereiAssasinating:
                        m_AssainatingGuardGuid = creature->GetGUID();
                        break;
                    case CreatureAuchenaiAssainated:
                        m_AssainatedGuardGuid = creature->GetGUID();
                        break;
                    default:
                        break;
                }

                if (creature->isDead() && creature->GetDBTableGUIDLow() &&
                    instance->GetCreatureRespawnTime(creature->GetDBTableGUIDLow()) > GameTime::GetGameTime())
                    RecordPlatformKill(*creature);
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            m_TeronogorPlatformActors.erase(creature->GetGUID());
            InstanceScript::OnCreatureRemove(creature);
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (!m_Instance)
                return;

            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case BossKaathar:
                {
                    if (GameObject* l_Holybarrier = instance->GetGameObject(GetGuidData(DataHolyBarrier)))
                    {
                        l_Holybarrier->Delete();
                        m_KaatharDied = true;
                    }
                    break;
                }
                case BossAzaakel:
                    if (GameObject* l_Felbarrier = instance->GetGameObject(GetGuidData(DataFelBarrier)))
                        l_Felbarrier->Delete();
                    break;
                case CreatureGromtashTheDestructor:
                case CreatureGulkosh:
                case CreatureDuragTheDominator:
                    RecordPlatformKill(*creature);
                    break;
                case BossTeronogor:
                {
                    if (creature->GetMap() && creature->GetMap()->IsHeroic())
                        DoCompleteAchievement(AchievementAuchindounHeroic);
                    else
                        DoCompleteAchievement(AchievementAuchindounNormal);

                    /// Curtain flames achievement, No Tags Backs! (9552)
                    UnitList targets;
                    //Trinity::AnyUnitHavingBuffInObjectRangeCheck u_check(creature, creature, 100, 153392, true);
                    //Trinity::UnitListSearcher<Trinity::AnyUnitHavingBuffInObjectRangeCheck> searcher(creature, targets, u_check);
                    //creature->VisitNearbyObject(100, searcher);

                    if (!targets.empty())
                        DoCompleteAchievement(AchievementNoTagBacks);
                    break;
                }
                default:
                    break;
            }
        }

        ObjectGuid GetGuidData(uint32 p_Data) const override
        {
            switch (p_Data)
            {
                case DataCrystal:
                    return m_AuchindounCrystal;
                case DataTuulani02:
                    return m_Tuulani02Guid;
                case DataGuard:
                    return m_UniqueGuardGuid;
                case DataElum:
                    return m_ElumGuid;
                case DataIruun:
                    return m_IruunGuid;
                case DataJorra:
                    return m_JoraGuid;
                case DataSoulTransportStart:
                case DataSoulTransport1:
                case DataSoulTransport2:
                case DataSoulTransport3:
                    return m_SoulTransporters[p_Data - DataSoulTransportStart];
                case DataHolyBarrier:
                    return m_HolyBarrierKathaarObjectGuid;
                case DataAuchindounWindow:
                    return m_WindowGuid;
                case DataFelBarrier:
                    return m_FelBarrierAzzakelObjectGuid;
                case DataFelPortal:
                    return m_FelPortalGuid;
                case DataBossKathaar:
                    return m_KaatharGuid;
                case DataBossAzzakael:
                    return m_AzzakelGuid;
                case DataBossNyami:
                    return m_NyamibossGuid;
                case DataBossTeronogor:
                    return m_TeronogorGuid;
                case DataNyami:
                    return m_NyamiGuid;
                case DataTuulani:
                    return m_TuulaniGuid;
                case DataWarden:
                    return m_WardenGuid;
                case DataGulkosh:
                    return m_GulkoshGuid;
                case DataGromtash:
                    return m_GromtashGuid;
                case DataDurag:
                    return m_DuragGuid;
                case DataTriggerMiddleNyamiFightBubble:
                    return m_TriggerBubbleMiddleNyamiGuid;
                case DataTriggerAzzakelController:
                    return m_TriggerAzzakelFelPortalGuid;
                case DataAssinatingGuard:
                    return m_AssainatingGuardGuid;
                case DataAssinatedGuard:
                    return m_AssainatedGuardGuid;
                default:
                    break;
            }

            return ObjectGuid::Empty;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_auchindoun_InstanceMapScript(map);
    }
};

void AddSC_instance_auchindoun()
{
    new instance_auchindoun;
}

