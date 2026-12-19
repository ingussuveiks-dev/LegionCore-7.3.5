#ifndef LEGIONCORE_VASHJIR_ICKTHYS_H
#define LEGIONCORE_VASHJIR_ICKTHYS_H

#include "GameObjectAI.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

namespace VashjirIckthys
{
constexpr uint32 MapId = 0;
constexpr uint32 Area = 5103;
constexpr uint32 Quest = 26111;
constexpr uint32 LuringTotem = 203456;
constexpr uint64 LuringTotemSpawn = 240194;
constexpr uint32 LuringEvent = 24996;
constexpr uint32 Boss = 41648;
constexpr uint32 VoidZone = 42145;
constexpr uint64 VoidZoneSpawn = 162840;
constexpr uint32 BeamActor = 42128;
constexpr uint32 BeamController = 78604;
constexpr uint32 RisePoint = 1;
constexpr uint32 RevealDelay = 12000;
constexpr uint32 EncounterLifetime = 300000;
Position const EncounterPosition{-5650.27f, 6312.47f, -1065.4f, 2.55124f};

struct npc_vashjir_ickthys : SmartAI
{
    explicit npc_vashjir_ickthys(Creature* creature) : SmartAI(creature) { }

    void Rise(ObjectGuid const& caller)
    {
        _caller = caller;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MovePoint(RisePoint, EncounterPosition, false, 3.5f);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        SmartAI::MovementInform(type, point);
        if (type != POINT_MOTION_TYPE || point != RisePoint || _caller.IsEmpty())
            return;
        Talk(0, _caller);
        _approach = 2500;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_approach && _approach <= diff)
        {
            _approach = 0;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_AGGRESSIVE);
            if (auto* player = ObjectAccessor::GetPlayer(*me, _caller);
                player && player->IsAlive() && player->InSamePhase(me) && me->IsWithinDistInMap(player, 65.f))
                AttackStart(player);
            _caller.Clear();
        }
        else if (_approach)
            _approach -= diff;
        SmartAI::UpdateAI(diff);
    }

private:
    ObjectGuid _caller;
    uint32 _approach = 0;
};

class go_vashjir_luring_totem : public GameObjectScript
{
public:
    go_vashjir_luring_totem() : GameObjectScript("go_vashjir_luring_totem") { }

    struct LuringAI : GameObjectAI
    {
        explicit LuringAI(GameObject* object) : GameObjectAI(object) { }

        bool Arm(Player& player)
        {
            if (!_caller.IsEmpty() || !_boss.IsEmpty() || go->getLootState() != GO_READY || !go->isSpawned() ||
                go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
                !player.IsAlive() || player.HasPendingTeleport() || player.GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
                !player.InSamePhase(go) || !go->IsWithinDistInMap(&player, go->GetInteractionDistance()) || !player.IsWithinLOSInMap(go))
                return false;
            auto* center = go->FindNearestCreature(VoidZone, 35.f);
            if (!center || center->GetDBTableGUIDLow() != VoidZoneSpawn)
                return false;
            _receipt = player.GetQuestCancellationReceipt(Quest);
            if (!_receipt)
                return false;
            _caller = player.GetGUID();
            _center = center->GetGUID();
            return true;
        }

        void EventInform(uint32 event) override
        {
            if (event != LuringEvent || _caller.IsEmpty() || _delay || !_boss.IsEmpty())
                return;
            _delay = RevealDelay;
            _beamsActive = true;
            ForEachBeamActor([](Creature& actor) { actor.CastSpell(&actor, BeamController, true); });
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_boss.IsEmpty())
            {
                if (auto* boss = go->GetMap()->GetCreature(_boss))
                {
                    if (boss->IsAlive() && (!CurrentCaller() || boss->GetDistance(go) > 85.f))
                    {
                        boss->DespawnOrUnsummon();
                        Finish();
                    }
                    else if (!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                        StopBeams();
                }
                else
                    Finish();
                return;
            }
            if (!_delay)
                return;
            auto* player = CurrentCaller();
            if (!player)
            {
                Finish();
                return;
            }
            if (_delay > diff)
            {
                _delay -= diff;
                return;
            }
            _delay = 0;
            auto* center = go->GetMap()->GetCreature(_center);
            if (center && center->IsAlive())
                if (auto* boss = go->GetMap()->SummonCreature(Boss, center->GetPosition(), nullptr, EncounterLifetime, player))
                {
                    boss->SetTempSummonType(TEMPSUMMON_TIMED_OR_DEAD_DESPAWN);
                    if (auto* encounter = dynamic_cast<npc_vashjir_ickthys*>(boss->AI()))
                    {
                        _boss = boss->GetGUID();
                        encounter->Rise(_caller);
                        return;
                    }
                    boss->DespawnOrUnsummon();
                }
            TC_LOG_ERROR("scripts", "Stonespeaker's Luring Totem %u could not publish Ick'thys for event %u", uint32(LuringTotemSpawn), LuringEvent);
            Finish();
        }

        ObjectGuid GetGUID(int32) override { return _boss; }

    private:
        Player* CurrentCaller() const
        {
            auto* player = ObjectAccessor::GetPlayer(*go, _caller);
            if (!player || !player->IsAlive() || !player->InSamePhase(go) || !go->IsWithinDistInMap(player, 90.f) ||
                player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || !_receipt || _receipt->load(std::memory_order_acquire) ||
                player->GetQuestCancellationReceipt(Quest) != _receipt)
                return nullptr;
            return player;
        }

        template<class Action>
        void ForEachBeamActor(Action action)
        {
            std::list<Creature*> actors;
            go->GetCreatureListWithEntryInGrid(actors, BeamActor, 45.f);
            for (auto* actor : actors)
                if (actor->GetDBTableGUIDLow() >= 162841 && actor->GetDBTableGUIDLow() <= 162853)
                    action(*actor);
        }

        void StopBeams()
        {
            if (_beamsActive)
            {
                ForEachBeamActor([](Creature& actor) { actor.RemoveAurasDueToSpell(BeamController); });
                _beamsActive = false;
            }
        }

        void Finish()
        {
            StopBeams();
            _caller.Clear();
            _center.Clear();
            _boss.Clear();
            _receipt.reset();
            _delay = 0;
            go->ResetDoorOrButton();
        }

        ObjectGuid _caller;
        ObjectGuid _center;
        ObjectGuid _boss;
        std::shared_ptr<QuestCancellationReceipt const> _receipt;
        uint32 _delay = 0;
        bool _beamsActive = false;
    };

    bool OnGossipHello(Player* player, GameObject* object) override
    {
        if (object->GetEntry() != LuringTotem || object->GetMapId() != MapId || object->GetAreaId() != Area ||
            object->GetDBTableGUIDLow() != LuringTotemSpawn || object->GetGoType() != GAMEOBJECT_TYPE_GOOBER ||
            object->GetGOInfo()->goober.eventID != LuringEvent)
            return true;
        auto* lure = dynamic_cast<LuringAI*>(object->AI());
        return !lure || !lure->Arm(*player);
    }

    GameObjectAI* GetAI(GameObject* go) const override { return new LuringAI(go); }
};
}

#endif
