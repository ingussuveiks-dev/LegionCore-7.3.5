////////////////////////////////////////////////////////////////////////////////
//
//  MILLENIUM-STUDIO
//  Copyright 2016 Millenium-studio SARL
//  All Rights Reserved.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "PetBattle.h"
#include "BattlePetData.h"
#include "QuestData.h"
#include "PetBattleSystem.h"
#include "Garrison.h"
#include "ConditionMgr.h"
#include "World.h"

enum
{
    PetBattleTrainerFightActionID = GOSSIP_ACTION_INFO_DEF + 0xABCD,
    EnvironeerBert = 124617,
    BertsBots = 47895,
};

class npc_PetBattleTrainer : public CreatureScript
{
public:
    npc_PetBattleTrainer() : CreatureScript("npc_PetBattleTrainer") { }

    struct npc_PetBattleTrainerAI : CreatureAI
    {
        bool isTrainer;
        std::set<uint32> questIDs{};

        npc_PetBattleTrainerAI(Creature* me) : CreatureAI(me)
        {
            isTrainer = false;

            if (sBattlePetDataStore->GetPetBattleTrainerTeam(me->GetEntry()).empty())
                return;

            // Celestial Tournament opponents are scenario objectives, not
            // ordinary quest-objective trainers.
            if (me->GetMapId() == 1161)
                isTrainer = true;

            for (auto const& v : sQuestDataStore->GetQuestObjectivesByType(QUEST_OBJECTIVE_PET_TRAINER_DEFEAT))
                if (v.ObjectID == me->GetEntry())
                {
                    isTrainer = true;
                    questIDs.insert(v.QuestID);
                }
        }

        void UpdateAI(uint32 /*diff*/) override { }

        void OnSpellClick(Unit* clicker) override
        {
            auto* player = clicker->ToPlayer();
            auto* garrison = player ? player->GetGarrisonPtr() : nullptr;
            if (!garrison || !sWorld->getBoolConfig(CONFIG_PET_BATTLES) ||
                player->GetVehicle() || player->HasPendingTeleport() || player->IsSpectator())
                return;

            uint32 quest = 0;
            if (auto const* challenge = garrison->GetMenagerieChallenge(*me, quest))
                Fight(player, me, PetBattleTrainerFightActionID, challenge, quest);
        }

        void sGossipHello(Player* player) override
        {
            if (me->isQuestGiver())
                player->PrepareQuestMenu(me->GetGUID());

            if (isTrainer)
            {
                bool check = me->GetMapId() == 1161;
                for (auto questID : questIDs)
                    if (player->GetQuestStatus(questID) == QUEST_STATUS_INCOMPLETE)
                    {
                        check = true;
                        break;
                    }
                if (check)
                    if (BroadcastTextEntry const* bct = sBroadcastTextStore.LookupEntry(62660))
                        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(bct, player->GetSession()->GetSessionDbLocaleIndex()), GOSSIP_SENDER_MAIN, PetBattleTrainerFightActionID);
            }

            player->TalkedToCreature(me->GetEntry(), me->GetGUID());
            player->SEND_GOSSIP_MENU(player->GetGossipTextId(me), me->GetGUID());
        }
    };

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        return Fight(player, creature, action);
    }

    static bool Fight(Player* player, Creature* creature, uint32 action,
        DraenorMenagerie::Challenge const* challenge = nullptr, uint32 menagerieQuest = 0)
    {
        player->PlayerTalkClass->ClearMenus();

        if (action == PetBattleTrainerFightActionID)
        {
            player->CLOSE_GOSSIP_MENU();

            bool const isBert = creature->GetEntry() == EnvironeerBert;
            if (isBert && player->GetQuestStatus(BertsBots) != QUEST_STATUS_INCOMPLETE)
                return true;

            float const distance = challenge ? 6.0f : 10.0f;

            float l_X = creature->m_positionX + (std::cos(creature->GetOrientation()) * distance);
            float l_Y = creature->m_positionY + (std::sin(creature->GetOrientation()) * distance);
            auto getBattleFloor = [&](float x, float y)
            {
                if (isBert || challenge)
                    return player->GetMap()->GetHeight(player->GetPhases(), x, y, creature->GetPositionZ() + 2.0f, true, 5.0f, nullptr, player);
                return player->GetMap()->GetHeight(x, y, MAX_HEIGHT);
            };
            float l_Z = getBattleFloor(l_X, l_Y);

            Position playerPosition = Position(l_X, l_Y, l_Z);
            playerPosition.SetOrientation(atan2(creature->m_positionY - l_Y, creature->m_positionX - l_X));
            playerPosition.SetOrientation((playerPosition.GetOrientation() >= 0.0f) ? playerPosition.GetOrientation() : 2 * M_PI + playerPosition.GetOrientation());

            Position trainerPosition = creature->GetPosition();

            Position battleCenterPosition = Position((playerPosition.m_positionX + trainerPosition.m_positionX) / 2, (playerPosition.m_positionY + trainerPosition.m_positionY) / 2, 0.0f, trainerPosition.GetOrientation() + M_PI);
            battleCenterPosition.m_positionZ = getBattleFloor(battleCenterPosition.m_positionX, battleCenterPosition.m_positionY);
            if ((isBert || challenge) && (std::abs(l_Z - creature->GetPositionZ()) > 2.0f ||
                std::abs(battleCenterPosition.GetPositionZ() - creature->GetPositionZ()) > 2.0f))
            {
                player->GetSession()->SendPetBattleRequestFailed(PETBATTLE_REQUEST_NOT_HERE_UNEVEN_GROUND);
                return true;
            }

            PetBattleRequest* battleRequest = sPetBattleSystem->CreateRequest(player->GetGUID());
            battleRequest->OpponentGuid = creature->GetGUID();
            battleRequest->PetBattleCenterPosition = battleCenterPosition;
            battleRequest->TeamPosition[PETBATTLE_TEAM_1] = playerPosition;
            battleRequest->TeamPosition[PETBATTLE_TEAM_2] = trainerPosition;
            battleRequest->RequestType = PETBATTLE_TYPE_PVE;

            eBattlePetRequests canEnterResult = sPetBattleSystem->CanPlayerEnterInPetBattle(player, battleRequest);
            if (canEnterResult != PETBATTLE_REQUEST_OK)
            {
                player->GetSession()->SendPetBattleRequestFailed(canEnterResult);
                sPetBattleSystem->RemoveRequest(battleRequest->RequesterGuid);
                return true;
            }

            std::shared_ptr<BattlePetInstance> playerPets[MAX_PETBATTLE_SLOTS];
            std::shared_ptr<BattlePetInstance> wildBattlePets[MAX_PETBATTLE_SLOTS];

            for (size_t i = 0; i < MAX_PETBATTLE_SLOTS; ++i)
            {
                playerPets[i] = nullptr;
                wildBattlePets[i] = nullptr;
            }

            auto petSlots = player->GetBattlePetCombatTeam();
            uint8 highestLevel = 1;
            if (isBert)
                for (size_t slot = 0; slot < std::min<size_t>(MAX_PETBATTLE_SLOTS, player->GetUnlockedPetBattleSlot()); ++slot)
                    if (petSlots[slot])
                        highestLevel = std::max<uint8>(highestLevel, petSlots[slot]->Level);

            std::vector<BattlePetNpcTeamMember> team;
            if (challenge)
            {
                for (uint32 species : challenge->Species)
                    if (species)
                    {
                        if (!sBattlePetSpeciesStore.LookupEntry(species))
                        {
                            sPetBattleSystem->RemoveRequest(battleRequest->RequesterGuid);
                            return true;
                        }
                        BattlePetNpcTeamMember member{};
                        member.Specie = species;
                        member.minlevel = member.maxlevel = 25;
                        member.minquality = 3;
                        member.BreedIDs.insert(3);
                        team.push_back(member);
                    }
            }
            else
                team = sBattlePetDataStore->GetPetBattleTrainerTeam(creature->GetEntry());
            if (isBert)
                std::sort(team.begin(), team.end(), [](auto const& left, auto const& right) { return left.Specie > right.Specie; });
            uint32 wildsPetCount = 0;
            for (BattlePetNpcTeamMember const& v : team)
            {
                if (wildsPetCount >= MAX_PETBATTLE_SLOTS)
                    break;

                auto battlePetInstance = std::make_shared<BattlePetInstance>();

                uint32 l_DisplayID = 0;

                if (sBattlePetSpeciesStore.LookupEntry(v.Specie) && sObjectMgr->GetCreatureTemplate(sBattlePetSpeciesStore.LookupEntry(v.Specie)->CreatureID))
                {
                    l_DisplayID = sObjectMgr->GetCreatureTemplate(sBattlePetSpeciesStore.LookupEntry(v.Specie)->CreatureID)->Modelid[0];

                    if (!l_DisplayID)
                    {
                        l_DisplayID = sObjectMgr->GetCreatureTemplate(sBattlePetSpeciesStore.LookupEntry(v.Specie)->CreatureID)->Modelid[1];

                        if (!l_DisplayID)
                        {
                            l_DisplayID = sObjectMgr->GetCreatureTemplate(sBattlePetSpeciesStore.LookupEntry(v.Specie)->CreatureID)->Modelid[2];
                            if (!l_DisplayID)
                                l_DisplayID = sObjectMgr->GetCreatureTemplate(sBattlePetSpeciesStore.LookupEntry(v.Specie)->CreatureID)->Modelid[3];
                        }
                    }
                }

                battlePetInstance->JournalID.Clear();
                battlePetInstance->Slot = 0;
                battlePetInstance->NameTimeStamp = 0;
                battlePetInstance->Species = v.Specie;
                battlePetInstance->DisplayModelID = l_DisplayID;
                battlePetInstance->XP = 0;
                battlePetInstance->Flags = 0;
                battlePetInstance->Health = 20000;

                uint8 randQuality = sBattlePetDataStore->GetRandomQuailty();
                battlePetInstance->Quality = v.minquality > randQuality ? v.minquality : randQuality;
                battlePetInstance->Breed = sBattlePetDataStore->GetRandomBreedID(v.BreedIDs);
                if (isBert || challenge)
                {
                    battlePetInstance->Level = challenge ? v.minlevel : highestLevel;
                    if (challenge)
                        battlePetInstance->Quality = v.minquality;
                    battlePetInstance->UpdateAbilities();
                }
                else
                {
                    battlePetInstance->Level = std::max(urand(v.minlevel, v.maxlevel), static_cast<uint32>(1));
                    for (size_t i = 0; i < MAX_PETBATTLE_ABILITIES; ++i)
                        battlePetInstance->Abilities[i] = v.Ability[i];
                }

                wildBattlePets[wildsPetCount] = battlePetInstance;
                wildBattlePets[wildsPetCount]->OriginalCreature.Clear();
                wildsPetCount++;
            }

            size_t playerPetCount = 0;
            for (size_t i = 0; i < MAX_PETBATTLE_SLOTS; ++i)
            {
                if (!petSlots[i])
                    continue;

                if (playerPetCount >= MAX_PETBATTLE_SLOTS || playerPetCount >= player->GetUnlockedPetBattleSlot())
                    break;

                playerPets[playerPetCount] = std::make_shared<BattlePetInstance>();
                playerPets[playerPetCount]->CloneFrom(petSlots[i]);
                playerPets[playerPetCount]->Slot = playerPetCount;
                playerPets[playerPetCount]->OriginalBattlePet = petSlots[i];

                ++playerPetCount;
            }

            player->GetSession()->SendPetBattleFinalizeLocation(battleRequest);

            PetBattle* petBattle = sPetBattleSystem->CreateBattle();

            petBattle->Teams[PETBATTLE_TEAM_1]->OwnerGuid = player->GetGUID();
            petBattle->Teams[PETBATTLE_TEAM_1]->PlayerGuid = player->GetGUID();
            petBattle->Teams[PETBATTLE_TEAM_2]->OwnerGuid = creature->GetGUID();

            for (size_t i = 0; i < MAX_PETBATTLE_SLOTS; ++i)
            {
                if (playerPets[i])
                    petBattle->AddPet(PETBATTLE_TEAM_1, playerPets[i]);

                if (wildBattlePets[i])
                    petBattle->AddPet(PETBATTLE_TEAM_2, wildBattlePets[i]);
            }

            petBattle->BattleType = battleRequest->RequestType;
            petBattle->PveBattleType = PVE_PETBATTLE_TRAINER;
            if (isBert)
                petBattle->TrainerQuestAttempt = player->GetQuestCancellationReceipt(BertsBots);
            if (menagerieQuest)
                petBattle->TrainerQuestAttempt = player->GetQuestCancellationReceipt(menagerieQuest);

            player->_petBattleId = petBattle->ID;

            sPetBattleSystem->RemoveRequest(battleRequest->RequesterGuid);

            for (size_t i = 0; i < MAX_PETBATTLE_SLOTS; ++i)
            {
                if (playerPets[i])
                    playerPets[i] = nullptr;

                if (wildBattlePets[i])
                    wildBattlePets[i] = nullptr;
            }

            player->GetMotionMaster()->MovePointWithRot(PETBATTLE_ENTER_MOVE_SPLINE_ID, playerPosition.GetPositionX(), playerPosition.GetPositionY(), playerPosition.GetPositionZ(), playerPosition.GetOrientation());
        }
        else
            player->CLOSE_GOSSIP_MENU();

        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_PetBattleTrainerAI(creature);
    }
};

class condition_draenor_menagerie_quest : public ConditionScript
{
public:
    condition_draenor_menagerie_quest() : ConditionScript("condition_draenor_menagerie_quest") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        auto* garrison = player ? player->GetGarrisonPtr() : nullptr;
        return garrison && garrison->CanOfferMenagerieQuest(condition->SourceEntry);
    }
};

void AddSC_npc_PetBattleTrainer()
{
    new npc_PetBattleTrainer;
    new condition_draenor_menagerie_quest;
}
