#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "VermillionBattle.h"
#include <array>

namespace
{
using namespace VermillionBattle;
constexpr uint32 FlightProperties = 161;
constexpr uint32 SceneProperties = 3054;
constexpr uint32 Fade = 94394;
constexpr uint32 ReturnSpell = 93065;
constexpr uint32 Lifetime = 900000;
constexpr uint32 SceneLength = 138000;
constexpr uint32 SceneTimeout = 150000;
constexpr int32 EndRide = 1;

Position const Trailhead{-2680.86f, -3189.35f, 179.377f, 4.47509f};
Position const SceneExit{-4146.0f, -3600.69f, 214.271f, 0.0f};

struct SceneActor
{
    uint32 Entry;
    uint32 Spell;
    Position Site;
};

// Positions retained by the Legion spell-target archive.
std::array<SceneActor, 6> const Scene{{
    {51148, 94263, {-3916.65f, -3472.15f, 658.524f}},
    {51038, 94295, {-3991.99f, -3456.56f, 553.859f}},
    {51159, 94327, {-4068.42f, -3490.26f, 326.638f}},
    {51171, 94344, {-4214.90f, -3388.50f, 230.545f}},
    {51173, 94350, {-4100.27f, -3463.10f, 272.017f}},
    {51172, 94351, {-4098.65f, -3462.19f, 272.710f}}
}};

struct SceneLine
{
    uint32 Time;
    std::size_t Speaker;
    uint32 Text;
    ChatMsg Type;
};

std::array<SceneLine, 8> const SceneLines{{
    {49000, 3, 49434, CHAT_MSG_MONSTER_SAY},
    {55000, 3, 49435, CHAT_MSG_MONSTER_SAY},
    {65000, 3, 49436, CHAT_MSG_MONSTER_EMOTE},
    {70000, 3, 49437, CHAT_MSG_MONSTER_SAY},
    {100000, 3, 49438, CHAT_MSG_MONSTER_SAY},
    {108000, 3, 49439, CHAT_MSG_MONSTER_SAY},
    {115000, 3, 49440, CHAT_MSG_MONSTER_SAY},
    {126000, 0, 49445, CHAT_MSG_MONSTER_YELL}
}};

TempSummon* PublishActor(Player& player, uint32 entry, uint32 spell, Position const& position, bool vehicle)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(vehicle ? FlightProperties : SceneProperties);
    if (!properties)
        return nullptr;
    auto* map = player.GetMap();
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
        entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()) ||
        (vehicle && (!actor->GetVehicleKit() || !actor->GetVehicleKit()->HasEmptySeat(0))))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get(), !vehicle);
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->SetReactState(REACT_PASSIVE);
    if (vehicle)
    {
        actor->setFaction(player.getFaction());
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
    }
    else
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
    actor->setActive(true);
    actor->InitStats(vehicle ? Lifetime : 180000);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

class spell_vermillion_vanguard_mount : public SpellScript
{
    PrepareSpellScript(spell_vermillion_vanguard_mount);

    SpellCastResult CheckMount()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetOriginalTarget();
        auto* drake = target ? target->ToCreature() : nullptr;
        if (!player || !HasActiveQuest(*player) || player->GetZoneId() != Zone || player->GetVehicle() || !drake ||
            drake->GetEntry() != BoardingDrake || !drake->IsAlive() || !drake->GetDBTableGUIDLow() ||
            drake->GetZoneId() != Zone || drake->GetAreaId() != 5699 || !drake->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
            !drake->IsWithinLOSInMap(player) || !player->InSamePhase(drake))
            return SPELL_FAILED_BAD_TARGETS;

        for (auto const& guid : *player->GetSummonList(Vanguard))
            if (auto* ride = ObjectAccessor::GetCreature(*player, guid); ride && !ride->IsDespawn() && !ride->IsQuestObjectExpired())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Launch(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckMount() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        if (auto* ride = PublishActor(*player, Vanguard, SummonVanguard, GetOriginalTarget()->GetPosition(), true))
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, ride, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vermillion_vanguard_mount::CheckMount);
        OnEffectHit += SpellEffectFn(spell_vermillion_vanguard_mount::Launch, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_vermillion_shadowdrake : ScriptedAI
{
    explicit npc_vermillion_shadowdrake(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (!IsBattleEnemy(me))
            return ScriptedAI::CanBeVisibleFor(seer);
        auto* unit = seer ? seer->ToUnit() : nullptr;
        auto* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && HasActiveQuest(*player) && RideOf(*player) && ScriptedAI::CanBeVisibleFor(seer);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!IsBattleEnemy(me))
            return;
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !HasActiveQuest(*player) || !RideOf(*player))
            damage = 0;
    }

    void Reset() override { _circling = false; }

    void UpdateAI(uint32) override
    {
        if (!_circling && IsBattleEnemy(me))
        {
            _circling = true;
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            auto const& home = me->GetHomePosition();
            me->GetMotionMaster()->MoveCirclePath(home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), 7.0f,
                me->GetDBTableGUIDLow() % 2 == 0, 8);
        }
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    bool _circling = false;
};

class spell_vermillion_finishing_strike : public SpellScript
{
    PrepareSpellScript(spell_vermillion_finishing_strike);

    SpellCastResult CheckStrike()
    {
        auto* caster = GetCaster();
        auto* player = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
        auto* target = GetExplTargetUnit();
        auto* drake = target ? target->ToCreature() : nullptr;
        if (caster->GetEntry() == Vanguard && (!player || !HasActiveQuest(*player) || RideOf(*player) != caster ||
            !IsBattleEnemy(drake) || !drake->HealthBelowPct(30)))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_vermillion_finishing_strike::CheckStrike); }
};

struct npc_vermillion_vanguard : ScriptedAI
{
    explicit npc_vermillion_vanguard(Creature* actor) : ScriptedAI(actor) { }

    void DoAction(int32 action) override
    {
        if (action == EndRide && !_finished)
            if (auto* player = Passenger())
                Finish(player, CanReturn(*player));
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_finished)
            return;
        auto* player = Passenger();
        if (diff >= _remaining)
        {
            Finish(player, player && CanReturn(*player));
            return;
        }
        _remaining -= diff;
        bool seated = player && RideOf(*player, false) == me;
        if (!_boarded && seated)
        {
            _boarded = true;
            player->UpdateVisibilityForPlayer();
        }
        if (!_boarded)
        {
            if (_remaining < Lifetime - 5000)
                Finish(nullptr, false);
            return;
        }
        if (!seated || (!HasActiveQuest(*player) && !CanReturn(*player)))
        {
            Finish(player, player && CanReturn(*player));
            return;
        }
        if (!_watching && CanReturn(*player))
        {
            if (!StartScene(*player))
                Finish(player, true);
            return;
        }
        if (_watching)
            UpdateScene(*player, diff);
    }

    void JustDied(Unit*) override
    {
        if (!_finished)
            Finish(Passenger(), false);
    }

private:
    Player* Passenger() const
    {
        auto* summon = me->ToTempSummon();
        return summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    static bool CanReturn(Player& player)
    {
        return player.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
            player.GetQuestObjectiveData(QuestId, Shadowdrake) == 8;
    }

    Creature* Actor(std::size_t index) const { return me->GetMap()->GetCreature(_actors[index]); }

    bool StartScene(Player& player)
    {
        for (std::size_t i = 0; i < Scene.size(); ++i)
        {
            SceneActor const& spec = Scene[i];
            me->GetMap()->LoadGrid(spec.Site.GetPositionX(), spec.Site.GetPositionY());
            auto* actor = PublishActor(player, spec.Entry, spec.Spell, spec.Site, false);
            if (!actor)
                return false;
            _actors[i] = actor->GetGUID();
        }
        auto* camera = Actor(1);
        auto* mirror = Actor(5);
        mirror->SetDisplayId(player.GetDisplayId());
        player.CastSpell(mirror, 94348, true);
        Actor(0)->SetDisableGravity(true);
        Actor(4)->SetDisableGravity(true);
        Actor(2)->CastSpell(Actor(2), 92178, true);
        Actor(3)->CastSpell(Actor(3), 92147, true);
        camera->SetDisableGravity(true);
        camera->SetOrientation(camera->GetAngle(Actor(0)));
        me->CombatStop(true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        player.CastSpell(&player, Fade, true);
        player.SetClientControl(me, false);
        if (player.GetViewpoint() == me)
            player.SetViewpoint(me, false);
        player.SetViewpoint(camera, true);
        player.SetSeer(camera);
        player.UpdateVisibilityForPlayer();
        _watching = true;
        return true;
    }

    void UpdateScene(Player& player, uint32 diff)
    {
        auto* camera = Actor(1);
        auto* calen = Actor(2);
        auto* alexstrasza = Actor(3);
        if (!camera || !calen || !alexstrasza || player.GetViewpoint() != camera)
        {
            Finish(&player, true);
            return;
        }
        _sceneElapsed += diff;
        if (_sceneElapsed >= SceneTimeout)
        {
            Finish(&player, true);
            return;
        }
        if (_sceneElapsed >= 6000 && !_cameraMoved)
        {
            _cameraMoved = true;
            Movement::PointsArray shot{{-3991.99f,-3456.56f,553.859f}, {-4007.10f,-3449.25f,527.509f},
                {-4040.0f,-3482.0f,414.0f}, {-4085.0f,-3483.0f,308.0f}, {-4114.0f,-3478.0f,282.0f}};
            Movement::MoveSplineInit movement(*camera);
            movement.MovebyPath(shot);
            movement.SetFacing(camera->GetAngle(calen));
            movement.SetVelocity(12.0f);
            movement.SetFly();
            movement.Launch();
        }
        while (_nextLine < SceneLines.size() && _sceneElapsed >= SceneLines[_nextLine].Time)
        {
            auto const& line = SceneLines[_nextLine++];
            if (auto* speaker = Actor(line.Speaker))
            {
                CreatureTextEntry message{};
                message.BroadcastTextID = line.Text;
                sCreatureTextMgr->SendText(speaker, &message, player.GetGUID(), line.Type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            }
        }
        if (_cameraMoved && camera->movespline->Finalized() && _sceneElapsed >= SceneLength)
            Finish(&player, true);
    }

    void Finish(Player* player, bool completed)
    {
        _finished = true;
        if (player)
        {
            if (auto* camera = Actor(1); camera && player->GetViewpoint() == camera)
            {
                player->SetViewpoint(camera, false);
                player->SetSeer(player);
            }
            Position const& destination = completed ? SceneExit : Trailhead;
            if (player->GetVehicleBase() == me)
                player->ExitVehicle(&destination);
            if (player->IsAlive() && player->GetMap() == me->GetMap() && !player->HasPendingTeleport())
            {
                if (!completed || player->CastSpell(player, ReturnSpell, true) != SPELL_CAST_OK || !player->HasPendingTeleport())
                    player->NearTeleportTo(destination);
                player->SetFallInformation(0, destination.GetPositionZ());
                player->SetClientControl(player, true);
                player->UpdateVisibilityForPlayer();
            }
        }
        for (auto const& guid : _actors)
            if (auto* actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<ObjectGuid, std::tuple_size<decltype(Scene)>::value> _actors{};
    uint32 _remaining = Lifetime;
    uint32 _sceneElapsed = 0;
    std::size_t _nextLine = 0;
    bool _watching = false;
    bool _cameraMoved = false;
    bool _boarded = false;
    bool _finished = false;
};

class vermillion_battle_player : public PlayerScript
{
public:
    vermillion_battle_player() : PlayerScript("vermillion_battle_player") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* ride = RideOf(*player, false))
            if (auto* driver = ride->GetDisabledAI() ? ride->GetDisabledAI() : ride->GetAI())
                driver->DoAction(EndRide);
    }

    void OnUpdate(Player* player, uint32) override
    {
        if (auto* ride = RideOf(*player, false); ride && ride->IsQuestObjectExpired())
            if (auto* driver = ride->GetDisabledAI() ? ride->GetDisabledAI() : ride->GetAI())
                driver->DoAction(EndRide);
    }
};
}

void AddSC_vermillion_battle()
{
    RegisterSpellScript(spell_vermillion_vanguard_mount);
    RegisterSpellScript(spell_vermillion_finishing_strike);
    RegisterCreatureAI(npc_vermillion_shadowdrake);
    RegisterCreatureAI(npc_vermillion_vanguard);
    new vermillion_battle_player();
}
