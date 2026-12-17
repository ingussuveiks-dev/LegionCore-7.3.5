#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SkullcrusherTheMountain.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include <array>
#include <vector>

namespace
{
using namespace SkullcrusherTheMountain;

constexpr uint32 Hammer = 46717;
constexpr uint32 HammerSpawn = 191999;
constexpr uint32 Chogall = 46900;
constexpr uint32 ChogallSummon = 87358;
constexpr uint32 MirrorAppearance = 87361;
constexpr uint32 Kneel = 94469;
constexpr uint32 IntroLifetime = 75000;

Position const Summit{-5248.09f, -4829.98f, 444.471f, 0.994838f};
Position const Ledge{-5220.09f, -4829.98f, 449.762f, 3.141593f};
Position const GronnSite{-5254.09f, -4829.98f, 444.45f, 0.0f};
Position const ChogallSite{-5252.09f, -4823.05f, 444.60f, 5.2f};
Position const CameraSite{-5237.50f, -4843.50f, 454.30f, 2.20f};
Position const CameraEnd{-5238.50f, -4836.70f, 450.30f, 2.65f};

uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
}

bool AtSummit(Player& player)
{
    return player.IsInWorld() && player.GetMapId() == 0 && player.IsAlive() && player.CanContact() &&
        !player.IsSpectator() && !player.HasPendingTeleport() && player.GetExactDist(Summit) < 70.0f;
}

bool NeedsBackhand(Player& player)
{
    uint32 quest = QuestFor(player);
    return AtSummit(player) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(quest, BackhandCredit);
}

bool IsHammer(Creature const& creature)
{
    return creature.GetMapId() == 0 && creature.GetEntry() == Hammer && creature.GetDBTableGUIDLow() == HammerSpawn;
}

TempSummon* PublishActor(Player& player, uint32 entry, uint32 spell, uint32 propertiesId, Position const& site, uint32 duration,
    GuidUnorderedSet const* participants = nullptr)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
        entry, 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(site);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    actor->setActive(true);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    player.BindQuestObject(QuestFor(player), actor.get(), !participants);
    if (participants)
        actor->AddPlayersInPersonnalVisibilityList(*participants);
    actor->InitStats(duration);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    actor->InitSummon();
    return actor.release();
}

bool IsIntroCamera(Creature const& actor)
{
    return actor.GetMapId() == 0 && actor.GetEntry() == Camera && actor.HasQuestObjectScope() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == CameraSummon && actor.ToTempSummon();
}

Creature* FindIntroCamera(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Camera))
        if (auto* actor = ObjectAccessor::GetCreature(player, guid); actor && IsIntroCamera(*actor) &&
            actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
            actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return actor;
    return nullptr;
}

struct npc_skullcrusher_intro_camera : ScriptedAI
{
    explicit npc_skullcrusher_intro_camera(Creature* creature) : ScriptedAI(creature) { }

    bool Begin(Player& player)
    {
        float z = me->GetMap()->GetHeight(player.GetPhases(), Ledge.GetPositionX(), Ledge.GetPositionY(),
            Ledge.GetPositionZ() + 2.0f, true, 6.0f, nullptr, &player);
        if (std::abs(z - Ledge.GetPositionZ()) > 1.0f)
            return false;
        _landing = Ledge;
        _landing.m_positionZ = z + 0.15f;

        auto* gronn = PublishActor(player, IntroGronn, GronnSummon, 3054, GronnSite, IntroLifetime);
        auto* chogall = PublishActor(player, Chogall, ChogallSummon, 3054, ChogallSite, IntroLifetime);
        auto* mirror = PublishActor(player, Mirror, MirrorSummon, 3053, Summit, IntroLifetime);
        if (gronn)
            _gronn = gronn->GetGUID();
        if (chogall)
            _chogall = chogall->GetGUID();
        if (mirror)
            _mirror = mirror->GetGUID();
        if (!gronn || !chogall || !mirror)
            return false;

        for (auto* actor : {gronn, chogall, mirror, me->ToTempSummon()})
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        mirror->SetDisplayId(player.GetDisplayId());
        if (!player.AddAura(MirrorAppearance, mirror))
            return false;
        mirror->SetFacingTo(mirror->GetAngle(gronn));
        gronn->SetFacingTo(gronn->GetAngle(mirror));
        chogall->SetFacingTo(chogall->GetAngle(mirror));
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetFacingTo(me->GetAngle(gronn));

        player.PlayerTalkClass->SendCloseGossip();
        player.SetClientControl(&player, false);
        player.SetViewpoint(me, true);
        player.SetSeer(me);
        player.UpdateVisibilityForPlayer();
        Movement::MoveSplineInit shot(*me);
        shot.MoveTo(CameraEnd, false);
        shot.SetFacing(CameraEnd.GetAngle(GronnSite));
        shot.SetFly();
        shot.SetVelocity(0.50f);
        shot.Launch();
        _stage = Stage::Watching;
        return true;
    }

    void BackhandHit(Creature const& gronn, Unit const& target)
    {
        if (_stage == Stage::Backhand && gronn.GetGUID() == _gronn && target.GetGUID() == _mirror)
            _stage = Stage::Struck;
    }

    void Stop(Player* player)
    {
        if (player)
        {
            ReleaseCamera(*player);
            if (_stage == Stage::Landing && player->IsAlive() && !player->HasPendingTeleport() &&
                std::abs(player->GetPositionZ() - Summit.GetPositionZ()) < 22.0f)
                player->NearTeleportTo(_landing);
            player->RemoveAurasDueToSpell(Fade, me->GetGUID());
        }
        _stage = Stage::Done;
        for (auto const& guid : {_gronn, _chogall, _mirror})
            if (auto* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Idle || _stage == Stage::Done)
            return;

        auto* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        if (!player || !NeedsBackhand(*player) || player->GetMap() != me->GetMap() || player->GetVehicle())
            return Stop(player);
        _elapsed += diff;
        if (_elapsed >= IntroLifetime - 5000)
            return Stop(player);

        if (_stage == Stage::Landing)
        {
            if (!player->movespline->Finalized() || player->GetExactDist(_landing) > 2.0f)
                return;
            player->SetFallInformation(0, player->GetPositionZ());
            me->SetCustomData(Backhand);
            player->KilledMonsterCredit(BackhandCredit, me->GetGUID());
            _stage = Stage::Done;
            return Stop(player);
        }

        if (player->GetViewpoint() != me)
            return Stop(player);
        auto* gronn = ObjectAccessor::GetCreature(*me, _gronn);
        auto* mirror = ObjectAccessor::GetCreature(*me, _mirror);
        auto* chogall = ObjectAccessor::GetCreature(*me, _chogall);
        if (!gronn || !mirror || !chogall || gronn->IsDespawn() || mirror->IsDespawn() || chogall->IsDespawn())
            return Stop(player);

        if (_stage == Stage::Watching && _elapsed >= 18500 && me->movespline->Finalized())
        {
            _stage = Stage::Backhand;
            gronn->CastSpell(mirror, Backhand, false);
        }
        else if (_stage == Stage::Struck)
        {
            me->AddAura(Fade, player);
            mirror->CastSpell(mirror, Kneel, true);
            ReleaseCamera(*player);
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            _stage = Stage::Landing;
            player->GetMotionMaster()->MoveJump(_landing, 17.0f, 13.0f, EVENT_JUMP, true);
        }
    }

private:
    void ReleaseCamera(Player& player)
    {
        if (player.GetViewpoint() != me)
            return;
        player.SetViewpoint(me, false);
        if (!player.GetVehicle())
            player.SetClientControl(&player, true);
        player.UpdateVisibilityForPlayer();
    }

    enum class Stage { Idle, Watching, Backhand, Struck, Landing, Done };
    Stage _stage = Stage::Idle;
    ObjectGuid _gronn;
    ObjectGuid _chogall;
    ObjectGuid _mirror;
    Position _landing;
    uint32 _elapsed = 0;
};

struct npc_skullcrusher_intro_gronn : ScriptedAI
{
    explicit npc_skullcrusher_intro_gronn(Creature* creature) : ScriptedAI(creature) { }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell->Id != Backhand || target->GetEntry() != Mirror || !me->HasQuestObjectScope() || me->IsQuestObjectExpired() ||
            !me->ToTempSummon() || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != GronnSummon)
            return;
        if (auto* owner = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID()))
            if (auto* camera = FindIntroCamera(*owner))
                if (auto* scene = dynamic_cast<npc_skullcrusher_intro_camera*>(camera->AI()))
                    scene->BackhandHit(*me, *target);
    }
};

constexpr uint32 EncounterLifetime = 6 * MINUTE * IN_MILLISECONDS;
constexpr uint32 Revive = 93799;
constexpr uint32 FistOfChogall = 93764;
constexpr uint32 GroundPound = 93767;
constexpr uint32 MassiveShockwave = 93760;
constexpr uint32 ArenaProperties = 64;

struct FactionFormation
{
    uint32 Leader;
    std::array<uint32, 2> Allies;
    uint32 Instrument;
    uint32 SummonInstrument;
    uint32 SoundInstrument;
    uint32 Reinforcement;
    uint32 ReinforcementAttack;
};

FactionFormation const Alliance{46895, {46892, 47038}, 50653, 94502, 93801, 50612, 93758};
FactionFormation const Horde{46897, {46893, 47039}, 50655, 94560, 93800, 50599, 93756};
Position const LeaderSite{-5242.07f, -4833.35f, 444.539f, 2.96706f};
Position const FirstAllySite{-5253.70f, -4825.96f, 444.579f, 5.46288f};
Position const SecondAllySite{-5244.56f, -4824.20f, 444.567f, 4.17134f};
Position const InstrumentSite{-5243.42f, -4831.88f, 444.415f, 1.37135f};
Position const ReinforcementEntry{-5248.82f, -4856.20f, 458.0f, 1.6f};
Position const ReinforcementPass{-5248.82f, -4834.98f, 450.8f, 1.6f};

struct Altar
{
    uint32 Entry;
    uint32 State;
    uint32 Activate;
    uint32 Aura;
    uint32 Trigger;
    Position Site;
};

std::array<Altar, 5> const Altars{{
    {50635, 94271, 93779, 93777, 93778, {-5269.35f, -4824.57f, 445.686f, 3.00197f}},
    {50636, 94272, 93781, 93780, 93782, {-5232.41f, -4847.03f, 445.517f, 2.30383f}},
    {50643, 94269, 93788, 93786, 93787, {-5258.73f, -4848.63f, 445.603f, 1.02974f}},
    {50638, 94275, 93792, 93789, 93790, {-5248.51f, -4806.79f, 445.585f, 1.72788f}},
    {50640, 94265, 93796, 93796, 93797, {-5226.59f, -4820.46f, 445.630f, 3.63029f}}
}};

bool NeedsBattle(Player& player)
{
    uint32 quest = QuestFor(player);
    return AtSummit(player) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(quest, BackhandCredit) && !player.GetQuestObjectiveData(quest, Boss);
}

Creature* FindArena(Player& player)
{
    std::list<Creature*> nearby;
    player.GetCreatureListWithEntryInGrid(nearby, Boss, 75.0f);
    for (auto* boss : nearby)
        if (boss->IsAlive() && !boss->IsDespawn() && boss->HasQuestObjectScope() && !boss->IsQuestObjectExpired() &&
            boss->IsInPersonnalVisibilityList(player.GetGUID()))
            return boss;
    return nullptr;
}

struct npc_skullcrusher_battle : ScriptedAI
{
    explicit npc_skullcrusher_battle(Creature* creature) : ScriptedAI(creature) { }

    bool Begin(Player& player, GuidUnorderedSet participants)
    {
        _owner = player.GetGUID();
        _formation = player.GetTeam() == ALLIANCE ? &Alliance : &Horde;
        if (auto* group = player.GetGroup(); group && !group->isRaidGroup())
            _group = group->GetGUID();
        _participants = std::move(participants);
        for (auto const& guid : _participants)
            if (auto* member = ObjectAccessor::GetPlayer(*me, guid))
                _receipts.emplace(guid, member->GetQuestCancellationReceipt(QuestFor(*member)));

        auto* leader = Publish(player, _formation->Leader, LeaderSite);
        auto* first = Publish(player, _formation->Allies[0], FirstAllySite);
        auto* second = Publish(player, _formation->Allies[1], SecondAllySite);
        if (!leader || !first || !second)
            return false;
        _leader = leader->GetGUID();
        _assistants = {first->GetGUID(), second->GetGUID()};
        for (auto* ally : {leader, first, second})
        {
            ally->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            ally->SetReactState(REACT_DEFENSIVE);
        }

        for (size_t i = 0; i < Altars.size(); ++i)
        {
            auto const& altar = Altars[i];
            auto* actor = Publish(player, altar.Entry, altar.Site);
            if (!actor)
                return false;
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            actor->CastSpell(actor, altar.State, true);
            _altars[i] = actor->GetGUID();
        }

        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_DEFENSIVE);
        _phase = Phase::Fighting;
        AttackStart(leader);
        for (auto* ally : {leader, first, second})
            ally->AI()->AttackStart(me);
        return true;
    }

    Player* Participant(ObjectGuid guid) const
    {
        auto found = _receipts.find(guid);
        auto* player = found == _receipts.end() ? nullptr : ObjectAccessor::GetPlayer(*me, guid);
        if (!player || !found->second || found->second->load(std::memory_order_acquire) || !NeedsBattle(*player) ||
            player->GetMap() != me->GetMap() || !player->InSamePhase(me) || !player->IsWithinDistInMap(me, 50.0f) ||
            player->GetQuestCancellationReceipt(QuestFor(*player)) != found->second ||
            (guid != _owner && (!_group || !player->GetGroup() || player->GetGroup()->GetGUID() != _group)))
            return nullptr;
        return player;
    }

    bool CanRevive(Player& player, Creature const& ally) const
    {
        return _phase == Phase::LeaderDown && ally.GetGUID() == _leader && Participant(player.GetGUID()) &&
            player.IsWithinDistInMap(&ally, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&ally);
    }

    void DropLeader(Creature& ally)
    {
        if (_phase != Phase::Fighting || ally.GetGUID() != _leader)
            return;
        _phase = Phase::LeaderDown;
        _downTime = 0;
        ally.AttackStop();
        ally.StopMoving();
        ally.SetStandState(UNIT_STAND_STATE_KNEEL);
        ally.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_IMMUNE_TO_NPC);
        ally.SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        if (auto* owner = Participant(_owner))
            AttackStart(owner);
    }

    void LeaderRevived(Player& player, Creature& ally)
    {
        if (!CanRevive(player, ally))
            return;
        auto* owner = Participant(_owner);
        if (!owner)
            return;
        auto* instrument = Publish(*owner, _formation->Instrument, InstrumentSite, _formation->SummonInstrument);
        if (!instrument)
            return;
        _instrument = instrument->GetGUID();
        instrument->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        ally.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        ally.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_IMMUNE_TO_NPC);
        ally.SetStandState(UNIT_STAND_STATE_STAND);
        ally.AI()->AttackStart(me);
        _phase = Phase::WaitingForSignal;
    }

    void Signal(Player& player, Creature& instrument)
    {
        if (_phase != Phase::WaitingForSignal || instrument.GetGUID() != _instrument || !Participant(player.GetGUID()) ||
            !player.IsWithinDistInMap(&instrument, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(&instrument))
            return;
        auto* owner = Participant(_owner);
        if (!owner)
            return;
        _phase = Phase::Signaling;
        _signalTimer = 3000;
        instrument.CastSpell(&instrument, _formation->SoundInstrument, true);
    }

    void SignalHit(Creature& instrument, uint32 spell)
    {
        if (_phase != Phase::Signaling || instrument.GetGUID() != _instrument || spell != _formation->SoundInstrument)
            return;
        auto* owner = Participant(_owner);
        if (!owner)
            return;

        for (size_t i = 0; i < _flight.size(); ++i)
        {
            float offset = (float(i) - 1.0f) * 4.0f;
            Position arrival = ReinforcementEntry;
            arrival.m_positionX += offset;
            auto* rider = Publish(*owner, _formation->Reinforcement, arrival);
            if (!rider)
            {
                for (auto& guid : _flight)
                    if (auto* summon = Actor(guid))
                    {
                        summon->DespawnOrUnsummon();
                        guid.Clear();
                    }
                _phase = Phase::WaitingForSignal;
                return;
            }
            _flight[i] = rider->GetGUID();
            rider->SetCanFly(true);
            rider->SetDisableGravity(true);
            Position pass = ReinforcementPass;
            pass.m_positionX += offset;
            rider->GetMotionMaster()->MoveSmoothFlyPath(1, pass, 11.0f);
        }
        instrument.DespawnOrUnsummon();
        _phase = Phase::Arriving;
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell->Id == FistOfChogall && _tagged && target->GetGUID() == _leader)
            if (auto* ally = target->ToCreature())
                DropLeader(*ally);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!attacker || _phase == Phase::Idle || _phase == Phase::Finished)
        {
            damage = 0;
            return;
        }
        if (auto* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (!Participant(player->GetGUID()))
            {
                damage = 0;
                return;
            }
            if (damage && !_tagged)
            {
                _tagged = true;
                me->ResetPlayerDamageReq();
            }
            if (_phase == Phase::Rallied)
            {
                if (damage >= me->GetHealth(attacker))
                    for (auto const& guid : _participants)
                        if (!Participant(guid))
                            me->RemovePlayerFromPersonnalVisibilityList(guid);
                return;
            }
        }
        else if (!_tagged || (attacker->GetGUID() != _leader &&
            std::find(_assistants.begin(), _assistants.end(), attacker->GetGUID()) == _assistants.end() &&
            std::find(_flight.begin(), _flight.end(), attacker->GetGUID()) == _flight.end()))
        {
            damage = 0;
            return;
        }

        uint64 health = me->GetHealth(attacker);
        uint64 floor = _phase == Phase::Rallied ? 1 : std::max<uint64>(1, CalculatePct(me->GetMaxHealth(attacker), 18));
        if (health <= floor || damage > health - floor)
            damage = health > floor ? uint32(health - floor) : 0;
        if (_phase == Phase::Fighting && _tagged && health - damage <= floor)
            _fistTimer = 0;
    }

    void JustDied(Unit*) override
    {
        if (_phase != Phase::Rallied || !me->HasQuestObjectScope())
            return;
        _phase = Phase::Finished;
        StopAltar();
        if (auto* leader = Actor(_leader))
        {
            leader->CombatStop(true);
            leader->SetReactState(REACT_PASSIVE);
            leader->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }
        for (auto const& guid : _children)
            if (guid != _leader)
                if (auto* actor = Actor(guid))
                    actor->DespawnOrUnsummon(3500);
    }

    void Stop()
    {
        _phase = Phase::Finished;
        StopAltar();
        for (auto const& guid : _children)
            if (auto* actor = Actor(guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == Phase::Idle || _phase == Phase::Finished)
            return;
        auto* leader = Actor(_leader);
        if (!Participant(_owner) || !leader || !leader->IsAlive() || me->GetExactDist(Summit) > 39.0f)
            return Stop();
        if (_phase == Phase::LeaderDown)
        {
            _downTime += diff;
            if (_downTime >= 35000)
                return Stop();
        }
        if (_phase == Phase::Signaling)
        {
            if (_signalTimer <= diff)
                _phase = Phase::WaitingForSignal;
            else
                _signalTimer -= diff;
        }
        if (_phase == Phase::Arriving)
        {
            bool arrived = true;
            for (auto const& guid : _flight)
            {
                auto* rider = Actor(guid);
                if (!rider)
                    return Stop();
                arrived &= rider->movespline->Finalized() && rider->GetExactDist(ReinforcementPass) < 6.0f;
            }
            if (arrived)
            {
                me->SetCustomData(RallyAcknowledged);
                _phase = Phase::Rallied;
                for (auto const& guid : _flight)
                    if (auto* rider = Actor(guid))
                        rider->CastSpell(me, _formation->ReinforcementAttack, true);
            }
        }
        if (_altarTimer <= diff)
        {
            StopAltar();
            _currentAltar = (_currentAltar + 1) % Altars.size();
            if (auto* altar = Actor(_altars[_currentAltar]))
                altar->CastSpell(altar, Altars[_currentAltar].Activate, true);
            _altarTimer = 12500;
        }
        else
            _altarTimer -= diff;

        if (_fistTimer > diff)
            _fistTimer -= diff;
        else if (_phase == Phase::Fighting && _tagged && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->CastSpell(leader, FistOfChogall, false);
            _fistTimer = 21000;
        }
        if (_attackTimer > diff)
            _attackTimer -= diff;
        else if (me->getVictim() && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->CastSpell(me, _pound ? GroundPound : MassiveShockwave, false);
            _pound = !_pound;
            _attackTimer = 10500;
        }
        DoMeleeAttackIfReady();
    }

private:
    TempSummon* Publish(Player& player, uint32 entry, Position const& site, uint32 spell = 0)
    {
        auto* actor = PublishActor(player, entry, spell, ArenaProperties, site, EncounterLifetime, &_participants);
        if (actor)
            _children.push_back(actor->GetGUID());
        return actor;
    }

    Creature* Actor(ObjectGuid const& guid) const
    {
        auto* actor = guid ? ObjectAccessor::GetCreature(*me, guid) : nullptr;
        return actor && !actor->IsDespawn() && !actor->IsQuestObjectExpired() ? actor : nullptr;
    }

    void StopAltar()
    {
        if (_currentAltar >= Altars.size())
            return;
        auto const& pattern = Altars[_currentAltar];
        auto const& guid = _altars[_currentAltar];
        if (auto* altar = Actor(guid))
            for (uint32 spell : {pattern.Activate, pattern.Aura, pattern.Trigger})
                altar->RemoveAurasDueToSpell(spell);
        for (auto const& member : _participants)
            if (auto* player = ObjectAccessor::GetPlayer(*me, member))
                for (uint32 spell : {pattern.Activate, pattern.Aura, pattern.Trigger})
                    player->RemoveAurasDueToSpell(spell, guid);
    }

    enum class Phase { Idle, Fighting, LeaderDown, WaitingForSignal, Signaling, Arriving, Rallied, Finished };
    Phase _phase = Phase::Idle;
    FactionFormation const* _formation = nullptr;
    ObjectGuid _owner;
    ObjectGuid _group;
    ObjectGuid _leader;
    ObjectGuid _instrument;
    std::array<ObjectGuid, 2> _assistants;
    std::array<ObjectGuid, Altars.size()> _altars;
    std::array<ObjectGuid, 3> _flight;
    GuidUnorderedSet _participants;
    std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _receipts;
    std::vector<ObjectGuid> _children;
    size_t _currentAltar = Altars.size() - 1;
    uint32 _altarTimer = 4000;
    uint32 _fistTimer = 14000;
    uint32 _attackTimer = 8500;
    uint32 _downTime = 0;
    uint32 _signalTimer = 0;
    bool _tagged = false;
    bool _pound = false;
};

npc_skullcrusher_battle* BattleFor(Creature& actor)
{
    auto scope = actor.GetQuestObjectScope().lock();
    auto* player = scope && !scope->Cancelled ? ObjectAccessor::GetPlayer(actor, scope->Owner) : nullptr;
    auto* boss = player ? FindArena(*player) : nullptr;
    return boss && boss->GetQuestObjectScope().lock() == scope ? dynamic_cast<npc_skullcrusher_battle*>(boss->AI()) : nullptr;
}

struct npc_skullcrusher_leader : ScriptedAI
{
    explicit npc_skullcrusher_leader(Creature* creature) : ScriptedAI(creature) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        uint64 health = me->GetHealth(attacker);
        if (health && damage >= health && BattleFor(*me))
            damage = uint32(health - 1);
    }

    void OnSpellClick(Unit* clicker) override
    {
        if (auto* player = clicker->ToPlayer())
            if (auto* battle = BattleFor(*me); battle && battle->CanRevive(*player, *me))
                player->CastSpell(me, Revive, false);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == Revive)
            if (auto* player = caster->ToPlayer())
                if (auto* battle = BattleFor(*me))
                    battle->LeaderRevived(*player, *me);
    }

    void UpdateAI(uint32) override
    {
        if (UpdateVictim() && !me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED))
            DoMeleeAttackIfReady();
    }
};

struct npc_skullcrusher_instrument : ScriptedAI
{
    explicit npc_skullcrusher_instrument(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker) override
    {
        if (auto* player = clicker->ToPlayer())
            if (auto* battle = BattleFor(*me))
                battle->Signal(*player, *me);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (caster == me)
            if (auto* battle = BattleFor(*me))
                battle->SignalHit(*me, spell->Id);
    }
};

struct npc_skullcrusher_hammer : ScriptedAI
{
    explicit npc_skullcrusher_hammer(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestFor(*player))
            StartIntro(*player);
    }

    void MoveInLineOfSight(Unit* unit) override
    {
        auto* player = unit->ToPlayer();
        if (!player || !IsHammer(*me) || !AtSummit(*player) || player->GetVehicle() ||
            !player->IsWithinDistInMap(me, 10.0f) || !player->IsWithinLOSInMap(me) || FindIntroCamera(*player))
            return;

        if (NeedsBattle(*player) && !FindArena(*player))
        {
            GuidUnorderedSet participants{player->GetGUID()};
            if (auto* group = player->GetGroup(); group && !group->isRaidGroup())
                for (auto* member = group->GetFirstMember(); member; member = member->next())
                    if (auto* ally = member->getSource(); ally && ally != player && NeedsBattle(*ally) &&
                        ally->InSamePhase(me) && ally->IsWithinDistInMap(me, 40.0f) && !FindArena(*ally))
                        participants.insert(ally->GetGUID());
            auto* boss = PublishActor(*player, Boss, 0, ArenaProperties, Summit, EncounterLifetime, &participants);
            auto* battle = boss ? dynamic_cast<npc_skullcrusher_battle*>(boss->AI()) : nullptr;
            if (battle)
            {
                if (!battle->Begin(*player, std::move(participants)))
                    battle->Stop();
            }
            else if (boss)
                boss->DespawnOrUnsummon();
        }
        else if (player->GetQuestStatus(QuestFor(*player)) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(QuestFor(*player), BackhandCredit) && player->GetQuestObjectiveData(QuestFor(*player), Boss))
        {
            auto const& formation = player->GetTeam() == ALLIANCE ? Alliance : Horde;
            std::list<Creature*> leaders;
            player->GetCreatureListWithEntryInGrid(leaders, formation.Leader, 40.0f);
            for (auto* leader : leaders)
                if (!leader->IsDespawn() && leader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) &&
                    leader->IsInPersonnalVisibilityList(player->GetGUID()))
                    return;
            if (auto* leader = PublishActor(*player, formation.Leader, 0, ArenaProperties, LeaderSite, EncounterLifetime))
                leader->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }
    }

    void sGossipHello(Player* player) override
    {
        if (!CanStart(*player))
            return;
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(Hammer);
        menu.AddMenuItem(0, GossipOptionNpc::None, "Examine the Hammer of Twilight.", 0, 0, "", 0);
        player->PlayerTalkClass->SendGossipMenu(0, me->GetGUID());
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& items = player->PlayerTalkClass->GetGossipMenu();
        if (menu == Hammer && option == 0 && items.GetMenuId() == menu && items.GetItem(option))
            StartIntro(*player);
    }

private:
    bool CanStart(Player& player) const
    {
        return IsHammer(*me) && NeedsBackhand(player) && !player.isInCombat() && !player.GetVehicle() &&
            !player.GetGuidValue(PLAYER_FIELD_FARSIGHT_OBJECT) && !FindIntroCamera(player) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me);
    }

    void StartIntro(Player& player)
    {
        if (!CanStart(player))
            return;
        auto* camera = PublishActor(player, Camera, CameraSummon, 3053, CameraSite, IntroLifetime);
        auto* scene = camera ? dynamic_cast<npc_skullcrusher_intro_camera*>(camera->AI()) : nullptr;
        if (!scene)
        {
            if (camera)
                camera->DespawnOrUnsummon();
            return;
        }
        if (!scene->Begin(player))
            scene->Stop(&player);
    }
};

class SkullcrusherIntroCleanup : public PlayerScript
{
public:
    SkullcrusherIntroCleanup() : PlayerScript("SkullcrusherIntroCleanup") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* camera = FindIntroCamera(*player))
            if (auto* scene = dynamic_cast<npc_skullcrusher_intro_camera*>(camera->AI()))
                scene->Stop(player);
    }
};
}

void AddSC_skullcrusher_the_mountain()
{
    RegisterCreatureAI(npc_skullcrusher_hammer);
    RegisterCreatureAI(npc_skullcrusher_intro_camera);
    RegisterCreatureAI(npc_skullcrusher_intro_gronn);
    RegisterCreatureAI(npc_skullcrusher_battle);
    RegisterCreatureAI(npc_skullcrusher_leader);
    RegisterCreatureAI(npc_skullcrusher_instrument);
    new SkullcrusherIntroCleanup();
}
