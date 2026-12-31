#include "Creature.h"
#include "GameObject.h"
#include "GameObjectModel.h"
#include "Item.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Transport.h"

namespace
{
constexpr uint32 AimingHigh = 28598, Fargo = 49020, Cannon = 207277, Skyshredder = 207227, LaunchCredit = 49180;
constexpr uint64 FargoSpawn = 153389, CannonSpawn = 540902, FocusSpawn = 540903;
constexpr uint32 Explosives = 64660, Plant = 91787, Focus = 207296, Charge = 49212, ChargeProperties = 2910;
constexpr uint32 LaunchStun = 91681, Blast = 91759, CosmeticBlast = 91795;
constexpr uint32 LaunchTime = 1800;
Position const Landing{-5.14235f, -5.11182f, -17.6076f, 4.71239f};

bool IsQuestActive(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.GetMapId() == 0 && player.GetTeam() == ALLIANCE && player.GetQuestStatus(AimingHigh) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(AimingHigh) < MAX_QUEST_LOG_SIZE;
}

Transport* GetSkyshredder(Player& player)
{
    auto* ship = player.GetMap()->GetMovingTransportByEntry(Skyshredder);
    return ship && ship->InSamePhase(&player) && ship->m_model ? ship : nullptr;
}

bool CanLaunch(Player& player)
{
    return IsQuestActive(player) && !player.HasPendingTeleport() && !player.GetTransport() && !player.GetVehicle() &&
        !player.IsFlying() && !player.isInFlight() && !player.isInCombat() && !player.HasAura(LaunchStun) &&
        !player.GetQuestObjectiveData(AimingHigh, LaunchCredit);
}

Position DeckPosition(Transport& ship)
{
    float x, y, z, orientation;
    Landing.GetPosition(x, y, z, orientation);
    ship.CalculatePassengerPosition(x, y, z, &orientation);
    return {x, y, z, orientation};
}

void ConfirmLaunch(Player& player, ObjectGuid shipGuid, uint8 remaining)
{
    if (!IsQuestActive(player) || !player.GetTransport() || player.GetTransport()->GetGUID() != shipGuid)
        return;
    if (!player.HasPendingTeleport())
    {
        Position const deck = DeckPosition(*player.GetTransport());
        if (player.GetExactDist(&deck) < 3.0f &&
            !player.GetQuestObjectiveData(AimingHigh, LaunchCredit))
        {
            player.RemoveAurasDueToSpell(LaunchStun, player.GetGUID());
            player.KilledMonsterCredit(LaunchCredit);
        }
        return;
    }
    if (remaining)
        player.AddQuestDelayedEvent(AimingHigh, 200, [&player, shipGuid, remaining] { ConfirmLaunch(player, shipGuid, remaining - 1); });
}

void FinishJump(Player& player, ObjectGuid shipGuid, Position destination, uint32 splineId, uint8 remaining)
{
    if (!IsQuestActive(player) || player.HasPendingTeleport() || player.GetVehicle() || player.GetTransport() ||
        player.movespline->GetId() != splineId)
        return;
    if (!player.movespline->Finalized())
    {
        if (remaining)
            player.AddQuestDelayedEvent(AimingHigh, 100, [&player, shipGuid, destination, splineId, remaining]
                { FinishJump(player, shipGuid, destination, splineId, remaining - 1); });
        return;
    }
    player.ClearUnitState(UNIT_STATE_LONG_JUMP);

    auto* ship = GetSkyshredder(player);
    if (!ship || ship->GetGUID() != shipGuid || player.GetExactDist(&destination) > 2.0f)
        return;

    Position pose = DeckPosition(*ship);
    if (player.GetExactDist(&pose) > 5.0f)
        return;
    float const floor = ship->m_model->getHeight(pose.GetPositionX(), pose.GetPositionY(), pose.GetPositionZ() + 1.0f, 3.0f, player.GetPhases(), true);
    if (!std::isfinite(floor) || std::abs(floor - pose.GetPositionZ()) > 1.0f)
        return;

    Position local = Landing;
    local.m_positionZ += floor - pose.GetPositionZ();
    pose.m_positionZ = floor;
    player.m_movementInfo.transport.Pos.Relocate(local);
    player.m_movementInfo.transport.MoveTime = ship->GetPathProgress();
    player.m_movementInfo.transport.VehicleSeatIndex = -1;
    ship->AddPassenger(&player);
    if (!player.TeleportTo(0, &pose, TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_UNSUMMON_PET | TELE_TO_SPELL))
    {
        ship->RemovePassenger(&player);
        return;
    }
    ConfirmLaunch(player, shipGuid, 30);
}

void WaitForCannon(Player& player, ObjectGuid origin, uint32 remaining)
{
    if (!IsQuestActive(player) || !remaining)
        return;
    auto* cannon = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Cannon, CannonSpawn));
    if (!cannon || !cannon->isSpawned())
        return;
    if (player.HasPendingTeleport() && origin == cannon->GetGUID())
    {
        player.AddQuestDelayedEvent(AimingHigh, 500, [&player, origin, remaining] { WaitForCannon(player, origin, remaining - 1); });
        return;
    }

    auto* actor = origin == cannon->GetGUID() ? static_cast<WorldObject*>(cannon) : player.GetMap()->GetCreature(origin);
    if (!CanLaunch(player) || !actor || !player.IsWithinDistInMap(actor, INTERACTION_DISTANCE) ||
        !player.IsWithinLOSInMap(actor))
        return;

    auto* ship = GetSkyshredder(player);
    Position future;
    if (!ship || !ship->GetPositionAtPathTime(ship->GetPathProgress() + LaunchTime, future) ||
        cannon->GetExactDist2d(&future) > 105.0f)
    {
        player.AddQuestDelayedEvent(AimingHigh, 500, [&player, origin, remaining] { WaitForCannon(player, origin, remaining - 1); });
        return;
    }

    if (actor != cannon)
    {
        Position const originPosition = cannon->GetPosition();
        if (player.TeleportTo(0, &originPosition, TELE_TO_NOT_UNSUMMON_PET | TELE_TO_SPELL))
            player.AddQuestDelayedEvent(AimingHigh, 500, [&player, guid = cannon->GetGUID(), remaining]
                { WaitForCannon(player, guid, remaining - 1); });
        return;
    }

    float x, y, z, orientation;
    Landing.GetPosition(x, y, z, orientation);
    TransportBase::CalculatePassengerPosition(x, y, z, &orientation, future.GetPositionX(), future.GetPositionY(),
        future.GetPositionZ(), future.GetOrientation());
    Position const destination{x, y, z, orientation};
    float const angle = player.GetAngle(&destination);
    if (!player.AddAura(LaunchStun, &player))
        return;
    cannon->SendCustomAnim(0);
    player.GetMotionMaster()->MoveJump({x, y, z, angle}, player.GetExactDist(&destination) / (LaunchTime / 1000.0f), 18.0f);
    player.AddQuestDelayedEvent(AimingHigh, LaunchTime, [&player, guid = ship->GetGUID(), destination, spline = player.movespline->GetId()]
        { FinishJump(player, guid, destination, spline, 15); });
}

class npc_aiming_high_fargo : public CreatureScript
{
public:
    npc_aiming_high_fargo() : CreatureScript("npc_aiming_high_fargo") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == AimingHigh && creature->GetEntry() == Fargo && creature->GetDBTableGUIDLow() == FargoSpawn)
            WaitForCannon(*player, creature->GetGUID(), 240);
        return false;
    }
};

class go_aiming_high_cannon : public GameObjectScript
{
public:
    go_aiming_high_cannon() : GameObjectScript("go_aiming_high_cannon") { }

    bool OnGossipHello(Player* player, GameObject* cannon) override
    {
        if (cannon->GetDBTableGUIDLow() != CannonSpawn || !CanLaunch(*player))
            return false;
        WaitForCannon(*player, cannon->GetGUID(), 240);
        return true;
    }
};

GameObject* FindChargeFocus(Player& player)
{
    auto* ship = player.GetTransport();
    if (!IsQuestActive(player) || player.HasPendingTeleport() || player.GetVehicle() ||
        player.GetQuestObjectiveData(AimingHigh, LaunchCredit) != 1 || !ship || ship->GetEntry() != Skyshredder)
        return nullptr;

    for (auto* object : ship->_staticPassengers)
        if (auto* focus = object->ToGameObject(); focus && focus->GetEntry() == Focus && focus->GetDBTableGUIDLow() == FocusSpawn &&
            focus->IsInWorld() && focus->isSpawned() && focus->GetTransport() == ship &&
            focus->GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS && focus->GetGOInfo()->spellFocus.spellFocusType == 1705 &&
            focus->IsWithinDistInMap(&player, float(focus->GetGOInfo()->spellFocus.radius)) &&
            player.IsWithinLOSInMap(focus))
            return focus;
    return nullptr;
}

void Detonate(TempSummon& bomb)
{
    auto* unit = bomb.GetSummoner();
    auto* owner = unit ? unit->ToPlayer() : nullptr;
    if (owner && IsQuestActive(*owner) && owner->GetZoneId() == 4922 && !bomb.IsQuestObjectExpired() &&
        bomb.GetTransport() && bomb.GetTransport()->GetEntry() == Skyshredder &&
        owner->GetQuestObjectiveData(AimingHigh, LaunchCredit) == 1 && !owner->GetQuestObjectiveData(AimingHigh, Charge) &&
        bomb.CastSpell(&bomb, CosmeticBlast, true) == SPELL_CAST_OK)
    {
        if (owner->GetTransport() == bomb.GetTransport())
            bomb.CastSpell(owner, Blast, true);
        owner->KilledMonsterCredit(Charge);
    }
    bomb.DespawnOrUnsummon();
}

class spell_aiming_high_charge : public SpellScript
{
    PrepareSpellScript(spell_aiming_high_charge);

    bool Validate(SpellInfo const* info) override
    {
        auto const* effect = info->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_SUMMON && effect->MiscValue == Charge &&
            effect->MiscValueB == ChargeProperties && info->GetDuration() > 0 &&
            sSummonPropertiesStore.LookupEntry(ChargeProperties);
    }

    SpellCastResult CheckPlant()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        if (!player || !item || item->GetEntry() != Explosives || item->GetOwnerGUID() != player->GetGUID() ||
            !FindChargeFocus(*player))
            return SPELL_FAILED_REQUIRES_SPELL_FOCUS;

        for (auto const& guid : *player->GetSummonList(Charge))
            if (auto* bomb = player->GetMap()->GetCreature(guid); bomb && !bomb->IsDespawn() && !bomb->IsQuestObjectExpired())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void PlaceCharge(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (CheckPlant() != SPELL_CAST_OK)
            return;

        auto* player = GetCaster()->ToPlayer();
        auto* focus = FindChargeFocus(*player);
        auto const* properties = sSummonPropertiesStore.LookupEntry(ChargeProperties);
        if (!focus || !properties)
            return;

        auto* ship = player->GetTransport();
        auto* map = player->GetMap();
        auto bomb = std::make_unique<TempSummon>(properties, player, false);
        if (!bomb->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), Charge, 0,
            player->GetTeam(), focus->GetPositionX(), focus->GetPositionY(), focus->GetPositionZ(), focus->GetOrientation()))
            return;

        bomb->SetHomePosition(focus->GetPosition());
        bomb->SetPhaseId(player->GetPhases(), false);
        bomb->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        player->BindQuestObject(AimingHigh, bomb.get());
        if (!bomb->HasQuestObjectScope())
            return;
        bomb->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, Plant);
        bomb->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        bomb->SetReactState(REACT_PASSIVE);
        bomb->setActive(true);
        uint32 const fuse = GetSpellInfo()->GetDuration();
        bomb->InitStats(fuse + 2000);
        bomb->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        bomb->SetTratsport(ship);
        if (!map->AddToMap(static_cast<Creature*>(bomb.get())))
        {
            ship->RemovePassenger(bomb.get());
            return;
        }

        auto* placed = bomb.release();
        placed->InitSummon();
        placed->AddDelayedEvent(fuse, [placed] { Detonate(*placed); });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_aiming_high_charge::CheckPlant);
        OnEffectHit += SpellEffectFn(spell_aiming_high_charge::PlaceCharge, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};
}

void AddSC_twilight_aiming_high()
{
    new npc_aiming_high_fargo();
    new go_aiming_high_cannon();
    RegisterSpellScript(spell_aiming_high_charge);
}
