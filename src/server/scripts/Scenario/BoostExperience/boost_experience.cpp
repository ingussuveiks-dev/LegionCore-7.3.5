/*
 * Level 100 character boost tutorial (Legion, client 7.3.5).
 *
 * The client ships the class-specific scenarios and both faction gunship
 * maps, but the original server-side passengers and encounter controller
 * are not part of the public 7.3.5 database.  Keep the scenario criteria in
 * DB2 and supply only the missing server-controlled actors and waves here.
 */

#include <algorithm>
#include <cmath>
#include <mutex>

#include "ScriptMgr.h"
#include "Creature.h"
#include "InstanceScript.h"
#include "Player.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Transport.h"
#include "GameObjectModel.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Vehicle.h"
#include "QuestData.h"
#include "CharacterService.h"
#include "BoostDeparture.h"
#include "LFGMgr.h"

namespace BoostExperience
{
enum Maps : uint32
{
    MAP_ALLIANCE = 1554,
    MAP_HORDE    = 1557
};

enum GameObjects : uint32
{
    GO_DAWN_BLADE = 246606,
    GO_WARBRINGER = 246607
};

enum Creatures : uint32
{
    NPC_ALLIANCE_TRAINER = 100448,
    NPC_HORDE_TRAINER    = 105317,
    NPC_ALLIANCE_EXIT    = 107543,
    NPC_HORDE_EXIT       = 112565,
    NPC_ALLIANCE_SPAR    = 109010,
    NPC_HORDE_SPAR       = 111995,

    NPC_TRAINING_DUMMY   = 107104,
    NPC_ARCANE_CONSTRUCT = 108478,

    NPC_LEGION_IMP       = 102658,
    NPC_LEGION_INFERNAL  = 112639,
    NPC_LEGION_BAT       = 111776
};

enum Spells : uint32
{
    SPELL_START_TRAINING = 219615,
    SPELL_LEAVE_TUTORIAL = 219912,
    SPELL_LESSON_FIREBALL = 209368,
    SPELL_DIVINE_SHIELD = 642,
    SPELL_FROST_NOVA = 122,
    SPELL_HEX = 51514
};

// CreatureTemplateWDB 112639 also lists 11686, its invisible display.
constexpr uint32 FelblazeInfernalDisplay = 62196;

enum Criteria : uint32
{
    CRITERIA_SPAR_COMPLETE = 48772,
    CRITERIA_CONSTRUCTS_DESTROYED = 50571,
    CRITERIA_FREEZING_ROOTS = 52062
};

enum InstanceData : uint32
{
    DATA_SPAR_SURRENDER = 1,
    DATA_HEX_TARGET,
    DATA_TRAINEE
};

enum class CombatStage : uint8
{
    None,
    OneOpponent,
    TwoOpponents,
    LegionAttack,
    Exit
};

constexpr CombatStage GetCombatStage(uint32 step, uint32 stepCount)
{
    if (stepCount < 4)
        return CombatStage::None;
    if (step == stepCount - 4)
        return CombatStage::OneOpponent;
    if (step == stepCount - 3)
        return CombatStage::TwoOpponents;
    if (step == stepCount - 2)
        return CombatStage::LegionAttack;
    return step >= stepCount - 1 ? CombatStage::Exit : CombatStage::None;
}

constexpr bool ShouldSparringOpponentSurrender(uint64 health, uint64 maxHealth, uint32 damage)
{
    return damage && (damage >= health || uint64(health - damage) * 100 <= uint64(maxHealth) * 15);
}

static_assert(GetCombatStage(9, 14) == CombatStage::None, "Ability lesson must precede combat");
static_assert(GetCombatStage(10, 14) == CombatStage::OneOpponent, "First opponent must spawn alone");
static_assert(GetCombatStage(11, 14) == CombatStage::TwoOpponents, "Second wave has two opponents");
static_assert(GetCombatStage(12, 14) == CombatStage::LegionAttack, "Legion attacks after sparring");
static_assert(GetCombatStage(13, 14) == CombatStage::Exit, "Exit follows the Legion attack");
static_assert(ShouldSparringOpponentSurrender(100, 100, 1000), "A one-shot hit must surrender");
static_assert(ShouldSparringOpponentSurrender(100, 100, 85), "The threshold hit must surrender");
static_assert(!ShouldSparringOpponentSurrender(100, 100, 84), "Early damage must not surrender");
static_assert(!ShouldSparringOpponentSurrender(10, 100, 0), "Zero damage must not surrender");
static_assert(ShouldSparringOpponentSurrender(10000, 10000, 20000), "Scaled lethal damage must surrender");
static_assert(!ShouldSparringOpponentSurrender(5000000000ULL, 5000000000ULL, 1), "Health must not truncate to 32 bits");

CreatureAI* CreateBoostSparringAI(Creature* creature);

struct BoostDeckDefenderAI : public ScriptedAI
{
    BoostDeckDefenderAI(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

bool IsAppliedLessonHex(Player const* player, Unit const* target)
{
    if (!player || !target || !player->IsAlive() || !target->IsAlive() || !player->GetTransport() ||
        player->GetTransport() != target->GetTransport() || player->GetMap() != target->GetMap())
        return false;

    InstanceScript const* instance = player->GetInstanceScript();
    return instance && instance->GetGuidData(DATA_TRAINEE) == player->GetGUID() &&
        instance->GetGuidData(DATA_HEX_TARGET) == target->GetGUID() && target->HasAura(SPELL_HEX, player->GetGUID());
}

struct BoostHexTargetAI : ScriptedAI
{
    explicit BoostHexTargetAI(Creature* creature) : ScriptedAI(creature) { }

    void AttackStart(Unit*) override { }
    void UpdateAI(uint32) override { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (spell->Id == SPELL_HEX && IsAppliedLessonHex(player, me))
            if (Scenario* scenario = sScenarioMgr->GetScenario(me->GetInstanceId()))
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_CAST_SPELL, SPELL_HEX, 0, 0, me, player);
    }
};

class achievement_boost_lesson_hex : public AchievementCriteriaScript
{
public:
    achievement_boost_lesson_hex() : AchievementCriteriaScript("achievement_boost_lesson_hex") { }

    bool OnCheck(Player* player, Unit* target) override { return IsAppliedLessonHex(player, target); }
};

// WorldSafeLocs 5219 and 5752 are transport-local boost spawn positions.
Position const AllianceDeck = { 11.1372f, -0.363736f, 20.6586f, 2.937f };
Position const HordeDeck    = { 0.720768f, 1.68496f, 34.501f, 6.2787f };

uint32 GetScenarioFor(Player const* player)
{
    switch (player->getClass())
    {
        case CLASS_PALADIN:      return 1073;
        case CLASS_HUNTER:       return player->GetSpecializationId() == 255 ? 1214 : 1083;
        case CLASS_WARLOCK:      return 1084;
        case CLASS_PRIEST:       return 1090;
        case CLASS_SHAMAN:       return player->GetSpecializationId() == 263 ? 1182 : 1091;
        case CLASS_WARRIOR:      return 1093;
        case CLASS_DEATH_KNIGHT: return 1094;
        case CLASS_MONK:         return 1095;
        case CLASS_DRUID:        return player->GetSpecializationId() == 102 ? 1181 : 1096;
        case CLASS_MAGE:         return 1132;
        case CLASS_ROGUE:        return 1133;
        default:                 return 0;
    }
}

uint8 GetFirstTargetLesson(uint32 scenarioId)
{
    // The opening lessons for these scenarios summon a pet, enter a form or
    // prepare a weapon before the first target-based ability is introduced.
    switch (scenarioId)
    {
        case 1083: // Beast Mastery Hunter: Call Pet
        case 1084: // Affliction Warlock: Summon Voidwalker
        case 1094: // Unholy Death Knight: Raise Dead
        case 1132: // Frost Mage: Summon Water Elemental
        case 1181: // Balance Druid: Moonkin Form
        case 1182: // Enhancement Shaman: Flametongue
        case 1214: // Survival Hunter: Call Pet
            return 2;
        case 1096: // Feral Druid: Cat Form, then Prowl
        case 1133: // Assassination Rogue: Deadly Poison, then Stealth
            return 3;
        default:
            return 1;
    }
}

bool HasLessonCriterion(CriteriaTree const* tree, uint32 type, uint32 asset)
{
    if (!tree)
        return false;
    if (tree->Criteria && tree->Criteria->Entry->Type == type && tree->Criteria->Entry->Asset == asset)
        return true;
    for (CriteriaTree const* child : tree->Children)
        if (HasLessonCriterion(child, type, asset))
            return true;
    return false;
}

bool NeedsArcaneConstructs(CriteriaTree const* tree)
{
    // Native shared AoE completion event; Victory Rush also needs killable
    // targets to earn Victorious, although its lesson has no destroy event.
    return HasLessonCriterion(tree, CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_CONSTRUCTS_DESTROYED) ||
        HasLessonCriterion(tree, CRITERIA_TYPE_CAST_SPELL, 34428);
}

void EnsureDoomguardShard(Player* player, uint32 step)
{
    // The earlier Affliction lessons can consume the last shard. The
    // Doomguard lesson requires one and must remain possible on reconnect.
    if (player && player->getClass() == CLASS_WARLOCK && step == 9 &&
        player->GetPower(POWER_SOUL_SHARDS) < 10)
        player->SetPower(POWER_SOUL_SHARDS, 10);
}

Position Offset(Position const& base, float x, float y, float z = 0.0f, float orientation = 0.0f)
{
    // CUSTOM placement in the player's starting frame: x is forward, y is
    // left. The faction safe locations face opposite directions on their
    // respective transports; raw shared X/Y offsets put actors in cabins.
    float const facing = base.GetOrientation();
    float const cosine = std::cos(facing);
    float const sine = std::sin(facing);
    return Position(base.GetPositionX() + x * cosine - y * sine,
        base.GetPositionY() + x * sine + y * cosine,
        base.GetPositionZ() + z, Position::NormalizeOrientation(facing + orientation));
}

bool PreparePassengerPosition(Transport* transport, Position& position, bool grounded)
{
    // The native safe location is one point on a curved/sloping deck. Copying
    // its Z to every offset buries Horde entourage feet by up to 0.36 yards.
    // Resolve standing actors against this ship, retaining intentional flight.
    if (!grounded)
        return true;
    if (!transport->m_model)
        return false;

    float x, y, z, orientation;
    position.GetPosition(x, y, z, orientation);
    transport->CalculatePassengerPosition(x, y, z, &orientation);
    float floor = transport->m_model->getHeight(x, y, z + 2.0f, 5.0f, transport->GetPhases(), false);
    if (!std::isfinite(floor))
        return false;
    transport->CalculatePassengerOffset(x, y, floor, &orientation);
    position.Relocate(x, y, floor, orientation);
    return true;
}
}

using namespace BoostExperience;

class instance_boost_experience : public InstanceMapScript
{
public:
    instance_boost_experience(char const* name, uint32 mapId, bool alliance) :
        InstanceMapScript(name, mapId), _alliance(alliance) { }

    struct instance_boost_experience_InstanceScript : public InstanceScript
    {
        instance_boost_experience_InstanceScript(InstanceMap* map, bool alliance) :
            InstanceScript(map), _alliance(alliance), _setupTimer(500), _setupComplete(false),
            _visibilityTimer(0), _lastCombatStep(0xFF), _exitSpawned(false) { }

        bool _alliance;
        uint32 _setupTimer;
        bool _setupComplete;
        bool _foreignScenarioReported = false;
        bool _arrivalBarsPending = false;
        uint32 _visibilityTimer;
        uint32 _practiceTargetEntry = 0;
        uint8 _lastCombatStep;
        bool _exitSpawned;
        ObjectGuid _transportGuid;
        ObjectGuid _trainerGuid;
        ObjectGuid _traineeGuid;
        ObjectGuid _practiceTargetGuid;
        WorldLocation _graveyard;
        std::vector<ObjectGuid> _passengerGuids;
        std::vector<ObjectGuid> _defenderGuids;
        std::vector<ObjectGuid> _sparringGuids;
        std::vector<ObjectGuid> _creditedSparringGuids;
        std::vector<ObjectGuid> _yieldedSparringGuids;
        std::vector<ObjectGuid> _pendingCombatGuids;
        std::vector<ObjectGuid> _legionGuids;
        std::map<ObjectGuid, ObjectGuid> _combatTargets;
        uint32 _defenderTimer = 0;
        uint32 _secondWaveTimer = 0;
        uint32 _constructStep = uint32(-1);
        uint32 _constructRetryTimer = 0;
        bool _constructCredit = false;
        std::vector<ObjectGuid> _constructGuids;
        std::vector<ObjectGuid> _deadConstructGuids;

        bool IsActiveSparringOpponent(ObjectGuid guid) const
        {
            if (std::find(_sparringGuids.begin(), _sparringGuids.end(), guid) == _sparringGuids.end() ||
                std::find(_creditedSparringGuids.begin(), _creditedSparringGuids.end(), guid) != _creditedSparringGuids.end())
                return false;

            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario)
                return false;

            CombatStage stage = GetCombatStage(scenario->GetCurrentStep(), scenario->GetStepCount(false));
            return (stage == CombatStage::OneOpponent && _sparringGuids.size() == 1) ||
                (stage == CombatStage::TwoOpponents && _sparringGuids.size() == 2);
        }

        void OnCreatureDamageTaken(Creature* creature, Unit* attacker, uint32& damage) override
        {
            if (!creature)
                return;

            ObjectGuid guid = creature->GetGUID();
            if (guid == GetGuidData(DATA_HEX_TARGET))
            {
                damage = 0;
                return;
            }
            if (std::find(_constructGuids.begin(), _constructGuids.end(), guid) != _constructGuids.end())
            {
                // Real, killable lesson actors. Only the trainee and their
                // pets/guardians may finish this personal exercise.
                if (!attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != GetPlayer())
                    damage = 0;
                return;
            }
            if (std::find(_yieldedSparringGuids.begin(), _yieldedSparringGuids.end(), guid) != _yieldedSparringGuids.end())
            {
                damage = 0;
                return;
            }

            if (!IsActiveSparringOpponent(guid))
                return;

            // Sparring is completed by the trainee or their pet. Damage from
            // deck actors or unrelated summons must not advance the lesson.
            if (!attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != GetPlayer())
            {
                damage = 0;
                return;
            }

            // The player can exceed the opponent's entire health pool with a
            // single spell. Clamp that hit before Unit::DealDamage can kill it.
            // Use the same target-relative health as Unit::DealDamage. The
            // unscaled template health can be much larger for level-100 players.
            if (!ShouldSparringOpponentSurrender(creature->GetHealth(attacker), creature->GetMaxHealth(attacker), damage))
                return;

            TC_LOG_INFO("scripts", "Boost tutorial opponent %s surrendered to %s: health %llu/%llu, final damage %u",
                guid.ToString().c_str(), attacker->GetGUID().ToString().c_str(),
                static_cast<unsigned long long>(creature->GetHealth(attacker)),
                static_cast<unsigned long long>(creature->GetMaxHealth(attacker)), damage);
            damage = 0;
            _yieldedSparringGuids.push_back(guid);
            creature->RemoveAllAuras();
            creature->CombatStop(true);
            creature->SetReactState(REACT_PASSIVE);
            creature->setFaction(35);
            creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            creature->SetStandState(UNIT_STAND_STATE_KNEEL);
            creature->MonsterSay("I yield!", LANG_UNIVERSAL, ObjectGuid::Empty);
            creature->DespawnOrUnsummon(5000);
            SetGuidData(DATA_SPAR_SURRENDER, guid);
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            if (type == DATA_TRAINEE)
                return _traineeGuid;
            if (type == DATA_HEX_TARGET && _practiceTargetEntry && _practiceTargetEntry != NPC_TRAINING_DUMMY)
                return _practiceTargetGuid;
            return InstanceScript::GetGuidData(type);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            if (type != DATA_SPAR_SURRENDER || !IsActiveSparringOpponent(guid))
                return;

            Player* player = GetPlayer();
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!player || !scenario)
                return;

            uint32 step = scenario->GetCurrentStep();

            _creditedSparringGuids.push_back(guid);
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_SPAR_COMPLETE);
            TC_LOG_INFO("scripts", "Boost tutorial credited sparring opponent %s for %s at step %u",
                guid.ToString().c_str(), player->GetName(), step);
        }

        void CreatureDies(Creature* creature, Unit* killer) override
        {
            if (!creature)
                return;

            if (HandleConstructDeath(creature, killer))
                return;

            if (IsActiveSparringOpponent(creature->GetGUID()))
            {
                TC_LOG_ERROR("scripts", "Boost tutorial sparring opponent %s died before surrender; crediting fallback",
                    creature->GetGUID().ToString().c_str());
                SetGuidData(DATA_SPAR_SURRENDER, creature->GetGUID());
                return;
            }

            bool const legionAttacker = std::find(_legionGuids.begin(), _legionGuids.end(), creature->GetGUID()) != _legionGuids.end();
            bool const deckDefender = _defenderTimer &&
                std::find(_defenderGuids.begin(), _defenderGuids.end(), creature->GetGUID()) != _defenderGuids.end();
            if (legionAttacker || deckDefender)
                TC_LOG_INFO("scripts", "Boost tutorial deck %s %u died at local Z %.3f (killer entry %u)",
                    legionAttacker ? "attacker" : "defender", creature->GetEntry(),
                    creature->m_movementInfo.transport.Pos.GetPositionZ(), killer ? killer->GetEntry() : 0);

            if (!legionAttacker)
                return;

            // Allies can finish Legion attackers. Their kills still count for
            // the player's defense objective; player and pet kills are already
            // credited by the normal kill path.
            if (killer && !creature->GetLootRecipient() &&
                std::find(_defenderGuids.begin(), _defenderGuids.end(), killer->GetGUID()) != _defenderGuids.end())
                if (Player* player = GetPlayer())
                    player->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, creature->GetEntry(), 1, 0, creature, true);
        }

        Position const& Deck() const { return _alliance ? AllianceDeck : HordeDeck; }
        uint32 TransportEntry() const { return _alliance ? GO_DAWN_BLADE : GO_WARBRINGER; }

        Player* GetPlayer() const
        {
            Map::PlayerList const& players = instance->GetPlayers();
            if (players.isEmpty())
                return nullptr;

            return players.begin()->getSource();
        }

        Transport* GetGunship()
        {
            if (!_transportGuid.IsEmpty())
                if (GameObject* object = instance->GetGameObject(_transportGuid))
                    return object->ToTransport();

            if (GameObject* object = GetGameObjectByEntry(TransportEntry()))
                return object->ToTransport();

            return nullptr;
        }

        WorldLocation* GetClosestGraveYard(float /*x*/, float /*y*/, float /*z*/) override
        {
            Transport* transport = GetGunship();
            if (!transport)
                return nullptr;

            Position const& deck = Deck();
            float x = deck.GetPositionX();
            float y = deck.GetPositionY();
            float z = deck.GetPositionZ();
            float orientation = deck.GetOrientation();
            transport->CalculatePassengerPosition(x, y, z, &orientation);
            _graveyard.WorldRelocate(instance->GetId(), x, y, z, orientation);
            return &_graveyard;
        }

        TempSummon* SummonPassenger(Transport* transport, uint32 entry, Position const& position,
            Unit* summoner = nullptr, TempSummonType type = TEMPSUMMON_MANUAL_DESPAWN, uint32 duration = 0, bool grounded = true)
        {
            Position spawnPosition = position;
            if (!PreparePassengerPosition(transport, spawnPosition, grounded))
            {
                TC_LOG_ERROR("scripts", "Boost tutorial passenger %u has no supporting deck on transport %s at local %.3f %.3f %.3f",
                    entry, transport->GetGUID().ToString().c_str(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ());
                return nullptr;
            }
            TempSummon* passenger = transport->SummonPassenger(entry, spawnPosition, type, nullptr, duration, summoner);
            if (!passenger)
            {
                TC_LOG_ERROR("scripts", "Boost tutorial failed to summon passenger %u on transport %s",
                    entry, transport->GetGUID().ToString().c_str());
                return nullptr;
            }

            // Transport::SummonPassenger registers runtime summons as static
            // passengers. Moving transports may unload that collection when
            // their current grid is considered inactive, even while a player
            // is attached to the transport. The scenario then remains active
            // but its trainer, dummies and entourage all disappear. Move the
            // summon to the regular passenger collection, which is retained
            // for the lifetime of the runtime summon.
            transport->RemovePassenger(passenger);
            transport->AddPassenger(passenger);
            passenger->m_movementInfo.transport.Pos.Relocate(spawnPosition);
            passenger->m_movementInfo.transport.VehicleSeatIndex = -1;
            _passengerGuids.push_back(passenger->GetGUID());

            // Instance transports do not inherit the player's phase set.  A
            // boost character usually has Legion intro phases, so passengers
            // created with the transport's empty phase set existed server-side
            // but were invisible to the player.
            if (Player* player = GetPlayer())
            {
                passenger->SetPhaseMask(player->GetPhaseMask(), false);
                passenger->SetPhaseId(player->GetPhases(), false);
                passenger->setIgnorePhaseIdCheck(true);
                passenger->UpdateObjectVisibility();
            }

            return passenger;
        }

        void SpawnStaticPassengers(Transport* transport, Player const& trainee)
        {
            Position const& deck = Deck();
            uint32 trainer = _alliance ? NPC_ALLIANCE_TRAINER : NPC_HORDE_TRAINER;
            uint32 allianceEntourage[] = { 95093, 105628, 107953, 107541 };
            uint32 hordeEntourage[] = { 112038, 112002, 112026, 112025 };
            uint32 const* entourage = _alliance ? allianceEntourage : hordeEntourage;

            if (TempSummon* creature = SummonPassenger(transport, trainer, Offset(deck, 5.0f, 0.0f, 0.0f, 3.14f)))
            {
                creature->SetReactState(REACT_PASSIVE);
                // Transport summons enter the map later. Their AI is created in AddToWorld.
                _trainerGuid = creature->GetGUID();
                _traineeGuid = trainee.GetGUID();
                _defenderGuids.push_back(_trainerGuid);
            }

            uint8 index = 0;
            for (uint8 entourageIndex = 0; entourageIndex < 4; ++entourageIndex)
            {
                uint32 entry = entourage[entourageIndex];
                if (TempSummon* creature = SummonPassenger(transport, entry,
                    Offset(deck, 8.0f, -6.0f + 4.0f * index++, 0.0f, 3.14f)))
                {
                    creature->SetReactState(REACT_PASSIVE);
                    _defenderGuids.push_back(creature->GetGUID());
                }
            }
        }

        void ClearConstructWave()
        {
            for (ObjectGuid const& guid : _constructGuids)
            {
                if (Creature* construct = instance->GetCreature(guid))
                    construct->DespawnOrUnsummon();
                _passengerGuids.erase(std::remove(_passengerGuids.begin(), _passengerGuids.end(), guid), _passengerGuids.end());
            }
            _constructGuids.clear();
            _deadConstructGuids.clear();
        }

        void SetArcaneConstructsForStep(Player* player, uint32 step, uint8 stepCount)
        {
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            CriteriaTree const* tree = scenario ? sAchievementMgr->GetCriteriaTree(scenario->GetScenarioCriteriaByStep(step)) : nullptr;
            bool wanted = player && step > 0 && stepCount >= 5 && step < uint32(stepCount - 4) && NeedsArcaneConstructs(tree);
            if (_constructStep != step || !wanted)
            {
                ClearConstructWave();
                _constructCredit = false;
                _constructRetryTimer = 0;
                _constructStep = step;
            }
            if (!wanted)
                return;
            if (_constructGuids.size() == 3)
            {
                if (!_constructRetryTimer)
                    _constructRetryTimer = 1000;
                return;
            }

            Transport* transport = GetGunship();
            if (!transport)
            {
                _constructRetryTimer = 1000;
                return;
            }

            // CUSTOM three-target cluster within Multi-Shot/other AoE range,
            // on the lesson deck. No retail spawn count/coordinates are known.
            Position const poses[] = { Offset(Deck(), 4.0f, -7.0f), Offset(Deck(), 6.0f, -7.0f), Offset(Deck(), 5.0f, -10.0f) };
            while (_constructGuids.size() < 3)
            {
                TempSummon* construct = SummonPassenger(transport, NPC_ARCANE_CONSTRUCT, poses[_constructGuids.size()], nullptr,
                    TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000);
                if (!construct)
                {
                    _constructRetryTimer = 1000;
                    return;
                }
                construct->setFaction(14);
                construct->SetReactState(REACT_PASSIVE);
                construct->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_FLEEING);
                construct->SetControlled(true, UNIT_STATE_ROOT);
                _constructGuids.push_back(construct->GetGUID());
                _visibilityTimer = 500;
                TC_LOG_INFO("scripts", "Boost tutorial construct %s initialized: level %u, template health %llu/%llu, target health %llu/%llu, multiplier %.6f",
                    construct->GetGUID().ToString().c_str(), uint32(construct->getLevel()),
                    static_cast<unsigned long long>(construct->GetHealth()), static_cast<unsigned long long>(construct->GetMaxHealth()),
                    static_cast<unsigned long long>(construct->GetHealth(player)), static_cast<unsigned long long>(construct->GetMaxHealth(player)),
                    construct->GetHealthMultiplierForTarget(player));
            }
            _constructRetryTimer = 1000;
            TC_LOG_INFO("scripts", "Boost tutorial spawned three Arcane Constructs for %s at step %u", player->GetName(), step);
        }

        bool HandleConstructDeath(Creature* creature, Unit* killer)
        {
            ObjectGuid guid = creature->GetGUID();
            auto itr = std::find(_constructGuids.begin(), _constructGuids.end(), guid);
            if (itr == _constructGuids.end())
                return false;
            if (std::find(_deadConstructGuids.begin(), _deadConstructGuids.end(), guid) != _deadConstructGuids.end())
                return true;

            Player* player = GetPlayer();
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!player || !scenario || scenario->GetCurrentStep() != _constructStep)
                return true;
            if (!killer || killer->GetCharmerOrOwnerPlayerOrPlayerItself() != player)
            {
                // Unexpected deaths restart the group without awarding credit.
                ClearConstructWave();
                _constructRetryTimer = 1000;
                return true;
            }

            _deadConstructGuids.push_back(guid);
            if (_constructGuids.size() != 3 || _deadConstructGuids.size() != 3)
                return true;

            uint32 step = _constructStep;
            CriteriaTree const* tree = sAchievementMgr->GetCriteriaTree(scenario->GetScenarioCriteriaByStep(step));
            if (!_constructCredit && HasLessonCriterion(tree, CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_CONSTRUCTS_DESTROYED))
            {
                _constructCredit = true; // Criteria update can synchronously change the step and clear these actors.
                TC_LOG_INFO("scripts", "Boost tutorial credited destroyed Arcane Constructs for %s at step %u", player->GetName(), step);
                player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_CONSTRUCTS_DESTROYED);
            }
            if (scenario->GetCurrentStep() == step)
                _constructRetryTimer = 2000; // A pet may finish before the required cast; keep a target available.
            return true;
        }

        void UpdateConstructLesson(uint32 diff)
        {
            if (!_constructRetryTimer)
                return;
            if (_constructRetryTimer > diff)
            {
                _constructRetryTimer -= diff;
                return;
            }
            _constructRetryTimer = 0;
            bool missingActor = std::any_of(_constructGuids.begin(), _constructGuids.end(), [this](ObjectGuid const& guid)
            {
                return std::find(_deadConstructGuids.begin(), _deadConstructGuids.end(), guid) == _deadConstructGuids.end() &&
                    !instance->GetCreature(guid);
            });
            if (missingActor || (_constructGuids.size() == 3 && _deadConstructGuids.size() == 3))
                ClearConstructWave();
            if (Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                SetArcaneConstructsForStep(GetPlayer(), scenario->GetCurrentStep(), scenario->GetStepCount(false));
        }

        void SetPracticeTargetForStep(Player* player, uint32 step, uint8 stepCount)
        {
            SetArcaneConstructsForStep(player, step, stepCount);
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            CriteriaTree const* tree = scenario ? sAchievementMgr->GetCriteriaTree(scenario->GetScenarioCriteriaByStep(step)) : nullptr;
            // Ordinary target lessons keep one immortal dummy. AoE/kill-based
            // lessons replace it with actual destructible constructs.
            bool const needsTarget = player && scenario && stepCount >= 5 &&
                step >= GetFirstTargetLesson(scenario->GetScenarioId()) && step < uint32(stepCount - 4) && !NeedsArcaneConstructs(tree);
            uint32 entry = 0;
            if (needsTarget)
                entry = HasLessonCriterion(tree, CRITERIA_TYPE_CAST_SPELL, SPELL_HEX) ?
                    (_alliance ? NPC_ALLIANCE_SPAR : NPC_HORDE_SPAR) : NPC_TRAINING_DUMMY;

            Creature* previousTarget = instance->GetCreature(_practiceTargetGuid);
            if (_practiceTargetEntry == entry && (!entry || (previousTarget && previousTarget->IsAlive())))
                return;

            if (!_practiceTargetGuid.IsEmpty())
            {
                if (previousTarget)
                {
                    if (_practiceTargetEntry == NPC_TRAINING_DUMMY)
                        previousTarget->DespawnOrUnsummon();
                    else
                    {
                        // Give the successful transformation time to appear on the client.
                        previousTarget->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                        previousTarget->DespawnOrUnsummon(2500);
                    }
                }

                _passengerGuids.erase(std::remove(_passengerGuids.begin(), _passengerGuids.end(),
                    _practiceTargetGuid), _passengerGuids.end());
                _practiceTargetGuid.Clear();
            }

            _practiceTargetEntry = 0;
            if (!entry)
                return;

            // Keep the target on the lesson deck beside the trainer, facing
            // across the lesson area. Both factions use the same local layout.
            Position const targetPosition = Offset(Deck(), 5.0f, -8.0f, 0.0f, 1.5708f);
            if (Transport* transport = GetGunship())
                if (TempSummon* target = SummonPassenger(transport, entry, targetPosition))
                {
                    target->setFaction(14);
                    target->SetReactState(REACT_PASSIVE);
                    // Keep the practice target aboard through crowd control.
                    target->SetControlled(true, UNIT_STATE_ROOT);
                    _practiceTargetGuid = target->GetGUID();
                    _practiceTargetEntry = entry;
                    _visibilityTimer = 500;
                }
        }

        void PutPlayerOnTransport(Player* player, Transport* transport)
        {
            Position const& deck = Deck();
            float x = deck.GetPositionX();
            float y = deck.GetPositionY();
            float z = deck.GetPositionZ();
            float orientation = deck.GetOrientation();
            transport->CalculatePassengerPosition(x, y, z, &orientation);

            // A character that logs out aboard the gunship is restored as an
            // existing passenger with the last client-reported local offset.
            // Do not keep that stale offset: every new tutorial instance must
            // start at the retail WorldSafeLoc pose, facing down the deck.
            if (Transport* currentTransport = player->GetTransport())
                if (currentTransport != transport)
                    currentTransport->RemovePassenger(player);

            if (player->GetTransport() != transport)
                transport->AddPassenger(player);

            player->m_movementInfo.transport.Guid = transport->GetGUID();
            player->m_movementInfo.transport.Pos.Relocate(deck);
            player->m_movementInfo.transport.VehicleSeatIndex = -1;
            if (!player->IsInWorld())
            {
                // Instance admission runs before SendInitSelf. Establish the
                // deck pose and attachment before the client's first self.
                player->Relocate(x, y, z, orientation);
                player->SetFallInformation(0, z);
            }
            else
                player->NearTeleportTo(x, y, z, orientation);
        }

        bool Setup()
        {
            Player* player = GetPlayer();
            Transport* transport = GetGunship();
            if (!player || !transport)
                return false;

            uint32 scenarioId = GetScenarioFor(player);
            if (!scenarioId)
            {
                TC_LOG_ERROR("scripts", "Boost tutorial has no scenario for class %u", player->getClass());
                return false;
            }

            transport->EnableMovement(true);
            // The pre-create placement already owns an arrival hold; a second
            // near teleport here would clear it and restart client movement.
            if (player->GetTransport() != transport)
                PutPlayerOnTransport(player, transport);

            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario)
                scenario = sScenarioMgr->AddScenario(instance, scenarioId);

            if (!scenario)
                return false;

            Map* scenarioMap = scenario->GetMap();
            // Keep the already selected tutorial when a trainee changes specialization.
            if (scenarioMap != instance || (!_setupComplete && scenario->GetScenarioId() != scenarioId))
            {
                if (!_foreignScenarioReported)
                {
                    TC_LOG_ERROR("scripts", "Boost tutorial instance %u on map %u found scenario %u on map %u, expected %u",
                        instance->GetInstanceId(), instance->GetId(), scenario->GetScenarioId(), scenarioMap ? scenarioMap->GetId() : 0, scenarioId);
                    _foreignScenarioReported = true;
                }
                return false;
            }

            if (!_setupComplete)
                SpawnStaticPassengers(transport, *player);

            SetPracticeTargetForStep(player, scenario->GetCurrentStep(), scenario->GetStepCount(false));
            EnsureDoomguardShard(player, scenario->GetCurrentStep());
            scenario->SendStepUpdate(player, true);
            player->SendActionButtons(1);
            setScenarioStep(scenario->GetCurrentStep());
            TC_LOG_INFO("scripts", "Started boost tutorial scenario %u for %s on map %u instance %u (player phases: %u, transport phases: %u)",
                scenario->GetScenarioId(), player->GetName(), instance->GetId(), instance->GetInstanceId(),
                uint32(player->GetPhases().size()), uint32(transport->GetPhases().size()));
            return true;
        }

        void OnGameObjectCreate(GameObject* gameObject) override
        {
            InstanceScript::OnGameObjectCreate(gameObject);
            if (gameObject->GetEntry() == TransportEntry())
                _transportGuid = gameObject->GetGUID();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            if (creature->GetGUID() == GetGuidData(DATA_HEX_TARGET))
            {
                if (!creature->AIM_Initialize(new BoostHexTargetAI(creature)))
                    TC_LOG_ERROR("scripts", "Boost tutorial Hex target %u failed to initialize its AI", creature->GetEntry());
                return;
            }
            if (creature->GetGUID() != _trainerGuid)
                return;

            if (CreatureAI* ai = creature->AI())
                ai->SetGUID(_traineeGuid);
            else
                TC_LOG_ERROR("scripts", "Boost shield lesson trainer %u has no AI after entering map %u instance %u",
                    creature->GetEntry(), instance->GetId(), instance->GetInstanceId());
        }

        void OnPlayerEnter(Player* player) override
        {
            _arrivalBarsPending = true;
            if (Transport* transport = GetGunship())
                PutPlayerOnTransport(player, transport);
            else
                TC_LOG_ERROR("scripts", "Boost tutorial cannot prepare deck arrival: transport %u missing on map %u instance %u",
                    TransportEntry(), instance->GetId(), instance->GetInstanceId());
            _setupTimer = 100;
        }

        void RefreshTutorialActionBar()
        {
            if (!_arrivalBarsPending || !_setupComplete)
                return;
            Player* player = GetPlayer();
            if (!player || !player->IsInWorld() || player->isBeingLoaded() ||
                player->IsMapObjectArrivalProtected() || player->GetTransport() != GetGunship())
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario)
                return;
            // Fresh boost spell learning/client initialization can populate the
            // UI after Setup's early packet. Resend the current lesson overlay
            // once after the real loading/arrival hold, without changing saves.
            player->SendActionButtons(1);
            _arrivalBarsPending = false;
            TC_LOG_INFO("scripts", "Boost tutorial action overlay refreshed after arrival on map %u at step %u",
                instance->GetId(), scenario->GetCurrentStep());
        }

        void Update(uint32 diff) override
        {
            UpdateConstructLesson(diff);
            RefreshTutorialActionBar();
            if (_secondWaveTimer)
            {
                if (_secondWaveTimer > diff)
                    _secondWaveTimer -= diff;
                else
                {
                    _secondWaveTimer = 0;
                    if (Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId()))
                        if (GetCombatStage(scenario->GetCurrentStep(), scenario->GetStepCount(false)) == CombatStage::TwoOpponents)
                            SpawnSparringWave(2);
                }
            }

            if (_defenderTimer)
            {
                if (_defenderTimer > diff)
                    _defenderTimer -= diff;
                else
                {
                    _defenderTimer = 1000;
                    for (ObjectGuid const& defenderGuid : _defenderGuids)
                    {
                        Creature* defender = instance->GetCreature(defenderGuid);
                        if (!defender || !defender->IsAlive() || !defender->AI() || defender->getVictim())
                            continue;

                        Creature* nextTarget = nullptr;
                        uint32 leastSupport = uint32(_defenderGuids.size()) + 1;
                        for (ObjectGuid const& legionGuid : _legionGuids)
                            if (Creature* attacker = instance->GetCreature(legionGuid))
                                if (attacker->IsAlive() && attacker->IsInWorld())
                                {
                                    if (_combatTargets[legionGuid] == defenderGuid)
                                    {
                                        nextTarget = attacker;
                                        break;
                                    }
                                    // Once an ally's own pair is defeated, help
                                    // the remaining fight without all selecting
                                    // the first enemy in the spawn list.
                                    uint32 support = 0;
                                    for (ObjectGuid const& allyGuid : _defenderGuids)
                                        if (Creature* ally = instance->GetCreature(allyGuid))
                                            if (ally->getVictim() == attacker)
                                                ++support;
                                    if (support < leastSupport)
                                    {
                                        leastSupport = support;
                                        nextTarget = attacker;
                                    }
                                }
                        if (nextTarget)
                            defender->AI()->AttackStart(nextTarget);
                    }
                }
            }

            // Transport::SummonPassenger queues creatures with AddToMapWait.
            // Their AI is initialized only when the map processes that queue.
            if (!_pendingCombatGuids.empty())
            {
                if (Player* player = GetPlayer())
                    _pendingCombatGuids.erase(std::remove_if(_pendingCombatGuids.begin(), _pendingCombatGuids.end(),
                        [this, player](ObjectGuid const& guid)
                        {
                            Creature* summon = instance->GetCreature(guid);
                            if (!summon || !summon->IsInWorld() || !summon->AI())
                                return false;

                            // Runtime transport summons can receive a generic summon AI
                            // when the template script binding is missing or stale.
                            // Install the tutorial AI explicitly before combat begins.
                            if (std::find(_sparringGuids.begin(), _sparringGuids.end(), guid) != _sparringGuids.end())
                            {
                                CreatureAI* sparringAI = CreateBoostSparringAI(summon);
                                if (!summon->AIM_Initialize(sparringAI))
                                {
                                    delete sparringAI;
                                    return false;
                                }
                            }

                            Unit* target = ObjectAccessor::GetUnit(*summon, _combatTargets[guid]);
                            if (!target || !target->IsAlive())
                                target = player;
                            summon->AddThreat(target, 100.0f);
                            summon->AI()->AttackStart(target);
                            TC_LOG_INFO("scripts", "Boost tutorial attacker %s assigned to %s",
                                guid.ToString().c_str(), target->GetGUID().ToString().c_str());
                            if (Creature* defender = target->ToCreature())
                                if (defender->AI() && !defender->getVictim())
                                    defender->AI()->AttackStart(summon);
                            return true;
                        }), _pendingCombatGuids.end());
                else
                    _pendingCombatGuids.clear();
            }

            // Runtime passengers are queued for addition to the map. Their
            // first visibility update can therefore run before they are in
            // world, and transport passengers are skipped by the ordinary
            // grid notifier afterwards. Synchronize them once the add queue
            // has completed so the client receives their create packets.
            if (_visibilityTimer)
            {
                if (_visibilityTimer > diff)
                    _visibilityTimer -= diff;
                else
                {
                    _visibilityTimer = 0;
                    if (Player* player = GetPlayer())
                    {
                        for (ObjectGuid const& guid : _passengerGuids)
                        {
                            Creature* passenger = instance->GetCreature(guid);
                            if (!passenger || !passenger->IsInWorld())
                            {
                                TC_LOG_ERROR("scripts", "Boost tutorial passenger %s was not added to map %u instance %u",
                                    guid.ToString().c_str(), instance->GetId(), instance->GetInstanceId());
                                continue;
                            }

                            bool alreadyVisible = player->HaveAtClient(passenger);
                            if (player->ShouldDeferMapObjectArrivalVisibility(passenger))
                            {
                                _visibilityTimer = 100;
                                continue;
                            }
                            if (!alreadyVisible)
                            {
                                passenger->SendUpdateToPlayer(player);
                                player->AddClient(passenger->GetGUID());
                                player->SendInitialVisiblePackets(passenger);
                            }

                            TC_LOG_INFO("scripts", "Boost tutorial passenger %u %s for %s (distance %.2f, client visible %u -> %u)",
                                passenger->GetEntry(), passenger->GetGUID().ToString().c_str(), player->GetName(),
                                player->GetDistance(passenger), uint32(alreadyVisible), uint32(player->HaveAtClient(passenger)));
                        }
                    }
                }
            }

            if (!_setupTimer)
                return;

            if (_setupTimer > diff)
            {
                _setupTimer -= diff;
                return;
            }

            if (Setup())
            {
                _setupComplete = true;
                _setupTimer = 0;
                _visibilityTimer = 500;
            }
            else
                _setupTimer = 500;
        }

        void StartCombat(TempSummon* summon, Unit* target)
        {
            if (!summon || !target)
                return;

            summon->setFaction(14);
            // These scripted opponents use PvE faction 14. Clear the PvP byte inherited from their original faction.
            summon->SetPvP(false);
            summon->SetReactState(REACT_DEFENSIVE);
            _combatTargets[summon->GetGUID()] = target->GetGUID();
            _pendingCombatGuids.push_back(summon->GetGUID());
        }

        void ClearSparringWave()
        {
            for (ObjectGuid const& guid : _sparringGuids)
            {
                if (Creature* opponent = instance->GetCreature(guid))
                    if (std::find(_yieldedSparringGuids.begin(), _yieldedSparringGuids.end(), guid) == _yieldedSparringGuids.end())
                        opponent->DespawnOrUnsummon();

                _passengerGuids.erase(std::remove(_passengerGuids.begin(), _passengerGuids.end(), guid),
                    _passengerGuids.end());
                _pendingCombatGuids.erase(std::remove(_pendingCombatGuids.begin(), _pendingCombatGuids.end(), guid),
                    _pendingCombatGuids.end());
                _combatTargets.erase(guid);
            }
            _sparringGuids.clear();
            _creditedSparringGuids.clear();
        }

        void SpawnSparringWave(uint8 count)
        {
            Transport* transport = GetGunship();
            Player* player = GetPlayer();
            if (!transport || !player)
                return;

            uint32 entry = _alliance ? NPC_ALLIANCE_SPAR : NPC_HORDE_SPAR;
            Position const& deck = Deck();
            ClearSparringWave();
            for (uint8 index = 0; index < count; ++index)
                if (TempSummon* opponent = SummonPassenger(transport, entry,
                    Offset(deck, 4.0f, count == 1 ? -7.0f : -7.0f + 14.0f * index, 0.0f, 3.14f), nullptr,
                    TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
                {
                    _sparringGuids.push_back(opponent->GetGUID());
                    StartCombat(opponent, player);
                    TC_LOG_INFO("scripts", "Boost tutorial sparring %s initialized: level %u, target level %u, health %llu/%llu, multiplier %.6f",
                        opponent->GetGUID().ToString().c_str(), uint32(opponent->getLevel()), uint32(opponent->GetLevelForTarget(player)),
                        static_cast<unsigned long long>(opponent->GetHealth(player)),
                        static_cast<unsigned long long>(opponent->GetMaxHealth(player)), opponent->GetHealthMultiplierForTarget(player));
                }

            TC_LOG_INFO("scripts", "Boost tutorial spawned sparring wave %u/%u for %s",
                uint32(_sparringGuids.size()), uint32(count), player->GetName());
        }

        void SpawnLegionWave()
        {
            Transport* transport = GetGunship();
            Player* player = GetPlayer();
            if (!transport || !player)
                return;

            Position const& deck = Deck();
            _legionGuids.clear();
            _defenderTimer = 1000;
            std::vector<Unit*> targets{ player };
            for (ObjectGuid const& guid : _defenderGuids)
                if (Creature* defender = instance->GetCreature(guid))
                {
                    CreatureAI* defenderAI = new BoostDeckDefenderAI(defender);
                    if (!defender->AIM_Initialize(defenderAI))
                        delete defenderAI;
                    defender->setFaction(player->getFaction());
                    defender->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NON_ATTACKABLE);
                    defender->SetReactState(REACT_AGGRESSIVE);
                    targets.push_back(defender);
                }

            for (uint8 index = 0; index < 10; ++index)
                if (TempSummon* attacker = SummonPassenger(transport, NPC_LEGION_IMP,
                    Offset(deck, 2.0f + float(index % 5) * 2.0f, -8.0f + float(index / 5) * 16.0f, 0.0f, 3.14f),
                    nullptr, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
                {
                    _legionGuids.push_back(attacker->GetGUID());
                    StartCombat(attacker, targets[(_legionGuids.size() - 1) % targets.size()]);
                }

            TC_LOG_INFO("scripts", "Boost tutorial spawned Legion imps %u/10 for %s",
                uint32(_legionGuids.size()), player->GetName());

            if (TempSummon* attacker = SummonPassenger(transport, NPC_LEGION_INFERNAL, Offset(deck, 3.0f, 4.0f, 0.0f, 3.14f),
                nullptr, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
            {
                attacker->SetOutfit(FelblazeInfernalDisplay);
                attacker->SetDisplayId(FelblazeInfernalDisplay);
                attacker->SetNativeDisplayId(FelblazeInfernalDisplay);
                _legionGuids.push_back(attacker->GetGUID());
                StartCombat(attacker, targets[(_legionGuids.size() - 1) % targets.size()]);
            }
            if (TempSummon* attacker = SummonPassenger(transport, NPC_LEGION_BAT, Offset(deck, 0.0f, 8.0f, 3.0f),
                nullptr, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000, false))
            {
                _legionGuids.push_back(attacker->GetGUID());
                StartCombat(attacker, targets[(_legionGuids.size() - 1) % targets.size()]);
            }
        }

        void SpawnExit()
        {
            if (_exitSpawned)
                return;

            if (Transport* transport = GetGunship())
            {
                uint32 entry = _alliance ? NPC_ALLIANCE_EXIT : NPC_HORDE_EXIT;
                if (TempSummon* creature = SummonPassenger(transport, entry, Offset(Deck(), 12.0f, 0.0f, 0.0f, 3.14f)))
                {
                    creature->SetReactState(REACT_PASSIVE);
                    _exitSpawned = true;
                }
            }
        }

        void onScenarionNextStep(uint32 newStep) override
        {
            if (Player* player = GetPlayer())
            {
                EnsureDoomguardShard(player, newStep);
                player->SendActionButtons(1);
            }
            if (_lastCombatStep == newStep)
                return;

            Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            if (!scenario)
                return;

            uint8 stepCount = scenario->GetStepCount(false);
            SetPracticeTargetForStep(GetPlayer(), newStep, stepCount);
            switch (GetCombatStage(newStep, stepCount))
            {
                case CombatStage::OneOpponent:
                    SpawnSparringWave(1);
                    break;
                case CombatStage::TwoOpponents:
                    _secondWaveTimer = 2000;
                    break;
                case CombatStage::LegionAttack:
                    ClearSparringWave();
                    SpawnLegionWave();
                    break;
                case CombatStage::Exit:
                    _defenderTimer = 0;
                    SpawnExit();
                    break;
                default:
                    return;
            }

            _lastCombatStep = uint8(newStep);
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_boost_experience_InstanceScript(map, _alliance);
    }

private:
    bool _alliance;
};

class npc_boost_trainer : public CreatureScript
{
public:
    npc_boost_trainer() : CreatureScript("npc_boost_trainer") { }

    struct TrainerAI : public ScriptedAI
    {
        TrainerAI(Creature* creature) : ScriptedAI(creature) { }

        ObjectGuid traineeGuid;
        uint32 fireballTimer = 1000;
        bool shieldedAtLaunch = false;
        bool reportedCastFailure = false;

        void SetGUID(ObjectGuid const& guid, int32 /*id*/ = 0) override
        {
            traineeGuid = guid;
        }

        bool IsTrainee(Player const* player) const
        {
            return player && player->GetGUID() == traineeGuid && player->IsInWorld() && player->IsAlive() &&
                !player->isBeingLoaded() && !player->IsMapObjectArrivalProtected() && !player->GetVehicle() &&
                me->GetTransport() && player->GetTransport() == me->GetTransport();
        }

        bool NeedsFireball(Scenario* scenario) const
        {
            if (!scenario || scenario->GetMap() != me->GetMap())
                return false;

            uint32 tree = scenario->GetScenarioCriteriaByStep(scenario->GetCurrentStep());
            uint32 objective = 0;
            if (scenario->GetScenarioId() == 1073 && tree == 47322)
                objective = 47326; // You're So Divine
            else if (scenario->GetScenarioId() == 1090 && tree == 48727)
                objective = 48733; // A Shield From Your Enemies
            else
                return false;

            CriteriaProgressMap const* progress = scenario->GetAchievementMgr().GetCriteriaProgressMap();
            auto itr = progress->find(objective);
            return itr == progress->end() || itr->second.Counter < 2;
        }

        void UpdateAI(uint32 diff) override
        {
            if (fireballTimer > diff)
            {
                fireballTimer -= diff;
                return;
            }
            fireballTimer = 1000;

            Player* player = ObjectAccessor::GetPlayer(*me, traineeGuid);
            if (!IsTrainee(player) || !NeedsFireball(sScenarioMgr->GetScenario(me->GetInstanceId())) ||
                !me->IsWithinDistInMap(player, 25.0f) || !me->IsWithinLOSInMap(player))
                return;

            // The native Fireball has a missile and a caster-side visual spell.
            // Leave time for the missile before offering the next practice cast.
            shieldedAtLaunch = player->HasAura(SPELL_DIVINE_SHIELD);
            me->SetFacingToObject(player);
            SpellCastResult result = me->CastSpell(player, SPELL_LESSON_FIREBALL, false);
            fireballTimer = 4000;
            if (result == SPELL_CAST_OK)
                reportedCastFailure = false;
            else if (!reportedCastFailure)
            {
                reportedCastFailure = true;
                TC_LOG_ERROR("scripts", "Boost shield lesson Fireball cast failed (%u) on map %u instance %u",
                    uint32(result), me->GetMapId(), me->GetInstanceId());
            }
        }

        void SpellMissTarget(Unit* target, SpellInfo const* spell, SpellMissInfo miss) override
        {
            Player* player = target->ToPlayer();
            if (spell->Id != SPELL_LESSON_FIREBALL || miss != SPELL_MISS_IMMUNE || !shieldedAtLaunch || !IsTrainee(player))
                return;

            // A real Divine Shield block bypasses the normal spell-target receipt.
            // Route this miss through the same scenario criterion as a normal hit.
            shieldedAtLaunch = false;
            if (Scenario* scenario = sScenarioMgr->GetScenario(me->GetInstanceId()); NeedsFireball(scenario))
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_BE_SPELL_TARGET, spell->Id, 0, 0, me, player);
        }

        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override
        {
            // Keep the 50% native practice hit when safe. A second unshielded
            // hit or a critical must leave a living trainee for the heal lesson.
            if (type != SPELL_DIRECT_DAMAGE || !IsTrainee(victim->ToPlayer()))
                return;

            uint64 floor = std::max<uint64>(victim->GetMaxHealth() / 4, 1);
            uint64 health = victim->GetHealth();
            damage = uint32(std::min<uint64>(damage, health > floor ? health - floor : 0));
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new TrainerAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I am ready to begin training.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        player->SEND_GOSSIP_MENU(29277, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != GOSSIP_ACTION_INFO_DEF + 1)
            return true;

        player->CLOSE_GOSSIP_MENU();
        player->CastSpell(player, SPELL_START_TRAINING, true);

        // The opening criteria tree contains separate Horde and Alliance
        // children under an ALL operator. The valid faction child reaches 1/1,
        // but the mutually exclusive sibling prevents the generic criteria
        // evaluator from advancing the step. The trainer is the only valid
        // source of the opening spell, so finish this faction gate explicitly.
        if (Scenario* scenario = sScenarioMgr->GetScenario(player->GetInstanceId()))
            if (scenario->GetCurrentStep() == 0 && scenario->GetStepCount(false) > 1)
            {
                scenario->SetCurrentStep(1);
                TC_LOG_INFO("scripts", "Boost tutorial trainer advanced %s to scenario %u step 1",
                    player->GetName(), scenario->GetScenarioId());
            }

        return true;
    }
};

namespace
{
    std::mutex departureRidersMutex;
    std::unordered_map<ObjectGuid, bool> departureRiders;

    void HoldDepartureRider(Player& player)
    {
        bool const restoreGravity = !player.HasUnitMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY);
        {
            std::lock_guard lock(departureRidersMutex);
            departureRiders.emplace(player.GetGUID(), restoreGravity);
        }
        if (restoreGravity)
            player.SetDisableGravity(true);
        player.SetClientControl(&player, false);
    }

    bool ReleaseDepartureRider(Player& player)
    {
        bool restoreGravity;
        {
            std::lock_guard lock(departureRidersMutex);
            auto rider = departureRiders.find(player.GetGUID());
            if (rider == departureRiders.end())
                return false;
            restoreGravity = rider->second;
            departureRiders.erase(rider);
        }
        if (restoreGravity)
            player.SetDisableGravity(false);
        if (player.GetUnitBeingMoved() == &player)
            player.SetClientControl(&player, true);
        return true;
    }
}

class npc_boost_exit : public CreatureScript
{
public:
    npc_boost_exit() : CreatureScript("npc_boost_exit") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Take me to the Broken Shore.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        player->SEND_GOSSIP_MENU(creature->GetEntry() == NPC_ALLIANCE_EXIT ? 29837 : 30357, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        player->CLOSE_GOSSIP_MENU();
        if (sender != GOSSIP_SENDER_MAIN || action != GOSSIP_ACTION_INFO_DEF + 1 || player->GetVehicle())
            return true;

        player->CombatStop(true);
        // Board the actual gossip bird. A second, identical vehicle left the
        // client showing the rider on deck while the other bird flew away.
        if (creature->AI())
            creature->AI()->SetGUID(player->GetGUID());
        return true;
    }

    struct DepartureAI : public ScriptedAI
    {
        DepartureAI(Creature* creature) : ScriptedAI(creature) { }
        enum class Stage { Board, Seat, Flight, Dismount, Queue, Transfer };

        ObjectGuid rider;
        uint32 timer = 0;
        uint32 remaining = 0;
        Stage stage = Stage::Board;
        Position landing;
        bool flightArrived = false;
        bool queueRequested = false;

        void RestoreRiderControl(Player* player)
        {
            // Seat 16967 does not charm its vehicle, so the generic vehicle
            // removal path does not restore the active mover for this ride.
            if (player->GetUnitBeingMoved() == me)
                player->SetClientControl(player, true);
            else if (player->GetViewpoint() == me)
                player->SetViewpoint(me, false);
        }

        void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
        {
            if (!apply)
                if (Player* player = passenger->ToPlayer())
                    RestoreRiderControl(player);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (stage == Stage::Flight && type == POINT_MOTION_TYPE && id == 1 &&
                me->GetExactDist(&landing) < 1.f && me->movespline->GetTimePassed() == me->movespline->Duration())
                flightArrived = true;
        }

        void AcknowledgeQueue(Player const& player)
        {
            if (stage == Stage::Dismount && player.GetGUID() == rider && me->GetVehicleKit() &&
                me->GetVehicleKit()->GetPassenger(0) == &player)
                queueRequested = true;
        }

        void SetGUID(ObjectGuid const& guid, int32 /*id*/ = 0) override
        {
            if (!rider.IsEmpty())
                return;
            rider = guid;
            me->SetReactState(REACT_PASSIVE);
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            // Vehicle 4933 belongs to the Horde tutorial exit bird in this DB.
            // Reuse its passenger layout for the Alliance model as well.
            if (!me->GetVehicleKit() && !me->CreateVehicleKit(4933, me->GetEntry()))
            {
                rider.Clear();
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                return;
            }
            Position worldPosition = me->GetPosition();
            if (Transport* transport = me->GetTransport())
                transport->RemovePassenger(me);
            me->NearTeleportTo(worldPosition);
            me->setActive(true);
            timer = 500;
        }

        void ReleaseRider(Player* player)
        {
            if (!ReleaseDepartureRider(*player))
                RestoreRiderControl(player);
        }

        void Recover(Player* player, char const* reason)
        {
            TC_LOG_WARN("scripts", "Boost tutorial departure for %s stopped during stage %u: %s",
                player->GetName(), uint32(stage), reason);
            if (stage == Stage::Queue)
                TC_LOG_WARN("scripts", "Boost tutorial departure dismount for %s: vehicle attached %u, exit spline finalized %u, elapsed %d of %d ms",
                    player->GetName(), uint32(player->GetVehicleBase() != nullptr), uint32(player->movespline->Finalized()),
                    player->movespline->GetTimePassed(), player->movespline->Initialized() ? player->movespline->Duration() : 0);
            ReleaseRider(player);
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            if (player->IsAlive() && !player->HasPendingTeleport() && !player->GetVehicleBase())
            {
                // Both captains have the normal embarkation gossip.
                if (player->GetTeam() == ALLIANCE)
                    player->TeleportTo(0, -8336.22f, 1377.07f, 11.3572f, 0.34331f);
                else
                    player->TeleportTo(1, 1438.67f, -5017.09f, 12.1109f, 1.29683f);
            }
            me->DespawnOrUnsummon(1000);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!timer)
                return;
            remaining -= std::min(diff, remaining);
            if (timer > diff)
            {
                timer -= diff;
                return;
            }
            timer = 100;
            Player* player = ObjectAccessor::GetPlayer(*me, rider);
            if (!player)
            {
                timer = 0;
                me->DespawnOrUnsummon(1000);
                return;
            }
            if (player->HasPendingTeleport())
            {
                timer = 0;
                ReleaseRider(player);
                me->DespawnOrUnsummon(1000);
                return;
            }
            if (!player->IsAlive() || (stage != Stage::Board && !remaining))
            {
                timer = 0;
                Recover(player, !player->IsAlive() ? "rider died" : "the current step timed out");
                return;
            }

            if (stage == Stage::Board)
            {
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                player->StopMoving();
                if (Transport* transport = player->GetTransport())
                    transport->RemovePassenger(player);
                player->EnterVehicle(me, 0, true);
                // Wait for VehicleJoinEvent AND its boarding spline to finish.
                stage = Stage::Seat;
                remaining = 10000;
            }
            else if (stage == Stage::Seat)
            {
                if (player->GetVehicleBase() != me || !player->movespline->Finalized())
                    return;
                TC_LOG_INFO("scripts", "Boost tutorial departure bird %s boarded by %s; starting flight",
                    me->GetGUID().ToString().c_str(), player->GetName());
                // This seat is a passenger seat, not a controllable vehicle.
                // A farsight field alone leaves the client's active mover on
                // the ship. Use the same handoff as other scripted flights:
                // send control-off and active-mover packets for the bird while
                // the server drives it. SetClientControl also sets viewpoint.
                me->GetVehicleKit()->RelocatePassengers();
                player->SendMovementFlagUpdate(true);
                player->SetClientControl(me, false);
                TC_LOG_INFO("scripts", "Boost tutorial departure handoff for %s: mover %s, vehicle %s",
                    player->GetName(), player->GetUnitBeingMoved()->GetGUID().ToString().c_str(),
                    player->GetVehicleBase()->GetGUID().ToString().c_str());
                // CUSTOM short takeoff route, not an official sniffed spline.
                // Boarding can span several creature updates on the deck,
                // which correctly restore its grounded state. Rearm flight
                // only now, so the native point spline starts with Fly too.
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                landing.Relocate(me->GetPositionX() + 60.0f, me->GetPositionY() + 40.0f, me->GetPositionZ() + 45.0f);
                stage = Stage::Flight;
                remaining = 30000;
                me->GetMotionMaster()->MovePoint(1, landing, false);
            }
            else if (stage == Stage::Flight)
            {
                if (player->GetVehicleBase() != me)
                {
                    timer = 0;
                    Recover(player, "the rider left before the flight ended");
                    return;
                }
                if (!flightArrived)
                    return;

                // Once per successful tutorial departure, after all lessons and
                // talent learning. Re-entry/login must keep later manual layouts.
                sCharacterService->ArrangeBoostActionBar(player);
                // Native action states persist on ordinary save/logout. Do not
                // force a character-position checkpoint on the airborne bird.
                // Alliance returns to Genn; Horde returns to Eitrigg.
                uint32 questId = player->GetTeam() == ALLIANCE ? 42740 : 40518;
                if (player->GetQuestStatus(questId) == QUEST_STATUS_NONE && !player->GetQuestRewardStatus(questId))
                    if (Quest const* quest = sQuestDataStore->GetQuestTemplate(questId))
                        if (player->CanAddQuest(quest, false))
                            player->AddQuest(quest, nullptr);
                // The native cast runs all passenger effects while the seat is
                // occupied. Its queue effect acknowledges this bird's handoff.
                stage = Stage::Dismount;
                remaining = 6000;
                auto result = me->CastSpell(me, SPELL_LEAVE_TUTORIAL, true);
                TC_LOG_INFO("scripts", "Boost tutorial bird reached its endpoint for %s; departure spell result %u, queue request %u",
                    player->GetName(), uint32(result), uint32(queueRequested));
            }
            else if (stage == Stage::Dismount)
            {
                if (!queueRequested)
                    return;
                if (player->GetVehicleBase() && player->GetVehicleBase() != me)
                {
                    timer = 0;
                    Recover(player, "the rider switched vehicles");
                    return;
                }
                // Keep the rider suspended and locked to the exit spline until
                // the LFG transfer is issued. PassengerBoarded sees the self mover.
                if (player->GetVehicleBase() == me)
                    me->GetVehicleKit()->RelocatePassengers();
                HoldDepartureRider(*player);
                if (player->GetVehicleBase() == me)
                    player->ExitVehicle();
                stage = Stage::Queue;
                remaining = 6000;
                timer = 1000;
            }
            else if (stage == Stage::Queue && !player->GetVehicleBase() && player->movespline->Finalized())
            {
                TC_LOG_INFO("scripts", "Boost tutorial dismount completed for %s before Broken Shore queue; spline finalized: 1", player->GetName());
                stage = Stage::Transfer;
                remaining = 15000;
                std::set<uint32> slots{908};
                sLFGMgr->JoinLfg(player, player->GetSpecializationRoleMaskForGroup(), slots);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new DepartureAI(creature); }
};

bool BoostExperience::IsTutorialShip(Player const& player)
{
    return player.GetMapId() == MAP_ALLIANCE || player.GetMapId() == MAP_HORDE;
}

void BoostExperience::AcknowledgeDepartureQueue(Player& player)
{
    auto* bird = player.GetVehicleCreatureBase();
    if (bird && (bird->GetEntry() == NPC_ALLIANCE_EXIT || bird->GetEntry() == NPC_HORDE_EXIT))
        if (auto* departure = CAST_AI(npc_boost_exit::DepartureAI, bird->AI()))
            departure->AcknowledgeQueue(player);
}

struct npc_boost_training_dummy : public ScriptedAI
{
    npc_boost_training_dummy(Creature* creature) : ScriptedAI(creature)
    {
        me->AddUnitTypeMask(UNIT_MASK_TRAINING_DUMMY);
        me->SetReactState(REACT_PASSIVE);
    }

    // A training target must not chase attackers or run an evade/home spline
    // when a lesson changes. Its position is maintained by the moving ship.
    void AttackStart(Unit* /*target*/) override { }
    void UpdateAI(uint32 /*diff*/) override { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_FROST_NOVA || (me->GetMapId() != MAP_ALLIANCE && me->GetMapId() != MAP_HORDE))
            return;

        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !me->GetTransport() || player->GetTransport() != me->GetTransport() ||
            !me->GetAuraEffect(SPELL_FROST_NOVA, EFFECT_1, player->GetGUID()))
            return;

        Scenario* scenario = sScenarioMgr->GetScenario(player->GetInstanceId());
        if (scenario && scenario->GetScenarioId() == 1132 &&
            scenario->GetScenarioCriteriaByStep(scenario->GetCurrentStep()) == 48840)
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, CRITERIA_FREEZING_ROOTS);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (me->GetMapId() == MAP_ALLIANCE || me->GetMapId() == MAP_HORDE)
            damage = 0;
    }
};

class npc_boost_sparring_opponent : public CreatureScript
{
public:
    npc_boost_sparring_opponent() : CreatureScript("npc_boost_sparring_opponent") { }

    struct npc_boost_sparring_opponentAI : public ScriptedAI
    {
        npc_boost_sparring_opponentAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            if (me->GetMapId() == MAP_ALLIANCE || me->GetMapId() == MAP_HORDE)
                me->setFaction(14);
        }

        void IsSummonedBy(Unit* summoner) override
        {
            if (Player* player = summoner ? summoner->ToPlayer() : nullptr)
                AttackStart(player);
        }

        void UpdateAI(uint32 /*diff*/) override
        {
            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_boost_sparring_opponentAI(creature);
    }
};

CreatureAI* BoostExperience::CreateBoostSparringAI(Creature* creature)
{
    return new npc_boost_sparring_opponent::npc_boost_sparring_opponentAI(creature);
}

class player_boost_tutorial_bars : public PlayerScript
{
public:
    player_boost_tutorial_bars() : PlayerScript("player_boost_tutorial_bars") { }
    void OnMapChanged(Player* player) override
    {
        if (!BoostExperience::IsTutorialShip(*player))
            ReleaseDepartureRider(*player);
        // Outside the tutorial SendActionButtons uses the untouched full layout.
        // This also covers teleports, disconnect recovery and the skip route.
        player->SendActionButtons(1);
    }

    void OnBeforeLogout(Player* player) override
    {
        ReleaseDepartureRider(*player);
    }
};

void AddSC_boost_experience()
{
    new instance_boost_experience("instance_boost_experience_alliance", MAP_ALLIANCE, true);
    new instance_boost_experience("instance_boost_experience_horde", MAP_HORDE, false);
    new npc_boost_trainer();
    new npc_boost_exit();
    RegisterCreatureAI(npc_boost_training_dummy);
    new npc_boost_sparring_opponent();
    new achievement_boost_lesson_hex();
    new player_boost_tutorial_bars();
}
