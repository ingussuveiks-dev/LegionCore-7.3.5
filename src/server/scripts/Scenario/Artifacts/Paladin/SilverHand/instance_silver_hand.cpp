/*
    Paladin Specialization: Holy
*/

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "GameObject.h"
#include "Group.h"
#include "PartyPackets.h"
#include "SilverHandParty.h"
#include "TemporarySummon.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "MapManager.h"
#include "silver_hand_first_fight.h"
#include "silver_hand_first_path.h"
#include "silver_hand_return.h"
#include "../../Priest/slaghammer_handoff.h"


class instance_silver_hand : public InstanceMapScript
{
public:
    instance_silver_hand() : InstanceMapScript("instance_silver_hand", 1539) {}

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_silver_hand_InstanceMapScript(map);
    }

    struct instance_silver_hand_InstanceMapScript : public InstanceScript, public SlaghammerHandoff::Instance
    {
        instance_silver_hand_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        using Companions = std::array<ObjectGuid, SilverHandParty::CompanionCount>;
        static constexpr uint64 CompanionSpawns[4][SilverHandParty::CompanionCount] =
        {
            {361895, 361893, 361894}, // Travard, Efrina, Duvall at the entrance
            {361991, 361986, 361987}, // At the broken ritual
            {362006, 362008, 362009}, // In the prison
            {362046, SilverHandParty::RitualLyanaeSpawn, 371010} // Anak, Lyanae, Kelissa at the ritual
        };

        std::array<Companions, 4> _companionActors{};
        std::array<bool, SilverHandParty::CompanionCount> _prisonCompanionDead{};
        Companions _partyRoster{};
        ObjectGuid _partyOwner;
        ObjectGuid _standaloneParty;
        ObjectGuid _prisonMordoth;
        ObjectGuid _ritualTravard;
        ObjectGuid _ritualMordoth;
        ObjectGuid _campHippogryph;
        GuidSet _ritualEnemies;
        uint32 _finaleRetryTimer = 0;
        uint8 _finaleAttempts = 0;
        bool _finaleSpoken = false;
        bool _mordothDefeated = false;
        bool _mordothBound = false;
        std::array<std::pair<int32, int32>, SilverHandParty::CompanionCount> _partyHealth{};
        uint32 _partyUpdateTimer = 0;
        bool _escortPartyStarted = false;

        void SetData(uint32 type, uint32 value) override
        {
            if (type == SilverHandParty::StartEscortParty && value == 1)
                _escortPartyStarted = true;
            if (type == SilverHandParty::RefreshRitualParty && value == 1)
                _partyUpdateTimer = 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            if (type >= SilverHandParty::FirstCompanionGuid && type < SilverHandParty::PartyOwnerGuid)
                return _partyRoster[type - SilverHandParty::FirstCompanionGuid];
            if (type == SilverHandParty::PartyOwnerGuid)
                return _partyOwner;
            if (type == SilverHandParty::StandalonePartyGuid)
                return _standaloneParty;
            return InstanceScript::GetGuidData(type);
        }

        void Update(uint32 diff) override
        {
            _finaleRetryTimer = _finaleRetryTimer > diff ? _finaleRetryTimer - diff : 0;
            if (_partyUpdateTimer > diff)
            {
                _partyUpdateTimer -= diff;
                return;
            }
            _partyUpdateTimer = 250;

            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1092)
                return;

            if (scenario->GetCurrentStep() == 10 && !_finaleRetryTimer)
                DispatchFinale();

            for (auto const& reference : instance->GetPlayers())
            {
                Player* player = reference.getSource();
                if (!player || !player->CanContact() || player->getClass() != CLASS_PALADIN ||
                    (player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE && player->GetGUID() != _partyOwner))
                    continue;

                RefreshParty(player, scenario->GetCurrentStep());
                SilverHandReturn::UpdateCampBird(player, _campHippogryph);
                break;
            }
        }

        void RefreshParty(Player* player, uint32 step)
        {
            Group* group = player->GetGroup();
            Companions roster{};
            bool const escortActive = (!group || (group->isLFGGroup() && group->GetMembersCount() == 1)) &&
                player->GetQuestStatus(42120) == QUEST_STATUS_INCOMPLETE && !player->GetQuestRewardStatus(42120) &&
                step >= 1 && step <= 10 && (_escortPartyStarted || step >= 2) &&
                !player->GetQuestObjectiveData(42120, 106357);
            if (escortActive)
            {
                uint32 section = step <= 3 ? 0 : step == 4 ? 1 : step < 9 ? 2 : 3;
                for (uint32 i = 0; i < roster.size(); ++i)
                {
                    if (section == 2 && _prisonCompanionDead[i])
                        continue;
                    ObjectGuid guid = _companionActors[section][i];
                    Creature* actor = guid.IsEmpty() ? nullptr : instance->GetCreature(guid);
                    if (actor && actor->IsInWorld() && !actor->IsPreDelete() && (actor->IsAlive() || step >= 9) &&
                        player->InSamePhase(actor) && !player->IsHostileTo(actor))
                        roster[i] = guid;
                }
            }

            // The camp teleports a solo player directly. Use a distinct Party
            // GUID subtype and keep that roster while the next phase loads.
            ObjectGuid standaloneParty;
            bool const existingParty = _partyOwner == player->GetGUID() && !_standaloneParty.IsEmpty();
            if (!group && escortActive && (existingParty || roster != Companions{}))
                standaloneParty = ObjectGuid::Create<HighGuid::Party>(instance->GetInstanceId(), 1);

            if (_partyRoster != roster || _partyOwner != player->GetGUID() || _standaloneParty != standaloneParty)
            {
                ObjectGuid previousStandaloneParty = _standaloneParty;
                bool sendRoster = _partyRoster != roster || previousStandaloneParty != standaloneParty;
                _partyOwner = player->GetGUID();
                _partyRoster = roster;
                _standaloneParty = standaloneParty;
                _partyHealth = {};
                if (!previousStandaloneParty.IsEmpty() && standaloneParty.IsEmpty())
                    SilverHandParty::ClearStandaloneRoster(player, previousStandaloneParty);
                if (sendRoster)
                {
                    if (group)
                        group->SendUpdateToPlayer(_partyOwner);
                    else if (!standaloneParty.IsEmpty() && SilverHandParty::SendStandaloneRoster(player))
                        TC_LOG_INFO("scripts", "Silver Hand: sent solo companion roster for instance %u at step %u with %u companions",
                            instance->GetInstanceId(), step, uint32(std::count_if(roster.begin(), roster.end(), [](ObjectGuid const& guid) { return !guid.IsEmpty(); })));
                }
            }

            auto companions = SilverHandParty::GetCompanions(player);
            AssistCompanionCombat(player, companions, step);
            for (uint32 i = 0; i < companions.size(); ++i)
                if (Creature* actor = companions[i])
                {
                    std::pair<int32, int32> health{int32(actor->GetHealth()), int32(actor->GetMaxHealth())};
                    if (_partyHealth[i] == health)
                        continue;
                    _partyHealth[i] = health;

                    WorldPackets::Party::PartyMemberStatseUpdate update;
                    update.MemberState.GUID = actor->GetGUID();
                    update.MemberState.Status = MEMBER_STATUS_ONLINE | (actor->IsAlive() ? 0 : MEMBER_STATUS_DEAD);
                    update.MemberState.CurrentHealth = health.first;
                    update.MemberState.MaxHealth = health.second;
                    player->SendDirectMessage(update.Write());
                }
        }

        static bool IsEscortOpponent(Unit const* unit, uint32 step)
        {
            if (!unit || !unit->IsCreature())
                return false;
            switch (unit->GetEntry())
            {
                case 106578: // Flesh Spawn
                case 106579: // Masterless Faceless One
                case 106580: // Faceless Corruptor
                    return step == 1 || step == 2 || step == 4 || step == 5;
                case 106624: // G'norz the Crazed
                    return step == 2;
                case 106669: // Horrific Aberration
                    return step == 5;
                default:
                    return false;
            }
        }

        void AssistCompanionCombat(Player* player, std::array<Creature*, SilverHandParty::CompanionCount> const& companions, uint32 step)
        {
            if (step == 7)
            {
                Creature* travard = companions[0];
                Creature* mordoth = _prisonMordoth.IsEmpty() ? nullptr : instance->GetCreature(_prisonMordoth);
                if (travard && travard->IsAlive() && mordoth && mordoth->IsAlive() && mordoth->IsAIEnabled &&
                    !mordoth->getVictim() && mordoth->IsWithinDistInMap(travard, 70.0f) &&
                    mordoth->IsWithinLOSInMap(travard) && mordoth->IsValidAttackTarget(travard))
                    mordoth->AI()->AttackStart(travard);
                return;
            }
            if (step != 1 && step != 2 && step != 4 && step != 5 && step != 9)
                return;

            for (Creature* actor : companions)
            {
                if (!actor || !actor->IsAlive() || !actor->IsAIEnabled || !actor->GetCharmerGUID().IsEmpty() ||
                    actor->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CASTING))
                    continue;
                if (Unit const* victim = actor->getVictim(); victim && victim->IsAlive() && victim->IsInWorld())
                    continue;

                auto attack = [actor](Unit* target)
                {
                    if (!target || !target->IsAlive() || !target->IsInWorld() || !actor->IsWithinDistInMap(target, 70.0f) ||
                        !actor->IsWithinLOSInMap(target) || !actor->IsValidAttackTarget(target))
                        return false;
                    actor->AI()->AttackStart(target);
                    return actor->getVictim() == target;
                };

                if (step == 9)
                {
                    for (ObjectGuid const& guid : _ritualEnemies)
                        if (attack(instance->GetCreature(guid)))
                            break;
                    continue;
                }

                Unit* opponent = player->getAttackerForHelper();
                if (IsEscortOpponent(opponent, step) && attack(opponent))
                    continue;
                for (Creature* ally : companions)
                    if (ally && ally->IsAlive())
                    {
                        opponent = ally->getAttackerForHelper();
                        if (IsEscortOpponent(opponent, step) && attack(opponent))
                            break;
                    }
            }
        }

        void OnPlayerEnter(Player* player) override
        {
            slaghammer.Rejoin(player);
            _finaleAttempts = 0;
            _finaleRetryTimer = 0;
        }

        void OnPlayerLeave(Player* player) override
        {
            if (Creature* bird = instance->GetCreature(_campHippogryph))
                if (TempSummon* summon = bird->ToTempSummon(); summon && summon->GetSummonerGUID() == player->GetGUID())
                    summon->UnSummon();
            if (_partyOwner != player->GetGUID())
                return;
            bool hadCompanions = _partyRoster != Companions{};
            ObjectGuid standaloneParty = _standaloneParty;
            _partyOwner.Clear();
            _partyRoster = {};
            _standaloneParty.Clear();
            if (!standaloneParty.IsEmpty())
                SilverHandParty::ClearStandaloneRoster(player, standaloneParty);
            if (Group* group = player->GetGroup(); group && hadCompanions)
                group->SendUpdateToPlayer(player->GetGUID());
        }

        bool IsEntranceOpen() const
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() >= 2;
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            if (object->GetEntry() == 251349 && object->GetDBTableGUIDLow() == SilverHandFirstPath::EntranceBlockerSpawn && IsEntranceOpen())
            {
                object->SetGoState(GO_STATE_ACTIVE);
                object->SetPhaseMask(2, false);
            }
        }

        void OnCreatureCreate(Creature* creature) override
        {
            if (creature->GetEntry() == 114242 && creature->GetPhases().count(7003))
                _companionActors[3][3] = creature->GetGUID();

            uint64 spawn = creature->GetDBTableGUIDLow();
            if (spawn == 362044 && creature->GetEntry() == 106719)
                _prisonMordoth = creature->GetGUID();
            if (spawn == 362048 && creature->GetEntry() == 106777)
            {
                _ritualTravard = creature->GetGUID();
                _finaleAttempts = 0;
            }
            if (!_ritualTravard.IsEmpty() && (creature->GetEntry() == 106578 || creature->GetEntry() == 106580 || creature->GetEntry() == 106719))
                if (TempSummon* waveEnemy = creature->ToTempSummon(); waveEnemy && waveEnemy->GetSummonerGUID() == _ritualTravard)
                {
                    _ritualEnemies.insert(creature->GetGUID());
                    if (creature->GetEntry() == 106719)
                    {
                        _ritualMordoth = creature->GetGUID();
                        _mordothDefeated = false;
                        _mordothBound = false;
                        _finaleAttempts = 0;
                    }
                }
            for (uint32 section = 0; section < _companionActors.size(); ++section)
                for (uint32 i = 0; i < SilverHandParty::CompanionCount; ++i)
                    if (spawn && spawn == CompanionSpawns[section][i])
                        _companionActors[section][i] = creature->GetGUID();

            switch (creature->GetEntry())
            {
                case 106094:
                    if (creature->GetDBTableGUIDLow() == SilverHandFirstPath::EntranceWallVisualSpawn && IsEntranceOpen())
                    {
                        creature->RemoveAura(200181);
                        creature->RemoveAura(204891);
                    }
                    if (creature->HasAura(211502))
                        creature->SetVisible(false);
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);
            if (creature->GetGUID() == _campHippogryph)
                _campHippogryph.Clear();
            _ritualEnemies.erase(creature->GetGUID());
            for (auto& actors : _companionActors)
                for (ObjectGuid& guid : actors)
                    if (guid == creature->GetGUID())
                        guid.Clear();
        }

        WorldLocation loc_res_pla;

        void CreatureDies(Creature* creature, Unit* /*killer*/) override
        {
            _ritualEnemies.erase(creature->GetGUID());
            if (creature->GetGUID() == _ritualMordoth)
            {
                _mordothDefeated = true;
                _finaleAttempts = 0;
            }
            for (uint32 i = 1; i < SilverHandParty::CompanionCount; ++i)
                if (_companionActors[2][i] == creature->GetGUID())
                    _prisonCompanionDead[i] = true;
            SilverHandFirstFight::DeliverDeath(creature);
        }

        WorldLocation* GetClosestGraveYard(float x, float y, float z) override
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (scenario && scenario->GetScenarioId() == 1037)
            {
                // Keep the outdoor start until actual49022 accepts tomb entry.
                // Only49058 at6->7 acknowledges the passage into Zakajz's prison.
                uint32 step = scenario->GetCurrentStep();
                uint32 safeId = step < 4 ? 5339 : step < 7 ? 5335 : 5705;
                WorldSafeLocsEntry const* safe = sWorldSafeLocsStore.LookupEntry(safeId);
                if (!safe || safe->ID != safeId || safe->MapID != 1539 || !(safe->Loc.X || safe->Loc.Y || safe->Loc.Z) ||
                    !MapManager::IsValidMapCoord(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f))
                {
                    TC_LOG_ERROR("scripts", "Stromkar graveyard: invalid native WorldSafeLocs %u for instance %u", safeId, instance->GetInstanceId());
                    return nullptr;
                }
                loc_res_pla.WorldRelocate(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f);
                return &loc_res_pla;
            }
            if (scenario && scenario->GetScenarioId() == 991 && scenario->GetCurrentStep() >= 2)
            {
                // Native48121 acknowledges actual tomb entry at1->2. Only the
                // final passage guard's48393 at6->7 unlocks the prison checkpoint.
                uint32 safeId = scenario->GetCurrentStep() < 7 ? 5335 : 5351;
                WorldSafeLocsEntry const* safe = sWorldSafeLocsStore.LookupEntry(safeId);
                if (!safe || safe->ID != safeId || safe->MapID != 1539 || !(safe->Loc.X || safe->Loc.Y || safe->Loc.Z) ||
                    !MapManager::IsValidMapCoord(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f))
                {
                    TC_LOG_ERROR("scripts", "Shadow graveyard: invalid native WorldSafeLocs %u for instance %u", safeId, instance->GetInstanceId());
                    return nullptr;
                }
                loc_res_pla.WorldRelocate(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f);
                return &loc_res_pla;
            }
            if (scenario && scenario->GetScenarioId() == 1092)
            {
                // 50766 admits the crypt,50897 the prison. After50912 the
                // escape barrier closes behind the party; recover upstairs.
                uint32 step = scenario->GetCurrentStep();
                uint32 safeId = step < 2 ? 5488 : step >= 5 && step < 7 ? 5694 : 5693;
                WorldSafeLocsEntry const* safe = sWorldSafeLocsStore.LookupEntry(safeId);
                if (!safe || safe->ID != safeId || safe->MapID != 1539 || !(safe->Loc.X || safe->Loc.Y || safe->Loc.Z) ||
                    !MapManager::IsValidMapCoord(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f))
                {
                    TC_LOG_ERROR("scripts", "Silver Hand graveyard: invalid native WorldSafeLocs %u for instance %u", safeId, instance->GetInstanceId());
                    return nullptr;
                }
                loc_res_pla.WorldRelocate(1539, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f);
                return &loc_res_pla;
            }
            // Other1539 scenarios retain their existing general safe location.
            loc_res_pla.WorldRelocate(1539, x, y, z);

            uint32 graveyardId = 5281;

            if (graveyardId)
            {
                if (WorldSafeLocsEntry const* gy = sWorldSafeLocsStore.LookupEntry(graveyardId))
                {
                    loc_res_pla.WorldRelocate(gy->MapID, gy->Loc.X, gy->Loc.Y, gy->Loc.Z);
                }
            }
            return &loc_res_pla;
        }
        
        void DispatchFinale()
        {
            _finaleRetryTimer = 1000;
            if ((_finaleSpoken && (_mordothBound || _mordothDefeated)) || _finaleAttempts >= 30)
                return;

            bool hasParticipant = false;
            for (auto const& reference : instance->GetPlayers())
            {
                Player* player = reference.getSource();
                if (player && player->IsInWorld() && player->CanContact() && player->getClass() == CLASS_PALADIN &&
                    player->GetQuestStatus(42120) == QUEST_STATUS_INCOMPLETE && !player->GetQuestRewardStatus(42120))
                {
                    hasParticipant = true;
                    break;
                }
            }
            if (!hasParticipant)
                return;

            if (!_finaleSpoken)
            {
                Creature* travard = _ritualTravard.IsEmpty() ? nullptr : instance->GetCreature(_ritualTravard);
                if (travard && travard->IsInWorld() && !travard->IsPreDelete() && travard->IsAlive() && travard->IsAIEnabled)
                {
                    _finaleSpoken = true;
                    travard->AI()->Talk(3);
                }
            }

            int32 spellResult = -1;
            if (!_mordothDefeated && !_mordothBound)
            {
                Creature* mordoth = _ritualMordoth.IsEmpty() ? nullptr : instance->GetCreature(_ritualMordoth);
                if (mordoth && mordoth->IsInWorld() && !mordoth->IsPreDelete() && mordoth->IsAlive())
                {
                    SpellCastResult result = mordoth->CastSpell(mordoth, 215260);
                    mordoth->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_ATTACKABLE_1);
                    spellResult = int32(result);
                    _mordothBound = result == SPELL_CAST_OK;
                }
            }

            if (_finaleSpoken && (_mordothBound || _mordothDefeated))
                return;

            ++_finaleAttempts;
            if (_finaleAttempts == 1 || _finaleAttempts == 30)
                TC_LOG_WARN("scripts", "Silver Hand finale: instance %u, Travard speech %s, Mordoth %s, Blinding Light result %d, attempt %u/30",
                    instance->GetInstanceId(), _finaleSpoken ? "delivered" : "waiting",
                    _mordothDefeated ? "dead" : _mordothBound ? "bound" : _ritualMordoth.IsEmpty() ? "unregistered" : "waiting",
                    spellResult, uint32(_finaleAttempts));
        }


        void onScenarionNextStep(uint32 newStep) override
        {
            // This map also hosts the Priest and Warrior artifact scenarios.
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1092)
                return;

            if (newStep == 8)
            {
                Map::PlayerList const &PlList = instance->GetPlayers();
                if (PlList.isEmpty())
                    return;
                
                for (Map::PlayerList::const_iterator i = PlList.begin(); i != PlList.end(); ++i)
                {
                    Player* player = i->getSource();
                    if (!player || !player->CanContact())
                        continue;

                    if (Creature* travar = player->FindNearestCreature(106676, 70.0f, true))
                    {
                        travar->AI()->DoAction(true);
                        break;
                    }
                }
            }
            if (newStep == 10 && scenario->GetCurrentStep() == 10)
                DispatchFinale();
        }
    };
};

class npc_slaghammer_handoff : public CreatureScript
{
public:
    npc_slaghammer_handoff() : CreatureScript("npc_slaghammer_handoff") { }
    CreatureAI* GetAI(Creature* creature) const override { return new SlaghammerHandoff::AI(creature); }
};

void AddSC_instance_silver_hand()
{
    new instance_silver_hand();
    new npc_slaghammer_handoff();
}
