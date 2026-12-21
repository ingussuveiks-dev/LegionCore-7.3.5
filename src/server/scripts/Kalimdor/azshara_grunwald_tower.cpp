#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "GossipDef.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
namespace GrunwaldTower
{
constexpr uint32 Quest = 14464, Head = 49540, Slinky = 36729, SlinkySpawn = 98011, Menu = 10846;
constexpr uint32 Captain = 36680, CaptainSpawn = 97991, Mariel = 36687, MarielSpawn = 97992;
constexpr uint32 PlayerCord = 36707, PlayerCordSpawn = 98010, SlinkyCord = 36738, SlinkyCordSpawn = 98012;
constexpr uint32 TightenPlayerCord = 69194, PlayerCordSpell = 69177, SlinkyCordSpell = 69249, BlackCord = 69186;
constexpr uint32 LaunchGrapple = 69250;
constexpr uint32 ArmExplosives = 69265, Explosives = 36758, Parachute = 36761, ReadyParachute = 69272;
constexpr uint32 DescentPoint = 14464, Lifetime = 420000;
constexpr int32 StepOntoRoof = 1;
constexpr uint32 ParachuteAura = 66131;
Position const Roof{2870.0f, -4028.0f, 179.861f, 0.0f};
Position const RoofEdge{2871.3f, -4032.0f, 179.861f, 5.55f};
Position const Ground{2900.95f, -4063.19f, 122.601f, 5.25344f};

struct Leg
{
    uint32 PlayerSeat;
    uint32 PlayerSpawn;
    uint32 SlinkySeat;
    uint32 SlinkySeatSpawn;
    uint32 ForceSpell;
    uint32 RideSpell;
};

constexpr std::array<Leg, 3> Legs{{
    {36716, 98008, 36753, 98007, 69224, 69213},
    {36718, 98005, 36754, 98004, 69225, 69214},
    {36720, 97998, 36755, 97999, 69226, 69215}
}};

Creature* Placed(WorldObject const& observer, uint32 entry, uint32 spawn)
{
    return observer.GetMapId() == 1 ? observer.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, spawn)) : nullptr;
}

bool OnRoof(Unit const& actor)
{
    return actor.GetMapId() == 1 && actor.GetExactDist2d(&Roof) < 12.0f &&
        std::abs(actor.GetPositionZ() - Roof.GetPositionZ()) < 2.5f;
}

bool HasAttempt(Player const& player)
{
    auto const status = player.GetQuestStatus(Quest);
    return player.GetMapId() == 1 && player.IsAlive() && !player.IsSpectator() &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

TempSummon* MakeActor(Player& player, uint32 entry, Position const& position, bool seat = false)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(64);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(), entry, 0,
        player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    player.BindQuestObject(Quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    if (seat)
        actor->SetDisableGravity(true);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto* result = actor.release();
    result->InitSummon();
    return result;
}

Player* Owner(Creature const& actor)
{
    auto const scope = actor.GetQuestObjectScope().lock();
    return scope ? ObjectAccessor::GetPlayer(actor, scope->Owner) : nullptr;
}

bool IsMovingRide(Unit const& ride, Player const& player)
{
    auto const scope = ride.GetQuestObjectScope().lock();
    return ride.GetMapId() == 1 && scope && scope->Owner == player.GetGUID() &&
        (ride.GetEntry() == Slinky || std::any_of(Legs.begin(), Legs.end(), [&](Leg const& leg) { return ride.GetEntry() == leg.PlayerSeat; }));
}

void RecoverCancelledRider(Creature const& ride, Unit* passenger, bool apply)
{
    auto* player = passenger ? passenger->ToPlayer() : nullptr;
    auto const* summon = ride.ToTempSummon();
    if (apply || !ride.IsQuestObjectExpired() || !player || !summon || summon->GetSummonerGUID() != player->GetGUID())
        return;
    auto const* map = ride.GetMap();
    player->AddDelayedEvent(1, [player, map]
    {
        if (player->IsAlive() && player->GetMap() == map && !player->GetVehicle() && !player->IsBeingTeleported())
        {
            player->NearTeleportTo(Ground);
            player->ResummonPetTemporaryUnSummonedIfAny();
        }
    });
}

struct npc_azshara_grunwald_rappel_seat : ScriptedAI
{
    explicit npc_azshara_grunwald_rappel_seat(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        RecoverCancelledRider(*me, passenger, apply);
    }

    void DoAction(int32 action) override
    {
        if (action == StepOntoRoof)
            _exitAtRoof = true;
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (_exitAtRoof)
            position.Relocate(me->GetEntry() == Legs.back().PlayerSeat ? Roof : RoofEdge);
    }

private:
    bool _exitAtRoof = false;
};

struct npc_azshara_grunwald_slinky : ScriptedAI
{
    explicit npc_azshara_grunwald_slinky(Creature* creature) : ScriptedAI(creature), _sceneSummons(creature) { }

    static npc_azshara_grunwald_slinky* FindScene(Player& player)
    {
        for (auto const& guid : *player.GetSummonList(Slinky))
            if (auto* creature = ObjectAccessor::GetCreature(player, guid); creature && !creature->IsDespawn() &&
                !creature->IsQuestObjectExpired() && Owner(*creature) == &player)
                return dynamic_cast<npc_azshara_grunwald_slinky*>(creature->AI());
        return nullptr;
    }

    void OnStartQuest(Player* player, ::Quest const* quest) override
    {
        if (quest->GetQuestId() != Quest || me->GetDBTableGUIDLow() != SlinkySpawn || !HasAttempt(*player))
            return;
        auto const attempt = player->GetQuestCancellationReceipt(Quest);
        auto const giver = me->GetGUID();
        player->AddDelayedEvent(5000, [player, attempt, giver]
        {
            if (!attempt || attempt->load() || !HasAttempt(*player) || player->GetQuestCancellationReceipt(Quest) != attempt)
                return;
            if (auto* source = ObjectAccessor::GetCreature(*player, giver))
                if (auto* ai = dynamic_cast<npc_azshara_grunwald_slinky*>(source->AI()))
                    ai->Start(*player);
        });
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& shown = player->PlayerTalkClass->GetGossipMenu();
        if (menu == Menu && !option && shown.GetMenuId() == Menu && shown.GetItem(option) && Start(*player))
            player->PlayerTalkClass->SendCloseGossip();
    }

    bool Start(Player& player)
    {
        if (Placed(player, Slinky, SlinkySpawn) != me || !HasAttempt(player) || player.IsBeingTeleported() ||
            player.GetVehicle() || player.isInCombat() || player.GetTransport() || FindScene(player) ||
            !player.InSamePhase(me) || !player.IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(me))
            return false;
        auto* actor = MakeActor(player, Slinky, me->GetPosition());
        auto* scene = actor ? dynamic_cast<npc_azshara_grunwald_slinky*>(actor->AI()) : nullptr;
        if (!scene)
        {
            if (actor)
                actor->DespawnOrUnsummon();
            return false;
        }
        scene->Say(0, player);
        scene->_stage = Stage::Preparing;
        scene->_timer = 1400;
        return true;
    }

    void JustSummoned(Creature* actor) override { _sceneSummons.Summon(actor); }
    void SummonedCreatureDespawn(Creature* actor) override { _sceneSummons.Despawn(actor); }

    Creature* SeatFor(Unit const& rider, uint32 spell) const
    {
        if (_stage != Stage::Climbing || Legs[_leg].RideSpell != spell)
            return nullptr;
        auto* seat = me->GetMap()->GetCreature(&rider == me ? _slinkySeat : _playerSeat);
        if (!seat || seat->IsQuestObjectExpired() || seat->GetQuestObjectScope().lock() != me->GetQuestObjectScope().lock() ||
            !seat->GetVehicleKit() || !seat->GetVehicleKit()->HasEmptySeat(0))
            return nullptr;
        return seat;
    }

    Creature* CordFor(Unit const& caster, uint32 spell) const
    {
        if (_stage != Stage::Grapple || spell != (&caster == me ? SlinkyCordSpell : PlayerCordSpell))
            return nullptr;
        return me->GetMap()->GetCreature(&caster == me ? _slinkyCord : _playerCord);
    }

    Creature* GrappleTarget() const
    {
        return _stage == Stage::Grapple ? me->GetMap()->GetCreature(_playerSeat) : nullptr;
    }

    void GrappleHit(Player& player, Creature const* target)
    {
        if (target && target == GrappleTarget() && Owner(*me) == &player && HasAttempt(player))
            BoardRopes(player);
    }

    bool BoardParachute(Player& player, Creature const& parachute)
    {
        if (_stage != Stage::Parachute || Owner(*me) != &player || !HasAttempt(player) || !OnRoof(player) ||
            player.GetVehicle() || player.isInCombat() || !player.GetItemCount(Head) ||
            _parachute != parachute.GetGUID() || !me->GetVehicleKit() || me->GetVehicleKit()->GetPassenger(0) != &parachute ||
            !player.IsWithinDistInMap(&parachute, 5.0f) || !player.IsWithinLOSInMap(&parachute) || !FindLandingHeight())
            return false;
        _stage = Stage::Boarding;
        _timer = 4500;
        player.EnterVehicle(me, 1, true);
        return true;
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        RecoverCancelledRider(*me, passenger, apply);
        if (!apply || seat != 1 || _stage != Stage::Boarding || passenger != Owner(*me))
            return;
        std::array<G3D::Vector3, 5> const points{{
            {RoofEdge.GetPositionX(), RoofEdge.GetPositionY(), RoofEdge.GetPositionZ()},
            {2877.8f, -4038.0f, 182.3f}, {2888.6f, -4047.9f, 156.5f},
            {2898.1f, -4061.6f, 133.0f}, {Ground.GetPositionX(), Ground.GetPositionY(), _ground}
        }};
        Movement::PointsArray path(points.begin(), points.end());
        Movement::MoveSplineInit init(*me);
        init.MovebyPath(path);
        init.SetSmooth();
        init.SetFly();
        init.SetVelocity(11.0f);
        _stage = Stage::Descending;
        _timer = 18000;
        me->GetMotionMaster()->LaunchMoveSpline(std::move(init), DescentPoint);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != EFFECT_MOTION_TYPE || point != DescentPoint || _stage != Stage::Descending ||
            me->GetExactDist2d(&Ground) > 2.5f || std::abs(me->GetPositionZ() - _ground) > 2.5f)
            return;
        auto* owner = Owner(*me);
        if (!owner || owner->GetVehicleBase() != me || !HasAttempt(*owner))
            return;
        _stage = Stage::Landed;
        _timer = 3500;
        Position const landing{Ground.GetPositionX(), Ground.GetPositionY(), _ground, Ground.GetOrientation()};
        owner->ExitVehicle(&landing);
        Explode(*owner);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Idle)
            return;
        auto* player = Owner(*me);
        if (!player || !HasAttempt(*player) || me->IsQuestObjectExpired() || !player->InSamePhase(me) || !player->IsWithinDistInMap(me, 125.0f))
        {
            Finish(player);
            return;
        }
        bool const elapsed = _timer <= diff;
        _timer = elapsed ? 0 : _timer - diff;
        switch (_stage)
        {
            case Stage::Preparing:
                if (elapsed)
                {
                    if (player->GetVehicle() || player->isInCombat() || player->GetTransport() || !player->IsWithinDistInMap(me, 10.0f))
                        Finish(player);
                    else
                    {
                        if (!player->GetTemporaryUnsummonedPetNumber())
                        {
                            player->UnsummonPetTemporaryIfAny();
                            _temporaryPet = player->GetTemporaryUnsummonedPetNumber();
                        }
                        BeginLeg(*player);
                    }
                }
                break;
            case Stage::Grapple:
                if (elapsed)
                    Finish(player);
                break;
            case Stage::Climbing:
                if (elapsed && _dwell)
                {
                    if (++_leg < Legs.size())
                        BeginLeg(*player);
                    else
                        ReachRoof(*player);
                }
                else if (IsSeated(*player, _playerSeat) && IsSeated(*me, _slinkySeat))
                {
                    if (!_dwell)
                    {
                        _dwell = true;
                        _timer = _leg ? 1900 : 4400;
                    }
                }
                else if (elapsed || _dwell)
                    Finish(player);
                break;
            case Stage::SteppingOntoRoof:
                if (!player->IsSplineEnabled() && !me->IsSplineEnabled() && OnRoof(*player) && OnRoof(*me))
                    FinishAscent(*player);
                else if (elapsed)
                    Finish(player);
                break;
            case Stage::Fight:
                if (elapsed || !OnRoof(*player))
                    Finish(player);
                else if (ReadyToArm(*player))
                {
                    Say(1, *player);
                    me->CastSpell(me, ArmExplosives, true);
                    if (!_sceneSummons.GetCreature(Explosives))
                    {
                        TC_LOG_WARN("scripts.ai", "Lightning Strike Assassination: Slinky could not place the tower explosives");
                        Finish(player);
                        return;
                    }
                    _stage = Stage::Arming;
                    _timer = 3100;
                }
                break;
            case Stage::Arming:
                if (elapsed)
                    PrepareParachute(*player);
                break;
            case Stage::Parachute:
                if (elapsed || !OnRoof(*player))
                    Finish(player);
                break;
            case Stage::Boarding:
                if (elapsed)
                {
                    _stage = Stage::Parachute;
                    _timer = 90000;
                }
                break;
            case Stage::Descending:
                if (elapsed || player->GetVehicleBase() != me)
                    Finish(player);
                break;
            case Stage::Landed:
                if (elapsed)
                    Finish(player);
                break;
            case Stage::Idle: break;
        }
    }

    void RecoverOnRoof(Player& player)
    {
        _stage = Stage::Fight;
        _timer = 110000;
        if (ReadyToArm(player))
            UpdateAI(0);
    }

private:
    enum class Stage { Idle, Preparing, Grapple, Climbing, SteppingOntoRoof, Fight, Arming, Parachute, Boarding, Descending, Landed };

    void Say(uint8 group, Player const& player)
    {
        sCreatureTextMgr->SendChat(me, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    static bool IsSeated(Unit const& rider, ObjectGuid const& seat)
    {
        auto const* base = rider.GetVehicleBase();
        return base && base->GetGUID() == seat && base->GetVehicleKit()->GetPassenger(0) == &rider;
    }

    TempSummon* MakeAnchor(Player& player, uint32 entry, uint32 spawn)
    {
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        if (!data || data->id != entry || data->mapid != 1)
            return nullptr;
        auto* seat = MakeActor(player, entry, {data->posX, data->posY, data->posZ, data->orientation}, true);
        if (seat)
            _sceneSummons.Summon(seat);
        return seat;
    }

    void BeginLeg(Player& player)
    {
        auto const& leg = Legs[_leg];
        auto* playerSeat = MakeAnchor(player, leg.PlayerSeat, leg.PlayerSpawn);
        auto* slinkySeat = MakeAnchor(player, leg.SlinkySeat, leg.SlinkySeatSpawn);
        if (!playerSeat || !slinkySeat || !playerSeat->IsVehicle() || !slinkySeat->IsVehicle())
        {
            TC_LOG_WARN("scripts.ai", "Lightning Strike Assassination: could not publish the rappel seats for leg %u", uint32(_leg + 1));
            Finish(&player);
            return;
        }
        _playerSeat = playerSeat->GetGUID();
        _slinkySeat = slinkySeat->GetGUID();
        if (!_leg)
        {
            auto* playerCord = MakeAnchor(player, PlayerCord, PlayerCordSpawn);
            auto* slinkyCord = MakeAnchor(player, SlinkyCord, SlinkyCordSpawn);
            if (!playerCord || !slinkyCord)
            {
                Finish(&player);
                return;
            }
            _playerCord = playerCord->GetGUID();
            _slinkyCord = slinkyCord->GetGUID();
            _stage = Stage::Grapple;
            _timer = 3000;
            me->CastSpell(&player, TightenPlayerCord, true);
            me->CastSpell(slinkyCord, SlinkyCordSpell, true);
            me->CastSpell(&player, LaunchGrapple, true);
            return;
        }
        BoardRopes(player);
    }

    void BoardRopes(Player& player)
    {
        auto const& leg = Legs[_leg];
        _stage = Stage::Climbing;
        _dwell = false;
        _timer = 7500;
        me->CastSpell(&player, leg.ForceSpell, true);
        me->CastSpell(me, leg.RideSpell, true);
    }

    void ReachRoof(Player& player)
    {
        if (!IsSeated(player, _playerSeat) || !IsSeated(*me, _slinkySeat))
        {
            Finish(&player);
            return;
        }
        _stage = Stage::SteppingOntoRoof;
        _timer = 4500;
        player.GetVehicleCreatureBase()->AI()->DoAction(StepOntoRoof);
        me->GetVehicleCreatureBase()->AI()->DoAction(StepOntoRoof);
        player.ExitVehicle();
        me->ExitVehicle();
    }

    void FinishAscent(Player& player)
    {
        _stage = Stage::Fight;
        _timer = 240000;
        RestorePet(player);
        for (auto const& leg : Legs)
        {
            _sceneSummons.DespawnEntry(leg.PlayerSeat);
            _sceneSummons.DespawnEntry(leg.SlinkySeat);
        }
        _sceneSummons.DespawnEntry(PlayerCord);
        _sceneSummons.DespawnEntry(SlinkyCord);
    }

    bool ReadyToArm(Player const& player) const
    {
        if (player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Head))
            return true;
        auto const* captain = Placed(*me, Captain, CaptainSpawn);
        auto const* mariel = Placed(*me, Mariel, MarielSpawn);
        return captain && mariel && !captain->IsAlive() && !mariel->IsAlive();
    }

    void PrepareParachute(Player& player)
    {
        if (!OnRoof(player))
        {
            Finish(&player);
            return;
        }
        if (!_parachute)
        {
            auto* parachute = MakeActor(player, Parachute, me->GetPosition(), true);
            if (!parachute)
            {
                Finish(&player);
                return;
            }
            _sceneSummons.Summon(parachute);
            _parachute = parachute->GetGUID();
            parachute->EnterVehicle(me, 0, true);
            _timer = 250;
            return;
        }
        auto* parachute = me->GetMap()->GetCreature(_parachute);
        if (!parachute || !IsSeated(*parachute, me->GetGUID()))
        {
            TC_LOG_WARN("scripts.ai", "Lightning Strike Assassination: Slinky's parachute did not join seat 0");
            Finish(&player);
            return;
        }
        me->CastSpell(me, ReadyParachute, true);
        Say(2, player);
        Say(3, player);
        parachute->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        _stage = Stage::Parachute;
        _timer = 110000;
    }

    bool FindLandingHeight()
    {
        _ground = me->GetMap()->GetHeight(Ground.GetPositionX(), Ground.GetPositionY(), Ground.GetPositionZ() + 2.0f);
        return std::abs(_ground - Ground.GetPositionZ()) < 2.0f;
    }

    void RestorePet(Player& player)
    {
        if (_temporaryPet && player.GetTemporaryUnsummonedPetNumber() == _temporaryPet)
            player.ResummonPetTemporaryUnSummonedIfAny();
        _temporaryPet = 0;
    }

    void Explode(Player& player)
    {
        constexpr std::array<std::pair<uint32, uint32>, 4> effects{{{97996, 69118}, {97997, 69122}, {98001, 69119}, {98003, 69120}}};
        for (auto const& [spawn, spell] : effects)
            if (auto const* anchor = Placed(*me, 36654, spawn))
                if (auto* visual = MakeActor(player, 36654, anchor->GetPosition()))
                {
                    _sceneSummons.Summon(visual);
                    visual->CastSpell(visual, spell, true);
                }
    }

    void Finish(Player* player)
    {
        _stage = Stage::Idle;
        if (player)
        {
            if (auto* ride = player->GetVehicleBase(); ride && IsMovingRide(*ride, *player))
            {
                player->ExitVehicle(&Ground);
                player->CastSpell(player, ParachuteAura, true);
                player->NearTeleportTo(Ground.GetPositionX(), Ground.GetPositionY(), Ground.GetPositionZ(), Ground.GetOrientation());
            }
            RestorePet(*player);
        }
        _sceneSummons.DespawnAll();
        me->DespawnOrUnsummon();
    }

    SummonList _sceneSummons;
    ObjectGuid _playerSeat, _slinkySeat, _playerCord, _slinkyCord, _parachute;
    Stage _stage = Stage::Idle;
    size_t _leg = 0;
    uint32 _timer = 0;
    uint32 _temporaryPet = 0;
    float _ground = 0.0f;
    bool _dwell = false;
};

class spell_azshara_grunwald_rappel : public SpellScript
{
    PrepareSpellScript(spell_azshara_grunwald_rappel);

    void SelectSeat(WorldObject*& target)
    {
        target = nullptr;
        Unit* caster = GetCaster();
        if (auto* player = caster->ToPlayer())
        {
            if (auto* scene = npc_azshara_grunwald_slinky::FindScene(*player))
                target = scene->SeatFor(*caster, GetSpellInfo()->Id);
        }
        else if (auto* creature = caster->ToCreature(); creature && creature->GetEntry() == Slinky && !creature->IsQuestObjectExpired())
            if (auto* scene = dynamic_cast<npc_azshara_grunwald_slinky*>(creature->AI()))
                target = scene->SeatFor(*caster, GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_azshara_grunwald_rappel::SelectSeat, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_azshara_grunwald_cord : public SpellScript
{
    PrepareSpellScript(spell_azshara_grunwald_cord);

    Creature* Cord()
    {
        Unit* caster = GetCaster();
        if (auto* player = caster->ToPlayer())
        {
            if (auto* scene = npc_azshara_grunwald_slinky::FindScene(*player))
                return scene->CordFor(*caster, GetSpellInfo()->Id);
        }
        else if (auto* creature = caster->ToCreature(); creature && creature->GetEntry() == Slinky && !creature->IsQuestObjectExpired())
            if (auto* scene = dynamic_cast<npc_azshara_grunwald_slinky*>(creature->AI()))
                return scene->CordFor(*caster, GetSpellInfo()->Id);
        return nullptr;
    }

    void SelectCord(WorldObject*& target) { target = Cord(); }

    void DrawCord(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (auto* cord = Cord())
            GetCaster()->CastSpell(cord, BlackCord, true);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_azshara_grunwald_cord::SelectCord, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_grunwald_cord::DrawCord, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_azshara_grunwald_grapple : public SpellScript
{
    PrepareSpellScript(spell_azshara_grunwald_grapple);

    void SelectSeat(WorldObject*& target)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* scene = player ? npc_azshara_grunwald_slinky::FindScene(*player) : nullptr;
        target = scene ? scene->GrappleTarget() : nullptr;
    }

    void Launch(SpellEffIndex)
    {
        if (auto* player = GetCaster()->ToPlayer())
            if (auto* scene = npc_azshara_grunwald_slinky::FindScene(*player))
                scene->GrappleHit(*player, GetHitCreature());
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_azshara_grunwald_grapple::SelectSeat, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_azshara_grunwald_grapple::Launch, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_azshara_grunwald_parachute : ScriptedAI
{
    explicit npc_azshara_grunwald_parachute(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        if (player && Owner(*me) == player)
            if (auto* scene = npc_azshara_grunwald_slinky::FindScene(*player))
                scene->BoardParachute(*player, *me);
    }
};

class player_azshara_grunwald_tower : public PlayerScript
{
public:
    player_azshara_grunwald_tower() : PlayerScript("player_azshara_grunwald_tower") { }

    void OnLogin(Player* player) override
    {
        if (HasAttempt(*player) && OnRoof(*player) && !npc_azshara_grunwald_slinky::FindScene(*player))
            if (auto* actor = MakeActor(*player, Slinky, RoofEdge))
                if (auto* scene = dynamic_cast<npc_azshara_grunwald_slinky*>(actor->AI()))
                    scene->RecoverOnRoof(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* ride = player->GetVehicleBase(); ride && IsMovingRide(*ride, *player))
        {
            player->ExitVehicle(&Ground);
            player->StopMoving();
            player->UpdatePosition(Ground, true);
        }
    }
};
}
}

void AddSC_azshara_grunwald_tower()
{
    using namespace GrunwaldTower;
    RegisterCreatureAI(npc_azshara_grunwald_slinky);
    RegisterCreatureAI(npc_azshara_grunwald_rappel_seat);
    RegisterCreatureAI(npc_azshara_grunwald_parachute);
    RegisterSpellScript(spell_azshara_grunwald_rappel);
    RegisterSpellScript(spell_azshara_grunwald_cord);
    RegisterSpellScript(spell_azshara_grunwald_grapple);
    new player_azshara_grunwald_tower();
}
