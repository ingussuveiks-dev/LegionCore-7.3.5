/*
    Paladin Specialization: Retribution
*/

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "broken_shore.h"
#include "ashbringer_opening.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ObjectAccessor.h"
#include "TemporarySummon.h"
#include "Conversation.h"
#include "ObjectMgr.h"
#include "../../Warrior/Intro/malgalor_finale.h"
#include "../../Warrior/Intro/reinforcement_transition.h"
#include "../../Warrior/Intro/first_wave_transition.h"
#include "../../Warrior/Intro/opening_transition.h"
#include "CreatureTextMgr.h"
#include "../../Warrior/Intro/ritual_transition.h"
#include "../../Warrior/Intro/ragnvald_second_battle.h"

class instance_broken_shore : public InstanceMapScript
{
public:
    instance_broken_shore() : InstanceMapScript("instance_broken_shore", 1500) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_broken_shore_InstanceMapScript(map);
    }

    struct instance_broken_shore_InstanceMapScript : public InstanceScript
    {
        instance_broken_shore_InstanceMapScript(InstanceMap* map) : InstanceScript(map), warriorTransition(map), warriorFirstWave(map), warriorOpening(map), warriorRitual(map), ragnvaldSecondBattle(new RagnvaldSecondBattle::State(map)) {}

        WarriorReinforcement::State warriorTransition;
        WarriorFirstWave::State warriorFirstWave;
        WarriorOpening::State warriorOpening;
        WarriorRitual::State warriorRitual;

        std::list<Creature*> trashGUIDconteiner;
        GuidSet DoorGUIDconteiner;
        ObjectGuid tyrosusGUID;
        uint8 alliesFight;
        GuidSet openingCrusaders;
        GuidSet openingDemons;
        ObjectGuid openingZerus;
        uint32 openingUpdateTimer = 0;
        std::unique_ptr<RagnvaldSecondBattle::State> ragnvaldSecondBattle;

        void MalgalorDeath(Creature* creature, Unit* killer)
        {
            Scenario* scenario = MalgalorFinale::Progress(creature);
            if (!scenario || scenario->GetCurrentStep() != 4 || MalgalorFinale::Victory(scenario)) return;
            auto members = MalgalorFinale::Capture(creature);
            Player* owner = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            MalgalorFinale::Death(creature, members, owner ? owner->GetGUID() : ObjectGuid::Empty);
        }

        void Initialize() override
        {
            trashGUIDconteiner.clear();
            DoorGUIDconteiner.clear();
            tyrosusGUID.Clear();

            alliesFight = 0;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            uint32 const spawn = creature->GetDBTableGUIDLow();
            // The formation crosses the area 7796/7797 boundary. Its spawn IDs
            // distinguish it from the reuse of these templates later in the cave.
            if ((spawn >= 366281 && spawn <= 366284) || (spawn >= 366287 && spawn <= 366295))
                openingCrusaders.insert(creature->GetGUID());
            if (spawn == 366285 && creature->GetEntry() == NPC_JAILER_ZERUS)
                openingZerus = creature->GetGUID();
            if (AshbringerOpening::IsOpeningDemon(*creature))
                openingDemons.insert(creature->GetGUID());

            warriorTransition.Observe(creature);
            warriorOpening.Observe(creature);
            warriorRitual.Observe(creature);
            switch (creature->GetEntry())
            {
                case NPC_ARGENT_PHALANX_1:
                case NPC_ARGENT_PHALANX_2:
                case NPC_ARGENT_DAWNBRINGER_1:
                case NPC_ARGENT_DAWNBRINGER_2:
                case NPC_RIGHTEOUS_CRUSADER_1:
                case NPC_RIGHTEOUS_CRUSADER_2:
                case NPC_RIGHTEOUS_CRUSADER_3:
                case NPC_WRATHGUARD_CLEAVER_1:
                case NPC_WRATHGUARD_CLEAVER_2:
                case NPC_RAVENOUS_FELSTALKER_1:
                case NPC_RAVENOUS_FELSTALKER_2:
                    if (creature->GetAreaId() == 7797)
                        trashGUIDconteiner.push_back(creature);
                    break;
                case NPC_LORD_MAXWELL_TYROSUS:
                    tyrosusGUID = creature->GetGUID();
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            openingCrusaders.erase(creature->GetGUID());
            openingDemons.erase(creature->GetGUID());
            switch (creature->GetEntry())
            {
                case NPC_ARGENT_PHALANX_1:
                case NPC_ARGENT_PHALANX_2:
                case NPC_ARGENT_DAWNBRINGER_1:
                case NPC_ARGENT_DAWNBRINGER_2:
                case NPC_RIGHTEOUS_CRUSADER_1:
                case NPC_RIGHTEOUS_CRUSADER_2:
                case NPC_RIGHTEOUS_CRUSADER_3:
                case NPC_WRATHGUARD_CLEAVER_1:
                case NPC_WRATHGUARD_CLEAVER_2:
                case NPC_RAVENOUS_FELSTALKER_1:
                case NPC_RAVENOUS_FELSTALKER_2:
                    trashGUIDconteiner.remove(creature);
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            switch (go->GetEntry())
            {
                case GO_ZERUS_DOOR:
                case GO_BOSS_ZERUS_DOOR_1:
                case GO_BOSS_ZERUS_DOOR_2:
                    DoorGUIDconteiner.insert(go->GetGUID());
                    break;
            }
        }

        void OnGameObjectRemove(GameObject* go) override
        {
            DoorGUIDconteiner.erase(go->GetGUID());
            InstanceScript::OnGameObjectRemove(go);
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == WarriorOpening::ClaimData) { warriorOpening.Claim(data); return; }
            switch (type)
            {
                case DATA_TRASH_FIGHT:
                    alliesFight = data;
                    if (Creature* zerus = instance->GetCreature(openingZerus))
                        if (AshbringerOpening::GetScenario(*zerus))
                        {
                            for (ObjectGuid const& guid : openingDemons)
                                if (Creature* demon = instance->GetCreature(guid))
                                    if (demon->IsAlive())
                                    {
                                        demon->RemoveFlag(UNIT_FIELD_FLAGS, AshbringerOpening::BattleImmunities);
                                        demon->SetReactState(REACT_AGGRESSIVE);
                                    }
                            zerus->AI()->DoAction(true);
                            EngageOpeningDemons();
                            break;
                        }
                    if (!trashGUIDconteiner.empty())
                        for (auto trash : trashGUIDconteiner)
                        {
                            if (trash && trash->IsInWorld() && trash->IsAlive())
                            {
                                if (!trash->isInCombat())
                                    trash->AI()->DoZoneInCombat(trash, 100.0f);

                                if (trash->getFaction() == 1665)
                                {
                                    Position pos;
                                    pos = trash->GetNearPosition(20.0f, 0.0f);
                                    trash->SetHomePosition(pos);
                                }
                            }
                        }
                    break;
                case DATA_KILL_TRASH:
                {
                    // The infernals take out the whole formation, including the
                    // crusaders just outside area 7797. Maxwell survives.
                    for (ObjectGuid const& guid : openingCrusaders)
                        if (guid != tyrosusGUID)
                            if (Creature* crusader = instance->GetCreature(guid))
                                if (crusader->IsAlive())
                                    crusader->Kill(crusader);
                    if (!trashGUIDconteiner.empty())
                        for (std::list<Creature*>::iterator itr = trashGUIDconteiner.begin(); itr != trashGUIDconteiner.end(); ++itr)
                        {
                            if (!(*itr) || !(*itr)->IsInWorld() || !(*itr)->IsAlive())
                                continue;

                            (*itr)->Kill(*itr);
                        }
                    break;
                }
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == WarriorOpening::RequestData) return warriorOpening.Request();
            if (type == WarriorOpening::StartedData) return warriorOpening.started ? warriorOpening.epoch : 0;
            switch (type)
            {
                case DATA_TRASH_FIGHT:
                    return alliesFight;
                case DATA_HORN_READY:
                    return !openingDemons.empty() && instance->GetCreature(openingZerus) != nullptr;
                default:
                    return 0;
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            if (type == WarriorOpening::SourceData) return warriorOpening.source;
            if (type == WarriorRitual::DanicaData) return warriorRitual.danica;
            switch (type)
            {
                case NPC_LORD_MAXWELL_TYROSUS:
                    return tyrosusGUID;
                default:
                    return ObjectGuid::Empty;
            }
        }

        void onScenarionNextStep(uint32 newStep) override
        {
            switch (newStep)
            {
                case DATA_STAGE_3:
                {
                    GuidSet doors = DoorGUIDconteiner;
                    for (ObjectGuid const& guid : doors)
                        if (GameObject* go = instance->GetGameObject(guid))
                            if (go->GetGUID() == guid && go->GetEntry() == GO_ZERUS_DOOR)
                                HandleGameObject(guid, true);
                    break;
                }
            }
        }

        void CreatureDies(Creature* creature, Unit* killer) override
        {
            warriorRitual.Death(creature, killer);
            warriorFirstWave.Death(creature, killer);
            warriorTransition.Death(creature, killer);
            MalgalorDeath(creature, killer);
            switch (creature->GetEntry())
            {
                case NPC_BURNING_CRUSHER:
                    DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 52858); //+12
                    break;
                case NPC_MOARG_BRUTALIZER:
                    DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 52845); //+8
                    break;
                case NPC_WRATHGUARD_CLEAVER_1:
                case NPC_WRATHGUARD_CLEAVER_2:
                    DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 52846); //+5
                    break;
                case NPC_RAVENOUS_FELSTALKER_1:
                case NPC_RAVENOUS_FELSTALKER_2:
                    DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 52847); //+3
                    break;
                case NPC_JAILER_ZERUS_BOSS:
                {
                    DoUpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 46064); //Set Stage 4
                    GuidSet doors = DoorGUIDconteiner;
                    for (ObjectGuid const& guid : doors)
                    {
                        GameObject* go = instance->GetGameObject(guid);
                        if (!go || go->GetGUID() != guid)
                            continue;

                        if (go->GetEntry() == GO_BOSS_ZERUS_DOOR_1)
                            HandleGameObject(guid, true);
                        if (go->GetEntry() == GO_BOSS_ZERUS_DOOR_2)
                            go->SetPhaseMask(1, true);
                    }
                    break;
                }
            }
        }

        void SetGuidData(uint32 type, ObjectGuid value) override
        {
            if (type == WarriorRitual::HitData) warriorRitual.Hit(value);
            if (type == WarriorRitual::SecondBattleData) ragnvaldSecondBattle->Begin(warriorRitual, value);
        }

        void OnPlayerLeave(Player* player) override
        {
            player->RemoveAura(AshbringerOpening::HornAura);
        }

        void EngageOpeningDemons()
        {
            for (ObjectGuid const& guid : openingCrusaders)
            {
                Creature* crusader = instance->GetCreature(guid);
                if (!crusader || !crusader->IsAlive() || crusader->getVictim())
                    continue;

                Creature* target = nullptr;
                float nearest = 100.0f;
                for (ObjectGuid const& enemy : openingDemons)
                    if (Creature* demon = instance->GetCreature(enemy))
                        if (demon->IsAlive() && crusader->IsValidAttackTarget(demon))
                        {
                            float const distance = crusader->GetDistance(demon);
                            if (distance < nearest)
                            {
                                target = demon;
                                nearest = distance;
                            }
                        }

                if (target)
                    crusader->AI()->AttackStart(target);
            }
        }

        void UpdateAshbringerOpening(uint32 diff)
        {
            if (openingUpdateTimer > diff)
            {
                openingUpdateTimer -= diff;
                return;
            }
            openingUpdateTimer = 1000;

            Creature* maxwell = instance->GetCreature(tyrosusGUID);
            Scenario* scenario = maxwell ? AshbringerOpening::GetScenario(*maxwell) : nullptr;
            if (!scenario)
                return;

            bool const canOffer = scenario->GetCurrentStep() == DATA_STAGE_1 && GetData(DATA_HORN_READY);
            instance->ApplyOnEveryPlayer([&](Player* player)
            {
                if (canOffer && AshbringerOpening::CanUseHorn(*player, maxwell))
                {
                    if (!player->HasAura(AshbringerOpening::HornAura))
                        maxwell->AddAura(AshbringerOpening::HornAura, player);
                }
                else
                    player->RemoveAura(AshbringerOpening::HornAura);
            });

            if (scenario->GetCurrentStep() == DATA_STAGE_2 && alliesFight == IN_PROGRESS)
                EngageOpeningDemons();
        }

        void Update(uint32 diff) override
        {
            UpdateAshbringerOpening(diff);
            warriorOpening.Update(diff);
            warriorTransition.Update(diff);
            warriorFirstWave.Update(diff);
            warriorRitual.Update(diff);
            ragnvaldSecondBattle->Update();
        }
    };
};

void AddSC_instance_broken_shore()
{
    new instance_broken_shore();
}
