#include "Creature.h"
#include "FollowingTheYoungHome.h"
#include "Item.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
using namespace FollowingTheYoungHome;

constexpr uint32 CaveMarker = 14620955;
constexpr uint32 HatchlingVisual = 89033;
Position const Mouth{-5099.36f,-5369.66f,44.7642f};

class spell_obsidian_mothers_flame : public SpellScript
{
    PrepareSpellScript(spell_obsidian_mothers_flame);

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        if (!Active(player) || !item || item->GetEntry() != FlameItem || item->GetOwnerGUID() != player->GetGUID())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto const* nearbyWhelps = player->GetSummonList(Whelp);
        for (auto const& guid : *nearbyWhelps)
            if (auto* hatchling = ObjectAccessor::GetCreature(*player, guid); hatchling && !hatchling->IsDespawn() &&
                !hatchling->IsQuestObjectExpired() && hatchling->HasQuestObjectScope() &&
                hatchling->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonWhelp)
                return SPELL_FAILED_NOT_READY;

        std::list<GameObject*> eggs;
        for (uint32 entry : {206846u,206847u,206848u})
            player->GetGameObjectListWithEntryInGrid(eggs, entry, FlameRange);
        return std::any_of(eggs.begin(), eggs.end(), [player](GameObject const* egg) { return CanOpen(player, egg); })
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void RememberAttempt()
    {
        if (auto* player = GetCaster()->ToPlayer())
            _attempt = player->GetQuestCancellationReceipt(QuestId);
    }

    void SelectEggs(std::list<WorldObject*>& targets)
    {
        auto* player = GetCaster()->ToPlayer();
        targets.remove_if([player](WorldObject const* target) { return !CanOpen(player, target->ToGameObject()); });
        targets.sort([player](WorldObject const* left, WorldObject const* right) { return player->GetExactDist(left) < player->GetExactDist(right); });
        if (targets.size() > WhelpsPerAttempt)
            targets.resize(WhelpsPerAttempt);
    }

    void Hatch(SpellEffIndex effect)
    {
        auto* player = GetCaster()->ToPlayer();
        if (!CanOpen(player, GetHitGObj()) || !_attempt || _attempt->load(std::memory_order_acquire) ||
            player->GetQuestCancellationReceipt(QuestId) != _attempt)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_obsidian_mothers_flame::CheckCast);
        BeforeCast += SpellCastFn(spell_obsidian_mothers_flame::RememberAttempt);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_obsidian_mothers_flame::SelectEggs, EFFECT_0, TARGET_GAMEOBJECT_SRC_AREA);
        OnEffectHitTarget += SpellEffectFn(spell_obsidian_mothers_flame::Hatch, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

struct npc_obsidian_quest_whelp : ScriptedAI
{
    explicit npc_obsidian_quest_whelp(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        auto* egg = me->GetMap()->GetGameObject(me->GetTargetGUID());
        if (!Active(player) || !IsEgg(egg) || !me->HasQuestObjectScope() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonWhelp)
            return;
        _owner = player->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->CastSpell(me, HatchlingVisual, true);
        if (!player->GetQuestObjectiveData(QuestId, Controller))
            if (auto* controller = me->FindNearestCreature(Controller, 18.0f))
                player->KilledMonsterCredit(Controller, controller->GetGUID());
        _delay = 1500;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_owner)
            return;
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!Active(player) || me->IsQuestObjectExpired() ||
            player->GetQuestObjectiveData(QuestId, Infiltration))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_delay && _delay <= diff)
        {
            _delay = 0;
            StartPath(*player);
        }
        else if (_delay)
            _delay -= diff;
        if (!_followingInside && me->movespline->Finalized() && me->GetExactDist(Mouth) < 3.0f &&
            player->GetAreaId() == Lair && me->IsWithinDistInMap(player, 25.0f) && me->IsWithinLOSInMap(player))
        {
            _followingInside = true;
            me->GetMotionMaster()->MoveFollow(player, 4.0f, float(PET_FOLLOW_ANGLE));
        }
    }

private:
    void StartPath(Player& player)
    {
        // Load the traversed forest tiles before asking the world navigation mesh for the approach.
        Position const start = me->GetPosition();
        float distance = start.GetExactDist2d(Mouth);
        for (float progress = 0.0f; progress < distance; progress += 40.0f)
        {
            float ratio = progress / distance;
            me->GetMap()->LoadGrid(start.GetPositionX() + ratio * (Mouth.GetPositionX() - start.GetPositionX()),
                start.GetPositionY() + ratio * (Mouth.GetPositionY() - start.GetPositionY()));
        }
        me->GetMap()->LoadGrid(Mouth.GetPositionX(), Mouth.GetPositionY());
        auto* map = me->GetMap();
        PathGenerator route(&player);
        auto validRoute = [&](Position const& from)
        {
            return route.CalculatePath(from, Mouth) && (route.GetPathType() & PATHFIND_NORMAL) &&
                !(route.GetPathType() & PATHFIND_NOT_USING_PATH);
        };

        Movement::PointsArray points;
        if (validRoute(start))
            points = route.GetPath();
        else
        {
            for (float radius : {4.0f, 9.0f, 16.0f})
            {
                for (uint8 sector = 0; sector < 8 && points.empty(); ++sector)
                {
                    float angle = sector * float(M_PI) / 4.0f;
                    float x = start.GetPositionX() + std::cos(angle) * radius;
                    float y = start.GetPositionY() + std::sin(angle) * radius;
                    float z = map->GetHeight(player.GetPhases(), x, y, start.GetPositionZ() + 6.0f, true, 12.0f);
                    if (z <= INVALID_HEIGHT || !map->isInLineOfSight(start.GetPositionX(), start.GetPositionY(),
                        start.GetPositionZ() + 1.0f, x, y, z + 1.0f, player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing))
                        continue;
                    if (validRoute({x,y,z}))
                    {
                        points = route.GetPath();
                        points.insert(points.begin(), G3D::Vector3(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ()));
                    }
                }
                if (!points.empty())
                    break;
            }
        }
        if (points.size() < 2)
            return;

        for (auto& point : points)
            point.z += 0.6f;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        Movement::MoveSplineInit move(*me);
        move.MovebyPath(points);
        move.SetFly();
        move.SetVelocity(7.5f);
        move.Launch();
    }

    ObjectGuid _owner;
    uint32 _delay = 0;
    bool _followingInside = false;
};

struct npc_obsidian_lair_infiltration : ScriptedAI
{
    explicit npc_obsidian_lair_infiltration(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        auto* player = unit->ToPlayer();
        if (me->GetDBTableGUIDLow() == CaveMarker && Active(player) && player->GetAreaId() == Lair &&
            player->GetQuestObjectiveData(QuestId, Controller) && !player->GetQuestObjectiveData(QuestId, Infiltration) &&
            player->IsWithinDistInMap(me, 18.0f) && player->IsWithinLOSInMap(me))
            player->KilledMonsterCredit(Infiltration, me->GetGUID());
    }
};
}

void AddSC_following_the_young_home()
{
    RegisterSpellScript(spell_obsidian_mothers_flame);
    RegisterCreatureAI(npc_obsidian_quest_whelp);
    RegisterCreatureAI(npc_obsidian_lair_infiltration);
}
