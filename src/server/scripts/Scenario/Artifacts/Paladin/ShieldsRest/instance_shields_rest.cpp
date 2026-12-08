/*
    Paladin Specialization: Protection
*/

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "shields_rest.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include <array>
#include <cmath>
#include "../../Warrior/EarthWarder/magnar_start.h"
#include "../../Warrior/EarthWarder/hruthnir_pillik.h"
#include "../../Warrior/EarthWarder/earthwarder_crypt.h"
#include "../../Warrior/EarthWarder/magnar_combat.h"
#include "TemporarySummon.h"
#include "TruthguardWinds.h"
#include <set>



class instance_shields_rest : public InstanceMapScript
{
public:
    instance_shields_rest() : InstanceMapScript("instance_shields_rest", 1495) {}

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_shields_rest_InstanceMapScript(map);
    }

    struct instance_shields_rest_InstanceMapScript : public InstanceScript
    {
        instance_shields_rest_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        std::list<GameObject*> goDoorList;
        std::list<ObjectGuid> trashList;
        ObjectGuid eventDoorGUID;

        uint8 cryptstalkersDiedCount;
        uint8 windshaperDiedCount;
        uint8 igrimEvent;

        uint8 count_kills;
        std::array<ObjectGuid, 2> magnarGuardGUIDs;
        std::array<bool, 2> magnarGuardDeaths;
        ObjectGuid magnarCompanionGUID;
        ObjectGuid magnarDoorGUID;
        bool magnarGuardCreditSent;
        bool magnarGuardsDelivered;
        bool magnarGuardDispatching;
        uint32 magnarGuardGeneration = 0;
        ObjectGuid reylarGUID;
        bool reylarDefeated = false;
        ObjectGuid rearWindshaper;
        bool rearWindshaperDefeated = false;
        bool warriorWindHandoff = false;
        std::array<ObjectGuid, 2> warriorWindshapers;
        std::array<bool, 2> warriorWindDeaths{};
        std::array<ObjectGuid, 2> warriorWindSources;
        std::array<bool, 2> warriorWindFailures{};
        ObjectGuid warriorWindBarrier;

        void Initialize() override
        {
            goDoorList.clear();
            trashList.clear();
            eventDoorGUID.Clear();

            cryptstalkersDiedCount = 0;
            windshaperDiedCount = 0;
            igrimEvent = 0;
            count_kills = 0;
            reylarGUID.Clear();
            reylarDefeated = false;
            rearWindshaper.Clear();
            rearWindshaperDefeated = false;
            warriorWindHandoff = false;
            warriorWindshapers = {};
            warriorWindDeaths = {};
            warriorWindSources = {};
            warriorWindFailures = {};
            warriorWindBarrier.Clear();
            magnarGuardGUIDs = {};
            magnarGuardDeaths = {};
            magnarCompanionGUID.Clear();
            magnarDoorGUID.Clear();
            magnarGuardCreditSent = false;
            magnarGuardsDelivered = false;
            magnarGuardDispatching = false;
            ++magnarGuardGeneration;
            pillikGUID.Clear();
            pillikRecipient.Clear();
            pillikDied = false;
            magnarRouteCursor = 0;
            magnarRemovedBosses.clear();
            magnarRetiredCombat = {};
            MagnarCombat::Reset(instance, magnarCombat);
        }

        void OnPlayerEnter(Player* player) override
        {
            MagnarStart::Rejoin(instance->GetCreature(magnarCompanionGUID), player);
        }

        void OnCreatureDamageTaken(Creature* creature, Unit* attacker, uint32& damage) override
        {
            if (creature->GetEntry() != NPC_YRGRIM_THE_TRUTHSEEKER && creature->GetEntry() != NPC_RUNESHAPER_GRISELDA)
                return;

            Scenario const* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1082 || scenario->GetCurrentStep() != DATA_STAGE_5)
                return;

            // DealDamage has already divided by the level ratio. ModifyHealth
            // also works in attacker-relative health and converts back to base health.
            // Keep the finale's damage in the same units as its visible health.
            float const ratio = creature->GetHealthMultiplierForTarget(attacker);
            if (ratio > 0.0f && ratio < 1.0f)
                damage = uint32(std::ceil(double(damage) * ratio));
        }

        void OnCreatureCreate(Creature* creature) override
        {
            if (creature->GetPhases().count(6999))
            {
                if (creature->GetEntry() == 96433 && creature->GetDBTableGUIDLow() == 361404)
                {
                    reylarGUID = creature->GetGUID();
                    if (creature->IsAlive())
                        reylarDefeated = false;
                }
                for (unsigned slot = 0; slot < 2; ++slot)
                {
                    if (creature->GetEntry() == 94813 && creature->GetDBTableGUIDLow() == 361408 + slot * 2)
                    {
                        warriorWindshapers[slot] = creature->GetGUID();
                        if (creature->IsAlive())
                            warriorWindDeaths[slot] = false;
                        if (creature->IsAlive())
                            warriorWindHandoff = false;
                    }
                    if (creature->GetEntry() == 96740 && creature->GetDBTableGUIDLow() == 361407 + slot * 2)
                        warriorWindSources[slot] = creature->GetGUID();
                }
                if (creature->GetEntry() == 94813 && creature->GetDBTableGUIDLow() == 361411)
                {
                    rearWindshaper = creature->GetGUID();
                    if (creature->IsAlive())
                        rearWindshaperDefeated = false;
                }
            }
            MagnarCombat::Bind(instance, magnarCombat, creature, magnarGuardGeneration);
            if (creature->GetEntry() == 94714 && creature->GetDBTableGUIDLow() == 361361)
            {
                bool recordedDeath = pillikDied && !creature->IsAlive();
                pillikGUID = creature->GetGUID();
                pillikDied = recordedDeath;
                if (!recordedDeath)
                    pillikRecipient.Clear();
            }
            if (creature->GetEntry() == 96455)
                for (uint32 slot = 0; slot < magnarGuardGUIDs.size(); ++slot)
                    if (creature->GetDBTableGUIDLow() == 361412 + slot)
                    {
                        bool recordedDeath = magnarGuardDeaths[slot] && !creature->IsAlive();
                        magnarGuardGUIDs[slot] = creature->GetGUID();
                        magnarGuardDeaths[slot] = recordedDeath;
                    }
            if (creature->GetEntry() == 96468 && creature->GetDBTableGUIDLow() == 361306)
            {
                if (magnarCompanionGUID != creature->GetGUID())
                    magnarRouteCursor = 0;
                magnarCompanionGUID = creature->GetGUID();
            }
            switch (creature->GetEntry())
            {
                case NPC_INVISIBLE_MAN:
                case NPC_ORIK_TRUEHEART_PET:
                case NPC_CATO_PET:
                    trashList.push_back(creature->GetGUID());
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            if (go->GetEntry() == 243541 && go->GetDBTableGUIDLow() == 134168 && go->GetPhases().count(6999))
                warriorWindBarrier = go->GetGUID();
            if (go->GetEntry() == 243897 && go->GetDBTableGUIDLow() == 134170)
            {
                magnarDoorGUID = go->GetGUID();
                RestoreMagnarBarrier(go);
            }
            switch (go->GetEntry())
            {
                case GO_FIRST_DOOR:
                    goDoorList.push_back(go);
                    break;
                case GO_EVENT_DOOR:
                    eventDoorGUID = go->GetGUID();
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);
            // Publish before owned despawns can reenter the map. Intermediate
            // original recreations remain a chain until the one real companion
            // consumes its own old acknowledged GUID. Initialize clears it.
            if (creature->GetEntry() == 96034 && creature->GetDBTableGUIDLow() == 361400 &&
                creature->GetMap() == instance && creature->GetPhases().count(6999) &&
                magnarCombat.actor == creature->GetGUID() && magnarCombat.epoch == magnarGuardGeneration &&
                magnarGuardCreditSent && magnarGuardsDelivered)
                if (Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                    if (scenario->GetScenarioId() == 909)
                    {
                        if (!magnarCombat.earned && scenario->GetCurrentStep() == 3)
                            magnarRemovedBosses.insert(creature->GetGUID());
                        else if (magnarCombat.earned && scenario->GetCurrentStep() == 4)
                            magnarRetiredCombat = { creature->GetGUID(), magnarGuardGeneration,
                                creature->GetHealth(), creature->GetMaxHealth() };
                    }
            // Freeze both current/suspended old presentation before callbacks
            // and before native RemoveFromMap clears the actor's Map.
            MagnarCombat::RetirePresentation(creature);
            MagnarCombat::Remove(instance, magnarCombat, creature);
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (unit->GetTypeId() == TYPEID_PLAYER)
            {
                unit->RemoveAurasDueToSpell(SPELL_SUMMON_ORIK);
                unit->RemoveAurasDueToSpell(SPELL_SUMMON_CATO);

                if (getScenarionStep() == DATA_STAGE_3)
                {
                    if (GameObject* go = instance->GetGameObject(eventDoorGUID))
                    {
                        go->ResetDoorOrButton();
                        go->SetLootState(GO_NOT_READY);
                    }
                }
            }

            switch (unit->GetEntry())
            {
                case 94714:
                    RegisterPillikDeath(unit);
                    break;
                case 96433:
                    if (unit->GetGUID() == reylarGUID && !unit->IsAlive() && unit->GetMap() == instance)
                        if (Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                            if (scenario->GetScenarioId() == 909 && scenario->GetCurrentStep() <= 2)
                                reylarDefeated = true;
                    break;
                case NPC_INNA_THE_CRYPTSTALKER:
                case NPC_DRAKE_SHAE:
                {
                    cryptstalkersDiedCount++;
                    if (cryptstalkersDiedCount == 2)
                    {
                        if (!goDoorList.empty())
                            for (auto go : goDoorList)
                            {
                                if (go->GetDistance(doorPos[0]) < go->GetDistance(doorPos[1]))
                                    HandleGameObject(go->GetGUID(), true);
                            }
                        UpdateTruthguardWind();
                    }
                    break;
                }
                case NPC_SPECTRAL_WINDSHAPER:
                    windshaperDiedCount++;
                    if (windshaperDiedCount == 3)
                    {
                        if (!trashList.empty())
                            for (auto trashGuid : trashList)
                            {
                                if (trashGuid.GetEntry() == NPC_INVISIBLE_MAN)
                                    if (Creature* wind = instance->GetCreature(trashGuid))
                                    {
                                        wind->RemoveAurasDueToSpell(SPELL_SPIRIT_WINDS_AT);
                                        wind->RemoveAllAreaObjects();
                                    }
                            }
                        if (GetData(DATA_YRGRIM_EVENT) == 2)
                            SetData(DATA_YRGRIM_EVENT, 3);
                    }
                    break;
                case 94813:
                    if (Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                        if (scenario->GetScenarioId() == 909)
                        {
                            if (!unit->IsAlive() && unit->GetMap() == instance && scenario->GetCurrentStep() <= 2)
                            {
                                for (unsigned slot = 0; slot < 2; ++slot)
                                    if (unit->GetGUID() == warriorWindshapers[slot])
                                        warriorWindDeaths[slot] = true;
                                if (unit->GetGUID() == rearWindshaper)
                                    rearWindshaperDefeated = true;
                            }
                            UpdateWarriorCryptWinds();
                            break;
                        }
                    count_kills++;
                    if (count_kills == 2)
                    {
                        if (GameObject* go = unit->FindNearestGameObject(243541, 70.0f))
                            go->SetPhaseMask(4, true);
                        if (Creature* targ = unit->FindNearestCreature(96468, 100.0f, true))
                            targ->AI()->DoAction(1);
                    }
                    break;
                case 96455:
                    RegisterMagnarGuardDeath(unit);
                    break;
            }
        }

        void RegisterPillikDeath(Unit* unit)
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!unit || unit->GetEntry() != 94714 || !unit->IsInWorld() || unit->IsAlive() || unit->GetMap() != instance ||
                unit->GetGUID() != pillikGUID || !scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() > 1)
                return;
            pillikDied = true;
            if (Creature* creature = unit->ToCreature())
            {
                if (Player* player = creature->GetLootRecipient())
                    pillikRecipient = player->GetGUID();
                // The normal approach removes these authored scenery actors.
                // An early victory must retain that cleanup even if the living
                // Pillik lookup in Hruthnir's later cue can no longer find him.
                std::list<Creature*> nearby;
                GetCreatureListWithEntryInGrid(nearby, creature, 96571, 50.0f);
                std::list<ObjectGuid> cleanup;
                for (Creature* actor : nearby)
                    if (actor->IsAlive() && actor->InSamePhase(creature))
                        cleanup.push_back(actor->GetGUID());
                uint32 epoch = magnarGuardGeneration;
                for (ObjectGuid guid : cleanup)
                {
                    Creature* actor = instance->GetCreature(guid);
                    if (!actor || !actor->IsAlive())
                        continue;
                    actor->Kill(actor);
                    if (epoch != magnarGuardGeneration)
                        return;
                    if (Creature* remaining = instance->GetCreature(guid))
                        remaining->DespawnOrUnsummon(1000);
                }
            }
            // A genuine death is evidence, not credit or a fabricated arrival.
            // Hruthnir consumes it only after his real five-second approach cue.
        }

        void RegisterMagnarGuardDeath(Unit* unit)
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!unit || !unit->IsInWorld() || unit->IsAlive() || unit->GetMap() != instance ||
                !scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() > 2)
                return;
            for (uint32 slot = 0; slot < magnarGuardGUIDs.size(); ++slot)
                if (unit->GetGUID() == magnarGuardGUIDs[slot])
                    magnarGuardDeaths[slot] = true;
            TryAdvanceMagnarGuards();
        }

        void RestoreMagnarBarrier(GameObject* door)
        {
            if (!door || !magnarGuardCreditSent || !magnarGuardsDelivered ||
                door->GetMap() != instance || door->GetMapId() != 1495 ||
                door->GetEntry() != 243897 || door->GetDBTableGUIDLow() != 134170 ||
                door->GetGUID() != magnarDoorGUID || door->GetGoType() != GAMEOBJECT_TYPE_DOOR ||
                !door->GetPhases().count(6999) || (door->GetPhaseMask() != 3 && door->GetPhaseMask() != 4))
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() < 3 ||
                scenario->GetCurrentStep() > scenario->GetStepCount(true))
                return;
            uint32 generation = magnarGuardGeneration;
            ObjectGuid guid = door->GetGUID();
            bool published = door->IsInWorld();
            if (door->GetPhaseMask() != 4)
                door->SetPhaseMask(4, true);
            if (generation != magnarGuardGeneration)
                return;
            if (published)
            {
                door = instance->GetGameObject(guid);
                if (!door || !door->IsInWorld() || door->GetGUID() != magnarDoorGUID ||
                    door->GetEntry() != 243897 || !door->GetPhases().count(6999) || door->GetPhaseMask() != 4)
                    return;
            }
            // A hidden legacy phase alone leaves the phase-ID collision mesh
            // closed. Use the real DOOR open state; its native callback is last.
            if (door->GetGoState() == GO_STATE_READY)
                door->SetGoState(GO_STATE_ACTIVE);
        }

        void TryAdvanceMagnarGuards()
        {
            if (magnarGuardsDelivered || magnarGuardDispatching)
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 909 ||
                (scenario->GetCurrentStep() != 2 && !(magnarGuardCreditSent && scenario->GetCurrentStep() == 3)))
                return;
            if (scenario->GetCurrentStep() == 2)
            {
                if (!magnarGuardDeaths[0] || !magnarGuardDeaths[1])
                    return;
                for (uint32 slot = 0; slot < magnarGuardGUIDs.size(); ++slot)
                    if (Creature* guard = instance->GetCreature(magnarGuardGUIDs[slot]))
                        if (guard->IsAlive())
                        {
                            magnarGuardDeaths[slot] = false;
                            return;
                        }
            }
            Creature* companion = instance->GetCreature(magnarCompanionGUID);
            GameObject* door = instance->GetGameObject(magnarDoorGUID);
            if (!companion || !companion->IsInWorld() || !companion->IsAlive() || companion->IsDespawn() ||
                companion->GetEntry() != 96468 || !companion->IsAIEnabled || !companion->AI() ||
                !door || !door->IsInWorld() || door->GetEntry() != 243897 || !door->InSamePhase(companion))
                return;
            Player* recipient = nullptr;
            for (auto const& reference : instance->GetPlayers())
            {
                Player* player = reference.getSource();
                if (player && player->IsInWorld() && player->CanContact() && !player->isGameMaster() &&
                    !player->IsBeingTeleported() && player->getClass() == CLASS_WARRIOR && player->GetMap() == instance &&
                    player->GetInstanceId() == instance->GetInstanceId() && player->InSamePhase(companion) &&
                    player->IsWithinDistInMap(companion, 150.0f) && !player->GetQuestRewardStatus(39191) &&
                    (player->GetQuestStatus(39191) == QUEST_STATUS_INCOMPLETE || player->GetQuestStatus(39191) == QUEST_STATUS_COMPLETE) &&
                    (!recipient || companion->GetDistance(player) < companion->GetDistance(recipient)))
                    recipient = player;
            }
            if (!recipient)
                return;
            uint32 generation = magnarGuardGeneration;
            magnarGuardDispatching = true;
            if (scenario->GetCurrentStep() == 2)
            {
                CreatureAI* expectedAI = companion->AI();
                expectedAI->DoAction(2);
                if (generation != magnarGuardGeneration)
                    return;
                scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
                companion = instance->GetCreature(magnarCompanionGUID);
                if (!scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 2 ||
                    !companion || !companion->IsInWorld() || !companion->IsAlive() || companion->IsDespawn() ||
                    !companion->IsAIEnabled || companion->AI() != expectedAI || !expectedAI->GetData(1059))
                {
                    magnarGuardDispatching = false;
                    return;
                }
                magnarGuardCreditSent = true;
                recipient->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 46358);
            }
            if (generation != magnarGuardGeneration)
                return;
            scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            companion = instance->GetCreature(magnarCompanionGUID);
            door = instance->GetGameObject(magnarDoorGUID);
            if (scenario && scenario->GetScenarioId() == 909 && scenario->GetCurrentStep() == 3 &&
                companion && companion->IsInWorld() && companion->IsAlive() && !companion->IsDespawn() &&
                companion->GetEntry() == 96468 && companion->IsAIEnabled && companion->AI() &&
                door && door->IsInWorld() && door->GetEntry() == 243897 && door->InSamePhase(companion))
            {
                ObjectGuid companionGuid = companion->GetGUID();
                CreatureAI* expectedAI = companion->AI();
                magnarGuardsDelivered = true;
                RestoreMagnarBarrier(door);
                // SetGoState invokes native script hooks. A callback must not
                // send the old chamber action into a new epoch or actor/AI.
                if (generation != magnarGuardGeneration)
                    return;
                companion = instance->GetCreature(companionGuid);
                scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
                if (scenario && scenario->GetScenarioId() == 909 && scenario->GetCurrentStep() == 3 &&
                    companion && companion->GetEntry() == 96468 && companion->IsInWorld() && companion->IsAlive() && !companion->IsDespawn() &&
                    companion->GetGUID() == magnarCompanionGUID && companion->GetPhases().count(6999) &&
                    companion->IsAIEnabled && companion->AI() == expectedAI)
                    expectedAI->DoAction(2);
            }
            magnarGuardDispatching = false;
        }

        void RememberMagnarRoute(uint32 epoch)
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (epoch != magnarGuardGeneration || !magnarGuardCreditSent || !magnarGuardsDelivered ||
                !scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 3)
                return;
            ObjectGuid companionGuid = magnarCompanionGUID;
            Creature* companion = instance->GetCreature(companionGuid);
            if (!companion || !companion->IsInWorld() || !companion->IsAlive() || companion->IsDespawn() ||
                companion->GetEntry() != 96468 || companion->GetDBTableGUIDLow() != 361306 ||
                companion->GetMap() != instance || !companion->GetPhases().count(6999) ||
                !companion->IsAIEnabled || !companion->AI())
                return;
            CreatureAI* expectedAI = companion->AI();
            uint32 cursor = expectedAI->GetData(MagnarStart::RouteCursor);
            companion = instance->GetCreature(companionGuid);
            scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (cursor >= 1 && cursor <= 13 && epoch == magnarGuardGeneration &&
                companionGuid == magnarCompanionGUID && companion && companion->IsInWorld() &&
                companion->IsAlive() && !companion->IsDespawn() && companion->IsAIEnabled &&
                companion->AI() == expectedAI && magnarGuardCreditSent && magnarGuardsDelivered &&
                companion->GetEntry() == 96468 && companion->GetDBTableGUIDLow() == 361306 &&
                companion->GetMap() == instance && companion->GetPhases().count(6999) &&
                scenario && scenario->GetScenarioId() == 909 && scenario->GetCurrentStep() == 3)
                magnarRouteCursor = cursor;
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case MagnarStart::RouteCursor:
                    RememberMagnarRoute(data);
                    break;
                case DATA_YRGRIM_EVENT:
                {
                    igrimEvent = data;
                    if (!trashList.empty())
                        for (auto supportGuid : trashList)
                        {
                            if (supportGuid.GetEntry() == NPC_ORIK_TRUEHEART_PET || supportGuid.GetEntry() == NPC_CATO_PET)
                            {
                                if (Creature* support = instance->GetCreature(supportGuid))
                                {
                                    if (data == 2)
                                        support->CastSpell(support, SPELL_FIERCE_WINDS_STUN, true);
                                    else if (data == 3)
                                        support->RemoveAurasDueToSpell(SPELL_FIERCE_WINDS_STUN);
                                    else if (data == 5)
                                    {
                                        if (GameObject* go = instance->GetGameObject(eventDoorGUID))
                                            go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
                                    }
                                }
                            }
                        }
                    break;
                }
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case EarthwarderCrypt::ReylarDefeated:
                    return reylarDefeated;
                case EarthwarderCrypt::RearWindshaperDefeated:
                    return rearWindshaperDefeated;
                case PillikHandoff::Death:
                    return pillikDied;
                case 1059:
                    return magnarGuardCreditSent;
                case 1060:
                    return magnarGuardGeneration;
                case MagnarStart::ChamberDelivered:
                    return magnarGuardCreditSent && magnarGuardsDelivered;
                case MagnarStart::RouteCursor:
                    return magnarGuardCreditSent && magnarGuardsDelivered ? magnarRouteCursor : 0;
                case DATA_YRGRIM_EVENT:
                    return igrimEvent;
                default:
                    return 0;
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case EarthwarderCrypt::ReylarActor:
                    return reylarGUID;
                case EarthwarderCrypt::RearWindshaperActor:
                    return rearWindshaper;
                case PillikHandoff::Actor:
                    return pillikGUID;
                case PillikHandoff::Recipient:
                    return pillikRecipient;
                case PillikHandoff::Companion:
                    return magnarCompanionGUID;
                case 0:
                default:
                    return ObjectGuid::Empty;
            }
        }

        void ProcessEvent(WorldObject* obj, uint32 eventId) override
        {
            switch (eventId)
            {
                case 50566:
                    if (getScenarionStep() == DATA_STAGE_3)
                    {
                        DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50566); //Step 4
                        if (!goDoorList.empty())
                            for (auto go : goDoorList)
                            {
                                if (go->GetDistance(doorPos[1]) < go->GetDistance(doorPos[0]))
                                    HandleGameObject(go->GetGUID(), true);
                            }
                    }
                    if (GameObject* go = instance->GetGameObject(eventDoorGUID))
                        go->Delete();
                    break;
                case 50545:
                {
                    for (auto supportGuid : trashList)
                    {
                        if (supportGuid.GetEntry() == NPC_ORIK_TRUEHEART_PET || supportGuid.GetEntry() == NPC_CATO_PET)
                            if (Creature* support = instance->GetCreature(supportGuid))
                                support->AI()->DoAction(true);
                    }
                    break;
                }
                default:
                    break;
            }
        }

        void onScenarionNextStep(uint32 newStep) override
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1082 || scenario->GetCurrentStep() != newStep)
                return;

            switch (newStep)
            {
                case DATA_STAGE_2:
                    DoCastSpellOnPlayers(SPELL_SUMMON_ORIK);
                    DoCastSpellOnPlayers(SPELL_SUMMON_CATO);
                    break;
            }
        }

        uint32 hunterWindTimer = 0;

        void UpdateTruthguardWind()
        {
            auto const* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != TruthguardWinds::Scenario)
                return;

            bool const active = scenario->GetCurrentStep() == 1 && cryptstalkersDiedCount >= 2 && windshaperDiedCount < 3;
            for (auto guid : trashList)
                if (auto* wind = instance->GetCreature(guid); wind && wind->GetEntry() == TruthguardWinds::Emitter &&
                    wind->GetDBTableGUIDLow() == TruthguardWinds::Source && wind->GetPhases().count(TruthguardWinds::Phase))
                {
                    if (!active && wind->GetAreaObject(SPELL_SPIRIT_WINDS_AT))
                    {
                        wind->RemoveAurasDueToSpell(SPELL_SPIRIT_WINDS_AT);
                        wind->RemoveAreaObject(SPELL_SPIRIT_WINDS_AT);
                    }
                    else if (active && !wind->GetAreaObject(SPELL_SPIRIT_WINDS_AT))
                    {
                        Position const origin = TruthguardWinds::VisualOrigin();
                        if (wind->GetExactDist(origin) > 0.01f || wind->GetOrientation() != origin.GetOrientation())
                            wind->NearTeleportTo(origin);
                        wind->CastSpell(wind, SPELL_SPIRIT_WINDS_AT, true);
                    }
                    return;
                }
        }

        ObjectGuid pillikGUID;
        ObjectGuid pillikRecipient;
        bool pillikDied = false;
        uint32 magnarRouteCursor = 0;
        MagnarCombat::State magnarCombat;
        std::set<ObjectGuid> magnarRemovedBosses;
        MagnarCombat::Retired magnarRetiredCombat;
        void UpdateWarriorCryptWinds()
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 909)
                return;
            bool defeated = warriorWindDeaths[0] && warriorWindDeaths[1];
            bool active = !defeated && scenario->GetCurrentStep() <= 2;
            uint32 epoch = magnarGuardGeneration;
            for (unsigned slot = 0; slot < 2; ++slot)
                if (Creature* source = instance->GetCreature(warriorWindSources[slot]))
                {
                    if (!source->IsInWorld() || !source->IsAlive() || source->IsDespawn() ||
                        source->GetEntry() != 96740 || source->GetDBTableGUIDLow() != 361407 + slot * 2 ||
                        !source->GetPhases().count(6999))
                        continue;
                    // The native190842 vector points down the corridor
                    // (-2.54187,-14.7831). The two imported source facings
                    // instead point sideways at the guards. Its area/visual
                    // takes the caster orientation when it is created.
                    constexpr float corridorFacing = 4.54211f;
                    float facingDelta = std::abs(source->GetOrientation() - corridorFacing);
                    if (facingDelta > 0.01f && facingDelta < float(M_PI * 2) - 0.01f)
                    {
                        source->SetFacingTo(corridorFacing);
                        source->RemoveAurasDueToSpell(190842);
                        source->RemoveAreaObject(190842);
                    }
                    if (!active || warriorWindDeaths[slot])
                    {
                        source->RemoveAurasDueToSpell(190842);
                        source->RemoveAreaObject(190842);
                        warriorWindFailures[slot] = false;
                    }
                    else if (!source->HasAura(190842) || !source->GetAreaObject(190842))
                    {
                        // Repair a lost aura/area as one owned native pair.
                        source->RemoveAurasDueToSpell(190842);
                        source->RemoveAreaObject(190842);
                        SpellCastResult result = source->CastSpell(source, 190842, true);
                        if (epoch != magnarGuardGeneration)
                            return;
                        bool accepted = result == SPELL_CAST_OK && source->HasAura(190842) && source->GetAreaObject(190842);
                        if (!accepted && !warriorWindFailures[slot])
                            TC_LOG_WARN("scripts", "Earthwarder crypt: native wind190842 failed for source %u in instance %u (result %u); retained for retry", source->GetDBTableGUIDLow(), instance->GetInstanceId(), uint32(result));
                        warriorWindFailures[slot] = !accepted;
                    }
                }
            if (defeated)
                if (GameObject* barrier = instance->GetGameObject(warriorWindBarrier))
                    if (barrier->GetEntry() == 243541 && barrier->GetDBTableGUIDLow() == 134168 && barrier->GetPhases().count(6999))
                    {
                        // Keep the authored visual removal, and release the
                        // native door collision as well as its legacy mask.
                        if (barrier->GetPhaseMask() != 4)
                            barrier->SetPhaseMask(4, true);
                        if (epoch != magnarGuardGeneration)
                            return;
                        barrier = instance->GetGameObject(warriorWindBarrier);
                        if (barrier && barrier->GetGoState() == GO_STATE_READY)
                            barrier->SetGoState(GO_STATE_ACTIVE);
                    }
            if (epoch != magnarGuardGeneration)
                return;
            if (defeated && !warriorWindHandoff && scenario->GetCurrentStep() == 2)
                if (Creature* companion = instance->GetCreature(magnarCompanionGUID))
                    if (companion->IsInWorld() && companion->IsAlive() && companion->IsAIEnabled && companion->AI() &&
                        companion->GetEntry() == 96468 && companion->GetDBTableGUIDLow() == 361306 && companion->GetPhases().count(6999))
                    {
                        warriorWindHandoff = true;
                        companion->AI()->DoAction(1);
                    }
        }
        void Update(uint32 diff) override
        {
            if (hunterWindTimer > diff) { hunterWindTimer -= diff; return; }
            hunterWindTimer = 500;
            TryAdvanceMagnarGuards();
            UpdateWarriorCryptWinds();
            UpdateTruthguardWind();
            auto scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1068)
                return;
            bool active = scenario->GetCurrentStep() == 1 && windshaperDiedCount < 3;
            for (auto guid : trashList)
                if (auto helper = instance->GetCreature(guid))
                    // Native Hunter corridor emitters; the other invisible
                    // actors are rune/ritual effects and must remain untouched.
                    if (helper->GetDBTableGUIDLow() == 365439 || helper->GetDBTableGUIDLow() == 365440)
                    {
                        if (active && !helper->HasAura(SPELL_SPIRIT_WINDS_AT))
                            helper->CastSpell(helper, SPELL_SPIRIT_WINDS_AT, true);
                        else if (!active && helper->HasAura(SPELL_SPIRIT_WINDS_AT))
                        {
                            helper->RemoveAurasDueToSpell(SPELL_SPIRIT_WINDS_AT);
                            helper->RemoveAllAreaObjects();
                        }
                    }
        }
    };
};

bool MagnarStart::ConsumeRecreation(Creature* companion, CreatureAI const* expected,
    Creature* boss, ObjectGuid const& previous)
{
    if (!companion || !boss || previous.IsEmpty() || previous == boss->GetGUID() ||
        !companion->IsInWorld() || !companion->IsAlive() || companion->IsDespawn() ||
        !companion->IsAIEnabled || companion->AI() != expected ||
        companion->GetEntry() != 96468 || companion->GetDBTableGUIDLow() != 361306 ||
        companion->GetMap() != boss->GetMap() || !companion->GetPhases().count(6999) || !boss->AI())
        return false;
    auto instance = dynamic_cast<instance_shields_rest::instance_shields_rest_InstanceMapScript*>(companion->GetInstanceScript());
    if (!instance || instance->magnarCompanionGUID != companion->GetGUID() ||
        MagnarCombat::Find(boss, boss->AI()) != &instance->magnarCombat || instance->magnarCombat.earned ||
        !instance->magnarRemovedBosses.count(previous))
        return false;
    Scenario* scenario = sScenarioMgr->GetScenario(companion->GetInstanceId());
    if (!scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 3)
        return false;
    if (Creature* old = companion->GetMap()->GetCreature(previous))
        if (old->IsInWorld())
            return false;
    instance->magnarRemovedBosses.clear();
    return true;
}

void MagnarCombat::Reset(InstanceMap* map, State& state)
{
    State old = state;
    state = {};
    // Retire ownership before native despawn callbacks. A reentrant new bind
    // must survive; only the old boss's exact native TempSummons can be freed.
    for (ObjectGuid guid : old.roster)
        if (!guid.IsEmpty())
            if (Creature* actor = map->GetCreature(guid))
                if (TempSummon* summon = actor->ToTempSummon())
                    if (summon->GetSummonerGUID() == old.actor)
                        actor->DespawnOrUnsummon();
}

void MagnarCombat::Bind(InstanceMap* map, State& state, Creature* actor, unsigned epoch)
{
    if (actor->GetEntry() != 96034 || actor->GetDBTableGUIDLow() != 361400 || actor->GetMap() != map)
        return;
    if (state.actor == actor->GetGUID() && state.epoch == epoch)
        return;
    State old = state;
    state = {};
    state.actor = actor->GetGUID();
    state.epoch = epoch;
    Reset(map, old);
}

void MagnarCombat::Remove(InstanceMap* map, State& state, Creature* actor)
{
    if (state.actor == actor->GetGUID())
        Reset(map, state);
    else
        for (ObjectGuid& guid : state.roster)
            if (guid == actor->GetGUID())
                guid.Clear();
}

MagnarCombat::State* MagnarCombat::Find(Creature* actor, CreatureAI const* expected)
{
    if (!actor || !actor->IsInWorld() || !actor->IsAlive() || actor->IsDespawn() ||
        actor->GetMapId() != 1495 || actor->GetEntry() != 96034 || actor->GetDBTableGUIDLow() != 361400 ||
        !actor->IsAIEnabled || actor->AI() != expected || !actor->GetPhases().count(6999))
        return nullptr;
    auto instance = dynamic_cast<instance_shields_rest::instance_shields_rest_InstanceMapScript*>(actor->GetInstanceScript());
    if (!instance || !instance->magnarGuardCreditSent || !instance->magnarGuardsDelivered ||
        instance->magnarCombat.actor != actor->GetGUID() || instance->magnarCombat.epoch != instance->magnarGuardGeneration)
        return nullptr;
    return &instance->magnarCombat;
}

bool MagnarCombat::Rebind(Creature* actor, CreatureAI const* expected, std::uint64_t& health)
{
    State* state = Find(actor, expected);
    if (!state || state->earned)
        return false;
    auto instance = dynamic_cast<instance_shields_rest::instance_shields_rest_InstanceMapScript*>(actor->GetInstanceScript());
    Retired old = instance->magnarRetiredCombat;
    for (unsigned slot = 0; slot < state->roster.size(); ++slot)
        if (!state->roster[slot].IsEmpty() || state->deaths[slot])
            return false;
    if (old.actor.IsEmpty() || old.actor == actor->GetGUID() || old.epoch != instance->magnarGuardGeneration ||
        !old.health || !old.maximum || old.health > old.maximum || !actor->GetMaxHealth())
        return false;
    Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
    if (!scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 4)
        return false;
    if (Creature* previous = actor->GetMap()->GetCreature(old.actor))
        if (previous->IsInWorld())
            return false;
    std::uint64_t maximum = actor->GetMaxHealth();
    if (old.maximum == maximum)
        health = old.health;
    else
    {
        // Clamp before converting: on MSVC long double has double precision.
        long double scaled = static_cast<long double>(maximum) * static_cast<long double>(old.health) / static_cast<long double>(old.maximum);
        health = scaled >= maximum ? maximum : scaled < 1 ? 1 : static_cast<std::uint64_t>(scaled);
    }
    // No callbacks between consuming the old identity and publishing the new
    // earned binding. Old owned actors have already been retired, not adopted.
    instance->magnarRetiredCombat = {};
    state->roster = {};
    state->deaths = {};
    state->earned = true;
    return true;
}

bool MagnarCombat::NeedsReset(Creature* actor, CreatureAI const* expected)
{
    State* state = Find(actor, expected);
    if (!state || !state->earned)
        return false;
    Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
    return scenario && scenario->GetScenarioId() == 909 && scenario->GetCurrentStep() == 4;
}

void MagnarCombat::Remember(Creature* actor, CreatureAI const* expected,
    std::array<ObjectGuid, 12> const& roster, std::array<bool, 12> const& deaths)
{
    State* state = Find(actor, expected);
    if (!state)
        return;
    Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
    if (state->earned || !scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 3)
        return;
    unsigned count = 0;
    for (unsigned slot = 0; slot < roster.size(); ++slot)
    {
        if (deaths[slot])
        {
            if (roster[slot].IsEmpty())
                return;
            ++count;
        }
        if (Creature* member = actor->GetMap()->GetCreature(roster[slot]))
        {
            TempSummon* summon = member->ToTempSummon();
            unsigned entry = slot >= 10 ? 94813 : slot == 4 || slot == 9 ? 94707 : 97123;
            if (!summon || summon->GetSummonerGUID() != actor->GetGUID() || member->GetEntry() != entry ||
                (deaths[slot] && member->IsAlive()))
                return;
        }
    }
    if (count <= 10)
    {
        state->roster = roster;
        state->deaths = deaths;
        // Provisional ownership also survives native RemoveFromMap, which
        // clears the Creature's Map before its AI destructor can despawn it.
        // Only the original ten real deaths prepare combat restoration.
        state->earned = count == 10;
    }
}

bool MagnarCombat::Restore(Creature* actor, CreatureAI const* expected, SummonList& summons,
    std::array<ObjectGuid, 12>& roster, std::array<bool, 12>& deaths)
{
    State* state = Find(actor, expected);
    if (!state)
        return false;
    Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
    if (!state->earned || !scenario || scenario->GetScenarioId() != 909 || scenario->GetCurrentStep() != 4)
        return false;
    roster = state->roster;
    deaths = state->deaths;
    for (ObjectGuid guid : roster)
        if (Creature* member = actor->GetMap()->GetCreature(guid))
            if (TempSummon* summon = member->ToTempSummon())
                if (summon->GetSummonerGUID() == actor->GetGUID())
                    summons.Summon(member);
    return true;
}

void AddSC_instance_shields_rest()
{
    new instance_shields_rest();
}
