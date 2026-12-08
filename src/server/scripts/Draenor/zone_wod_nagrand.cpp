#include "BrokenPrecipice.h"
#include "DynamicTree.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"

namespace
{
using namespace BrokenPrecipice;

constexpr uint32 GreblinLanding = 1;
Position const RescueLanding(3995.0f, 7060.0f, 66.686f, 0.421459f);

bool HasRescuedGreblin(Player const& player)
{
    return player.GetQuestRewardStatus(Rescue) || player.GetQuestObjectiveData(Rescue, HangingGreblin) > 0;
}

bool CanRescueGreblin(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetQuestStatus(Rescue) == QUEST_STATUS_INCOMPLETE &&
        !HasRescuedGreblin(player);
}

bool CanReachGlider(Player const& player, GameObject const& glider)
{
    if (!player.InSamePhase(&glider) || !glider.IsWithinDistInMap(&player, glider.GetInteractionDistance()))
        return false;

    // The debris itself covers the end of the interaction ray.
    DynamicTreeCallback collision;
    collision.filter = [&glider](GameObject const* obstacle) { return obstacle != &glider; };
    auto const contact = glider.GetHitSpherePointFor(player.GetPosition());
    return player.GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
        contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ() + 2.0f,
        player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &collision, &player);
}

struct npc_wod_greblin_actors : ScriptedAI
{
    explicit npc_wod_greblin_actors(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const hanging = me->GetEntry() == HangingGreblin && me->GetDBTableGUIDLow() == HangingSpawn;
        bool const rescued = me->GetEntry() == RescuedGreblin && me->GetDBTableGUIDLow() == RescuedSpawn;
        if (me->GetMapId() != MapId || (!hanging && !rescued))
            return true;

        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && HasRescuedGreblin(*player) == rescued;
    }
};

struct go_wod_greblin_glider : GameObjectAI
{
    explicit go_wod_greblin_glider(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (!IsRescueGlider(go->GetMapId(), go->GetEntry(), go->GetDBTableGUIDLow()))
            return false;

        if (!player || player->GetUnitBeingMoved() != player || !CanRescueGreblin(*player) || !go->isSpawned() ||
            !CanReachGlider(*player, *go))
            return true;

        for (ObjectGuid const& guid : *player->GetSummonList(FallingGreblin))
            if (Creature* actor = player->GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return true;

        Creature* greblin = go->FindNearestCreature(HangingGreblin, 8.0f);
        if (greblin && greblin->GetDBTableGUIDLow() == HangingSpawn && greblin->InSamePhase(player))
            greblin->CastSpell(player, ForceUnhook, true);

        return true;
    }
};

struct npc_wod_greblin_fall : ScriptedAI
{
    explicit npc_wod_greblin_fall(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !CanRescueGreblin(*player) || !me->HasQuestObjectScope() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Unhook)
            return;

        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        me->GetMotionMaster()->MoveJump(RescueLanding, 5.0f, 3.0f, GreblinLanding, true);
        // A delayed DespawnOrUnsummon marks the actor despawned immediately.
        me->AddDelayedEvent(8000, [actor = me] { actor->DespawnOrUnsummon(); });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != GreblinLanding || !me->HasQuestObjectScope() ||
            me->IsQuestObjectExpired() || me->GetExactDist(&RescueLanding) > 1.0f)
            return;

        auto* summon = me->ToTempSummon();
        Unit* summoner = summon ? summon->GetSummoner() : nullptr;
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        Creature* receiver = me->FindNearestCreature(RescuedGreblin, 3.0f);
        if (player && CanRescueGreblin(*player) && me->InSamePhase(player) &&
            me->IsWithinDistInMap(player, 20.0f) && receiver && receiver->GetDBTableGUIDLow() == RescuedSpawn)
        {
            player->KilledMonsterCredit(HangingGreblin);
            player->UpdateVisibilityForPlayer();
        }

        me->DespawnOrUnsummon();
    }
};
}

void AddSC_wod_nagrand()
{
    RegisterCreatureAI(npc_wod_greblin_actors);
    RegisterCreatureAI(npc_wod_greblin_fall);
    RegisterGameObjectAI(go_wod_greblin_glider);
}
