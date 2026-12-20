/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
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

#include "DynamicTree.h"
#include "EventMap.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiers.h"
#include "Group.h"
#include "Item.h"
#include "KyleLunch.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

#include <algorithm>
#include <array>

/*######
# npc_skorn_whitecloud
######*/

#define GOSSIP_SW "Tell me a story, Skorn."

class npc_skorn_whitecloud : public CreatureScript
{
public:
    npc_skorn_whitecloud() : CreatureScript("npc_skorn_whitecloud") {}

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF)
            player->SEND_GOSSIP_MENU(523, creature->GetGUID());

        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (!player->GetQuestRewardStatus(770))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_SW, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

        player->SEND_GOSSIP_MENU(522, creature->GetGUID());

        return true;
    }

};

/*#####
# npc_kyle_frenzied
######*/

struct npc_kyle_frenzied : ScriptedAI
{
    explicit npc_kyle_frenzied(Creature* creature) : ScriptedAI(creature) { }

    bool CanAcceptLunch() const
    {
        return _stage == Stage::Idle && me->GetEntry() == KyleLunch::Frenzied && me->IsAlive() && !me->isInCombat();
    }

    void Reset() override
    {
        if (GameObject* food = ObjectAccessor::GetGameObject(*me, _food))
            food->Delete();
        _food.Clear();
        _owner.Clear();
        _stage = Stage::Idle;
        _timer = 0;
        me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_NONE);
        if (me->GetEntry() == KyleLunch::Friendly)
            me->UpdateEntry(KyleLunch::Frenzied);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (spell->Id != KyleLunch::Spell || !CanAcceptLunch() || !CanFeed(player))
            return;

        GameObject* food = player->GetGameObject(KyleLunch::Spell);
        if (!food || food->GetEntry() != KyleLunch::Food || !food->HasQuestObjectScope() || food->IsQuestObjectExpired())
            return;

        _food = food->GetGUID();
        _owner = player->GetGUID();
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
        Talk(0);
        me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_CREATURE_SPECIAL);
        _stage = Stage::Notice;
        _timer = 5000;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || point != LunchPoint || _stage != Stage::Approach)
            return;
        if (GameObject* food = ObjectAccessor::GetGameObject(*me, _food))
            ReachFood(food);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Idle)
            return;

        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        GameObject* food = ObjectAccessor::GetGameObject(*me, _food);
        if (_stage != Stage::Dance && (!CanFeed(owner) || !me->IsWithinDistInMap(owner, 40.0f) ||
            !food || food->GetOwnerGUID() != _owner || food->IsQuestObjectExpired() || me->isInCombat()))
        {
            ResumeMovement();
            return;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        switch (_stage)
        {
            case Stage::Notice:
                _stage = Stage::Approach;
                _timer = 12000;
                if (!ReachFood(food))
                    me->GetMotionMaster()->MovePoint(LunchPoint, food->GetPosition());
                break;
            case Stage::Eat:
                if (me->GetExactDist(food) > 2.5f)
                {
                    ResumeMovement();
                    break;
                }
                food->Delete();
                _food.Clear();
                owner->TalkedToCreature(KyleLunch::Frenzied, me->GetGUID());
                Talk(2);
                me->UpdateEntry(KyleLunch::Friendly);
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_DANCESPECIAL);
                _stage = Stage::Dance;
                _timer = 30000;
                break;
            case Stage::Approach:
            case Stage::Dance:
                ResumeMovement();
                break;
            case Stage::Idle:
                break;
        }
    }

    static bool CanFeed(Player const* player)
    {
        return player && player->IsAlive() && player->GetMapId() == 1 &&
            player->GetQuestStatus(KyleLunch::Quest) == QUEST_STATUS_INCOMPLETE;
    }

private:
    enum class Stage { Idle, Notice, Approach, Eat, Dance };
    static constexpr uint32 LunchPoint = 1;

    bool ReachFood(GameObject* food)
    {
        if (me->GetExactDist(food) > 2.5f || !me->IsWithinLOS(food->GetPositionX(), food->GetPositionY(), food->GetPositionZ()))
            return false;
        Talk(1);
        me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_USE_STANDING);
        _stage = Stage::Eat;
        _timer = 5000;
        return true;
    }

    void ResumeMovement()
    {
        Reset();
        me->StopMoving();
        me->GetMotionMaster()->Initialize();
    }

    ObjectGuid _owner;
    ObjectGuid _food;
    uint32 _timer = 0;
    Stage _stage = Stage::Idle;
};

class spell_kyle_lunch : public SpellScript
{
    PrepareSpellScript(spell_kyle_lunch);

    SpellCastResult CheckLunch()
    {
        Player* player = GetCaster()->ToPlayer();
        Item* item = GetCastItem();
        return npc_kyle_frenzied::CanFeed(player) && item && item->GetEntry() == KyleLunch::Item &&
            !player->GetGameObject(KyleLunch::Spell) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectKyle(WorldObject*& target)
    {
        Creature* creature = target ? target->ToCreature() : nullptr;
        auto kyle = creature ? dynamic_cast<npc_kyle_frenzied*>(creature->AI()) : nullptr;
        if (!kyle || !kyle->CanAcceptLunch() || !GetCaster()->IsWithinLOSInMap(creature))
            target = nullptr;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kyle_lunch::CheckLunch);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_kyle_lunch::SelectKyle, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

namespace
{
constexpr uint32 RiteOfTheWinds = 24215;
constexpr uint32 EagleSpirit = 36790;
constexpr uint32 SummonEagleSpirit = 69340;
constexpr uint32 EagleSpiritForm = 69324;
G3D::Vector3 const EagleFlight[] = {
    {-2884.155f, -71.08681f, 242.0678f},
    {-2720.592f, -111.0035f, 242.5955f},
    {-2683.951f, -382.9010f, 231.1792f},
    {-2619.148f, -484.9288f, 231.1792f},
    {-2543.868f, -525.3333f, 231.1792f},
    {-2465.321f, -502.4896f, 190.7347f},
    {-2343.872f, -401.8281f, -8.320873f},
};

struct npc_mulgore_eagle_spirit : SmartAI
{
    explicit npc_mulgore_eagle_spirit(Creature* creature) : SmartAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || me->GetEntry() != EagleSpirit || me->GetMapId() != 1 ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonEagleSpirit)
            return;

        Player* rider = passenger ? passenger->ToPlayer() : nullptr;
        bool const owner = rider && rider->GetGUID() == summon->GetSummonerGUID() && seat == 0;
        if (!apply)
        {
            if (owner && !_landed)
                me->DespawnOrUnsummon(1000);
            return;
        }

        if (!owner || !rider->IsAlive() || !rider->IsActiveQuest(RiteOfTheWinds) || _started)
        {
            if (passenger)
                passenger->ExitVehicle();
            return;
        }

        _started = true;
        me->setActive(true);
        me->CastSpell(me, EagleSpiritForm, true);
        // The native spline replaces its first vertex with the vehicle's current position.
        std::array<G3D::Vector3, std::size(EagleFlight) + 1> route{};
        std::copy(std::begin(EagleFlight), std::end(EagleFlight), route.begin() + 1);
        me->GetMotionMaster()->MoveSmoothFlyPath(EagleSpirit, route.data(), route.size());
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        auto const& landing = EagleFlight[std::size(EagleFlight) - 1];
        if (!_started || _landed || type != EFFECT_MOTION_TYPE || point != EagleSpirit ||
            !me->IsWithinDist3d(landing.x, landing.y, landing.z, 7.0f))
            return;

        _landed = true;
        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->RemoveAllPassengers();
        me->DespawnOrUnsummon(1000);
    }

private:
    bool _started = false;
    bool _landed = false;
};

constexpr uint32 LastRitesFirstRites = 24861;
constexpr uint32 ChiefHawkwind = 2981;
constexpr uint32 ChiefHawkwindSpawn = 169374;
constexpr uint32 WaterPitcher = 50465;
constexpr uint32 GreatmotherGrave = 301041;
constexpr uint32 GreatmotherGraveSpawn = 63400;
constexpr uint32 FuneralOfferingCredit = 38438;
constexpr uint32 FuneralOfferingCreditSpawn = 169375;

struct npc_mulgore_chief_hawkwind : SmartAI
{
    explicit npc_mulgore_chief_hawkwind(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() != LastRitesFirstRites || me->GetEntry() != ChiefHawkwind ||
            me->GetMapId() != 1 || me->GetDBTableGUIDLow() != ChiefHawkwindSpawn || !_eulogy.Empty())
            return;

        _eulogy.ScheduleEvent(1, Milliseconds(1000));
        _eulogy.ScheduleEvent(2, Milliseconds(7000));
        _eulogy.ScheduleEvent(3, Milliseconds(15000));
        _eulogy.ScheduleEvent(4, Milliseconds(22000));
    }

    void Reset() override
    {
        SmartAI::Reset();
        _eulogy.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        _eulogy.Update(diff);
        while (uint32 event = _eulogy.ExecuteEvent())
            Talk(uint8(event - 1));
    }

private:
    EventMap _eulogy;
};

class spell_mulgore_funeral_offering : public SpellScript
{
    PrepareSpellScript(spell_mulgore_funeral_offering);

    static bool IsOfferingTarget(Creature const* creature)
    {
        return creature && creature->IsAlive() && creature->GetEntry() == FuneralOfferingCredit &&
            creature->GetMapId() == 1 && creature->GetDBTableGUIDLow() == FuneralOfferingCreditSpawn;
    }

    SpellCastResult CheckOffering()
    {
        Player* player = GetCaster()->ToPlayer();
        Item* pitcher = GetCastItem();
        if (!player || !player->IsInWorld() || !player->IsAlive() || player->GetMapId() != 1 ||
            player->HasPendingTeleport() || !pitcher || pitcher->GetEntry() != WaterPitcher ||
            pitcher->GetOwnerGUID() != player->GetGUID() || player->GetQuestStatus(LastRitesFirstRites) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;

        auto* map = player->GetMap();
        auto* grave = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, GreatmotherGrave, GreatmotherGraveSpawn));
        Trinity::GameObjectFocusCheck atGrave(player, GetSpellInfo()->CastingReq.RequiresSpellFocus);
        if (!grave || !grave->isSpawned() || !player->InSamePhase(grave) || !atGrave(grave))
            return SPELL_FAILED_OUT_OF_RANGE;

        auto* credit = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, FuneralOfferingCredit, FuneralOfferingCreditSpawn));
        return IsOfferingTarget(credit) && player->InSamePhase(credit) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectOffering(WorldObject*& target)
    {
        if (!IsOfferingTarget(target ? target->ToCreature() : nullptr))
            target = nullptr;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_mulgore_funeral_offering::CheckOffering);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mulgore_funeral_offering::SelectOffering, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
    }
};

constexpr uint32 OurTribeImprisoned = 24852;
constexpr uint32 QuilboarCage = 202112;
constexpr uint32 CapturedBrave = 38345;
constexpr uint32 RunFromCage = 1;

// The original occupants are paired with their cages by their world spawns.
struct CagePair { uint64 Cage; uint64 Brave; };
constexpr CagePair Captives[] = {
    {32629, 93501}, {32634, 93658}, {32635, 93664}, {32636, 93665}, {32639, 93702},
    {32640, 93706}, {32641, 93707}, {51369, 169785}, {51370, 169830}, {51371, 169831}
};

bool IsReadyQuilboarCage(GameObject const* cage)
{
    return cage && cage->isSpawned() && cage->GetGoState() == GO_STATE_READY && cage->getLootState() == GO_READY &&
        !cage->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE);
}

struct npc_mulgore_captured_brave : ScriptedAI
{
    explicit npc_mulgore_captured_brave(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        if (me->GetMapId() != 1)
            return;
        for (CagePair const& pair : Captives)
            if (pair.Brave == me->GetDBTableGUIDLow())
            {
                ObjectGuid cage = ObjectGuid::Create<HighGuid::GameObject>(1, QuilboarCage, pair.Cage);
                if (!IsReadyQuilboarCage(ObjectAccessor::GetGameObject(*me, cage)))
                {
                    _cage = cage;
                    _state = WaitingForCage;
                    me->SetVisible(false);
                }
                return;
            }
    }

    bool IsCaptive() const { return _state == Captive && me->IsAlive(); }

    void BeginEscape(GameObject const& cage)
    {
        _cage = cage.GetGUID();
        _state = Opening;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_state == Escaping && type == POINT_MOTION_TYPE && id == RunFromCage)
            _timer = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        switch (_state)
        {
            case Captive:
                return;
            case Opening:
            {
                GameObject* cage = ObjectAccessor::GetGameObject(*me, _cage);
                if (!cage || cage->GetGoState() != GO_STATE_ACTIVE)
                {
                    _cage.Clear();
                    _state = Captive;
                    return;
                }

                // Native Use opens the model after OnStateChanged. Start
                // pathing on the next update through the already open door.
                Position destination = me->GetHomePosition();
                me->MovePositionToFirstCollision(destination, 12.0f, destination.GetOrientation() - me->GetOrientation());
                _state = Escaping;
                _timer = 8 * IN_MILLISECONDS;
                Talk(0);
                me->SetWalk(false);
                me->GetMotionMaster()->MovePoint(RunFromCage, destination);
                return;
            }
            case Escaping:
                if (_timer > diff)
                {
                    _timer -= diff;
                    return;
                }

                me->SetVisible(false);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                me->NearTeleportTo(me->GetHomePosition());
                _state = WaitingForCage;
                _timer = IN_MILLISECONDS;
                return;
            case WaitingForCage:
                if (_timer > diff)
                {
                    _timer -= diff;
                    return;
                }

                _timer = IN_MILLISECONDS;
                if (IsReadyQuilboarCage(ObjectAccessor::GetGameObject(*me, _cage)))
                {
                    _cage.Clear();
                    _state = Captive;
                    me->SetVisible(true);
                }
                return;
        }
    }

private:
    enum State { Captive, Opening, Escaping, WaitingForCage };
    State _state = Captive;
    ObjectGuid _cage;
    uint32 _timer = 0;
};

struct go_mulgore_quilboar_cage : GameObjectAI
{
    explicit go_mulgore_quilboar_cage(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        _opener.Clear();
        _brave.Clear();
        if (go->GetMapId() != 1 || go->GetEntry() != QuilboarCage || !IsReadyQuilboarCage(go) ||
            !player->IsAlive() || !player->CanContact() || player->IsSpectator() ||
            player->GetQuestStatus(OurTribeImprisoned) != QUEST_STATUS_INCOMPLETE ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->canSeeOrDetect(go) ||
            !CanReachCage(*player))
            return true;

        for (CagePair const& pair : Captives)
            if (pair.Cage == go->GetDBTableGUIDLow())
            {
                // Outdoor spawns use their original database GUIDs.
                Creature* captive = go->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, CapturedBrave, pair.Brave));
                auto ai = captive ? dynamic_cast<npc_mulgore_captured_brave*>(captive->AI()) : nullptr;
                if (ai && ai->IsCaptive() && go->IsWithinDistInMap(captive, 1.0f) && player->canSeeOrDetect(captive))
                {
                    _opener = player->GetGUID();
                    _brave = captive->GetGUID();
                    return false;
                }
                break;
            }
        return true;
    }

    void OnStateChanged(uint32 state, Unit* user) override
    {
        if (state != GO_ACTIVATED || !user || user->GetGUID() != _opener)
            return;
        if (Creature* captive = ObjectAccessor::GetCreature(*go, _brave))
            if (auto ai = dynamic_cast<npc_mulgore_captured_brave*>(captive->AI()))
                ai->BeginEscape(*go);
        _opener.Clear();
        _brave.Clear();
    }

private:
    bool CanReachCage(Player const& player) const
    {
        // The cage bars cover its interaction point. Exclude this cage only
        // from the ray to that point, keeping all surrounding collision.
        DynamicTreeCallback filter;
        filter.filter = [cage = go](GameObject const* obstruction) { return obstruction != cage; };
        Position target = go->GetHitSpherePointFor(player.GetPosition());
        return go->GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
            target.GetPositionX(), target.GetPositionY(), target.GetPositionZ() + 2.0f,
            player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &filter, &player);
    }

    ObjectGuid _opener;
    ObjectGuid _brave;
};
}

namespace
{
constexpr uint32 WarDanceQuest = 24540;
constexpr uint32 OrnoGrimtotem = 36931;
constexpr uint32 OrnoSpawn = 11298994;
constexpr uint32 StonetalonPassArea = 4836;
constexpr uint32 BaineConfrontation = 37058;
constexpr uint32 GrimtotemAmbusher = 37062;
constexpr uint32 AmbushBehind = 69827;
constexpr uint32 AmbushRight = 69834;
constexpr uint32 WarDanceStomp = 69830;
constexpr uint32 WarDanceCharge = 69879;

enum class WarDanceStep : uint8
{
    Ready,
    BaineArrives,
    GrimtotemCall,
    GrimtotemThreat,
    BaineReply,
    BaineChallenge,
    LastWords,
    Finish,
    Unavailable,
};

struct npc_mulgore_orno_war_dance : SmartAI
{
    explicit npc_mulgore_orno_war_dance(Creature* creature) : SmartAI(creature), _ambushers(creature) { }

    void Reset() override
    {
        ClearEncounter(WarDanceStep::Ready);
        SmartAI::Reset();
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        SmartAI::DamageTakenAfterScaling(attacker, damage, type);
        if (!attacker || !damage || !IsWarDanceOrno())
            return;

        uint64 const health = me->GetHealth(attacker);
        if (_step == WarDanceStep::Ready && health > 1 && health <= uint64(damage) + me->CountPctFromMaxHealth(80, attacker))
        {
            Player* fighter = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (fighter && (!me->hasLootRecipient() || me->isTappedBy(fighter)))
                if (Player* participant = FindParticipant(fighter))
                {
                    _attempt = participant->GetQuestCancellationReceipt(WarDanceQuest);
                    if (_attempt)
                    {
                        _participant = participant->GetGUID();
                        Next(WarDanceStep::BaineArrives, 100);
                    }
                }
        }

        if (_step != WarDanceStep::Ready && _step != WarDanceStep::Unavailable && damage >= health)
            damage = health ? uint32(health - 1) : 0;
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (summon->GetEntry() == GrimtotemAmbusher && _step == WarDanceStep::GrimtotemCall)
        {
            _ambushers.Summon(summon);
            if (Creature* baine = me->GetMap()->GetCreature(_baine))
                summon->AI()->AttackStart(baine);
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        SmartAI::SummonedCreatureDespawn(summon);
        _ambushers.Despawn(summon);
    }

    void JustDied(Unit* killer) override
    {
        Creature* baine = me->GetMap()->GetCreature(_baine);
        bool const completedEncounter = killer && killer == baine && _step == WarDanceStep::Finish;
        if (completedEncounter)
        {
            _baine.Clear();
            baine->MonsterSay(42893, LANG_UNIVERSAL, ObjectGuid::Empty);
            baine->AddDelayedEvent(2500, [baine]() { baine->MonsterSay(42894, LANG_UNIVERSAL, ObjectGuid::Empty); });
            baine->DespawnOrUnsummon(8000);
        }
        ClearEncounter(WarDanceStep::Unavailable);
        SmartAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_step == WarDanceStep::Ready || _step == WarDanceStep::Unavailable)
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        Player* participant = ObjectAccessor::GetPlayer(*me, _participant);
        Creature* baine = me->GetMap()->GetCreature(_baine);
        if (!CanParticipate(participant) || _attempt->load(std::memory_order_acquire) ||
            participant->GetQuestCancellationReceipt(WarDanceQuest) != _attempt ||
            (_step != WarDanceStep::BaineArrives && (!baine || !baine->IsAlive())))
        {
            ClearEncounter(WarDanceStep::Unavailable);
            return;
        }

        switch (_step)
        {
            case WarDanceStep::BaineArrives:
            {
                Position arrival = me->GetNearPosition(12.f, me->GetRelativeAngle(participant));
                baine = me->SummonCreature(BaineConfrontation, arrival, TEMPSUMMON_TIMED_DESPAWN, 60000);
                if (!baine)
                {
                    TC_LOG_ERROR("scripts", "War Dance: could not summon Baine at Orno spawn %u", OrnoSpawn);
                    ClearEncounter(WarDanceStep::Unavailable);
                    return;
                }
                _baine = baine->GetGUID();
                baine->SetFacingToObject(me);
                me->MonsterSay(36893, LANG_UNIVERSAL, ObjectGuid::Empty);
                Next(WarDanceStep::GrimtotemCall, 1500);
                break;
            }
            case WarDanceStep::GrimtotemCall:
                baine->MonsterSay(36894, LANG_UNIVERSAL, ObjectGuid::Empty);
                me->MonsterYell(36896, LANG_UNIVERSAL, ObjectGuid::Empty);
                if (me->CastSpell(me, AmbushBehind, true) != SPELL_CAST_OK ||
                    me->CastSpell(me, AmbushRight, true) != SPELL_CAST_OK || _ambushers.size() != 2)
                {
                    TC_LOG_ERROR("scripts", "War Dance: Orno could not cast the original ambush spells at spawn %u", OrnoSpawn);
                    ClearEncounter(WarDanceStep::Unavailable);
                    return;
                }
                Next(WarDanceStep::GrimtotemThreat, 3000);
                break;
            case WarDanceStep::GrimtotemThreat:
                me->MonsterSay(36899, LANG_UNIVERSAL, ObjectGuid::Empty);
                Next(WarDanceStep::BaineReply, 3000);
                break;
            case WarDanceStep::BaineReply:
                baine->MonsterSay(36900, LANG_UNIVERSAL, ObjectGuid::Empty);
                Next(WarDanceStep::BaineChallenge, 5000);
                break;
            case WarDanceStep::BaineChallenge:
            {
                baine->MonsterYell(36901, LANG_UNIVERSAL, ObjectGuid::Empty);
                if (baine->CastSpell(baine, WarDanceStomp, true) != SPELL_CAST_OK ||
                    baine->CastSpell(me, WarDanceCharge, true) != SPELL_CAST_OK)
                {
                    TC_LOG_ERROR("scripts", "War Dance: Baine could not cast the original stomp and charge at spawn %u", OrnoSpawn);
                    ClearEncounter(WarDanceStep::Unavailable);
                    return;
                }
                GuidList const remaining = _ambushers;
                for (ObjectGuid const& guid : remaining)
                    if (Creature* ambusher = me->GetMap()->GetCreature(guid); ambusher && ambusher->IsAlive())
                        baine->Kill(ambusher, false);
                Next(WarDanceStep::LastWords, 2000);
                break;
            }
            case WarDanceStep::LastWords:
                if (me->GetHealth() > 1)
                    me->SetHealth(1);
                me->MonsterSay(36917, LANG_UNIVERSAL, ObjectGuid::Empty);
                Next(WarDanceStep::Finish, 2000);
                break;
            case WarDanceStep::Finish:
                baine->MonsterSay(36916, LANG_UNIVERSAL, ObjectGuid::Empty);
                baine->Kill(me, false);
                break;
            default:
                break;
        }
    }

private:
    bool IsWarDanceOrno() const
    {
        auto const* placement = me->GetCreatureData();
        return me->GetEntry() == OrnoGrimtotem && me->GetMapId() == 1 && me->GetDBTableGUIDLow() == OrnoSpawn &&
            placement && placement->areaId == StonetalonPassArea;
    }

    bool CanParticipate(Player* player) const
    {
        return player && player->IsAlive() && player->CanContact() && !player->HasPendingTeleport() && !player->IsSpectator() &&
            player->GetMap() == me->GetMap() && player->InSamePhase(me) && player->IsAtGroupRewardDistance(me) &&
            player->GetQuestStatus(WarDanceQuest) == QUEST_STATUS_INCOMPLETE;
    }

    Player* FindParticipant(Player* fighter) const
    {
        if (CanParticipate(fighter))
            return fighter;
        if (Group* group = fighter ? fighter->GetGroup() : nullptr)
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->getSource(); CanParticipate(member))
                    return member;
        return nullptr;
    }

    void Next(WarDanceStep step, uint32 delay)
    {
        _step = step;
        _timer = delay;
    }

    void ClearEncounter(WarDanceStep next)
    {
        Next(next, 0);
        _participant.Clear();
        _attempt.reset();
        if (Creature* baine = me->GetMap()->GetCreature(_baine))
            baine->DespawnOrUnsummon();
        _baine.Clear();
        _ambushers.DespawnAll();
    }

    WarDanceStep _step = WarDanceStep::Ready;
    uint32 _timer = 0;
    ObjectGuid _participant;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _baine;
    SummonList _ambushers;
};
}

void AddSC_mulgore()
{
    new npc_skorn_whitecloud();
    RegisterCreatureAI(npc_kyle_frenzied);
    RegisterSpellScript(spell_kyle_lunch);
    RegisterSpellScript(spell_mulgore_funeral_offering);
    RegisterCreatureAI(npc_mulgore_chief_hawkwind);
    RegisterCreatureAI(npc_mulgore_eagle_spirit);
    RegisterCreatureAI(npc_mulgore_captured_brave);
    RegisterGameObjectAI(go_mulgore_quilboar_cage);
    RegisterCreatureAI(npc_mulgore_orno_war_dance);
}
