#include "DynamicObject.h"
#include "Item.h"
#include "Spell.h"
#include "ArboretumSerpent.h"
#include "AreaTriggerAI.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectMgr.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "Vehicle.h"

namespace
{
using ArboretumSerpent::MapId;
using ArboretumSerpent::RingTraining;
using ArboretumSerpent::SpeedTraining;
using ArboretumSerpent::CheckpointTraining;
using ArboretumSerpent::CheckpointBalloon;
using ArboretumSerpent::SkyRace;
using ArboretumSerpent::FinishLine;
using ArboretumSerpent::FlightPennants;
constexpr uint32 Hatching = 30142;
constexpr uint32 StayAWhile = 31121;
constexpr uint32 ChoTeapot = 212900;
constexpr uint64 ChoTeapotSpawn = 85772;
constexpr uint32 ChoTeaAura = 123246;
constexpr uint32 ChoTeaSceneSpell = 123312;
constexpr uint32 ChoTeaScene = 106;
constexpr uint32 ChoTeaCredit = 63114;
constexpr uint32 ChoTeaTimeout = 2 * MINUTE * IN_MILLISECONDS;
constexpr float ChoTeaSceneRange = 24.f;
constexpr uint32 AcidRain = 29827;
constexpr uint32 ParkedGyrocopter = 55674;
constexpr uint64 ParkedGyrocopterSpawn = 14672490;
constexpr uint32 FlyingGyrocopter = 55676;
constexpr uint32 GyrocopterTakeoff = 104364;
constexpr uint32 GyrocopterProperties = 3166;
constexpr int8 GyrocopterPilotSeat = 1;
constexpr uint32 GyrocopterLifetime = 10 * MINUTE * IN_MILLISECONDS;
constexpr uint32 Nibstabber = 55701;
constexpr uint32 Gutripper = 55707;
// Reconstructed patrol over the archived Nook Nook placements.
std::array<Position, 7> const AcidRainPatrol{{
    {2470.f, -490.f, 380.f, 0.f}, {2380.f, -490.f, 380.f, 0.f}, {2315.f, -510.f, 385.f, 0.f},
    {2290.f, -600.f, 395.f, 0.f}, {2350.f, -650.f, 395.f, 0.f}, {2410.f, -610.f, 385.f, 0.f},
    {2400.f, -550.f, 380.f, 0.f}
}};
constexpr uint32 Growing = 30143;
constexpr uint32 GrowthScene = 218;
constexpr uint32 Windblade = 58420;
constexpr uint64 ArboretumWindblade = 226405;
constexpr uint32 GrowthInstructor = 58572;
constexpr uint32 SummonGrowthInstructor = 110976;
constexpr uint32 GrowthSceneTimeout = 32000;
constexpr uint32 FeedingTime = 30156;
constexpr uint32 AdultPooped = 31716;
constexpr uint32 WindwardIsle = 6012;
constexpr uint32 SaltbackMeat = 79027;
constexpr uint32 FeedingCredit = 58351;
constexpr uint32 Skythorn = 58228;
constexpr uint64 ArboretumSkythorn = 226428;
constexpr uint32 HatchInstructor = 58315;
constexpr uint32 HatchInstructorSpell = 110338;
constexpr uint32 HatchSummonProperties = 942;
constexpr uint32 CloudRingActor = 58423;
constexpr uint32 CloudRingCredit = 58426;
constexpr uint32 CloudRingField = 110669;
constexpr uint32 CloudRingVisual = 110671;
constexpr uint32 FleetWinds = 110668;
constexpr uint32 RidingSerpent = 110699;
constexpr uint32 WindbladeLaunchText = 57213;
constexpr uint32 CheckpointLaunchText = 57288;
constexpr uint32 ElderAnli = 58564;
constexpr uint64 ArboretumElderAnli = 226427;
constexpr uint32 CeremonyReputation = 1271;
constexpr uint32 CeremonySummonProperties = 3048;
constexpr uint32 CeremonyLifetime = 90000;
constexpr uint32 FlightGuide = 58444;
constexpr uint32 FlightGuideSummon = 110736;
constexpr uint32 GuideSerpentSummon = 110737;
constexpr uint32 GuideRope = 110759;
constexpr uint64 ArboretumFinishLine = 226455;
constexpr uint32 RaceStarter = 58529;
constexpr uint32 SummonRaceStarter = 110875;
constexpr uint32 RaceStartOption = 1;
constexpr uint32 RaceLifetime = 600000;
Position const TrainingLanding(1632.73f, -2638.27f, 149.90f, 5.54f);
constexpr std::array<uint32, 3> TrainingSummons{ 110733, 110734, 110735 };

struct SpeedTrainingMarker
{
    uint64 Spawn;
    uint32 Entry = 58440;
    uint32 Text = 0;
    Position const* Via = nullptr;
};

Position const WesternSpireClearance(1238.94f, -3016.22f, 226.50f);
Position const SouthernSpireClearance(1142.86f, -2874.17f, 203.995f);

// The retained 26972 pennants, checkpoint balloon and finish line define the route.
constexpr SpeedTrainingMarker SpeedRoute[] = {
    {226373, 58440, 57236}, {226378}, {226775, 58440, 57233}, {226777}, {226780}, {227357},
    {224526, 58440, 57281}, {227360}, {227065}, {227048, 58440, 57251}, {227034}, {226999},
    {226950, 58440, 57250}, {226855}, {226886}, {226839}, {226805, 58440, 67074}, {226806},
    {226786}, {227344}, {227345, 58440, 67071}, {227346}, {227350, 58440, 67073},
    {227440, 58438}, {227438, 58438, 0, &WesternSpireClearance}, {227436, 58440, 0, &SouthernSpireClearance},
    {227435}, {226542, 58440, 67081},
    {226455, FinishLine, 67075}, {226373}, {0}
};

constexpr SpeedTrainingMarker RaceRoute[] = {
    {226373}, {226378}, {226775}, {402810, CheckpointBalloon}, {226777}, {226780}, {227357},
    {224526}, {402811, CheckpointBalloon}, {227065}, {227048}, {227034}, {402812, CheckpointBalloon},
    {226999}, {226950}, {226855}, {226886}, {226839}, {226805}, {226806}, {226786},
    {402813, CheckpointBalloon}, {227344}, {227345}, {227346}, {227350}, {402814, CheckpointBalloon},
    {402815, CheckpointBalloon}, {227440, CheckpointBalloon}, {227438, CheckpointBalloon, 0, &WesternSpireClearance},
    {227436, 58440, 0, &SouthernSpireClearance}, {227439, CheckpointBalloon}, {227435}, {226542},
    {227437, CheckpointBalloon}, {ArboretumFinishLine, FinishLine}
};

struct SerpentEgg
{
    uint32 Delivery;
    uint32 Egg;
    uint32 SummonEgg;
    uint32 Hatchling;
    uint32 SummonHatchling;
    uint32 PenHatchling;
    uint32 PenAdult;
    uint32 FieldHatchling;
    uint32 SummonFieldHatchling;
};

static constexpr std::array<SerpentEgg, 3> SerpentEggs{{
    {30139, 58320, 110350, 58324, 110353, 65669, 65672, 58348, 110458},
    {30140, 58321, 110351, 58325, 110354, 65670, 65673, 58349, 110459},
    {30141, 58322, 110352, 58326, 110355, 65671, 65674, 58350, 110460}
}};

SerpentEgg const* GetDeliveredEgg(Player const& player)
{
    auto egg = std::find_if(SerpentEggs.begin(), SerpentEggs.end(), [&player](SerpentEgg const& candidate)
    {
        return player.GetQuestRewardStatus(candidate.Delivery);
    });
    if (egg == SerpentEggs.end())
        return nullptr;

    // Keep a stable colour for older logs with multiple completed deliveries.
    return &*egg;
}

bool CanWatchHatching(Player& player, Creature const& guide)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Hatching) == QUEST_STATUS_INCOMPLETE &&
        guide.IsAlive() && guide.GetMapId() == MapId && guide.GetAreaId() == 5931 &&
        guide.IsWithinDistInMap(&player, 24.0f) && player.IsWithinLOSInMap(&guide);
}

TempSummon* MakeJadeForestQuestActor(Player& player, Position const& position, uint32 quest, uint32 entry, uint32 spell,
    uint32 summonProperties, uint32 lifetime)
{
    auto properties = sSummonPropertiesStore.LookupEntry(summonProperties);
    if (!properties)
        return nullptr;

    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
            player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    summon->SetPhaseId(player.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(quest, summon.get());
    summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    summon->SetReactState(REACT_PASSIVE);
    if (quest == RingTraining || quest == SpeedTraining || quest == CheckpointTraining ||
        quest == SkyRace || ArboretumSerpent::IsCeremonyQuest(quest))
        summon->setActive(true);
    summon->SetTempSummonType(lifetime ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_DEAD_DESPAWN);
    summon->InitStats(lifetime);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
}

Player* TrainingOwner(Creature const& actor)
{
    auto summon = actor.ToTempSummon();
    return summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
}

bool CanTrain(Player& player, uint32 quest)
{
    auto status = player.GetQuestStatus(quest);
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && player.GetMapId() == MapId && player.GetZoneId() == 5785 &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

TempSummon* MakeTrainingActor(Player& player, Position const& position, uint32 quest, uint32 spell, uint32 lifetime = 0)
{
    auto summonSpell = sSpellMgr->GetSpellInfo(spell);
    auto effect = summonSpell ? summonSpell->GetEffect(EFFECT_0) : nullptr;
    if (!effect || effect->Effect != SPELL_EFFECT_SUMMON)
        return nullptr;
    return MakeJadeForestQuestActor(player, position, quest, effect->MiscValue, spell, effect->MiscValueB, lifetime);
}

bool ReadFlightMarker(uint64 spawn, uint32 entry, Position& site)
{
    auto data = sObjectMgr->GetCreatureData(spawn);
    if (!data || data->mapid != MapId || data->id != entry)
        return false;
    site.Relocate(data->posX, data->posY, data->posZ, data->orientation);
    return true;
}

bool CreditFlightMarker(Player& player, QuestStatusData& status, uint32 quest, uint32 entry, uint8 index,
    ObjectGuid source = ObjectGuid::Empty)
{
    uint32 const marker = uint32(1) << index;
    uint32 const before = status.SavedScriptData;
    if (before & marker)
        return false;

    int32 const previous = player.GetQuestObjectiveData(quest, entry);
    status.SavedScriptData |= marker;
    player.KilledMonsterCredit(entry, source);
    if (player.GetQuestObjectiveData(quest, entry) > previous)
        return true;
    if (player.getQuestStatus(quest) == &status)
        status.SavedScriptData = before;
    return false;
}

bool SetFlightObjective(Player& player, uint32 id, uint32 entry, ObjectGuid source, int32 value)
{
    auto quest = sQuestDataStore->GetQuestTemplate(id);
    if (!quest || (player.GetGroup() && player.GetGroup()->isRaidGroup() && !quest->IsAllowedInRaid(player.GetMap()->GetDifficultyID())))
        return false;
    auto const& objectives = quest->GetObjectives();
    auto objective = std::find_if(objectives.begin(), objectives.end(), [entry](QuestObjective const& candidate)
    {
        return candidate.Type == QUEST_OBJECTIVE_MONSTER && uint32(candidate.ObjectID) == entry;
    });
    if (objective == objectives.end() || value > objective->Amount)
        return false;

    player.SetQuestObjectiveData(quest, &*objective, value);
    player.SendQuestUpdateAddCredit(quest, source, *objective, value);
    return true;
}

uint32 FlownCheckpointCount(uint32 mask)
{
    uint32 count = 0;
    for (size_t index = 0; index < ArboretumSerpent::CheckpointSpawns.size(); ++index)
        count += (mask >> index) & 1;
    return count;
}

bool IsRacing(Creature& mount);

struct npc_arboretum_checkpoint_flag : ScriptedAI
{
    explicit npc_arboretum_checkpoint_flag(Creature* creature) : ScriptedAI(creature) { }

    void UpdateLifecycle(uint32 /*diff*/) override
    {
        auto base = me->GetVehicleBase();
        auto balloon = base ? base->ToCreature() : nullptr;
        auto kit = base ? base->GetVehicleKit() : nullptr;
        if (!balloon || balloon->GetEntry() != CheckpointBalloon || balloon->GetMapId() != MapId ||
            !balloon->IsAlive() || !kit || kit->GetPassenger(0) != me)
            return;

        auto const& spawns = ArboretumSerpent::CheckpointSpawns;
        auto found = std::find(spawns.begin(), spawns.end(), balloon->GetDBTableGUIDLow());
        if (found == spawns.end())
            return;

        std::list<Player*> nearby;
        me->GetPlayerListInGrid(nearby, 12.0f);
        for (auto player : nearby)
        {
            auto mount = player->GetVehicleCreatureBase();
            auto seat = mount ? mount->GetVehicleKit() : nullptr;
            if (!mount || !mount->IsFlying() || !seat || seat->GetPassenger(0) != player || TrainingOwner(*mount) != player ||
                mount->IsQuestObjectExpired() || !mount->InSamePhase(me) || mount->GetExactDist(me) > 6.0f)
                continue;

            uint32 const quest = IsRacing(*mount) ? SkyRace : CheckpointTraining;
            auto status = player->getQuestStatus(quest);
            if (!status || status->Status != QUEST_STATUS_INCOMPLETE || !CanTrain(*player, quest) ||
                !status->ScriptObjects || mount->GetQuestObjectScope().lock() != status->ScriptObjects)
                continue;

            uint32 const bit = uint32(1) << (found - spawns.begin());
            if (status->SavedScriptData & bit)
                continue;
            uint32 const mask = status->SavedScriptData | bit;
            if (!SetFlightObjective(*player, quest, CheckpointBalloon, balloon->GetGUID(), FlownCheckpointCount(mask)))
                continue;
            status->SavedScriptData = mask;
            if (player->CanCompleteQuest(quest))
                player->CompleteQuest(quest);
            else
                player->SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);
        }
    }
};

struct npc_arboretum_flight_instructor : ScriptedAI
{
    explicit npc_arboretum_flight_instructor(Creature* creature) : ScriptedAI(creature) { }

    void Prepare(Player& owner, Creature& pupil, Creature& serpent)
    {
        _pupil = pupil.GetGUID();
        _serpent = serpent.GetGUID();
        _pupilSpeed = pupil.GetSpeed(MOVE_FLIGHT);
        serpent.SetCanFly(true);
        me->EnterVehicle(&serpent, 0, true);
        Speak(owner, 67030);
    }

    void Stop()
    {
        if (_stopped)
            return;
        _stopped = true;
        if (auto owner = TrainingOwner(*me))
            owner->RemoveAurasDueToSpell(GuideRope, me->GetGUID());
        if (me->GetVehicle())
            me->ExitVehicle();
        if (auto serpent = ObjectAccessor::GetCreature(*me, _serpent))
            serpent->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stopped || !_pupil)
            return;
        auto owner = TrainingOwner(*me);
        auto pupil = ObjectAccessor::GetCreature(*me, _pupil);
        auto serpent = ObjectAccessor::GetCreature(*me, _serpent);
        if (!owner || !pupil || !serpent || !CanTrain(*owner, SpeedTraining) || me->IsQuestObjectExpired() ||
            owner->GetQuestStatus(SpeedTraining) != QUEST_STATUS_INCOMPLETE || owner->GetVehicleBase() != pupil ||
            (_started && me->GetVehicleBase() != serpent))
        {
            Stop();
            return;
        }

        if (!_started)
        {
            if (me->GetVehicleBase() == serpent && pupil->IsFlying() && pupil->GetExactDist(serpent) <= 35.0f)
            {
                // The native rope is a scripted dummy aura connecting the real guide and pupil.
                if (!me->AddAura(GuideRope, owner))
                {
                    Stop();
                    return;
                }
                _started = true;
                Speak(*owner, 57223);
                Speak(*owner, 57235);
                FlyToMarker(*serpent);
            }
            else if (diff >= _startWait)
                Stop();
            else
                _startWait -= diff;
            return;
        }

        if (diff >= _legRemaining)
        {
            Stop();
            return;
        }
        _legRemaining -= diff;
        bool const last = _marker + 1 == std::size(SpeedRoute);
        bool const landing = last && pupil->GetExactDist(_destination) <= 22.0f;
        if (pupil->GetExactDist(serpent) > 65.0f || (!pupil->IsFlying() && !landing))
        {
            if (!_separated)
                Speak(*owner, 57234);
            _separated += diff;
            if (_separated >= 5000)
                Stop();
            return;
        }
        _separated = 0;
        if (!serpent->movespline->Finalized() || serpent->GetExactDist(_destination) > 3.0f)
            return;

        bool const finish = SpeedRoute[_marker].Entry == FinishLine;
        if (pupil->GetExactDist(_destination) > (last || finish ? 22.0f : 45.0f))
        {
            _atMarkerWait += diff;
            if (_atMarkerWait >= 8000)
                Stop();
            return;
        }
        _atMarkerWait = 0;
        if (uint32 text = SpeedRoute[_marker].Text)
            Speak(*owner, text);
        if (!last)
        {
            ++_marker;
            FlyToMarker(*serpent);
            return;
        }

        owner->KilledMonsterCredit(FlightGuide, me->GetGUID());
        if (owner->GetQuestStatus(SpeedTraining) == QUEST_STATUS_COMPLETE)
            Speak(*owner, 67077);
        Stop();
    }

private:
    void Speak(Player& owner, uint32 text)
    {
        auto lines = sCreatureTextMgr->GetTextGroup(FlightGuide, 0);
        if (!lines)
            return;
        auto line = std::find_if(lines->begin(), lines->end(), [text](CreatureTextEntry const& candidate)
        {
            return candidate.BroadcastTextID == text;
        });
        if (line != lines->end())
            sCreatureTextMgr->SendText(me, &*line, owner.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    }

    void FlyToMarker(Creature& serpent)
    {
        auto const& marker = SpeedRoute[_marker];
        if (!marker.Spawn)
            _destination = TrainingLanding.GetPositionWithOffset({4.0f, 6.0f, 3.0f, 0.0f});
        else if (!ReadFlightMarker(marker.Spawn, marker.Entry, _destination))
        {
            Stop();
            return;
        }
        float progress = float(_marker) / float(std::size(SpeedRoute) - 1);
        Movement::MoveSplineInit flight(serpent);
        if (marker.Via)
        {
            Movement::PointsArray points{
                {serpent.GetPositionX(), serpent.GetPositionY(), serpent.GetPositionZ()},
                {marker.Via->GetPositionX(), marker.Via->GetPositionY(), marker.Via->GetPositionZ()},
                {_destination.GetPositionX(), _destination.GetPositionY(), _destination.GetPositionZ()}
            };
            flight.MovebyPath(points);
        }
        else
            flight.MoveTo(_destination, false);
        flight.SetFly();
        flight.SetUncompressed();
        flight.SetVelocity(_pupilSpeed * (0.85f + 0.32f * progress));
        _legRemaining = flight.Launch() + 12000;
    }

    ObjectGuid _pupil;
    ObjectGuid _serpent;
    Position _destination;
    float _pupilSpeed = 0.0f;
    size_t _marker = 0;
    uint32 _startWait = 30000;
    uint32 _separated = 0;
    uint32 _atMarkerWait = 0;
    uint32 _legRemaining = 0;
    bool _started = false;
    bool _stopped = false;
};

struct npc_arboretum_training_ring : ScriptedAI
{
    explicit npc_arboretum_training_ring(Creature* creature) : ScriptedAI(creature) { }

    void SetPennantSegment(uint32 quest, uint8 index)
    {
        _quest = quest;
        _segment = index;
        me->SetDisplayId(16946);
        DoCastSelf(CloudRingVisual, true);
        DoCastSelf(CloudRingField, true);
    }

    void Cross(Player& player)
    {
        auto mount = player.GetVehicleBase();
        auto kit = mount ? mount->GetVehicleKit() : nullptr;
        auto scope = me->GetQuestObjectScope().lock();
        auto status = player.getQuestStatus(_quest);
        if (!scope || me->IsQuestObjectExpired() || TrainingOwner(*me) != &player ||
            !CanTrain(player, _quest) || !status || status->Status != QUEST_STATUS_INCOMPLETE ||
            !kit || kit->GetPassenger(0) != &player || !mount->ToCreature() || !mount->IsFlying() ||
            mount->GetQuestObjectScope().lock() != scope || mount->GetExactDist(me) > 8.0f)
            return;

        if (_quest == RingTraining && !CreditFlightMarker(player, *status, RingTraining, CloudRingCredit, _segment))
            return;
        player.CastSpell(&player, FleetWinds, true);
        me->DespawnOrUnsummon();
    }

private:
    uint32 _quest = 0;
    uint8 _segment = 0;
};

struct at_arboretum_training_ring : AreaTriggerAI
{
    explicit at_arboretum_training_ring(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    void CalculateDuration(int32& duration) override
    {
        auto caster = at->GetCaster();
        if (at->GetSpellId() == CloudRingField && caster && caster->GetEntry() == CloudRingActor &&
            at->InheritQuestObjectScope(caster))
            duration = -1; // The personal ring actor owns the field until crossing or dismount.
    }

    bool CreateUnitList(std::list<Unit*>& result) override
    {
        auto caster = at->GetCaster();
        auto ring = caster ? caster->ToCreature() : nullptr;
        if (ring)
            if (auto owner = TrainingOwner(*ring))
                result.push_back(owner);
        return true;
    }

    void OnUnitEnter(Unit* unit) override
    {
        auto caster = at->GetCaster();
        auto ring = caster ? caster->ToCreature() : nullptr;
        if (at->GetSpellId() == CloudRingField && ring && ring->GetEntry() == CloudRingActor && unit->IsPlayer())
            if (auto controller = dynamic_cast<npc_arboretum_training_ring*>(ring->AI()))
                controller->Cross(*unit->ToPlayer());
    }
};

void RaceText(Creature* speaker, Player& owner, uint32 text, ChatMsg type = CHAT_MSG_MONSTER_SAY)
{
    CreatureTextEntry message{};
    message.BroadcastTextID = text;
    sCreatureTextMgr->SendText(speaker, &message, owner.GetGUID(), type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

bool IsUnderFinishLine(Position const& rider, Position const& line)
{
    float const x = rider.GetPositionX() - line.GetPositionX();
    float const y = rider.GetPositionY() - line.GetPositionY();
    float const z = rider.GetPositionZ() - line.GetPositionZ();
    float const faceX = std::cos(line.GetOrientation());
    float const faceY = std::sin(line.GetOrientation());
    return z >= -8.0f && z <= 1.0f && std::abs(x * faceX + y * faceY) <= 4.0f &&
        std::abs(y * faceX - x * faceY) <= 9.0f;
}

struct npc_arboretum_race_starter : ScriptedAI
{
    explicit npc_arboretum_race_starter(Creature* creature) : ScriptedAI(creature) { }

    bool Prepare(Player& owner, Creature& pupil)
    {
        _pupil = pupil.GetGUID();
        for (auto const& marker : RaceRoute)
        {
            Position pos;
            if (!ReadFlightMarker(marker.Spawn, marker.Entry, pos))
                return false;
            if (marker.Via)
                _route.push_back(*marker.Via);
            if (marker.Entry == FinishLine)
                pos.m_positionZ -= 3.0f;
            _route.push_back(pos);
        }

        constexpr std::array<uint32, 5> RiderSpells{110860, 110869, 110868, 110867, 110866};
        for (size_t index = 0; index < _racers.size(); ++index)
        {
            auto const start = _route.front().GetPositionWithOffset({0.0f, 4.0f * (float(index) - 2.0f), -9.0f, 0.0f});
            auto& racer = _racers[index];
            auto mount = MakeTrainingActor(owner, start, SkyRace, 110861 + index, RaceLifetime);
            if (!mount)
                return false;
            racer.Mount = mount->GetGUID();
            mount->SetCanFly(true);
            mount->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
            auto rider = MakeTrainingActor(owner, start, SkyRace, RiderSpells[index], RaceLifetime);
            if (!rider || !mount->GetVehicleKit())
                return false;
            racer.Rider = rider->GetGUID();
            rider->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
            rider->EnterVehicle(mount, 0, true);
        }
        RaceText(me, owner, 57289);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stopped)
            return;
        auto owner = TrainingOwner(*me);
        auto mount = FindActor(_pupil);
        if (!owner || !mount || !CanTrain(*owner, SkyRace) || owner->GetVehicleBase() != mount)
        {
            Stop();
            return;
        }
        if (_started)
            return;

        static constexpr std::array<uint32, 6> Lines{57290, 57308, 57291, 57292, 57293, 57294};
        if (_untilLine > diff)
        {
            _untilLine -= diff;
            return;
        }
        if (mount->GetExactDist(TrainingLanding) > 42.0f)
        {
            Stop();
            return;
        }
        RaceText(me, *owner, Lines[_line++]);
        _untilLine = _line < 3 ? 3000 : 1000;
        if (_line == Lines.size())
            _started = LaunchRacers(*owner);
    }

    bool IsRunning() const { return _started && !_stopped; }

    void Finish(Player& owner, Creature& line)
    {
        if (!IsRunning() || owner.GetQuestStatus(SkyRace) != QUEST_STATUS_COMPLETE)
            return;
        uint32 place = 0;
        for (auto const& racer : _racers)
            if (auto mount = FindActor(racer.Mount); mount && mount->movespline->Finalized() && IsUnderFinishLine(*mount, line))
                ++place;

        RaceText(&line, owner, 57296 + place, CHAT_MSG_RAID_BOSS_EMOTE);
        owner.CastSpell(&owner, 110880 + place, true);
        if (auto mount = FindActor(_pupil))
            if (auto boost = mount->GetAura(FleetWinds); boost && boost->GetStackAmount() >= 10)
            {
                owner.CastSpell(&owner, 128959, true);
                // The 26972 criterion still uses the retired 110877 finish event.
                owner.UpdateAchievementCriteria(CRITERIA_TYPE_BE_SPELL_TARGET, 110877, 0, 0, &line);
            }
        Stop();
    }

    void Stop()
    {
        if (_stopped)
            return;
        _stopped = true;
        if (_started)
            if (auto owner = TrainingOwner(*me))
                owner->SendMusic(0);
        for (auto const& racer : _racers)
        {
            if (auto rider = FindActor(racer.Rider))
            {
                rider->ExitVehicle();
                rider->DespawnOrUnsummon();
            }
            if (auto mount = FindActor(racer.Mount))
                mount->DespawnOrUnsummon();
        }
        DespawnRings();
        me->DespawnOrUnsummon();
    }

private:
    struct Racer
    {
        ObjectGuid Rider;
        ObjectGuid Mount;
    };

    Creature* FindActor(ObjectGuid const& guid) const
    {
        auto actor = ObjectAccessor::GetCreature(*me, guid);
        return actor && actor->IsAlive() && !actor->IsQuestObjectExpired() &&
            actor->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock() ? actor : nullptr;
    }

    bool LaunchRacers(Player& owner)
    {
        constexpr std::array<float, 5> Velocities{22.0f, 18.0f, 24.0f, 20.0f, 29.0f};
        for (size_t index = 0; index < _racers.size(); ++index)
        {
            auto mount = FindActor(_racers[index].Mount);
            auto rider = FindActor(_racers[index].Rider);
            if (!mount || !rider || !mount->GetVehicleKit() || mount->GetVehicleKit()->GetPassenger(0) != rider)
            {
                Stop();
                return false;
            }
            Movement::PointsArray points{{mount->GetPositionX(), mount->GetPositionY(), mount->GetPositionZ()}};
            for (auto const& pos : _route)
                points.emplace_back(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
            Movement::MoveSplineInit flight(*mount);
            flight.MovebyPath(points);
            flight.SetFly();
            flight.SetUncompressed();
            flight.SetVelocity(Velocities[index]);
            if (!flight.Launch())
            {
                Stop();
                return false;
            }
        }

        MakeRaceRings(owner);
        RaceText(me, owner, 57295, CHAT_MSG_RAID_BOSS_EMOTE);
        owner.SendMusic(32015);
        return true;
    }

    void MakeRaceRings(Player& owner)
    {
        for (size_t index = 1; index < _route.size(); ++index)
        {
            auto const& from = _route[index - 1];
            auto const& to = _route[index];
            float const dx = to.GetPositionX() - from.GetPositionX();
            float const dy = to.GetPositionY() - from.GetPositionY();
            float const length = std::sqrt(dx * dx + dy * dy);
            if (length < 16.0f)
                continue;
            float const fraction = frand(0.35f, 0.65f);
            float const offset = frand(-4.0f, 4.0f) / length;
            Position site(from.GetPositionX() + dx * fraction - dy * offset,
                from.GetPositionY() + dy * fraction + dx * offset,
                from.GetPositionZ() + (to.GetPositionZ() - from.GetPositionZ()) * fraction,
                from.GetAngle(to.GetPositionX(), to.GetPositionY()));
            if (!me->GetMap()->isInLineOfSight(from.GetPositionX(), from.GetPositionY(), from.GetPositionZ(),
                site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), me->GetPhases(), VMAP::ModelIgnoreFlags::Nothing, nullptr, me))
                continue;
            if (auto ring = MakeJadeForestQuestActor(owner, site, SkyRace, CloudRingActor, CloudRingField, 64, RaceLifetime))
            {
                _rings.push_back(ring->GetGUID());
                if (auto controller = dynamic_cast<npc_arboretum_training_ring*>(ring->AI()))
                    controller->SetPennantSegment(SkyRace, 0);
            }
        }
    }

    void DespawnRings()
    {
        for (auto const& guid : _rings)
            if (auto ring = FindActor(guid))
                ring->DespawnOrUnsummon();
        _rings.clear();
    }

    std::array<Racer, 5> _racers;
    std::vector<Position> _route;
    std::vector<ObjectGuid> _rings;
    ObjectGuid _pupil;
    uint32 _untilLine = 5000;
    size_t _line = 0;
    bool _started = false;
    bool _stopped = false;
};

struct npc_arboretum_training_mount : ScriptedAI
{
    explicit npc_arboretum_training_mount(Creature* creature) : ScriptedAI(creature) { }

    // The trainee controls movement while this AI keeps the lesson and its rings active.
    void OnCharmed(bool /*apply*/) override { }

    void Arrive(uint32 quest)
    {
        _quest = quest;
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetCanFly(true);
        Movement::MoveSplineInit flight(*me);
        flight.MoveTo(TrainingLanding, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        _arrival = flight.Launch();
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto owner = TrainingOwner(*me);
        if (!apply)
        {
            if (owner && passenger == owner)
            {
                ClearGuide();
                ClearRings();
                owner->RemoveAurasDueToSpell(RidingSerpent);
                if (_quest == SkyRace)
                {
                    if (auto race = GetRace())
                        race->Stop();
                    me->DespawnOrUnsummon(200);
                }
            }
            return;
        }
        if (seat != 0 || !owner || passenger != owner || !CanTrain(*owner, _quest) || me->IsQuestObjectExpired() || _arrival)
        {
            passenger->ExitVehicle();
            return;
        }
        me->SetCanFly(true);
        owner->CastSpell(owner, RidingSerpent, true);
        if ((_quest == RingTraining || _quest == CheckpointTraining) && owner->GetQuestStatus(_quest) == QUEST_STATUS_INCOMPLETE)
            MakeRings(*owner);
        else if (_quest == SpeedTraining)
            BeginSpeedLesson(*owner);
        else if (_quest == SkyRace)
            BeginRace(*owner);
    }

    void BeginSpeedLesson(Player& owner)
    {
        if (_quest != SpeedTraining || owner.GetQuestStatus(_quest) != QUEST_STATUS_INCOMPLETE || !_guide.IsEmpty() ||
            owner.GetVehicleBase() != me || me->IsQuestObjectExpired() || me->GetExactDist(TrainingLanding) > 24.0f)
            return;

        Position const start = TrainingLanding.GetPositionWithOffset({4.0f, 6.0f, 3.0f, 0.0f});
        auto guide = MakeTrainingActor(owner, start, _quest, FlightGuideSummon);
        if (!guide)
            return;
        auto serpent = MakeTrainingActor(owner, start, _quest, GuideSerpentSummon);
        auto ai = dynamic_cast<npc_arboretum_flight_instructor*>(guide->AI());
        if (!serpent || !serpent->GetVehicleKit() || !ai)
        {
            guide->DespawnOrUnsummon();
            if (serpent)
                serpent->DespawnOrUnsummon();
            return;
        }
        _guide = guide->GetGUID();
        ai->Prepare(owner, *me, *serpent);
        MakeRings(owner);
    }

    void UpdateAI(uint32 diff) override
    {
        auto owner = TrainingOwner(*me);
        if (!owner || !CanTrain(*owner, _quest) || me->IsQuestObjectExpired() ||
            (!owner->IsOnVehicle(me) && !owner->IsWithinDistInMap(me, 45.0f)))
        {
            ClearGuide();
            ClearRings();
            if (owner && owner->IsOnVehicle(me))
                owner->ExitVehicle();
            me->DespawnOrUnsummon();
            return;
        }
        if (_guide && !ObjectAccessor::GetCreature(*me, _guide))
        {
            _guide.Clear();
            ClearRings();
        }
        if (!_arrival)
            return;
        if (_arrival > diff)
        {
            _arrival -= diff;
            return;
        }
        _arrival = 0;
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void UpdateLifecycle(uint32 /*diff*/) override
    {
        // A fast rider can clear the finish line between throttled creature AI updates.
        if (_quest == SkyRace && !_arrival && !me->IsQuestObjectExpired())
            if (auto owner = TrainingOwner(*me); owner && owner->GetVehicleBase() == me &&
                CanTrain(*owner, SkyRace) && owner->GetQuestStatus(SkyRace) == QUEST_STATUS_INCOMPLETE)
                UpdateRace(*owner);
    }

    npc_arboretum_race_starter* GetRace() const
    {
        auto guide = ObjectAccessor::GetCreature(*me, _raceGuide);
        return guide && guide->GetEntry() == RaceStarter && guide->IsAlive() && !guide->IsQuestObjectExpired() &&
            guide->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock() ?
            dynamic_cast<npc_arboretum_race_starter*>(guide->AI()) : nullptr;
    }

private:
    void BeginRace(Player& owner)
    {
        auto status = owner.getQuestStatus(SkyRace);
        if (!status || status->Status != QUEST_STATUS_INCOMPLETE || !owner.GetQuestRewardStatus(CheckpointTraining) ||
            me->GetExactDist(TrainingLanding) > 12.0f || _raceGuide)
            return;
        auto guide = MakeTrainingActor(owner, TrainingLanding, SkyRace, SummonRaceStarter, RaceLifetime);
        auto race = guide ? dynamic_cast<npc_arboretum_race_starter*>(guide->AI()) : nullptr;
        if (!race || !race->Prepare(owner, *me) ||
            !SetFlightObjective(owner, SkyRace, CheckpointBalloon, ObjectGuid::Empty, 0) ||
            !SetFlightObjective(owner, SkyRace, FinishLine, ObjectGuid::Empty, 0))
        {
            if (race)
                race->Stop();
            else if (guide)
                guide->DespawnOrUnsummon();
            owner.ExitVehicle();
            return;
        }
        status->SavedScriptData = 0;
        owner.RemoveAurasDueToSpell(FleetWinds);
        _raceGuide = guide->GetGUID();
    }

    void UpdateRace(Player& owner)
    {
        auto race = GetRace();
        if (!race)
        {
            owner.ExitVehicle();
            return;
        }
        if (!race->IsRunning() || !me->IsFlying())
            return;

        auto line = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, FinishLine, ArboretumFinishLine));
        if (!line || !line->IsAlive() || !line->InSamePhase(me) || !IsUnderFinishLine(*me, *line))
        {
            _warnedAtFinish = false;
            return;
        }
        auto status = owner.getQuestStatus(SkyRace);
        if (!status || (status->SavedScriptData & ArboretumSerpent::AllTrainingCheckpoints) != ArboretumSerpent::AllTrainingCheckpoints)
        {
            if (!_warnedAtFinish)
                RaceText(line, owner, 57302, CHAT_MSG_RAID_BOSS_EMOTE);
            _warnedAtFinish = true;
            return;
        }
        if (SetFlightObjective(owner, SkyRace, FinishLine, line->GetGUID(), 1) && owner.CanCompleteQuest(SkyRace))
        {
            owner.CompleteQuest(SkyRace);
            race->Finish(owner, *line);
        }
    }

    void ClearGuide()
    {
        if (auto guide = ObjectAccessor::GetCreature(*me, _guide))
            if (auto ai = dynamic_cast<npc_arboretum_flight_instructor*>(guide->AI()))
                ai->Stop();
        _guide.Clear();
    }

    void ClearRings()
    {
        for (auto const& guid : _rings)
            if (auto ring = ObjectAccessor::GetCreature(*me, guid))
                ring->DespawnOrUnsummon();
        _rings.clear();
    }

    void MakeRings(Player& owner)
    {
        auto status = owner.getQuestStatus(RingTraining);
        if (_quest == RingTraining && !status)
            return;
        size_t const markers = _quest == RingTraining ? FlightPennants.size() : std::size(SpeedRoute);
        for (uint8 index = 0; index + 1 < markers; ++index)
        {
            if (_quest == RingTraining && (status->SavedScriptData & (uint32(1) << index)))
                continue;
            auto first = _quest == RingTraining ? SpeedTrainingMarker{FlightPennants[index]} : SpeedRoute[index];
            auto last = _quest == RingTraining ? SpeedTrainingMarker{FlightPennants[index + 1]} : SpeedRoute[index + 1];
            Position from, to;
            if (!ReadFlightMarker(first.Spawn, first.Entry, from) || !ReadFlightMarker(last.Spawn, last.Entry, to))
                continue;
            if (last.Via)
                from = *last.Via;
            Position const site((from.GetPositionX() + to.GetPositionX()) / 2.0f,
                (from.GetPositionY() + to.GetPositionY()) / 2.0f, (from.GetPositionZ() + to.GetPositionZ()) / 2.0f,
                from.GetAngle(to.GetPositionX(), to.GetPositionY()));
            auto ring = MakeJadeForestQuestActor(owner, site, _quest, CloudRingActor, CloudRingField, 64, 0);
            if (ring)
                if (auto controller = dynamic_cast<npc_arboretum_training_ring*>(ring->AI()))
                {
                    _rings.push_back(ring->GetGUID());
                    controller->SetPennantSegment(_quest, index);
                }
        }
    }

    std::vector<ObjectGuid> _rings;
    ObjectGuid _guide;
    ObjectGuid _raceGuide;
    uint32 _quest = 0;
    uint32 _arrival = 0;
    bool _warnedAtFinish = false;
};

bool IsRacing(Creature& mount)
{
    auto controller = dynamic_cast<npc_arboretum_training_mount*>(mount.AI());
    auto race = controller ? controller->GetRace() : nullptr;
    return race && race->IsRunning();
}

void CallTrainingSerpent(Player& player, Creature& instructor, uint32 quest)
{
    if (instructor.GetDBTableGUIDLow() != ArboretumWindblade || player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE ||
        !CanTrain(player, quest) || !player.IsWithinDistInMap(&instructor, INTERACTION_DISTANCE) ||
        !player.IsWithinLOSInMap(&instructor))
        return;
    if (auto vehicle = player.GetVehicleBase())
    {
        if (quest == SpeedTraining)
            if (auto creature = vehicle->ToCreature())
                if (auto controller = dynamic_cast<npc_arboretum_training_mount*>(creature->AI()))
                    controller->BeginSpeedLesson(player);
        return;
    }
    for (uint32 entry : {58441u, 58442u, 58443u})
        for (auto const& guid : *player.GetSummonList(entry))
            if (auto mount = ObjectAccessor::GetCreature(player, guid); mount && mount->IsInWorld() &&
                mount->HasQuestObjectScope() && !mount->IsQuestObjectExpired())
                return;

    auto color = GetDeliveredEgg(player);
    auto index = color ? size_t(color - SerpentEggs.data()) : 2;
    uint32 const spell = TrainingSummons[index];
    Position const arrival(1601.57f, -2609.71f, 150.51f, 5.54f);
    if (auto mount = MakeTrainingActor(player, arrival, quest, spell))
        if (auto controller = dynamic_cast<npc_arboretum_training_mount*>(mount->AI()))
        {
            if (quest == SkyRace)
                RaceText(&instructor, player, WindbladeLaunchText);
            else
                instructor.Talk(quest == CheckpointTraining ? CheckpointLaunchText : WindbladeLaunchText, CHAT_MSG_MONSTER_SAY, 15.0f, &player);
            controller->Arrive(quest);
        }
}

constexpr uint32 QuaRoWhitebrow = 58511;
constexpr uint32 ConjureDuelImage = 130085;

struct npc_arboretum_duel_image : ScriptedAI
{
    explicit npc_arboretum_duel_image(Creature* creature) : ScriptedAI(creature) { }

    void SetTrainer(Creature& trainer)
    {
        _trainer = trainer.GetGUID();
        me->setFaction(trainer.getFaction());
        DoCastSelf(130101, true);
    }

    void UpdateAI(uint32 diff) override
    {
        auto trainer = ObjectAccessor::GetCreature(*me, _trainer);
        auto owner = TrainingOwner(*me);
        if (!owner || !trainer || !trainer->AI() || me->IsQuestObjectExpired() ||
            trainer->AI()->GetGUID(ArboretumSerpent::TrainerChallengerGuid) != owner->GetGUID())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_untilCast > diff)
        {
            _untilCast -= diff;
            return;
        }
        _untilCast = 3000;
        DoCast(owner, 130080);
    }

private:
    ObjectGuid _trainer;
    uint32 _untilCast = 1000;
};

struct npc_arboretum_trainer_challenge : SmartAI
{
    explicit npc_arboretum_trainer_challenge(Creature* creature) : SmartAI(creature),
        _challenge(creature->GetMapId() == MapId ?
            ArboretumSerpent::FindTrainerChallenge(creature->GetEntry(), creature->GetDBTableGUIDLow()) : nullptr) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!_challenge)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }
        auto const& choices = player->PlayerTalkClass->GetGossipMenu();
        if (_challenger || menu != me->GetEntry() || option != 0 || !Eligible(*player) ||
            !me->IsAlive() || me->IsInEvadeMode() || me->isInCombat() ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me) ||
            choices.GetMenuId() != menu || !choices.GetItem(option))
            return;

        _challenger = player->GetGUID();
        _intro = 3000;
        _remaining = 63000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        player->PlayerTalkClass->SendCloseGossip();
        Talk(0, player->GetGUID());
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return !_challenge || (!_intro && !_surrender && IsChallenger(target));
    }

    ObjectGuid GetGUID(int32 id) override
    {
        if (id == ArboretumSerpent::TrainerChallengerGuid)
            return _intro || _surrender ? ObjectGuid::Empty : _challenger;
        if (id == ArboretumSerpent::TrainerWinnerGuid)
            return _winner;
        return SmartAI::GetGUID(id);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
        else
            SmartAI::DamageTaken(attacker, damage, type);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!_challenge || !damage || !CanAIAttack(attacker))
            return;

        uint64 const health = me->GetHealth();
        uint64 const floor = std::max<uint64>(1, me->CountPctFromMaxHealth(5));
        uint64 const allowed = health > floor ? health - floor : 0;
        if (damage >= allowed)
        {
            damage = uint32(allowed);
            _surrender = true;
        }
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_challenge || !_challenger)
            return;

        auto player = ObjectAccessor::GetPlayer(*me, _challenger);
        if (!player || !Eligible(*player) || player->GetExactDist(me->GetHomePosition()) > 35.0f || _remaining <= diff)
        {
            EnterEvadeMode();
            return;
        }
        _remaining -= diff;
        if (_surrender)
        {
            if (me->GetHealth() <= std::max<uint64>(1, me->CountPctFromMaxHealth(5)))
            {
                _winner = player->GetGUID();
                player->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
                _winner.Clear();
                Talk(1, player->GetGUID());
                EnterEvadeMode();
            }
            else
                _surrender = false;
            return;
        }
        if (!_intro)
        {
            if (me->GetEntry() == QuaRoWhitebrow)
            {
                if (_imageDelay <= diff)
                {
                    MakeDuelImage(*player);
                    _imageDelay = 9000;
                }
                else
                    _imageDelay -= diff;
            }
            return;
        }
        if (_intro > diff)
        {
            _intro -= diff;
            return;
        }
        _intro = 0;
        me->setFaction(14);
        DoCastSelf(129772, true);
        SmartAI::AttackStart(player);
    }

    void EnterEvadeMode() override
    {
        if (_challenge)
            RestoreTrainer();
        SmartAI::EnterEvadeMode();
    }

private:
    bool Eligible(Player& player) const
    {
        return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
            !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
            player.GetMap() == me->GetMap() && me->InSamePhase(&player) &&
            player.GetQuestStatus(_challenge->Quest) == QUEST_STATUS_INCOMPLETE;
    }

    bool IsChallenger(Unit const* actor) const
    {
        auto player = actor ? actor->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && _challenger && player->GetGUID() == _challenger && Eligible(*player);
    }

    void MakeDuelImage(Player& player)
    {
        auto const site = me->GetFirstCollisionPosition(5.0f, _imageToLeft ? 0.64f : -0.64f);
        _imageToLeft = !_imageToLeft;
        if (auto image = MakeTrainingActor(player, site, _challenge->Quest, ConjureDuelImage, 15000))
            if (auto ai = dynamic_cast<npc_arboretum_duel_image*>(image->AI()))
                ai->SetTrainer(*me);
    }

    void RestoreTrainer()
    {
        _challenger.Clear();
        _winner.Clear();
        _intro = 0;
        _remaining = 0;
        _imageDelay = 5500;
        _surrender = false;
        me->setFaction(me->GetCreatureTemplate()->faction);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->RemoveAurasDueToSpell(129772);
        me->SetFullHealth();
    }

    ArboretumSerpent::TrainerChallenge const* _challenge;
    ObjectGuid _challenger;
    ObjectGuid _winner;
    uint32 _intro = 0;
    uint32 _remaining = 0;
    uint32 _imageDelay = 5500;
    bool _surrender = false;
    bool _imageToLeft = true;
};

enum CeremonyRole : uint8
{
    CeremonyElder, CeremonySkythorn, CeremonyJenova, CeremonySerpent, CeremonyClone, CeremonyLens,
    CeremonyTarget, CeremonySuchi, CeremonyBao, CeremonyAce, CeremonyWindblade, CeremonyRoles = CeremonyWindblade
};

bool CanWatchCeremony(Player& player, uint32 quest, Position const& shrine)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() && !player.isInFlight() &&
        player.GetMapId() == MapId && player.GetAreaId() == 5931 && player.GetExactDist(shrine) <= 23.0f &&
        player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.GetQuestRewardStatus(Hatching) &&
        player.GetReputationRank(CeremonyReputation) == REP_EXALTED;
}

struct npc_arboretum_ceremony_windblade : ScriptedAI
{
    explicit npc_arboretum_ceremony_windblade(Creature* creature) : ScriptedAI(creature) { }

    bool Prepare(Player& owner, uint32 quest, uint8 color, Position const& shrine, Position const& court)
    {
        _quest = quest;
        _shrine = shrine;
        constexpr std::array<uint32, 3> SerpentSpells{111044, 111045, 111043};
        struct Placement { uint32 Entry; uint32 Spell; Position Offset; };
        std::array<Placement, CeremonyRoles> const actors{{
            {58600, 111048, {1.0f, 0.0f, 0.0f, 0.0f}},
            {58601, 111047, {0.0f, 3.2f, 0.0f, 0.0f}},
            {58602, 111049, {-2.0f, 3.2f, 0.0f, 0.0f}},
            {0, SerpentSpells[color], {5.2f, 4.0f, 0.4f, 2.4f}},
            {58596, 0, {3.0f, 0.0f, 0.0f, 3.1f}},
            {ArboretumSerpent::CeremonyCamera, 0, {21.0f, -10.0f, 11.0f, 3.1f}},
            {58603, 0, {1.0f, 0.0f, 2.0f, 0.0f}},
            {58510, 0, {-5.6f, -2.0f, 0.0f, 0.2f}},
            {58508, 0, {-4.0f, -4.5f, 0.0f, 0.6f}},
            {58506, 0, {-3.0f, 6.0f, 0.0f, 5.2f}}
        }};

        for (size_t index = 0; index < actors.size(); ++index)
        {
            auto const& actor = actors[index];
            auto site = court.GetPositionWithOffset(actor.Offset);
            if (index != CeremonyLens && index != CeremonyTarget)
                site.m_positionZ = me->GetMap()->GetHeight(me->GetPhases(), site.GetPositionX(), site.GetPositionY(),
                    site.GetPositionZ() + 4.0f, true, 12.0f, nullptr, me) + actor.Offset.GetPositionZ();
            auto pilgrim = actor.Spell ? MakeTrainingActor(owner, site, quest, actor.Spell) :
                MakeJadeForestQuestActor(owner, site, quest, actor.Entry, 0, CeremonySummonProperties, CeremonyLifetime);
            if (!pilgrim)
                return false;
            _actors[index] = pilgrim->GetGUID();
            pilgrim->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        }

        auto clone = FindActor(CeremonyClone);
        auto camera = FindActor(CeremonyLens);
        auto subject = FindActor(CeremonyTarget);
        if (!clone || !camera || !subject)
            return false;
        _cameraDestination = court.GetPositionWithOffset({14.28f, -6.8f, 8.0f, 3.1f});
        auto clear = [&](Position const& from, Position const& to)
        {
            return me->GetMap()->isInLineOfSight(from.GetPositionX(), from.GetPositionY(), from.GetPositionZ(),
                to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), owner.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, nullptr, &owner);
        };
        if (!clear(camera->GetPosition(), _cameraDestination) || !clear(_cameraDestination, subject->GetPosition()))
            return false;

        subject->SetDisplayId(11686);
        clone->SetDisplayId(owner.GetDisplayId());
        owner.AddAura(45204, clone);
        clone->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_KNEEL);
        camera->SetFacingTo(camera->GetAngle(subject));
        owner.PlayerTalkClass->SendCloseGossip();
        owner.SetViewpoint(camera, true);
        owner.SetSeer(camera);
        owner.UpdateVisibilityForPlayer();

        Movement::MoveSplineInit shot(*camera);
        shot.MoveTo(_cameraDestination, false);
        shot.SetFacing(_cameraDestination.GetAngle(subject));
        shot.SetFly();
        shot.SetVelocity(1.45f);
        shot.Launch();
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_quest || _done)
            return;
        auto owner = TrainingOwner(*me);
        auto camera = FindActor(CeremonyLens);
        if (!owner || !CanWatchCeremony(*owner, _quest, _shrine) || !camera || owner->GetViewpoint() != camera ||
            owner->m_seer != camera || me->IsQuestObjectExpired())
        {
            Stop(owner);
            return;
        }
        for (uint8 role = 0; role < CeremonyRoles; ++role)
            if (!FindActor(CeremonyRole(role)))
            {
                Stop(owner);
                return;
            }

        struct Line { uint32 Time; CeremonyRole Role; uint32 Text; };
        static constexpr Line Lines[] = {
            {14000, CeremonyElder, 57348}, {30000, CeremonySkythorn, 57350},
            {36500, CeremonyWindblade, 57351}, {42000, CeremonyJenova, 57352},
            {50000, CeremonyElder, 57349}, {57000, CeremonyElder, 57355},
            {63000, CeremonySuchi, 67231}, {66000, CeremonyBao, 67229}, {69000, CeremonyAce, 67230}
        };
        _elapsed += diff;
        while (_line < std::size(Lines) && Lines[_line].Time <= _elapsed)
        {
            auto const& line = Lines[_line];
            auto speaker = FindActor(line.Role);
            if (!speaker || !sBroadcastTextStore.LookupEntry(line.Text))
            {
                Stop(owner);
                return;
            }
            CreatureTextEntry message{};
            message.BroadcastTextID = line.Text;
            sCreatureTextMgr->SendText(speaker, &message, owner->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            if (line.Text == 57355)
                FindActor(CeremonyClone)->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
            ++_line;
        }

        if (_elapsed >= 75000 && _line == std::size(Lines) && camera->movespline->Finalized() &&
            camera->GetExactDist(_cameraDestination) < 3.0f)
        {
            owner->KilledMonsterCredit(ArboretumSerpent::CeremonyWindblade, me->GetGUID());
            Stop(owner);
        }
        else if (_elapsed >= CeremonyLifetime - 5000)
            Stop(owner);
    }

private:
    Creature* FindActor(CeremonyRole role)
    {
        if (role == CeremonyWindblade)
            return me;
        auto actor = ObjectAccessor::GetCreature(*me, _actors[role]);
        return actor && actor->IsInWorld() && actor->IsAlive() && !actor->IsQuestObjectExpired() &&
            actor->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock() ? actor : nullptr;
    }

    void Stop(Player* owner)
    {
        _done = true;
        if (owner)
        {
            owner->CancelQuestObjects(_quest);
            return;
        }
        for (auto const& guid : _actors)
            if (auto actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<ObjectGuid, CeremonyRoles> _actors;
    Position _shrine;
    Position _cameraDestination;
    uint32 _quest = 0;
    uint32 _elapsed = 0;
    size_t _line = 0;
    bool _done = false;
};

void BeginCeremony(Player& player, Creature& elder, uint32 quest)
{
    auto const& quests = ArboretumSerpent::CeremonyQuests;
    auto chosen = std::find(quests.begin(), quests.end(), quest);
    auto delivered = GetDeliveredEgg(player);
    if (chosen == quests.end() || elder.GetDBTableGUIDLow() != ArboretumElderAnli || !elder.IsAlive() ||
        !CanWatchCeremony(player, quest, elder.GetPosition()) || !player.IsWithinDistInMap(&elder, INTERACTION_DISTANCE) ||
        !player.IsWithinLOSInMap(&elder) || player.GetViewpoint() || !delivered ||
        uint8(chosen - quests.begin()) != uint8(delivered - SerpentEggs.data()))
        return;

    auto shrine = elder.GetPosition();
    auto court = shrine.GetPositionWithOffset({11.5f, -1.0f, 0.0f, 0.0f});
    auto windblade = MakeTrainingActor(player, court.GetPositionWithOffset({0.0f, -3.2f, 0.0f, 0.0f}), quest, 111042);
    if (!windblade)
        return;
    windblade->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    auto controller = dynamic_cast<npc_arboretum_ceremony_windblade*>(windblade->AI());
    if (!controller || !controller->Prepare(player, quest, uint8(chosen - quests.begin()), shrine, court))
        player.CancelQuestObjects(quest);
}

struct npc_arboretum_elder_anli : ScriptedAI
{
    explicit npc_arboretum_elder_anli(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override { BeginCeremony(*player, *me, quest->GetQuestId()); }

    void sGossipHello(Player* player) override
    {
        if (auto delivered = GetDeliveredEgg(*player))
            BeginCeremony(*player, *me, ArboretumSerpent::CeremonyQuests[delivered - SerpentEggs.data()]);
    }

    void sQuestReward(Player* player, Quest const* quest, uint32 /*reward*/) override
    {
        if (me->GetDBTableGUIDLow() != ArboretumElderAnli || !ArboretumSerpent::IsCeremonyQuest(quest->GetQuestId()))
            return;
        CreatureTextEntry message{};
        message.BroadcastTextID = 67269;
        sCreatureTextMgr->SendText(me, &message, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    }
};

struct npc_arboretum_hatching_view : ScriptedAI
{
    explicit npc_arboretum_hatching_view(Creature* creature) : ScriptedAI(creature) { }

    void SetEgg(TempSummon const& egg, SerpentEgg const& color)
    {
        _egg = egg.GetGUID();
        _color = &color;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_color)
            return;

        auto trainer = me->ToTempSummon();
        Player* player = trainer ? ObjectAccessor::GetPlayer(*me, trainer->GetSummonerGUID()) : nullptr;
        Creature* egg = ObjectAccessor::GetCreature(*me, _egg);
        auto scope = me->GetQuestObjectScope().lock();
        if (!player || !CanWatchHatching(*player, *me) || !scope || me->IsQuestObjectExpired() ||
            !egg || egg->IsDespawn() || !egg->IsAlive() || egg->GetQuestObjectScope().lock() != scope)
        {
            if (egg)
                egg->DespawnOrUnsummon();
            _color = nullptr;
            me->DespawnOrUnsummon();
            return;
        }

        constexpr std::array<uint32, 4> DialogueTime{4000, 8000, 14000, 18000};
        constexpr std::array<uint32, 4> DialogueText{57076, 57077, 57078, 57079};
        _elapsed += diff;
        auto texts = sCreatureTextMgr->GetTextGroup(HatchInstructor, 3);
        while (_line < DialogueTime.size() && _elapsed >= DialogueTime[_line])
        {
            if (texts)
            {
                auto text = std::find_if(texts->begin(), texts->end(), [this, &DialogueText](CreatureTextEntry const& candidate)
                {
                    return candidate.BroadcastTextID == DialogueText[_line];
                });
                if (text != texts->end())
                    sCreatureTextMgr->SendText(me, &*text, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            }
            ++_line;
        }

        if (_elapsed < 19500)
            return;

        if (MakeJadeForestQuestActor(*player, egg->GetPosition(), Hatching, _color->Hatchling, _color->SummonHatchling, HatchSummonProperties, 8000))
        {
            egg->DespawnOrUnsummon();
            player->KilledMonsterCredit(HatchInstructor);
        }
        else
        {
            egg->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
        }
        _color = nullptr;
    }

private:
    ObjectGuid _egg;
    SerpentEgg const* _color = nullptr;
    uint32 _elapsed = 0;
    size_t _line = 0;
};

void StartHatching(Player& player, Creature& sky)
{
    if (sky.GetEntry() != Skythorn || sky.GetDBTableGUIDLow() != ArboretumSkythorn || !CanWatchHatching(player, sky))
        return;

    auto color = GetDeliveredEgg(player);
    if (!color)
        return;

    for (auto const& guid : *player.GetSummonList(HatchInstructor))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return;

    auto grounded = [&sky](float distance)
    {
        Position position = sky.GetNearPosition(distance, 0.0f);
        float height = position.GetPositionZ();
        sky.UpdateGroundPositionZ(position.GetPositionX(), position.GetPositionY(), height);
        position.Relocate(position.GetPositionX(), position.GetPositionY(), height);
        return position;
    };
    Position eggPosition = grounded(7.0f);
    Position guidePosition = grounded(3.0f);
    auto egg = MakeJadeForestQuestActor(player, eggPosition, Hatching, color->Egg, color->SummonEgg, HatchSummonProperties, 30000);
    if (!egg)
        return;

    auto guide = MakeJadeForestQuestActor(player, guidePosition, Hatching, HatchInstructor, HatchInstructorSpell, HatchSummonProperties, 30000);
    if (guide)
        if (auto ai = dynamic_cast<npc_arboretum_hatching_view*>(guide->AI()))
        {
            ai->SetEgg(*egg, *color);
            return;
        }

    egg->DespawnOrUnsummon();
    if (guide)
        guide->DespawnOrUnsummon();
}

class npc_arboretum_skythorn : public CreatureScript
{
public:
    npc_arboretum_skythorn() : CreatureScript("npc_arboretum_skythorn") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == Hatching)
            StartHatching(*player, *creature);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        StartHatching(*player, *creature);
        return false;
    }
};

bool CanWatchGrowth(Player& player, Creature const& guide)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE && guide.IsAlive() &&
        guide.GetMapId() == MapId && guide.IsWithinDistInMap(&player, 24.f) && player.IsWithinLOSInMap(&guide);
}

Creature* FindGrowthInstructor(Player& player)
{
    for (auto const& guid : *player.GetSummonList(GrowthInstructor))
        if (auto guide = ObjectAccessor::GetCreature(player, guid); guide && guide->HasQuestObjectScope() &&
            !guide->IsDespawn() && !guide->IsQuestObjectExpired() && guide->IsAlive())
            return guide;
    return nullptr;
}

struct npc_arboretum_growth_instructor : ScriptedAI
{
    explicit npc_arboretum_growth_instructor(Creature* creature) : ScriptedAI(creature) { }

    void SetAdult(TempSummon& adult) { _adult = adult.GetGUID(); }

    Creature* GetAdult() const
    {
        return _adult.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, _adult);
    }

    void Stop()
    {
        if (auto adult = GetAdult())
            adult->DespawnOrUnsummon();
        _adult.Clear();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        auto trainer = me->ToTempSummon();
        auto player = trainer ? ObjectAccessor::GetPlayer(*me, trainer->GetSummonerGUID()) : nullptr;
        auto adult = GetAdult();
        if (!player || !CanWatchGrowth(*player, *me) || !adult || adult->IsDespawn() || !adult->IsAlive())
        {
            if (player)
                player->SendSpellScene(GrowthScene, nullptr, false, player);
            Stop();
            return;
        }

        if (_wait == 0)
            return;
        if (_wait > diff)
        {
            _wait -= diff;
            return;
        }

        _wait = 0;
        sCreatureTextMgr->SendChat(me, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        Movement::MoveSplineInit flight(*adult);
        flight.MoveTo(1647.79f, -2647.67f, 153.89f, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.Launch();
    }

private:
    ObjectGuid _adult;
    uint32 _wait = 2000;
};

struct npc_arboretum_windblade : ScriptedAI
{
    explicit npc_arboretum_windblade(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        uint32 const id = quest->GetQuestId();
        if (id == RingTraining || id == SpeedTraining || id == CheckpointTraining)
            CallTrainingSerpent(*player, *me, id);
    }

    void sGossipHello(Player* player) override
    {
        for (uint32 lesson : {CheckpointTraining, SpeedTraining, RingTraining})
            if (player->GetQuestStatus(lesson) == QUEST_STATUS_INCOMPLETE)
            {
                CallTrainingSerpent(*player, *me, lesson);
                break;
            }
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& choices = player->PlayerTalkClass->GetGossipMenu();
        if (me->GetDBTableGUIDLow() == ArboretumWindblade && menu == Windblade && option == RaceStartOption &&
            choices.GetMenuId() == menu && choices.GetItem(option) && !player->GetVehicle() &&
            player->GetQuestRewardStatus(Hatching) && player->GetQuestRewardStatus(CheckpointTraining) &&
            player->GetReputationRank(CeremonyReputation) >= REP_REVERED)
        {
            player->PlayerTalkClass->SendCloseGossip();
            CallTrainingSerpent(*player, *me, SkyRace);
            return;
        }
        if (me->GetDBTableGUIDLow() != ArboretumWindblade || menu != Windblade || option != 0 ||
            choices.GetMenuId() != menu || !choices.GetItem(option) || !CanWatchGrowth(*player, *me) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !sSpellMgr->GetSpellScene(GrowthScene))
            return;
        player->PlayerTalkClass->SendCloseGossip();
        if (FindGrowthInstructor(*player))
            return;

        auto color = GetDeliveredEgg(*player);
        auto const index = color ? uint32(color - SerpentEggs.data()) : 2;
        Position const approach(1709.67f, -2667.93f, 165.56f, 2.96f);
        player->SendSpellScene(GrowthScene, nullptr, false, player);
        auto trainer = MakeJadeForestQuestActor(*player, me->GetPosition(), Growing, GrowthInstructor,
            SummonGrowthInstructor, HatchSummonProperties, GrowthSceneTimeout + 2000);
        if (!trainer)
            return;
        auto grown = MakeJadeForestQuestActor(*player, approach, Growing, 58526 + index,
            110857 + index, 64, GrowthSceneTimeout + 2000);
        auto ai = dynamic_cast<npc_arboretum_growth_instructor*>(trainer->AI());
        if (!grown || !ai)
        {
            trainer->DespawnOrUnsummon();
            if (grown)
                grown->DespawnOrUnsummon();
            return;
        }
        grown->SetCanFly(true);
        ai->SetAdult(*grown);
        player->SendSpellScene(GrowthScene, nullptr, true, player);
        ObjectGuid const trainerGuid = trainer->GetGUID();
        player->AddDelayedEvent(GrowthSceneTimeout, [player, trainerGuid]
        {
            Creature* current = FindGrowthInstructor(*player);
            if (current && current->GetGUID() != trainerGuid)
                return;
            player->SendSpellScene(GrowthScene, nullptr, false, player);
            if (current)
                if (auto controller = dynamic_cast<npc_arboretum_growth_instructor*>(current->AI()))
                    controller->Stop();
        });
    }
};

class scene_arboretum_serpent_growth : public SceneTriggerScript
{
public:
    scene_arboretum_serpent_growth() : SceneTriggerScript("scene_arboretum_serpent_growth") { }

    bool OnTrigger(Player* player, SpellScene const*, std::string event) override
    {
        if (event != "complete" || !player->HasSceneStatus(GrowthScene, SCENE_COMPLETE))
            return true;
        if (Creature* trainer = FindGrowthInstructor(*player); trainer && CanWatchGrowth(*player, *trainer))
            if (auto controller = dynamic_cast<npc_arboretum_growth_instructor*>(trainer->AI()))
                if (auto adult = controller->GetAdult(); adult && adult->IsAlive() && !adult->IsDespawn() &&
                    adult->GetQuestObjectScope().lock() == trainer->GetQuestObjectScope().lock())
                {
                    player->KilledMonsterCredit(GrowthInstructor);
                    controller->Stop();
                }
        return true;
    }
};

struct npc_arboretum_pen_serpent : ScriptedAI
{
    explicit npc_arboretum_pen_serpent(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (me->GetMapId() != MapId || !ArboretumSerpent::IsPenCompanion(me->GetEntry(), me->GetDBTableGUIDLow()))
            return true;

        Player const* player = seer->ToPlayer();
        if (!player)
            return false;

        QuestStatus const adultDaily = player->GetQuestStatus(AdultPooped);
        bool const hasAdultDaily = adultDaily == QUEST_STATUS_INCOMPLETE || adultDaily == QUEST_STATUS_COMPLETE;
        if (!player->GetQuestRewardStatus(Hatching) && !hasAdultDaily)
            return false;

        // The golden pen serpent was used for characters with older, incomplete colour histories.
        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        bool const grown = player->GetQuestRewardStatus(Growing) || hasAdultDaily;
        return me->GetEntry() == (grown ? color->PenAdult : color->PenHatchling);
    }
};

constexpr uint32 CatchQuest = 30151;
constexpr uint32 BouncyBall = 79043;
constexpr uint32 Juggler = 110562;
constexpr uint32 CatchPractice = 127152;
constexpr uint32 BallShadow = 110560;
constexpr uint32 BallOut = 110558;
constexpr uint32 BallOutImpact = 110559;
constexpr uint32 BallBack = 110577;
constexpr uint32 BallBackImpact = 110576;
constexpr uint32 BallMiss = 110584;
constexpr uint32 BallMarkerSummon = 110568;
constexpr uint32 CatchCredit = 58395;
constexpr uint32 CatchHatchlingSummon = 110571;
constexpr uint32 CatchHatchlingEntry = 58384;
constexpr uint32 CatchPoint = 1;
constexpr float CatchGroundRadius = 235.0f;

Position const CatchPen{1542.8f, -2565.6f, 151.232f};

bool CanPlayCatch(Player& player)
{
    return CanTrain(player, CatchQuest) && player.IsActiveQuest(CatchQuest) && player.GetQuestRewardStatus(Hatching) &&
        !player.GetVehicle() && !player.isInFlight() && !player.IsFlying() && !player.IsInWater() &&
        player.GetExactDist2d(CatchPen) <= CatchGroundRadius && player.HasItemCount(BouncyBall);
}

bool FindCatchGround(Player& player, Position& site, float distance, float direction)
{
    for (float angle : {direction, direction + 0.85f, direction - 0.85f, direction + 2.2f, direction - 2.2f})
    {
        Position const next = player.GetFirstCollisionPosition(distance, angle);
        if (player.GetExactDist2d(next) < 6.0f || std::abs(next.GetPositionZ() - player.GetPositionZ()) > 4.0f ||
            next.GetExactDist2d(CatchPen) > CatchGroundRadius || player.GetMap()->IsInWater(next.GetPositionX(), next.GetPositionY(), next.GetPositionZ()) ||
            !player.IsWithinLOS(next.GetPositionX(), next.GetPositionY(), next.GetPositionZ() + 0.8f))
            continue;

        site = next;
        return true;
    }
    return false;
}

struct npc_arboretum_catch_hatchling : ScriptedAI
{
    explicit npc_arboretum_catch_hatchling(Creature* creature) : ScriptedAI(creature) { }

    bool ThrowToHatchling(Player& owner, Position const& site)
    {
        if (!PrepareShot(owner, site, 58383, Turn::Hatchling))
            return false;

        me->GetMotionMaster()->MovePoint(CatchPoint, site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 0.6f);
        owner.CastSpell(site, BallShadow, true);
        if (owner.CastSpell(site, BallOut, true) != SPELL_CAST_OK)
        {
            Stop(&owner);
            return false;
        }
        return true;
    }

    void Arrive(Unit& caster, uint32 spell, WorldLocation const& impact)
    {
        auto* owner = TrainingOwner(*me);
        auto* marker = ObjectAccessor::GetCreature(*me, _marker);
        if (!owner || !marker || !SessionIsActive(*owner) || marker->IsQuestObjectExpired() ||
            marker->GetQuestObjectScope().lock() != me->GetQuestObjectScope().lock() || marker->GetExactDist(impact) > 0.5f)
            return;

        if (_turn == Turn::Hatchling && spell == BallOutImpact && &caster == owner)
        {
            if (_outwardImpact)
                return;
            _outwardImpact = true;
            _shotTime = 1500;
            if (me->GetExactDist2d(marker) <= 2.5f)
                ThrowToPlayer(*owner);
        }
        else if (_turn == Turn::Player && spell == BallBackImpact && &caster == me)
        {
            if (owner->GetExactDist(marker) > 5.0f || !owner->IsWithinLOSInMap(marker))
            {
                Miss(*owner);
                return;
            }

            ClearShot();
            owner->KilledMonsterCredit(CatchCredit);
            Position next;
            if (!FindCatchGround(*owner, next, 11.0f, 0.0f) || !ThrowToHatchling(*owner, next))
                Stop(owner);
        }
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (me->IsDespawn() || !me->ToTempSummon())
            return;
        auto* owner = TrainingOwner(*me);
        if (!owner || !SessionIsActive(*owner))
        {
            Stop(owner);
            return;
        }
        if (_turn == Turn::Hatchling && _outwardImpact)
            if (auto* marker = ObjectAccessor::GetCreature(*me, _marker); marker && me->GetExactDist2d(marker) <= 2.5f)
            {
                ThrowToPlayer(*owner);
                return;
            }
        if (diff >= _shotTime)
            Miss(*owner);
        else
            _shotTime -= diff;
    }

private:
    enum class Turn { Idle, Hatchling, Player };

    bool SessionIsActive(Player& owner) const
    {
        return CanPlayCatch(owner) && owner.HasAura(Juggler, owner.GetGUID()) && me->HasQuestObjectScope() &&
            !me->IsQuestObjectExpired() && !me->IsDespawn() && me->IsWithinDistInMap(&owner, 80.0f);
    }

    bool PrepareShot(Player& owner, Position const& site, uint32 entry, Turn turn)
    {
        ClearShot();
        auto const* summon = sSpellMgr->GetSpellInfo(BallMarkerSummon)->GetEffect(EFFECT_0);
        auto* marker = MakeJadeForestQuestActor(owner, site, CatchQuest, entry, BallMarkerSummon, summon->MiscValueB, 12000);
        if (!marker || !marker->HasQuestObjectScope())
        {
            if (marker)
                marker->DespawnOrUnsummon();
            return false;
        }
        _marker = marker->GetGUID();
        _turn = turn;
        _shotTime = 11000;
        return true;
    }

    void ThrowToPlayer(Player& owner)
    {
        Position site;
        float const awayFromHatchling = me->GetAngle(owner) - owner.GetOrientation();
        if (!FindCatchGround(owner, site, 7.0f, awayFromHatchling) || !PrepareShot(owner, site, 58398, Turn::Player))
        {
            Stop(&owner);
            return;
        }
        me->CastSpell(site, BallShadow, true);
        if (me->CastSpell(site, BallBack, true) != SPELL_CAST_OK)
            Stop(&owner);
    }

    void ClearShot()
    {
        if (auto* marker = ObjectAccessor::GetCreature(*me, _marker); marker && !marker->IsDespawn())
            marker->DespawnOrUnsummon();
        _marker.Clear();
        _turn = Turn::Idle;
        _outwardImpact = false;
    }

    void Miss(Player& owner)
    {
        if (auto* marker = ObjectAccessor::GetCreature(*me, _marker))
            owner.CastSpell(marker->GetPosition(), BallMiss, true);
        Stop(&owner);
    }

    void Stop(Player* owner)
    {
        ClearShot();
        if (owner)
            owner->RemoveAurasDueToSpell(Juggler, owner->GetGUID());
        me->DespawnOrUnsummon();
    }

    ObjectGuid _marker;
    Turn _turn = Turn::Idle;
    uint32 _shotTime = 0;
    bool _outwardImpact = false;
};

npc_arboretum_catch_hatchling* FindCatchHatchling(Player& player)
{
    for (uint32 entry = CatchHatchlingEntry; entry < CatchHatchlingEntry + SerpentEggs.size(); ++entry)
        for (auto const& guid : *player.GetSummonList(entry))
            if (Creature* actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsQuestObjectExpired() && !actor->IsDespawn() && actor->IsAlive() && TrainingOwner(*actor) == &player)
                if (auto* controller = dynamic_cast<npc_arboretum_catch_hatchling*>(actor->AI()))
                    return controller;
    return nullptr;
}

bool IsIndependentCatchPractice(Unit const* caster)
{
    auto const* player = caster ? caster->ToPlayer() : nullptr;
    return player && player->HasAura(CatchPractice) && !player->IsActiveQuest(CatchQuest);
}

class aura_arboretum_catch_juggler : public AuraScript
{
    PrepareAuraScript(aura_arboretum_catch_juggler);

    bool Load() override { return !IsIndependentCatchPractice(GetCaster()); }

    void CheckHatchling(uint32 diff, AuraEffect*)
    {
        if (diff < _nextCheck)
        {
            _nextCheck -= diff;
            return;
        }

        _nextCheck = 500;
        auto* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (player && (!CanPlayCatch(*player) || !FindCatchHatchling(*player)))
            GetAura()->Remove();
    }

    void Register() override
    {
        OnEffectUpdate += AuraEffectUpdateFn(aura_arboretum_catch_juggler::CheckHatchling, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint32 _nextCheck = 500;
};

class spell_arboretum_start_catch : public SpellScript
{
    PrepareSpellScript(spell_arboretum_start_catch);

    bool Load() override { return !IsIndependentCatchPractice(GetCaster()); }

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Juggler, BallShadow, BallOut, BallBack, BallMiss, BallMarkerSummon,
            CatchHatchlingSummon, CatchHatchlingSummon + 1, CatchHatchlingSummon + 2});
    }

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != BouncyBall || item->GetOwnerGUID() != player->GetGUID() || !CanPlayCatch(*player))
            return SPELL_FAILED_BAD_TARGETS;
        return FindCatchHatchling(*player) ? SPELL_FAILED_SPELL_IN_PROGRESS : SPELL_CAST_OK;
    }

    void Start(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Check() != SPELL_CAST_OK)
            return;
        auto* owner = GetCaster()->ToPlayer();
        Position destination;
        if (!FindCatchGround(*owner, destination, 15.0f, 0.0f))
            return;

        auto const* color = GetDeliveredEgg(*owner);
        uint32 const colorIndex = color ? color - SerpentEggs.data() : SerpentEggs.size() - 1;
        auto* hatchling = MakeTrainingActor(*owner, owner->GetNearPosition(1.0f, 0.8f), CatchQuest, CatchHatchlingSummon + colorIndex, 180000);
        auto* controller = hatchling && hatchling->HasQuestObjectScope() ? dynamic_cast<npc_arboretum_catch_hatchling*>(hatchling->AI()) : nullptr;
        if (!controller)
        {
            if (hatchling)
                hatchling->DespawnOrUnsummon();
            return;
        }
        hatchling->SetCanFly(true);
        owner->CastSpell(owner, Juggler, true);
        if (!owner->HasAura(Juggler, owner->GetGUID()) || !controller->ThrowToHatchling(*owner, destination))
        {
            owner->RemoveAurasDueToSpell(Juggler, owner->GetGUID());
            hatchling->DespawnOrUnsummon();
        }
    }

    void SkipUnscopedThrow(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_arboretum_start_catch::Check);
        OnEffectHit += SpellEffectFn(spell_arboretum_start_catch::Start, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectLaunch += SpellEffectFn(spell_arboretum_start_catch::SkipUnscopedThrow, EFFECT_ALL, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_arboretum_start_catch::SkipUnscopedThrow, EFFECT_ALL, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

class spell_arboretum_catch_impact : public SpellScript
{
    PrepareSpellScript(spell_arboretum_catch_impact);

    bool Load() override { return !IsIndependentCatchPractice(GetCaster()); }

    void Impact(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (GetSpell()->m_castGuid[0].GetSubType() != SPELL_CAST_TYPE_MISSILE || !GetExplTargetDest())
            return;

        auto* caster = GetCaster();
        auto* owner = caster->ToPlayer();
        auto* actor = caster->ToCreature();
        auto* controller = owner ? FindCatchHatchling(*owner) : actor ? dynamic_cast<npc_arboretum_catch_hatchling*>(actor->AI()) : nullptr;
        if (controller)
            controller->Arrive(*caster, GetSpellInfo()->Id, *GetExplTargetDest());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_arboretum_catch_impact::Impact, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class player_arboretum_pen_serpent : public PlayerScript
{
public:
    player_arboretum_pen_serpent() : PlayerScript("player_arboretum_pen_serpent") { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        uint32 const questId = quest->GetQuestId();
        if (player->GetMapId() == MapId && (questId == Hatching || questId == Growing || questId == AdultPooped))
            player->UpdateObjectVisibility();
    }
};

bool CanFeedOnWindwardIsle(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetAreaId() == WindwardIsle && player.GetQuestRewardStatus(Hatching) &&
        player.GetQuestStatus(FeedingTime) == QUEST_STATUS_INCOMPLETE;
}

class spell_arboretum_feeding_companion : public AuraScript
{
    PrepareAuraScript(spell_arboretum_feeding_companion);

    void RefreshCompanion(uint32 diff, AuraEffect*)
    {
        if (_refresh > diff)
        {
            _refresh -= diff;
            return;
        }
        _refresh = 1000;

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;
        Creature* actor = ObjectAccessor::GetCreature(*player, _companion);
        if (!CanFeedOnWindwardIsle(*player) || player->IsFlying() || player->GetVehicle())
        {
            if (actor)
                actor->DespawnOrUnsummon();
            return;
        }
        if (actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
            actor->IsWithinDistInMap(player, 40.f))
            return;
        if (actor && !actor->IsDespawn())
            actor->DespawnOrUnsummon();

        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        auto summonSpell = sSpellMgr->GetSpellInfo(color->SummonFieldHatchling);
        auto summonEffect = summonSpell ? summonSpell->GetEffect(EFFECT_0) : nullptr;
        if (!summonEffect || !summonEffect->IsEffect(SPELL_EFFECT_SUMMON) || uint32(summonEffect->MiscValue) != color->FieldHatchling)
            return;

        if (TempSummon* follower = MakeJadeForestQuestActor(*player, player->GetNearPosition(2.f, float(M_PI)), FeedingTime,
            color->FieldHatchling, color->SummonFieldHatchling, summonEffect->MiscValueB, 0))
        {
            _companion = follower->GetGUID();
            follower->SetCanFly(true);
            follower->GetMotionMaster()->MoveFollow(player, 2.f, float(M_PI));
        }
    }

    void RemoveCompanion(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Unit* target = GetTarget())
            if (Creature* actor = ObjectAccessor::GetCreature(*target, _companion))
                actor->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectUpdate += AuraEffectUpdateFn(spell_arboretum_feeding_companion::RefreshCompanion, EFFECT_1, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_arboretum_feeding_companion::RemoveCompanion, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _refresh = 0;
    ObjectGuid _companion;
};

class spell_arboretum_feed_hatchling : public SpellScript
{
    PrepareSpellScript(spell_arboretum_feed_hatchling);

    bool CanFeed(Player* player, Unit* target)
    {
        Item const* meat = GetCastItem();
        auto actor = target ? target->ToTempSummon() : nullptr;
        if (!player || !actor || !meat || meat->GetEntry() != SaltbackMeat || !meat->IsInWorld() ||
            !Player::IsInventoryPos(meat->GetBagSlot(), meat->GetSlot()) || !CanFeedOnWindwardIsle(*player) ||
            !actor->IsAlive() || actor->IsDespawn() || !actor->HasQuestObjectScope() ||
            actor->GetSummonerGUID() != player->GetGUID() || !actor->CanTargetQuestObject(player) ||
            !player->IsWithinLOSInMap(actor) || !player->IsWithinDistInMap(actor, GetSpellInfo()->GetMaxRange(true, player, GetSpell())))
            return false;

        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        return actor->GetEntry() == color->FieldHatchling &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == color->SummonFieldHatchling;
    }

    SpellCastResult CheckTarget()
    {
        return CanFeed(GetCaster()->ToPlayer(), GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Feed(SpellEffIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetHitUnit();
        if (!CanFeed(player, target))
            return;

        uint32 const before = player->GetItemCount(SaltbackMeat, false);
        GetSpell()->TakeCastItem(true);
        if (!before || player->GetItemCount(SaltbackMeat, false) != before - 1)
            return;

        target->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
        player->KilledMonsterCredit(FeedingCredit);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_arboretum_feed_hatchling::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_arboretum_feed_hatchling::Feed, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct go_jade_forest_cho_teapot : GameObjectAI
{
    explicit go_jade_forest_cho_teapot(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (go->GetMapId() != MapId || go->GetDBTableGUIDLow() != ChoTeapotSpawn)
            return false;

        if (!CanWatch(*player) || player->GetUnitBeingMoved() != player || !go->isSpawned() ||
            go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go))
            return true;

        auto attempt = player->GetQuestCancellationReceipt(StayAWhile);
        auto pending = _waiting.find(player->GetGUID());
        if (pending != _waiting.end() && pending->second.Attempt == attempt &&
            GetMSTimeDiffToNow(pending->second.Start) < ChoTeaTimeout)
            return true;

        auto scene = sSpellMgr->GetSpellScene(ChoTeaScene);
        auto sceneSpell = sSpellMgr->GetSpellInfo(ChoTeaSceneSpell);
        if (!attempt || !scene || !sceneSpell || go->CastSpell(player, ChoTeaAura) != SPELL_CAST_OK)
            return true;

        _waiting[player->GetGUID()] = {std::move(attempt), getMSTime()};
        Position position = player->GetPosition();
        // The native scene spell uses destination targets and no unit hit.
        player->SendSpellScene(ChoTeaScene, sceneSpell, true, &position);
        return true;
    }

    void Finish(Player& player)
    {
        auto pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;

        auto const attempt = pending->second.Attempt;
        bool const inTime = GetMSTimeDiffToNow(pending->second.Start) < ChoTeaTimeout;
        _waiting.erase(pending);
        if (inTime && CanWatch(player) && player.GetQuestCancellationReceipt(StayAWhile) == attempt)
        {
            player.RemoveAurasDueToSpell(ChoTeaAura);
            player.KilledMonsterCredit(ChoTeaCredit);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 1000;

        for (auto pending = _waiting.begin(); pending != _waiting.end();)
        {
            auto player = ObjectAccessor::GetPlayer(*go, pending->first);
            if (player && CanWatch(*player) && GetMSTimeDiffToNow(pending->second.Start) < ChoTeaTimeout &&
                player->GetQuestCancellationReceipt(StayAWhile) == pending->second.Attempt)
            {
                ++pending;
                continue;
            }
            pending = _waiting.erase(pending);
            if (player)
            {
                Position position = player->GetPosition();
                player->SendSpellScene(ChoTeaScene, nullptr, false, &position);
                player->RemoveAurasDueToSpell(ChoTeaAura);
            }
        }
    }

private:
    bool CanWatch(Player const& player) const
    {
        return player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
            player.GetQuestStatus(StayAWhile) == QUEST_STATUS_INCOMPLETE && go->IsWithinDistInMap(&player, ChoTeaSceneRange);
    }

    struct PendingScene
    {
        std::shared_ptr<QuestCancellationReceipt const> Attempt;
        uint32 Start = 0;
    };
    std::unordered_map<ObjectGuid, PendingScene> _waiting;
    uint32 _checkTimer = 1000;
};

class scene_jade_forest_cho_tea : public SceneTriggerScript
{
public:
    scene_jade_forest_cho_tea() : SceneTriggerScript("scene_jade_forest_cho_tea") { }

    bool OnTrigger(Player* player, SpellScene const*, std::string event) override
    {
        if (event != "complete" || !player->HasSceneStatus(ChoTeaScene, SCENE_COMPLETE) || player->GetMapId() != MapId)
            return true;

        if (auto teapot = player->FindNearestGameObject(ChoTeapot, ChoTeaSceneRange))
            if (auto ai = dynamic_cast<go_jade_forest_cho_teapot*>(teapot->AI()))
                ai->Finish(*player);
        return true;
    }
};

Creature* FindParkedGyrocopter(Player* player)
{
    if (!player || player->GetMapId() != MapId || !player->IsAlive() || !player->CanContact() || player->IsSpectator() ||
        player->HasPendingTeleport() || player->GetVehicle() || player->isInCombat() ||
        player->GetQuestStatus(AcidRain) != QUEST_STATUS_INCOMPLETE)
        return nullptr;

    auto source = player->FindNearestCreature(ParkedGyrocopter, INTERACTION_DISTANCE);
    return source && source->GetDBTableGUIDLow() == ParkedGyrocopterSpawn && player->IsWithinLOSInMap(source) ? source : nullptr;
}

struct npc_jade_forest_acid_rain_gyrocopter : ScriptedAI
{
    explicit npc_jade_forest_acid_rain_gyrocopter(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool) override { }

    void IsSummonedBy(Unit*) override
    {
        _landing = me->GetPosition();
        _departure = _landing;
        _departure.m_positionZ += 38.f;
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto pilot = passenger->ToPlayer();
        auto summon = me->ToTempSummon();
        if (!pilot || !summon || summon->GetSummonerGUID() != pilot->GetGUID() || seat != GyrocopterPilotSeat)
            return;

        if (apply)
        {
            _boarded = true;
            return;
        }

        if (!_boarded)
            return;
        _boarded = false;
        pilot->RemoveAurasDueToSpell(GyrocopterTakeoff);
        if (!_landed && pilot->IsAlive() && !pilot->HasPendingTeleport())
            pilot->AddDelayedEvent(200, [pilot, landing = _landing]
            {
                if (pilot->GetMapId() == MapId && pilot->IsAlive() && !pilot->GetVehicle() && !pilot->HasPendingTeleport())
                    pilot->NearTeleportTo(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(), landing.GetOrientation());
            });
        me->DespawnOrUnsummon(300);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_boarded)
        {
            if (_boardTimeout <= diff)
                me->DespawnOrUnsummon();
            else
                _boardTimeout -= diff;
            return;
        }

        auto passenger = me->GetVehicleKit()->GetPassenger(GyrocopterPilotSeat);
        auto pilot = passenger ? passenger->ToPlayer() : nullptr;
        if (!pilot)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!pilot->IsAlive() || pilot->HasPendingTeleport() || me->IsQuestObjectExpired())
        {
            pilot->ExitVehicle();
            return;
        }
        if (_departureDelay > diff)
        {
            _departureDelay -= diff;
            return;
        }
        _departureDelay = 0;
        if (!me->movespline->Finalized())
            return;

        if (_descending)
        {
            _landed = true;
            pilot->ExitVehicle();
            return;
        }
        if (_returning)
        {
            _descending = true;
            FlyTo(_landing);
            return;
        }
        if (pilot->GetQuestStatus(AcidRain) != QUEST_STATUS_INCOMPLETE || me->ToTempSummon()->GetTimer() < 45000)
        {
            _returning = true;
            FlyTo(_departure);
            return;
        }
        if (!_departed)
        {
            _departed = true;
            FlyTo(_departure);
            return;
        }

        FlyTo(AcidRainPatrol[_nextPoint]);
        _nextPoint = (_nextPoint + 1) % AcidRainPatrol.size();
    }

private:
    void FlyTo(Position const& point)
    {
        Movement::MoveSplineInit flight(*me);
        flight.MoveTo(point, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.SetVelocity(10.f);
        flight.Launch();
    }

    Position _landing;
    Position _departure;
    uint32 _boardTimeout = 5000;
    uint32 _departureDelay = 1000;
    size_t _nextPoint = 0;
    bool _boarded = false;
    bool _departed = false;
    bool _returning = false;
    bool _descending = false;
    bool _landed = false;
};

class spell_jade_forest_acid_rain_takeoff : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_acid_rain_takeoff);

    SpellCastResult CheckBoarding()
    {
        return FindParkedGyrocopter(GetCaster()->ToPlayer()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Board(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* player = GetCaster()->ToPlayer();
        auto source = FindParkedGyrocopter(player);
        auto properties = sSummonPropertiesStore.LookupEntry(GyrocopterProperties);
        if (!source || !properties)
            return;

        for (auto const& guid : *player->GetSummonList(FlyingGyrocopter))
            if (auto existing = ObjectAccessor::GetCreature(*player, guid); existing && !existing->IsDespawn())
                return;

        _vehicle = player->GetMap()->SummonCreature(FlyingGyrocopter, source->GetPosition(), properties,
            GyrocopterLifetime, player, source->GetGUID(), GyrocopterTakeoff, 0, player->GetGUID());
        if (!_vehicle)
            return;

        player->BindQuestObject(AcidRain, _vehicle, true);
        player->UpdateVisibilityOf(_vehicle);
        if (!_vehicle->GetVehicleKit() || !player->HaveAtClient(_vehicle) || !_vehicle->HandleSpellClick(player, GyrocopterPilotSeat))
        {
            _vehicle->DespawnOrUnsummon();
            _vehicle = nullptr;
        }
    }

    void ClearFailedTakeoff()
    {
        if (!_vehicle)
            GetCaster()->RemoveAurasDueToSpell(GyrocopterTakeoff);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_forest_acid_rain_takeoff::CheckBoarding);
        OnEffectHit += SpellEffectFn(spell_jade_forest_acid_rain_takeoff::Board, EFFECT_0, SPELL_EFFECT_SUMMON);
        AfterCast += SpellCastFn(spell_jade_forest_acid_rain_takeoff::ClearFailedTakeoff);
    }

    TempSummon* _vehicle = nullptr;
};

Player* AcidRainPilot(Unit* caster)
{
    // The native action-bar spells can use the cast-by-charmer attribute.
    auto player = caster->ToPlayer();
    auto vehicle = player ? player->GetVehicleCreatureBase() : caster->ToCreature();
    if (!vehicle || vehicle->GetEntry() != FlyingGyrocopter || vehicle->GetMapId() != MapId || !vehicle->GetVehicleKit() ||
        !vehicle->HasQuestObjectScope() || vehicle->IsQuestObjectExpired())
        return nullptr;

    auto passenger = vehicle->GetVehicleKit()->GetPassenger(GyrocopterPilotSeat);
    auto pilot = passenger ? passenger->ToPlayer() : nullptr;
    return pilot && (!player || player == pilot) && pilot->IsAlive() && vehicle->CanTargetQuestObject(pilot) &&
        pilot->GetQuestStatus(AcidRain) == QUEST_STATUS_INCOMPLETE ? pilot : nullptr;
}

void HitAcidRainTarget(Player& pilot, Unit& vehicle, Creature* target, SpellInfo const* spell)
{
    if (!target || (target->GetEntry() != Nibstabber && target->GetEntry() != Gutripper) ||
        !target->IsAlive() || !vehicle.IsWithinDistInMap(target, 100.f) || !vehicle.IsWithinLOSInMap(target) ||
        !pilot.IsValidAttackTarget(target))
        return;

    pilot.DealDamage(target, std::max(target->GetHealth(), target->GetHealth(&pilot)), nullptr,
        DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE, spell, false);
}

class spell_jade_forest_acid_rain_throw : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_acid_rain_throw);

    void Hit(SpellEffIndex)
    {
        if (auto pilot = AcidRainPilot(GetCaster()))
            HitAcidRainTarget(*pilot, *pilot->GetVehicleBase(), GetHitCreature(), GetSpellInfo());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_acid_rain_throw::Hit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_jade_forest_acid_rain_blossom : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_acid_rain_blossom);

    void Hit(SpellEffIndex)
    {
        Player* pilot = AcidRainPilot(GetCaster());
        if (!pilot)
            return;
        Unit* vehicle = pilot->GetVehicleBase();

        for (uint32 entry : {Nibstabber, Gutripper})
        {
            std::list<Creature*> targets;
            GetCreatureListWithEntryInGrid(targets, vehicle, entry, 100.f);
            for (auto target : targets)
                if (vehicle->GetExactDist2d(target) <= 18.f)
                    HitAcidRainTarget(*pilot, *vehicle, target, GetSpellInfo());
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_acid_rain_blossom::Hit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
}

namespace
{
constexpr uint32 PeeringIntoThePast = 31152;
constexpr uint32 ChoEscortCredit = 63305;
constexpr uint32 ChoAtTheCircle = 63307;
constexpr uint32 GreatBlackTurtle = 127295;
constexpr uint64 ChoAtTheStartSpawn = 369647;
constexpr uint64 ChoAtTheCircleSpawn = 372243;
constexpr uint32 ChoEscortLifetime = 5 * MINUTE * IN_MILLISECONDS;

Position const EscortMeetingPoint{2056.32f, -710.23f, 354.46f, 0.f};
Position const EscortStonePoint{2137.39f, -561.47f, 391.45f, 0.f};
Position const EscortCircleCenter{2137.19f, -572.76f, 391.45f, 0.f};
std::array<Position, 12> const EscortTurtlePath{{
    {2045.17f, -720.93f, 353.33f, 0.f}, {2030.78f, -742.55f, 346.36f, 0.f},
    {2049.20f, -750.36f, 350.19f, 0.f}, {2074.65f, -753.58f, 357.92f, 0.f},
    {2102.10f, -741.96f, 364.83f, 0.f}, {2120.04f, -728.94f, 364.63f, 0.f},
    {2135.04f, -695.76f, 363.00f, 0.f}, {2151.62f, -675.04f, 364.75f, 0.f},
    {2177.04f, -660.55f, 368.26f, 0.f}, {2182.10f, -642.13f, 371.53f, 0.f},
    {2162.28f, -608.32f, 385.98f, 0.f}, {2146.39f, -582.56f, 391.44f, 0.f}
}};

bool CanEscortCho(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && !player.IsSpectator() && player.CanContact() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        player.GetQuestStatus(PeeringIntoThePast) == QUEST_STATUS_INCOMPLETE;
}

Creature* FindChoEscort(Player& player)
{
    for (auto const& guid : *player.GetSummonList(ChoAtTheCircle))
        if (auto cho = ObjectAccessor::GetCreature(player, guid); cho && cho->HasQuestObjectScope() &&
            !cho->IsQuestObjectExpired() && !cho->IsDespawn() && cho->IsAlive())
            return cho;
    return nullptr;
}

struct npc_jade_forest_cho_escort : ScriptedAI
{
    explicit npc_jade_forest_cho_escort(Creature* cho) : ScriptedAI(cho) { }

    void IsSummonedBy(Unit* owner) override
    {
        if (!owner || !owner->IsPlayer() || !me->HasQuestObjectScope())
            return;
        _owner = owner->GetGUID();
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        me->SetWalk(true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty())
            return;
        auto owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || owner->GetMap() != me->GetMap() || !CanEscortCho(*owner) || me->IsQuestObjectExpired())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!me->IsWithinDistInMap(owner, 60.f))
        {
            if (_lostTime >= 10000)
                me->DespawnOrUnsummon();
            else
                _lostTime += diff;
            return;
        }
        _lostTime = 0;
        if (_arrived || !me->movespline->Finalized())
            return;
        if (_destination && me->GetExactDist(_destination) > 2.f)
        {
            WalkTo(*_destination);
            return;
        }
        if (!me->IsWithinDistInMap(owner, 24.f))
            return;

        switch (_leg)
        {
            case 0:
                WalkTo(EscortMeetingPoint);
                break;
            case 1:
            {
                if (me->CastSpell(me, GreatBlackTurtle, true) != SPELL_CAST_OK || !me->HasAura(GreatBlackTurtle))
                {
                    me->DespawnOrUnsummon();
                    return;
                }
                Movement::MoveSplineInit route(*me);
                route.Path().push_back(G3D::Vector3(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()));
                for (Position const& point : EscortTurtlePath)
                    route.Path().push_back(G3D::Vector3(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()));
                route.SetUncompressed();
                route.SetVelocity(6.5f);
                route.Launch();
                _destination = &EscortTurtlePath.back();
                break;
            }
            case 2:
                me->RemoveAurasDueToSpell(GreatBlackTurtle);
                WalkTo(EscortStonePoint);
                break;
            case 3:
                WalkTo(EscortCircleCenter);
                break;
            case 4:
                _arrived = true;
                me->SetFacingToObject(owner);
                break;
        }
        ++_leg;
    }

    bool CanReportArrival(Player const& player) const
    {
        return _arrived && me->GetExactDist(&EscortCircleCenter) <= 2.f && me->IsWithinDistInMap(&player, 24.f) &&
            me->CanTargetQuestObject(&player) && _owner == player.GetGUID();
    }

private:
    void WalkTo(Position const& destination)
    {
        Movement::MoveSplineInit route(*me);
        route.MoveTo(destination, false);
        route.SetWalk(true);
        route.Launch();
        _destination = &destination;
    }

    ObjectGuid _owner;
    Position const* _destination = nullptr;
    uint32 _lostTime = 0;
    unsigned _leg = 0;
    bool _arrived = false;
};

struct npc_jade_forest_cho_escort_giver : ScriptedAI
{
    explicit npc_jade_forest_cho_escort_giver(Creature* cho) : ScriptedAI(cho) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == PeeringIntoThePast)
            StartEscort(*player);
    }

    void sGossipHello(Player* player) override { StartEscort(*player); }

private:
    void StartEscort(Player& player)
    {
        if (me->GetDBTableGUIDLow() == ChoAtTheStartSpawn && CanEscortCho(player) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me) && !FindChoEscort(player))
            MakeJadeForestQuestActor(player, me->GetPosition(), PeeringIntoThePast, ChoAtTheCircle, 0, 64, ChoEscortLifetime);
    }
};

struct npc_jade_forest_cho_escort_receiver : npc_jade_forest_cho_escort
{
    explicit npc_jade_forest_cho_escort_receiver(Creature* cho) : npc_jade_forest_cho_escort(cho) { }

    void sGossipHello(Player* player) override
    {
        if (me->GetDBTableGUIDLow() != ChoAtTheCircleSpawn || !CanEscortCho(*player) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;
        if (auto cho = FindChoEscort(*player))
            if (auto escort = dynamic_cast<npc_jade_forest_cho_escort*>(cho->AI()); escort && escort->CanReportArrival(*player))
            {
                player->KilledMonsterCredit(ChoEscortCredit);
                cho->DespawnOrUnsummon();
            }
    }
};
}

namespace
{
constexpr uint32 SmokeBeforeFire = 31743;
constexpr uint32 AllianceFlare = 89602;
constexpr uint32 CallInAirstrike = 130373;

struct TwinspireTarget
{
    uint32 Entry;
    uint32 Scene;
    uint32 Package;
};

constexpr std::array<TwinspireTarget, 4> TwinspireTargets{{
    {66301, 81, 221}, {66302, 82, 222}, {66303, 83, 223}, {66304, 84, 224}
}};

bool CanMarkTwinspire(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && player.GetQuestStatus(SmokeBeforeFire) == QUEST_STATUS_INCOMPLETE;
}

class spell_jade_forest_twinspire_airstrike : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_twinspire_airstrike);

    SpellCastResult CheckFlare()
    {
        auto player = GetCaster()->ToPlayer();
        auto item = GetCastItem();
        if (!item || item->GetEntry() != AllianceFlare)
            return SPELL_CAST_OK;
        return player && CanMarkTwinspire(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void RememberFlare()
    {
        auto player = GetCaster()->ToPlayer();
        auto item = GetCastItem();
        if (player && item && item->GetEntry() == AllianceFlare && CanMarkTwinspire(*player))
            _attempt = player->GetQuestCancellationReceipt(SmokeBeforeFire);
    }

    void MarkTargets(SpellEffIndex)
    {
        auto player = GetCaster()->ToPlayer();
        auto destination = GetHitDest();
        if (!player || !destination || !_attempt || !CanMarkTwinspire(*player) || player->GetQuestCancellationReceipt(SmokeBeforeFire) != _attempt)
            return;

        std::list<DynamicObject*> priorMarks;
        player->GetDynObjectList(priorMarks, CallInAirstrike);
        GuidUnorderedSet previous;
        for (auto mark : priorMarks)
            previous.insert(mark->GetGUID());

        // The missile creates its persistent ground flare immediately after this effect hook.
        player->AddDelayedEvent(1000, [player, attempt = _attempt, position = Position(*destination), previous = std::move(previous)]
        {
            if (!CanMarkTwinspire(*player) || player->GetQuestCancellationReceipt(SmokeBeforeFire) != attempt)
                return;
            std::list<DynamicObject*> marks;
            player->GetDynObjectList(marks, CallInAirstrike);
            auto found = std::find_if(marks.begin(), marks.end(), [&previous, &position](DynamicObject const* mark)
            {
                return !previous.count(mark->GetGUID()) && mark->IsInWorld() && mark->GetExactDist(&position) < 1.f && mark->GetRadius() > 0.f;
            });
            if (found == marks.end())
                return;
            auto mark = *found;

            for (auto target : TwinspireTargets)
            {
                auto scene = sSpellMgr->GetSpellScene(target.Scene);
                if (!scene || scene->SceneScriptPackageID != target.Package || player->GetQuestObjectiveData(SmokeBeforeFire, target.Entry))
                    continue;
                std::list<Creature*> targets;
                GetCreatureListWithEntryInGrid(targets, mark, target.Entry, mark->GetRadius());
                auto anchor = std::find_if(targets.begin(), targets.end(), [mark, player](Creature const* actor)
                {
                    return actor->GetDBTableGUIDLow() >= 19616240 && actor->GetDBTableGUIDLow() <= 19616245 &&
                        actor->IsAlive() && player->InSamePhase(actor) && player->IsWithinDistInMap(actor, 80.f) && mark->IsWithinLOSInMap(actor);
                });
                if (anchor == targets.end())
                    continue;
                Position center = (*anchor)->GetPosition();
                player->SendSpellScene(target.Scene, sSpellMgr->GetSpellInfo(CallInAirstrike), true, &center);
                player->KilledMonsterCredit(target.Entry, (*anchor)->GetGUID());
            }
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_forest_twinspire_airstrike::CheckFlare);
        BeforeCast += SpellCastFn(spell_jade_forest_twinspire_airstrike::RememberFlare);
        OnEffectHit += SpellEffectFn(spell_jade_forest_twinspire_airstrike::MarkTargets, EFFECT_0, SPELL_EFFECT_PERSISTENT_AREA_AURA);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

namespace
{
constexpr uint32 BridgeEarthAndSky = 29754;
constexpr uint32 PeiZhiEscort = 55963;
constexpr uint64 PeiZhiStartSpawn = 372223;
constexpr uint32 TanChaoCredit = 55964;
constexpr uint32 Spiritclaw = 55902;
constexpr uint32 TanChaoActor = 56017;
constexpr uint32 JitongOutro = 56116;
constexpr uint32 JitongGate = 56175;
constexpr uint32 PeiZhiOutro = 56095;
constexpr uint32 RitualBar = 105015;
constexpr uint32 OpeningTanChao = 105117;
constexpr uint32 RitualLifetime = 5 * MINUTE * IN_MILLISECONDS;
Position const TanChaoAltar{3068.6f, -1606.68f, 222.765f, 0.f};

bool CanProtectPeiZhi(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        player.GetQuestStatus(BridgeEarthAndSky) == QUEST_STATUS_INCOMPLETE;
}

Creature* FindRitualEscort(Player& player)
{
    for (auto const& guid : *player.GetSummonList(PeiZhiEscort))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn() && actor->IsAlive())
            return actor;
    return nullptr;
}

struct npc_jade_forest_pei_zhi_start : ScriptedAI
{
    explicit npc_jade_forest_pei_zhi_start(Creature* npc) : ScriptedAI(npc) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == BridgeEarthAndSky)
            StartRitual(*player);
    }

    void sGossipHello(Player* player) override { StartRitual(*player); }

private:
    void StartRitual(Player& player)
    {
        if (me->GetDBTableGUIDLow() == PeiZhiStartSpawn && CanProtectPeiZhi(player) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me) && !FindRitualEscort(player))
            MakeJadeForestQuestActor(player, me->GetPosition(), BridgeEarthAndSky, PeiZhiEscort, 105016, 2993, RitualLifetime);
    }
};

struct npc_jade_forest_pei_zhi_ritual : ScriptedAI
{
    explicit npc_jade_forest_pei_zhi_ritual(Creature* npc) : ScriptedAI(npc) { }

    void IsSummonedBy(Unit* owner) override
    {
        if (owner && owner->IsPlayer() && me->HasQuestObjectScope())
        {
            _owner = owner->GetGUID();
            me->setActive(true);
        }
    }

    void JustDied(Unit*) override { Stop(); }

    void UpdateAI(uint32 diff) override
    {
        auto owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !CanProtectPeiZhi(*owner) || me->IsQuestObjectExpired())
        {
            Stop();
            return;
        }
        if (!me->IsWithinDistInMap(owner, 55.f))
        {
            _away += diff;
            if (_away >= 10000)
                Stop();
            return;
        }
        _away = 0;
        if (_outro)
        {
            if (_outro <= diff)
                PullCaptive(*owner);
            else
                _outro -= diff;
            return;
        }
        if (!_captive.IsEmpty())
        {
            auto captive = ObjectAccessor::GetCreature(*me, _captive);
            auto gate = ObjectAccessor::GetCreature(*me, _gate);
            if (!captive || !gate || !captive->HasAura(105304))
                Stop();
            else if (captive->movespline->Finalized())
            {
                if (captive->GetExactDist(gate) <= 2.f)
                {
                    gate->CastSpell(gate, 105239, true);
                    Finish(*owner);
                }
                else
                    Stop();
            }
            return;
        }
        if (!_opening)
        {
            if (me->GetExactDist(&TanChaoAltar) > 3.f)
            {
                if (me->movespline->Finalized())
                    me->GetMotionMaster()->MovePoint(1, TanChaoAltar);
                return;
            }
            if (!me->IsWithinDistInMap(owner, 24.f))
                return;
            Begin(*owner);
            return;
        }
        if (!owner->HasAura(RitualBar, me->GetGUID()) || !me->HasAura(OpeningTanChao))
        {
            Stop();
            return;
        }
        if (owner->GetMaxPower(POWER_ALTERNATE) == 100 && owner->GetPower(POWER_ALTERNATE) == 100)
        {
            BeginOutro(*owner);
            return;
        }
        if (_wave <= diff)
        {
            CallAttacker(*owner);
            _wave = 17500;
        }
        else
            _wave -= diff;
    }

private:
    Creature* Spawn(Player& owner, uint32 entry, uint32 spell, uint32 props, Position const& position, uint32 lifetime)
    {
        auto actor = MakeJadeForestQuestActor(owner, position, BridgeEarthAndSky, entry, spell, props, lifetime);
        if (actor)
            _actors.push_back(actor->GetGUID());
        return actor;
    }

    void Begin(Player& owner)
    {
        me->CastSpell(&owner, RitualBar, true);
        me->SetPhaseId(owner.GetPhases(), false);
        auto altar = Spawn(owner, TanChaoActor, 105092, 719, TanChaoAltar, RitualLifetime);
        if (!altar || !owner.HasAura(RitualBar, me->GetGUID()) || me->CastSpell(me, OpeningTanChao, true) != SPELL_CAST_OK ||
            !me->HasAura(OpeningTanChao))
        {
            Stop();
            return;
        }
        _altar = altar->GetGUID();
        altar->CastSpell(altar, 105071, true);
        _opening = true;
    }

    void CallAttacker(Player& owner)
    {
        Position approach = me->GetNearPosition(10.f, float(M_PI));
        auto attacker = Spawn(owner, Spiritclaw, 104986, 64, approach, 55000);
        if (!attacker)
        {
            Stop();
            return;
        }
        attacker->SetReactState(REACT_AGGRESSIVE);
        attacker->AI()->AttackStart(me);
    }

    void BeginOutro(Player& owner)
    {
        auto altar = ObjectAccessor::GetCreature(*me, _altar);
        if (!altar)
        {
            Stop();
            return;
        }
        me->RemoveAurasDueToSpell(OpeningTanChao);
        altar->RemoveAurasDueToSpell(105071);
        altar->CastSpell(altar, 105182, true);
        altar->CastSpell(altar, 105188, true);
        for (auto guid : _actors)
            if (auto actor = ObjectAccessor::GetCreature(*me, guid); actor && actor->GetEntry() == Spiritclaw)
                actor->DespawnOrUnsummon();

        Position portalSite = me->GetNearPosition(8.f, 0.f);
        auto gate = Spawn(owner, JitongGate, 105364, 2993, portalSite, 16000);
        auto jitong = Spawn(owner, JitongOutro, 105251, 2993, portalSite, 16000);
        auto captive = Spawn(owner, PeiZhiOutro, 105252, 2993, me->GetPosition(), 16000);
        if (!gate || !jitong || !captive || jitong->CastSpell(captive, 105302, true) != SPELL_CAST_OK ||
            captive->CastSpell(captive, 105304, true) != SPELL_CAST_OK || !captive->HasAura(105304))
        {
            Stop();
            return;
        }
        gate->CastSpell(gate, 102918, true);
        _captive = captive->GetGUID();
        _gate = gate->GetGUID();
        me->SetVisible(false);
        _outro = 5500;
    }

    void PullCaptive(Player& owner)
    {
        _outro = 0;
        auto captive = ObjectAccessor::GetCreature(*me, _captive);
        auto gate = ObjectAccessor::GetCreature(*me, _gate);
        if (!captive || !gate || !owner.HasAura(RitualBar, me->GetGUID()))
        {
            Stop();
            return;
        }
        Movement::MoveSplineInit pull(*captive);
        pull.MoveTo(gate->GetPosition(), false);
        pull.SetVelocity(3.5f);
        pull.Launch();
    }

    void Finish(Player& owner)
    {
        if (owner.HasAura(RitualBar, me->GetGUID()) && owner.GetPower(POWER_ALTERNATE) == 100 && me->IsWithinDistInMap(&owner, 24.f))
            owner.KilledMonsterCredit(TanChaoCredit);
        Stop();
    }

    void Stop()
    {
        if (auto owner = ObjectAccessor::GetPlayer(*me, _owner))
            owner->RemoveAurasDueToSpell(RitualBar, me->GetGUID());
        for (auto guid : _actors)
            if (auto actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        _actors.clear();
        me->DespawnOrUnsummon();
    }

    ObjectGuid _owner;
    ObjectGuid _altar;
    ObjectGuid _captive;
    ObjectGuid _gate;
    std::vector<ObjectGuid> _actors;
    uint32 _away = 0;
    uint32 _wave = 15000;
    uint32 _outro = 0;
    bool _opening = false;
};

class spell_jade_forest_tan_chao_energize : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_tan_chao_energize);

    void SelectOwner(std::list<WorldObject*>& targets)
    {
        auto summon = GetCaster()->ToTempSummon();
        if (!summon || summon->GetEntry() != PeiZhiEscort || !summon->HasQuestObjectScope())
            return;
        targets.remove_if([summon](WorldObject* target)
        {
            auto player = target ? target->ToPlayer() : nullptr;
            return !player || player->GetGUID() != summon->GetSummonerGUID() || !CanProtectPeiZhi(*player) ||
                !player->HasAura(RitualBar, summon->GetGUID()) || summon->IsQuestObjectExpired();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_forest_tan_chao_energize::SelectOwner, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

class player_jade_forest_tan_chao : public PlayerScript
{
public:
    player_jade_forest_tan_chao() : PlayerScript("player_jade_forest_tan_chao") { }

    void OnBeforeLogout(Player* player) override { player->RemoveAurasDueToSpell(RitualBar); }

    void OnLogin(Player* player, bool) override
    {
        if (player->HasAura(RitualBar) && !FindRitualEscort(*player))
            player->RemoveAurasDueToSpell(RitualBar);
    }
};
}

namespace
{
constexpr uint32 OnwardAndInward = 31745;
constexpr uint32 PawdonArrival = 67070;
constexpr uint64 PawdonRogersSpawn = 19616246;

struct npc_jade_forest_pawdon_rogers : ScriptedAI
{
    explicit npc_jade_forest_pawdon_rogers(Creature* npc) : ScriptedAI(npc) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        if (auto player = unit->ToPlayer())
            Arrive(*player);
        ScriptedAI::MoveInLineOfSight(unit);
    }

    void sGossipHello(Player* player) override { Arrive(*player); }

private:
    void Arrive(Player& player)
    {
        if (me->GetMapId() == MapId && me->GetDBTableGUIDLow() == PawdonRogersSpawn && player.IsAlive() &&
            player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() &&
            !player.isInFlight() && !player.IsFlying() && !player.IsFalling() &&
            player.GetQuestStatus(OnwardAndInward) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(OnwardAndInward, PawdonArrival) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me))
            player.KilledMonsterCredit(PawdonArrival);
    }
};
}

namespace
{
constexpr uint32 RightToolForTheJob = 31735;
constexpr uint32 SullyFlaregun = 89624;
constexpr uint32 FirstBarricade = 66383;
constexpr uint32 SecondBarricade = 66384;
constexpr uint32 GatrulMarker = 66396;
constexpr uint32 GatrulActor = 66406;
constexpr uint32 ConfrontGatrul = 130623;

bool CanClearBarricades(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && player.GetQuestStatus(RightToolForTheJob) == QUEST_STATUS_INCOMPLETE;
}

class spell_jade_forest_sully_flaregun : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_sully_flaregun);

    SpellCastResult CheckFlaregun()
    {
        auto item = GetCastItem();
        if (!item || item->GetEntry() != SullyFlaregun)
            return SPELL_CAST_OK;
        auto player = GetCaster()->ToPlayer();
        return player && CanClearBarricades(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void RememberFlaregun()
    {
        auto player = GetCaster()->ToPlayer();
        auto item = GetCastItem();
        if (player && item && item->GetEntry() == SullyFlaregun && CanClearBarricades(*player))
            _attempt = player->GetQuestCancellationReceipt(RightToolForTheJob);
    }

    void HitBarricade(SpellEffIndex)
    {
        auto player = GetCaster()->ToPlayer();
        auto target = GetHitCreature();
        if (!_attempt || !player || !CanClearBarricades(*player) || player->GetQuestCancellationReceipt(RightToolForTheJob) != _attempt ||
            !target || !target->IsAlive() || !player->IsWithinLOSInMap(target))
            return;
        uint32 const entry = target->GetEntry();
        uint64 const placement = target->GetDBTableGUIDLow();
        if ((entry != FirstBarricade || placement != 19616250) && (entry != SecondBarricade || placement != 19616251))
            return;
        if (player->GetQuestObjectiveData(RightToolForTheJob, entry))
            return;
        if (target->CastSpell(target, 130562, true) == SPELL_CAST_OK && target->HasAura(130562))
            player->KilledMonsterCredit(entry, target->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_forest_sully_flaregun::CheckFlaregun);
        BeforeCast += SpellCastFn(spell_jade_forest_sully_flaregun::RememberFlaregun);
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_sully_flaregun::HitBarricade, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

struct npc_jade_forest_gatrul_confrontation : ScriptedAI
{
    explicit npc_jade_forest_gatrul_confrontation(Creature* npc) : ScriptedAI(npc) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        auto player = unit->ToPlayer();
        if (!player || !CanClearBarricades(*player) || !me->IsWithinDistInMap(player, 10.f) || !me->IsWithinLOSInMap(player) ||
            !player->GetQuestObjectiveData(RightToolForTheJob, FirstBarricade) ||
            !player->GetQuestObjectiveData(RightToolForTheJob, SecondBarricade) || player->GetQuestObjectiveData(RightToolForTheJob, GatrulMarker))
            return;

        if (me->GetEntry() == GatrulActor)
        {
            auto actor = me->ToTempSummon();
            if (actor && actor->GetSummonerGUID() == player->GetGUID() && me->HasQuestObjectScope() && !me->IsQuestObjectExpired() &&
                player->CastSpell(player, ConfrontGatrul, true) == SPELL_CAST_OK && player->GetQuestObjectiveData(RightToolForTheJob, GatrulMarker))
            {
                me->CastSpell(me, 130625, true);
                me->DespawnOrUnsummon(2000);
            }
            return;
        }

        if (me->GetDBTableGUIDLow() != 19616252)
            return;
        for (auto const& guid : *player->GetSummonList(GatrulActor))
            if (auto actor = ObjectAccessor::GetCreature(*me, guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsQuestObjectExpired() && !actor->IsDespawn() && actor->IsAlive())
                return;
        if (auto actor = MakeJadeForestQuestActor(*player, me->GetPosition(), RightToolForTheJob, GatrulActor, 130626, 719, 20000))
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
};
}

namespace
{
constexpr uint32 HostileNatives = 29730;
constexpr uint32 Riko = 55648, Gorrok = 55671, JadeStatue = 55378, Widow = 55381, WarningSign = 209615;
constexpr uint32 RikoSpawn = 230927, WarningSignSpawn = 78983;
Position const ReportStart{1456.87f, -1341.66f, 247.242f, 0.0f};
Position const StatueSite{1502.18f, -1260.24f, 244.135f, 0.0f};
Position const WidowSite{1503.43f, -1302.06f, 249.613f, 3.0f};
constexpr uint32 ReportLifetime = 20 * MINUTE * IN_MILLISECONDS;

bool CanTakePartInReport(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.GetMapId() == MapId && player.GetQuestStatus(HostileNatives) == QUEST_STATUS_INCOMPLETE;
}

Creature* GetReportVehicle(Player& player)
{
    auto vehicle = player.GetVehicleCreatureBase();
    auto status = player.getQuestStatus(HostileNatives);
    if (!CanTakePartInReport(player) || player.HasPendingTeleport() || !vehicle || vehicle->GetEntry() != Gorrok ||
        player.GetUnitBeingMoved() != vehicle || !status || !status->ScriptObjects ||
        !vehicle->IsAlive() || vehicle->IsQuestObjectExpired() || vehicle->GetVehicleKit()->GetPassenger(0) != &player ||
        vehicle->GetQuestObjectScope().lock() != status->ScriptObjects || TrainingOwner(*vehicle) != &player)
        return nullptr;
    return vehicle;
}

bool CanInspectReportActor(Player& player, Creature& actor)
{
    auto vehicle = GetReportVehicle(player);
    return vehicle && actor.IsAlive() && TrainingOwner(actor) == &player && !actor.IsQuestObjectExpired() &&
        actor.GetQuestObjectScope().lock() == vehicle->GetQuestObjectScope().lock() &&
        actor.IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
}

struct npc_jade_forest_riko_report_gorrok : ScriptedAI
{
    explicit npc_jade_forest_riko_report_gorrok(Creature* npc) : ScriptedAI(npc) { }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* unit, int8 seat, bool apply) override
    {
        Player* player = unit->ToPlayer();
        if (!player || seat != 0 || !me->ToTempSummon() || me->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
            return;

        if (apply)
        {
            _boarded = true;
            if (auto statue = MakeJadeForestQuestActor(*player, StatueSite, HostileNatives, JadeStatue, 0, 64, ReportLifetime))
                _statue = statue->GetGUID();
            if (auto widow = MakeJadeForestQuestActor(*player, WidowSite, HostileNatives, Widow, 104119, 3147, ReportLifetime))
            {
                widow->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                _widow = widow->GetGUID();
            }
            if (!_statue || !_widow)
                _ending = 1;
            return;
        }

        for (auto const& guid : {_statue, _widow})
            if (auto actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon(200);
        auto const spawn = sObjectMgr->GetCreatureData(RikoSpawn);
        if (!_boarded || !spawn || spawn->id != Riko || spawn->mapid != MapId)
            return;
        Position const departure = player->GetPosition();
        Position const destination{spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
        player->AddDelayedEvent(200, [player, departure, destination]
        {
            if (player->IsInWorld() && player->IsAlive() && player->CanContact() && !player->GetVehicle() &&
                player->GetMapId() == MapId && !player->HasPendingTeleport() && player->GetExactDist(&departure) < 20.0f)
                player->NearTeleportTo(destination);
        });
    }

    void DoAction(int32 action) override
    {
        if (action == 1 && !_ending)
        {
            me->SetDisplayId(43669);
            me->StopMoving();
            _ending = 2400;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        auto player = TrainingOwner(*me);
        if (!player || me->IsQuestObjectExpired() || !player->IsAlive())
        {
            if (player && player->GetVehicleBase() == me)
                player->ExitVehicle();
            me->DespawnOrUnsummon();
            return;
        }
        if (_ending)
        {
            if (_ending > diff)
                _ending -= diff;
            else if (player->GetVehicleBase() == me)
            {
                _ending = 0;
                player->ExitVehicle();
            }
            return;
        }
        if (_boarded)
            return;
        if (_boardingWindow <= diff)
        {
            me->DespawnOrUnsummon();
            return;
        }
        _boardingWindow -= diff;
        if (_retry > diff)
        {
            _retry -= diff;
            return;
        }
        if (!CanTakePartInReport(*player) || player->GetVehicle() || player->HasPendingTeleport() ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE))
            return;
        _retry = 1000;
        player->EnterVehicle(me, 0);
    }

private:
    ObjectGuid _statue, _widow;
    uint32 _boardingWindow = 15000;
    uint32 _retry = 0;
    uint32 _ending = 0;
    bool _boarded = false;
};

struct npc_jade_forest_riko_report : ScriptedAI
{
    explicit npc_jade_forest_riko_report(Creature* npc) : ScriptedAI(npc) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == HostileNatives)
            Begin(*player);
    }

    void sGossipHello(Player* player) override
    {
        if (me->GetDBTableGUIDLow() != RikoSpawn || !CanTakePartInReport(*player) || player->GetVehicle())
            return;
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(Riko);
        menu.AddMenuItem(0, GossipOptionNpc::None, "Continue Riko's report.", 0, 0, "", 0);
        player->PlayerTalkClass->SendGossipMenu(0, me->GetGUID());
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 choice) override
    {
        auto const& options = player->PlayerTalkClass->GetGossipMenu();
        if (menu == Riko && choice == 0 && options.GetMenuId() == menu && options.GetItem(choice))
            Begin(*player);
    }

private:
    void Begin(Player& player)
    {
        if (me->GetDBTableGUIDLow() != RikoSpawn || !CanTakePartInReport(player) || player.GetVehicle() ||
            player.HasPendingTeleport() || !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(me))
            return;
        for (auto const& guid : *player.GetSummonList(Gorrok))
            if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
                TrainingOwner(*actor) == &player && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return;
        auto gorrok = MakeJadeForestQuestActor(player, ReportStart, HostileNatives, Gorrok, 104348, 3090, ReportLifetime);
        if (!gorrok)
            return;
        if (!gorrok->GetVehicleKit())
        {
            gorrok->DespawnOrUnsummon();
            return;
        }
        gorrok->setActive(true);
        player.PlayerTalkClass->SendCloseGossip();
        player.NearTeleportTo(ReportStart);
    }
};

struct go_jade_forest_riko_report_sign : GameObjectAI
{
    explicit go_jade_forest_riko_report_sign(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (go->GetMapId() != MapId || go->GetDBTableGUIDLow() != WarningSignSpawn)
            return false;
        if (auto vehicle = GetReportVehicle(*player); vehicle && go->isSpawned() && player->InSamePhase(go) &&
            go->IsWithinDistInMap(player, go->GetInteractionDistance()) && player->IsWithinLOSInMap(go) &&
            !player->GetQuestObjectiveData(HostileNatives, WarningSign))
            player->KillCreditGO(WarningSign, go->GetGUID());
        return true;
    }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }
};

struct npc_jade_forest_riko_report_statue : ScriptedAI
{
    explicit npc_jade_forest_riko_report_statue(Creature* npc) : ScriptedAI(npc) { }

    void OnSpellClick(Unit* unit) override
    {
        auto player = unit->ToPlayer();
        if (player && CanInspectReportActor(*player, *me) && player->GetQuestObjectiveData(HostileNatives, WarningSign) &&
            !player->GetQuestObjectiveData(HostileNatives, JadeStatue))
            player->KilledMonsterCredit(JadeStatue, me->GetGUID());
    }
};

struct npc_jade_forest_riko_report_widow : ScriptedAI
{
    explicit npc_jade_forest_riko_report_widow(Creature* npc) : ScriptedAI(npc) { }

    void sGossipHello(Player* player) override
    {
        if (!CanInspectReportActor(*player, *me) || !player->GetQuestObjectiveData(HostileNatives, JadeStatue))
            return;
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(Widow);
        menu.AddMenuItem(0, GossipOptionNpc::None, "Ask about the jade statues.", 0, 0, "", 0);
        player->PlayerTalkClass->SendGossipMenu(0, me->GetGUID());
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 choice) override
    {
        auto const& options = player->PlayerTalkClass->GetGossipMenu();
        if (menu != Widow || choice != 0 || options.GetMenuId() != menu || !options.GetItem(choice) ||
            !CanInspectReportActor(*player, *me) || !player->GetQuestObjectiveData(HostileNatives, JadeStatue) ||
            player->GetQuestObjectiveData(HostileNatives, Widow))
            return;
        auto vehicle = player->GetVehicleCreatureBase();
        player->PlayerTalkClass->SendCloseGossip();
        player->KilledMonsterCredit(Widow, me->GetGUID());
        vehicle->AI()->DoAction(1);
    }
};
}

namespace
{
constexpr uint32 RellParkedGyro = 67067, RellFlyingGyro = 67068, Xhudaggab = 67069;
constexpr uint64 RellGyroSpawn = 19616280;
constexpr uint32 RellGyroSummon = 131866, XhudaggabSummon = 131868, RellParachute = 96038;
Position const PawdonDrop{ -282.651f, -1759.68f, 109.0f, 4.32968f };
Position const PawdonGround{ -282.651f, -1759.68f, 61.5941f, 4.32968f };
Position const XhudaggabSite{ -259.8f, -1727.71f, 104.0f, 4.32968f };

bool CanFlyToPawdon(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.GetMapId() == MapId && !player.HasPendingTeleport() &&
        player.GetQuestStatus(OnwardAndInward) == QUEST_STATUS_INCOMPLETE;
}

struct npc_jade_forest_rell_gyrocopter : ScriptedAI
{
    explicit npc_jade_forest_rell_gyrocopter(Creature* npc) : ScriptedAI(npc) { }

    void IsSummonedBy(Unit*) override
    {
        _start = me->GetPosition();
        _climb = _start;
        _climb.m_positionZ += 46.0f;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->setActive(true);
    }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* unit, int8 seat, bool apply) override
    {
        auto player = unit->ToPlayer();
        if (!player || TrainingOwner(*me) != player || seat != 0)
            return;
        if (apply && _stage == Waiting)
        {
            _stage = Climbing;
            FlyTo(_climb);
        }
        else if (!apply && _stage != Dropping)
        {
            _stage = Stopping;
            if (player->IsAlive() && !player->HasPendingTeleport())
                player->AddDelayedEvent(200, [player, start = _start]
                {
                    if (player->IsInWorld() && player->GetMapId() == MapId && player->IsAlive() &&
                        !player->GetVehicle() && !player->HasPendingTeleport())
                        player->NearTeleportTo(start);
                });
            me->DespawnOrUnsummon(300);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        auto player = TrainingOwner(*me);
        if (!player || !CanFlyToPawdon(*player) || me->IsQuestObjectExpired() || _budget <= diff)
        {
            if (player && player->GetVehicleBase() == me)
                player->ExitVehicle();
            RemoveAttacker();
            me->DespawnOrUnsummon();
            return;
        }

        _budget -= diff;
        if (_stage == Waiting && _budget < 55000)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_stage == Dropping)
        {
            if (player->movespline->Finalized() && !player->GetVehicle() && !player->IsFalling() &&
                player->GetExactDist(&PawdonGround) < 3.0f)
            {
                player->RemoveAurasDueToSpell(RellParachute);
                if (!player->GetQuestObjectiveData(OnwardAndInward, PawdonArrival))
                    player->KilledMonsterCredit(PawdonArrival);
                RemoveAttacker();
                me->DespawnOrUnsummon();
            }
            return;
        }
        if (player->GetVehicleBase() != me || !me->movespline->Finalized())
            return;
        if (_stage == Climbing && me->GetExactDist(&_climb) < 3.0f)
        {
            _stage = EnRoute;
            FlyTo(PawdonDrop);
            return;
        }
        if (_stage == EnRoute && me->GetExactDist(&PawdonDrop) < 3.0f)
        {
            if (auto sha = MakeJadeForestQuestActor(*player, XhudaggabSite, OnwardAndInward,
                    Xhudaggab, XhudaggabSummon, 2993, 14000))
            {
                _sha = sha->GetGUID();
                sha->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                sCreatureTextMgr->SendChat(sha, 3, player->GetGUID(), CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
                sha->CastSpell(me, 130538, true);
            }
            _stage = Struck;
            _strike = 1400;
        }
        else if (_stage == Struck && _strike > diff)
            _strike -= diff;
        else if (_stage == Struck)
        {
            if (me->CastSpell(player, RellParachute, true) != SPELL_CAST_OK || !player->HasAura(RellParachute))
            {
                player->ExitVehicle();
                return;
            }
            _stage = Dropping;
            player->ExitVehicle();
            me->SetVisible(false);
            Movement::MoveSplineInit chute(*player);
            chute.MoveTo(PawdonGround, false);
            chute.SetUncompressed();
            chute.SetSmooth();
            chute.SetVelocity(7.f);
            chute.Launch();
        }
    }

private:
    void FlyTo(Position const& site)
    {
        Movement::MoveSplineInit flight(*me);
        flight.MoveTo(site, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.SetVelocity(17.f);
        flight.Launch();
    }

    void RemoveAttacker()
    {
        if (auto sha = ObjectAccessor::GetCreature(*me, _sha))
            sha->DespawnOrUnsummon();
    }

    enum Stage : uint8 { Waiting, Climbing, EnRoute, Struck, Dropping, Stopping };
    Stage _stage = Waiting;
    Position _start, _climb;
    ObjectGuid _sha;
    uint32 _budget = 60000;
    uint32 _strike = 0;
};

class spell_jade_forest_rell_gyrocopter : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_rell_gyrocopter);

    SpellCastResult CheckRoute()
    {
        auto player = GetOriginalCaster() ? GetOriginalCaster()->ToPlayer() : nullptr;
        auto source = GetCaster()->ToCreature();
        if (!player || !source || source->GetEntry() != RellParkedGyro || source->GetDBTableGUIDLow() != RellGyroSpawn ||
            !source->IsAlive() || !CanFlyToPawdon(*player) || player->GetVehicle() || player->isInCombat() ||
            !player->InSamePhase(source) || !source->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(source))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Board(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (CheckRoute() != SPELL_CAST_OK)
            return;
        auto player = GetOriginalCaster()->ToPlayer();
        for (auto const& guid : *player->GetSummonList(RellFlyingGyro))
            if (auto flight = ObjectAccessor::GetCreature(*player, guid); flight && !flight->IsDespawn() &&
                flight->HasQuestObjectScope() && !flight->IsQuestObjectExpired())
                return;
        auto aircraft = MakeJadeForestQuestActor(*player, GetCaster()->GetPosition(), OnwardAndInward,
            RellFlyingGyro, RellGyroSummon, 3053, 60000);
        if (!aircraft)
            return;
        player->UpdateVisibilityOf(aircraft);
        if (aircraft->GetVehicleKit() && player->HaveAtClient(aircraft))
            player->EnterVehicle(aircraft, 0);
        else
            aircraft->DespawnOrUnsummon();
    }

    void KeepSourceIdle(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_forest_rell_gyrocopter::CheckRoute);
        OnEffectHit += SpellEffectFn(spell_jade_forest_rell_gyrocopter::Board, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_rell_gyrocopter::KeepSourceIdle, EFFECT_1, SPELL_EFFECT_APPLY_AURA);
        OnEffectHit += SpellEffectFn(spell_jade_forest_rell_gyrocopter::KeepSourceIdle, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
    }
};
}

void AddSC_arboretum_pen_quests()
{
    RegisterCreatureAI(npc_arboretum_pen_serpent);
    RegisterCreatureAI(npc_arboretum_catch_hatchling);
    RegisterAuraScript(aura_arboretum_catch_juggler);
    RegisterSpellScript(spell_arboretum_start_catch);
    RegisterSpellScript(spell_arboretum_catch_impact);
    new player_arboretum_pen_serpent();
}

void AddSC_the_jade_forest()
{
    RegisterCreatureAI(npc_jade_forest_cho_escort_giver);
    RegisterCreatureAI(npc_jade_forest_cho_escort_receiver);
    RegisterSpellScript(spell_jade_forest_twinspire_airstrike);
    RegisterCreatureAI(npc_jade_forest_pei_zhi_start);
    RegisterCreatureAI(npc_jade_forest_pei_zhi_ritual);
    RegisterSpellScript(spell_jade_forest_tan_chao_energize);
    new player_jade_forest_tan_chao();
    RegisterCreatureAI(npc_jade_forest_pawdon_rogers);
    RegisterCreatureAI(npc_jade_forest_rell_gyrocopter);
    RegisterSpellScript(spell_jade_forest_rell_gyrocopter);
    RegisterCreatureAI(npc_jade_forest_riko_report);
    RegisterCreatureAI(npc_jade_forest_riko_report_gorrok);
    RegisterCreatureAI(npc_jade_forest_riko_report_statue);
    RegisterCreatureAI(npc_jade_forest_riko_report_widow);
    RegisterGameObjectAI(go_jade_forest_riko_report_sign);
    RegisterCreatureAI(npc_jade_forest_gatrul_confrontation);
    RegisterSpellScript(spell_jade_forest_sully_flaregun);
    new npc_arboretum_skythorn();
    RegisterCreatureAI(npc_arboretum_hatching_view);
    RegisterCreatureAI(npc_arboretum_windblade);
    RegisterCreatureAI(npc_arboretum_flight_instructor);
    RegisterCreatureAI(npc_arboretum_race_starter);
    RegisterCreatureAI(npc_arboretum_checkpoint_flag);
    RegisterCreatureAI(npc_arboretum_elder_anli);
    RegisterCreatureAI(npc_arboretum_ceremony_windblade);
    RegisterCreatureAI(npc_arboretum_training_mount);
    RegisterCreatureAI(npc_arboretum_trainer_challenge);
    RegisterCreatureAI(npc_arboretum_duel_image);
    RegisterCreatureAI(npc_arboretum_training_ring);
    RegisterAreaTriggerAI(at_arboretum_training_ring);
    RegisterCreatureAI(npc_arboretum_growth_instructor);
    new scene_arboretum_serpent_growth();
    AddSC_arboretum_pen_quests();
    RegisterAuraScript(spell_arboretum_feeding_companion);
    RegisterSpellScript(spell_arboretum_feed_hatchling);
    RegisterGameObjectAI(go_jade_forest_cho_teapot);
    new scene_jade_forest_cho_tea();
    RegisterCreatureAI(npc_jade_forest_acid_rain_gyrocopter);
    RegisterSpellScript(spell_jade_forest_acid_rain_takeoff);
    RegisterSpellScript(spell_jade_forest_acid_rain_throw);
    RegisterSpellScript(spell_jade_forest_acid_rain_blossom);
}
