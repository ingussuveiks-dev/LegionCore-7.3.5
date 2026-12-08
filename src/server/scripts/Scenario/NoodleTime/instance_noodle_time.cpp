/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "ScriptMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptedCreature.h"
#include "noodle_time.h"

#include <array>
#include <map>
#include <set>
#include <vector>

namespace
{
enum NoodleEvents
{
    EVENT_START_ROUND = 1,
    EVENT_SPAWN_CUSTOMER,
    EVENT_END_ROUND,
    EVENT_RESTART_ROUND
};

enum CustomerKind
{
    CUSTOMER_MERCHANT,
    CUSTOMER_SCHOLAR,
    CUSTOMER_FARMHAND
};

uint32 constexpr BonusScore = 30000;

Position const NoodleStandPosition = { -269.45f, 604.40f, 167.55f, 6.20f };
Position const CustomerSpawnPosition = { -288.00f, 625.00f, 167.55f, 5.40f };
Position const CustomerQueuePosition = { -271.20f, 611.50f, 167.55f, 4.80f };
Position const FoodPositions[] =
{
    { -268.20f, 606.20f, 168.15f, 4.70f },
    { -267.20f, 606.20f, 168.15f, 4.70f },
    { -266.20f, 606.20f, 168.15f, 4.70f },
    { -265.20f, 606.20f, 168.15f, 4.70f }
};
Position const SeatPositions[] =
{
    { -258.413f, 597.519f, 167.548f, 1.33318f },
    { -263.689f, 601.899f, 167.548f, 1.33318f },
    { -252.592f, 598.724f, 167.548f, 1.33318f },
    { -257.276f, 602.899f, 167.548f, 1.33318f }
};

uint32 const NormalCustomers[] =
{
    NPC_MERCHANT_MALE, NPC_MERCHANT_FEMALE,
    NPC_SCHOLAR_MALE, NPC_SCHOLAR_FEMALE,
    NPC_FARMHAND_MALE, NPC_FARMHAND_FEMALE
};

uint32 const ImpatientCustomers[] =
{
    NPC_IMPATIENT_MERCHANT_MALE, NPC_IMPATIENT_MERCHANT_FEMALE,
    NPC_IMPATIENT_SCHOLAR_MALE, NPC_IMPATIENT_SCHOLAR_FEMALE,
    NPC_IMPATIENT_FARMHAND_MALE, NPC_IMPATIENT_FARMHAND_FEMALE
};

uint32 const HungryCustomers[] =
{
    NPC_HUNGRY_MERCHANT_MALE, NPC_HUNGRY_MERCHANT_FEMALE,
    NPC_HUNGRY_SCHOLAR_MALE, NPC_HUNGRY_SCHOLAR_FEMALE,
    NPC_HUNGRY_FARMHAND_MALE, NPC_HUNGRY_FARMHAND_FEMALE
};

CustomerKind GetCustomerKind(uint32 entry)
{
    switch (entry)
    {
        case NPC_SCHOLAR_MALE:
        case NPC_SCHOLAR_FEMALE:
        case NPC_IMPATIENT_SCHOLAR_MALE:
        case NPC_IMPATIENT_SCHOLAR_FEMALE:
        case NPC_HUNGRY_SCHOLAR_MALE:
        case NPC_HUNGRY_SCHOLAR_FEMALE:
            return CUSTOMER_SCHOLAR;
        case NPC_FARMHAND_MALE:
        case NPC_FARMHAND_FEMALE:
        case NPC_IMPATIENT_FARMHAND_MALE:
        case NPC_IMPATIENT_FARMHAND_FEMALE:
        case NPC_HUNGRY_FARMHAND_MALE:
        case NPC_HUNGRY_FARMHAND_FEMALE:
            return CUSTOMER_FARMHAND;
        default:
            return CUSTOMER_MERCHANT;
    }
}

uint32 GetPreferredFood(uint32 entry)
{
    switch (GetCustomerKind(entry))
    {
        case CUSTOMER_SCHOLAR:
            return NPC_NOODLE_SOUP;
        case CUSTOMER_FARMHAND:
            return NPC_PANDAREN_TREASURES_NOODLE_SOUP;
        default:
            return NPC_DRAGONS_NEST_NOODLE_SOUP;
    }
}

bool IsImpatient(uint32 entry)
{
    return entry >= NPC_IMPATIENT_MERCHANT_MALE && entry <= NPC_IMPATIENT_FARMHAND_FEMALE;
}

bool IsHungry(uint32 entry)
{
    return entry == NPC_HUNGRY_MERCHANT_MALE || entry == NPC_HUNGRY_MERCHANT_FEMALE ||
        (entry >= NPC_HUNGRY_SCHOLAR_MALE && entry <= NPC_HUNGRY_FARMHAND_FEMALE);
}
}

class instance_noodle_time : public InstanceMapScript
{
public:
    instance_noodle_time() : InstanceMapScript("instance_noodle_time", MAP_NOODLE_TIME) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_noodle_time_InstanceMapScript(map);
    }

    struct instance_noodle_time_InstanceMapScript : public InstanceScript
    {
        struct CustomerState
        {
            uint8 SeatIndex = 0xFF;
            uint8 Servings = 0;
            uint32 TimeLeft = 40000;
            bool Seated = false;
            bool Hungry = false;
            bool Impatient = false;
        };

        instance_noodle_time_InstanceMapScript(InstanceMap* map) : InstanceScript(map) { }

        EventMap Events;
        std::array<ObjectGuid, 4> Seats;
        std::array<ObjectGuid, 4> SeatOccupants;
        std::map<ObjectGuid, CustomerState> Customers;
        std::set<ObjectGuid> FoodBowls;
        ObjectGuid SungshinGuid;
        ObjectGuid NoodleStandGuid;
        ObjectGuid SelectedCustomer;
        ObjectGuid OwnerGuid;
        uint32 SelectedFood = 0;
        uint32 ScenarioId = 0;
        uint32 Score = 0;
        uint32 ServedCustomers = 0;
        uint8 EscapedCustomers = 0;
        bool RoundActive = false;
        bool RoundComplete = false;

        void Initialize() override
        {
            Events.Reset();
            Seats.fill(ObjectGuid::Empty);
            SeatOccupants.fill(ObjectGuid::Empty);
            Customers.clear();
            FoodBowls.clear();
            SungshinGuid.Clear();
            NoodleStandGuid.Clear();
            SelectedCustomer.Clear();
            OwnerGuid.Clear();
            SelectedFood = 0;
            ScenarioId = 0;
            Score = 0;
            ServedCustomers = 0;
            EscapedCustomers = 0;
            RoundActive = false;
            RoundComplete = false;
        }

        void OnPlayerEnter(Player* player) override
        {
            auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!progress || RoundComplete || (!OwnerGuid.IsEmpty() && player->GetGUID() != OwnerGuid))
                return;

            auto const active = [&](uint32 quest)
            {
                return player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player->FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
            };
            uint32 const scenario = progress->GetScenarioId();
            if ((scenario == SCENARIO_SECRET_INGREDIENT && !active(HalfhillNoodles::TutorialQuest)) ||
                (scenario == SCENARIO_NOODLE_TIME && !active(HalfhillNoodles::ShiftQuest) && !active(HalfhillNoodles::BonusQuest)) ||
                (scenario != SCENARIO_SECRET_INGREDIENT && scenario != SCENARIO_NOODLE_TIME))
                return;

            bool const firstArrival = OwnerGuid.IsEmpty();
            OwnerGuid = player->GetGUID();
            ScenarioId = scenario;
            if (firstArrival)
                player->KilledMonsterCredit(scenario == SCENARIO_SECRET_INGREDIENT ? HalfhillNoodles::TutorialQueued : HalfhillNoodles::ShiftQueued);

            if (!NoodleStandGuid || !instance->GetCreature(NoodleStandGuid))
                if (Creature* stand = instance->SummonCreature(NPC_NOODLE_STAND, NoodleStandPosition))
                    NoodleStandGuid = stand->GetGUID();
            if (Creature* stand = instance->GetCreature(NoodleStandGuid); stand && player->GetVehicleCreatureBase() != stand)
                player->EnterVehicle(stand, 0, true);

            SpawnSeats();
            if (!RoundActive && (ScenarioId == SCENARIO_NOODLE_TIME || progress->GetCurrentStep() > 0))
                Events.RescheduleEvent(EVENT_START_ROUND, 1500);
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            return type == DATA_NOODLE_OWNER ? OwnerGuid : InstanceScript::GetGuidData(type);
        }

        void OnPlayerLeave(Player* player) override
        {
            if (player->GetGUID() != OwnerGuid)
                return;
            if (auto* stand = player->GetVehicleCreatureBase(); stand && stand->GetGUID() == NoodleStandGuid)
                player->ExitVehicle();
            if (RoundComplete)
                return;
            RoundActive = false;
            Events.Reset();
            ClearCustomers(true);
            ClearFood();
            ResetBonusTimer();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            switch (creature->GetEntry())
            {
                case NPC_SUNGSHIN_IRONPAW:
                    SungshinGuid = creature->GetGUID();
                    creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    break;
                case NPC_NOODLE_STAND:
                    NoodleStandGuid = creature->GetGUID();
                    creature->SetReactState(REACT_PASSIVE);
                    break;
                case NPC_SEAT:
                case NPC_NOODLE_SOUP:
                case NPC_DRAGONS_NEST_NOODLE_SOUP:
                case NPC_PANDAREN_TREASURES_NOODLE_SOUP:
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    break;
                default:
                    if (IsNoodleCustomer(creature->GetEntry()))
                    {
                        creature->SetReactState(REACT_PASSIVE);
                        creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    }
                    break;
            }
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            switch (type)
            {
                case DATA_START_TUTORIAL:
                    if (ScenarioId == SCENARIO_SECRET_INGREDIENT && !RoundActive && !RoundComplete)
                    {
                        auto* owner = ObjectAccessor::FindPlayer(OwnerGuid);
                        auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId());
                        if (owner && owner->GetMap() == instance && progress)
                        {
                            progress->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, NPC_TUTORIAL_CREDIT, 1, 0, nullptr, owner);
                            StartRound();
                        }
                    }
                    break;
                case DATA_COOK_NOODLE_SOUP:
                    SpawnFood(NPC_NOODLE_SOUP);
                    break;
                case DATA_COOK_DRAGONS_NEST_SOUP:
                    SpawnFood(NPC_DRAGONS_NEST_NOODLE_SOUP);
                    break;
                case DATA_COOK_PANDAREN_TREASURES_SOUP:
                    SpawnFood(NPC_PANDAREN_TREASURES_NOODLE_SOUP);
                    break;
                case DATA_DESELECT_CUSTOMER:
                    SelectedCustomer.Clear();
                    break;
                case DATA_CLEAR_FOOD:
                    ClearFood();
                    break;
                default:
                    break;
            }
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            switch (type)
            {
                case DATA_SELECT_CUSTOMER:
                    if (Customers.count(guid) && !Customers[guid].Seated)
                    {
                        SelectedCustomer = guid;
                        if (Creature* customer = instance->GetCreature(guid))
                            customer->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
                    }
                    break;
                case DATA_SELECT_SEAT:
                    SeatCustomer(guid);
                    break;
                case DATA_SELECT_FOOD:
                    SelectFood(guid);
                    break;
                case DATA_SERVE_CUSTOMER:
                    ServeCustomer(guid);
                    break;
                default:
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            auto* owner = ObjectAccessor::FindPlayer(OwnerGuid);
            if (!owner || owner->GetMap() != instance)
                return;
            Events.Update(diff);
            while (uint32 eventId = Events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_START_ROUND:
                        StartRound();
                        break;
                    case EVENT_SPAWN_CUSTOMER:
                        SpawnCustomer();
                        if (RoundActive)
                            Events.ScheduleEvent(EVENT_SPAWN_CUSTOMER, 7000);
                        break;
                    case EVENT_END_ROUND:
                        if (RoundActive && ScenarioId == SCENARIO_NOODLE_TIME)
                            CompleteRound();
                        else if (RoundActive)
                        {
                            RoundActive = false;
                            Events.CancelEvent(EVENT_SPAWN_CUSTOMER);
                            ClearCustomers(true);
                            ClearFood();
                            Events.ScheduleEvent(EVENT_RESTART_ROUND, 3000);
                        }
                        break;
                    case EVENT_RESTART_ROUND:
                        StartRound();
                        break;
                    default:
                        break;
                }
            }

            if (!RoundActive)
                return;

            std::vector<ObjectGuid> expired;
            for (auto& itr : Customers)
            {
                CustomerState& state = itr.second;
                if (state.TimeLeft <= diff)
                    expired.push_back(itr.first);
                else
                    state.TimeLeft -= diff;
            }

            for (ObjectGuid const& guid : expired)
                CustomerEscaped(guid);
        }

    private:
        bool IsNoodleCustomer(uint32 entry) const
        {
            return (entry >= NPC_MERCHANT_MALE && entry <= NPC_HUNGRY_MERCHANT_FEMALE) ||
                (entry >= NPC_HUNGRY_SCHOLAR_MALE && entry <= NPC_HUNGRY_FARMHAND_FEMALE);
        }

        void SpawnSeats()
        {
            for (uint8 i = 0; i < Seats.size(); ++i)
            {
                if (Seats[i] && instance->GetCreature(Seats[i]))
                    continue;

                if (Creature* seat = instance->SummonCreature(NPC_SEAT, SeatPositions[i]))
                    Seats[i] = seat->GetGUID();
            }
        }

        void StartRound()
        {
            if (RoundActive || RoundComplete)
                return;
            auto* owner = ObjectAccessor::FindPlayer(OwnerGuid);
            auto* stand = owner && owner->GetMap() == instance ? owner->GetVehicleCreatureBase() : nullptr;
            if (!stand || stand->GetGUID() != NoodleStandGuid)
                return;

            ClearCustomers(true);
            ClearFood();
            Score = 0;
            ServedCustomers = 0;
            EscapedCustomers = 0;
            SelectedFood = 0;
            SelectedCustomer.Clear();
            RoundActive = true;

            if (Creature* sungshin = instance->GetCreature(SungshinGuid))
                sungshin->AI()->Talk(0);

            // Taking control of the existing trolley supplies the setup for this solo round.
            // The immutable bonus criterion uses the original Set Up Game timed event.
            if (ScenarioId == SCENARIO_NOODLE_TIME)
                if (auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                    progress->GetAchievementMgr().StartTimedAchievement(CRITERIA_TIMED_TYPE_SPELL_TARGET2, SPELL_SETUP_NOODLE_GAME);
            Events.ScheduleEvent(EVENT_SPAWN_CUSTOMER, 1000);
            Events.ScheduleEvent(EVENT_END_ROUND, 300000);
        }

        void ResetBonusTimer()
        {
            if (ScenarioId == SCENARIO_NOODLE_TIME)
                if (auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                    progress->GetAchievementMgr().RemoveTimedAchievement(CRITERIA_TIMED_TYPE_SPELL_TARGET2, SPELL_SETUP_NOODLE_GAME);
        }

        void SpawnCustomer()
        {
            uint32 entry = 0;
            uint32 roll = urand(0, 99);
            if (roll < 20)
                entry = ImpatientCustomers[urand(0, sizeof(ImpatientCustomers) / sizeof(uint32) - 1)];
            else if (roll < 40)
                entry = HungryCustomers[urand(0, sizeof(HungryCustomers) / sizeof(uint32) - 1)];
            else
                entry = NormalCustomers[urand(0, sizeof(NormalCustomers) / sizeof(uint32) - 1)];

            if (Creature* customer = instance->SummonCreature(entry, CustomerSpawnPosition))
            {
                CustomerState state;
                state.Hungry = IsHungry(entry);
                state.Impatient = IsImpatient(entry);
                state.TimeLeft = state.Impatient ? 20000 : 40000;
                Customers[customer->GetGUID()] = state;
                customer->GetMotionMaster()->MovePoint(1, CustomerQueuePosition);
            }
        }

        void SpawnFood(uint32 entry)
        {
            if (!RoundActive || FoodBowls.size() >= 4)
                return;

            Position const& position = FoodPositions[FoodBowls.size()];
            if (Creature* food = instance->SummonCreature(entry, position))
                FoodBowls.insert(food->GetGUID());
        }

        void SelectFood(ObjectGuid guid)
        {
            if (!FoodBowls.erase(guid))
                return;

            if (Creature* food = instance->GetCreature(guid))
            {
                SelectedFood = food->GetEntry();
                food->DespawnOrUnsummon();
            }
        }

        void SeatCustomer(ObjectGuid seatGuid)
        {
            if (!RoundActive || !SelectedCustomer)
                return;

            uint8 seatIndex = 0xFF;
            for (uint8 i = 0; i < Seats.size(); ++i)
                if (Seats[i] == seatGuid)
                {
                    seatIndex = i;
                    break;
                }

            if (seatIndex == 0xFF || SeatOccupants[seatIndex])
                return;

            auto itr = Customers.find(SelectedCustomer);
            Creature* customer = instance->GetCreature(SelectedCustomer);
            if (itr == Customers.end() || !customer || itr->second.Seated)
            {
                SelectedCustomer.Clear();
                return;
            }

            CustomerState& state = itr->second;
            state.Seated = true;
            state.SeatIndex = seatIndex;
            state.TimeLeft = state.Impatient ? 15000 : 30000;
            SeatOccupants[seatIndex] = SelectedCustomer;
            customer->GetMotionMaster()->MovePoint(2, SeatPositions[seatIndex]);
            SelectedCustomer.Clear();
        }

        void ServeCustomer(ObjectGuid guid)
        {
            if (!RoundActive || !SelectedFood)
                return;

            auto itr = Customers.find(guid);
            Creature* customer = instance->GetCreature(guid);
            if (itr == Customers.end() || !customer || !itr->second.Seated)
                return;

            CustomerState& state = itr->second;
            bool preferred = SelectedFood == GetPreferredFood(customer->GetEntry());
            SelectedFood = 0;
            ++state.Servings;

            if (state.Hungry && state.Servings == 1)
            {
                AddScore(preferred ? 600 : 300);
                state.TimeLeft = state.Impatient ? 15000 : 30000;
                return;
            }

            AddScore(preferred ? (state.Hungry ? 1000 : 975) : 500);
            ++ServedCustomers;
            FinishCustomer(guid);

            if (ScenarioId == SCENARIO_SECRET_INGREDIENT && ServedCustomers >= 5)
                CompleteRound();
            else if (ScenarioId == SCENARIO_NOODLE_TIME && Score >= BonusScore)
                CompleteRound();
        }

        void AddScore(uint32 amount)
        {
            Score += amount;
        }

        void FinishCustomer(ObjectGuid guid)
        {
            auto itr = Customers.find(guid);
            if (itr == Customers.end())
                return;

            if (itr->second.SeatIndex < SeatOccupants.size())
                SeatOccupants[itr->second.SeatIndex].Clear();

            if (Creature* customer = instance->GetCreature(guid))
            {
                customer->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
                customer->DespawnOrUnsummon(1500);
            }

            Customers.erase(itr);
        }

        void CustomerEscaped(ObjectGuid guid)
        {
            auto itr = Customers.find(guid);
            if (itr == Customers.end())
                return;

            if (itr->second.SeatIndex < SeatOccupants.size())
                SeatOccupants[itr->second.SeatIndex].Clear();

            if (Creature* customer = instance->GetCreature(guid))
                customer->DespawnOrUnsummon();
            Customers.erase(itr);

            if (++EscapedCustomers < 5)
                return;

            RoundActive = false;
            Events.CancelEvent(EVENT_SPAWN_CUSTOMER);
            Events.CancelEvent(EVENT_END_ROUND);
            ClearCustomers(true);
            ClearFood();
            ResetBonusTimer();
            if (Creature* sungshin = instance->GetCreature(SungshinGuid))
                sungshin->AI()->Talk(2);
            Events.ScheduleEvent(EVENT_RESTART_ROUND, 3000);
        }

        void ClearCustomers(bool includeSeated)
        {
            std::vector<ObjectGuid> removed;
            for (auto const& itr : Customers)
                if (includeSeated || !itr.second.Seated)
                    removed.push_back(itr.first);

            for (ObjectGuid const& guid : removed)
            {
                if (Creature* customer = instance->GetCreature(guid))
                    customer->DespawnOrUnsummon();
                Customers.erase(guid);
            }
            SeatOccupants.fill(ObjectGuid::Empty);
            SelectedCustomer.Clear();
        }

        void ClearFood()
        {
            for (ObjectGuid const& guid : FoodBowls)
                if (Creature* food = instance->GetCreature(guid))
                    food->DespawnOrUnsummon();
            FoodBowls.clear();
            SelectedFood = 0;
        }

        void CompleteRound()
        {
            if (!RoundActive || RoundComplete)
                return;

            RoundActive = false;
            RoundComplete = true;
            Events.CancelEvent(EVENT_SPAWN_CUSTOMER);
            Events.CancelEvent(EVENT_END_ROUND);
            ClearCustomers(true);
            ClearFood();

            if (Creature* sungshin = instance->GetCreature(SungshinGuid))
                sungshin->AI()->Talk(1);

            auto* owner = ObjectAccessor::FindPlayer(OwnerGuid);
            auto* progress = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!owner || owner->GetMap() != instance || !progress)
                return;

            progress->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_NOODLE_TIME_COMPLETE, 1, 0, nullptr, owner);
            if (ScenarioId == SCENARIO_NOODLE_TIME)
                progress->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, NPC_TOTAL_SCORE, Score, 0, nullptr, owner);

            if (progress->GetCurrentStep() >= progress->GetStepCount(false))
                owner->KilledMonsterCredit(ScenarioId == SCENARIO_SECRET_INGREDIENT ? HalfhillNoodles::TutorialComplete : HalfhillNoodles::ShiftComplete);
            if (ScenarioId == SCENARIO_NOODLE_TIME && progress->IsCompleted(true))
                owner->KilledMonsterCredit(HalfhillNoodles::BonusComplete);
            if (auto* stand = owner->GetVehicleCreatureBase(); stand && stand->GetGUID() == NoodleStandGuid)
                owner->ExitVehicle();
        }
    };
};

void AddSC_instance_noodle_time()
{
    new instance_noodle_time();
}
