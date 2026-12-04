#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include <array>

namespace
{
constexpr uint32 Pandaria = 870, GambitQuest = 31959, Malik = 62774, Vizier = 66791, ReportCredit = 66776;
constexpr uint32 HeartOfFearMalik = 256958;
constexpr uint32 SceneLifetime = 110000;
Position const VizierEntrance(170.36f, 4043.1f, 255.91f, 4.9f);

bool NeedsGambit(Player& player, Creature const& source, float range)
{
    return player.IsAlive() && player.CanContact() && !player.HasPendingTeleport() && !player.IsSpectator() &&
        player.GetQuestStatus(GambitQuest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(GambitQuest, ReportCredit) &&
        player.InSamePhase(&source) && player.IsWithinDistInMap(&source, range);
}

TempSummon* MakeGambitActor(Player& player, uint32 entry, Position const& position)
{
    auto actor = std::make_unique<TempSummon>(nullptr, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(), entry, 0,
            player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(GambitQuest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    actor->InitStats(SceneLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto published = actor.release();
    published->InitSummon();
    return published;
}

bool StartMalikPath(Creature& actor, G3D::Vector3& destination)
{
    WPPath const* path = sSmartWaypointMgr->GetPath(Malik);
    if (!path || path->size() != 4)
        return false;

    Movement::PointsArray points;
    points.emplace_back(actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ());
    for (uint32 index = 1; index <= path->size(); ++index)
    {
        auto point = path->find(index);
        if (point == path->end() || !point->second)
            return false;
        points.emplace_back(point->second->x, point->second->y, point->second->z);
    }

    destination = points.back();
    Movement::MoveSplineInit movement(actor);
    movement.MovebyPath(points);
    movement.SetWalk(true);
    return movement.Launch() > 0;
}

struct GambitScene
{
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    ObjectGuid MalikGuid;
    ObjectGuid VizierGuid;
    G3D::Vector3 MalikDestination;
    uint32 Remaining = SceneLifetime;
    uint32 Delay = 0;
    uint8 Line = 0;
};

struct GambitLine
{
    uint32 Speaker;
    uint8 Group;
    uint32 Duration;
};

constexpr std::array<GambitLine, 8> Dialogue{{
    {Malik, 1, 7000}, {Vizier, 1, 7000},
    {Malik, 2, 7000}, {Vizier, 2, 7000},
    {Malik, 3, 7000}, {Vizier, 3, 7000},
    {Vizier, 4, 3500}, {Vizier, 5, 7000},
}};

struct npc_dread_wastes_gambit_guide : SmartAI
{
    explicit npc_dread_wastes_gambit_guide(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || menu != Malik || option != 0 || !NeedsGambit(*player, *me, INTERACTION_DISTANCE) ||
            !player->canSeeOrDetect(me) || !player->IsWithinLOSInMap(me) || _scenes.count(player->GetGUID()))
            return;

        auto receipt = player->GetQuestCancellationReceipt(GambitQuest);
        if (!receipt || receipt->load())
            return;

        TempSummon* malik = MakeGambitActor(*player, Malik, me->GetPosition());
        if (!malik)
            return;
        GambitScene scene;
        scene.Receipt = std::move(receipt);
        scene.MalikGuid = malik->GetGUID();
        if (!StartMalikPath(*malik, scene.MalikDestination))
        {
            malik->DespawnOrUnsummon();
            return;
        }
        TempSummon* vizier = MakeGambitActor(*player, Vizier, VizierEntrance);
        if (!vizier)
        {
            malik->DespawnOrUnsummon();
            return;
        }
        scene.VizierGuid = vizier->GetGUID();

        _scenes.emplace(player->GetGUID(), std::move(scene));
        me->AddToHideList(player->GetGUID());
        player->UpdateVisibilityOf(me);
        player->PlayerTalkClass->SendCloseGossip();
    }

    void UpdateLifecycle(uint32 diff) override
    {
        for (auto scene = _scenes.begin(); scene != _scenes.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, scene->first);
            if (player && Advance(*player, scene->second, diff))
            {
                ++scene;
                continue;
            }

            for (ObjectGuid guid : {scene->second.MalikGuid, scene->second.VizierGuid})
                if (Creature* actor = me->GetMap()->GetCreature(guid))
                    actor->DespawnOrUnsummon();
            me->RemoveFromHideList(scene->first);
            if (player)
                player->UpdateVisibilityOf(me);
            scene = _scenes.erase(scene);
        }
    }

private:
    bool Advance(Player& player, GambitScene& scene, uint32 diff) const
    {
        if (scene.Receipt->load() || !NeedsGambit(player, *me, 100.0f) || scene.Remaining <= diff)
            return false;
        scene.Remaining -= diff;

        Creature* malik = me->GetMap()->GetCreature(scene.MalikGuid);
        if (!malik || malik->IsDespawn() || malik->IsQuestObjectExpired() || (scene.Line < Dialogue.size() && !malik->IsAlive()))
            return false;

        Creature* vizier = me->GetMap()->GetCreature(scene.VizierGuid);
        if (!vizier || vizier->IsDespawn() || !vizier->IsAlive() || vizier->IsQuestObjectExpired())
            return false;

        if (scene.Delay > diff)
        {
            scene.Delay -= diff;
            return true;
        }

        if (scene.Line == Dialogue.size())
        {
            if (!malik->IsAlive() && player.IsWithinDistInMap(vizier, 85.0f))
                player.KilledMonsterCredit(ReportCredit);
            return false;
        }

        if (scene.Line == Dialogue.size() - 1)
        {
            if (!malik->movespline->Finalized())
                return true;
            auto const& end = scene.MalikDestination;
            if (malik->GetExactDist(end.x, end.y, end.z) > 2.0f)
                return false;
            vizier->SetFacingToObject(malik);
            vizier->Kill(malik, false);
            if (malik->IsAlive())
                return false;
        }

        GambitLine const& line = Dialogue[scene.Line++];
        Creature* speaker = line.Speaker == Malik ? malik : vizier;
        sCreatureTextMgr->SendChat(speaker, line.Group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        scene.Delay = line.Duration;
        return true;
    }

    std::unordered_map<ObjectGuid, GambitScene> _scenes;
};

class npc_dread_wastes_malik : public CreatureScript
{
public:
    npc_dread_wastes_malik() : CreatureScript("npc_dread_wastes_malik") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == Pandaria && creature->GetDBTableGUIDLow() == HeartOfFearMalik)
            return new npc_dread_wastes_gambit_guide(creature);
        if (creature->HasQuestObjectScope())
            return new ScriptedAI(creature);
        return new SmartAI(creature);
    }
};

class npc_dread_wastes_gambit_vizier : public CreatureScript
{
public:
    npc_dread_wastes_gambit_vizier() : CreatureScript("npc_dread_wastes_gambit_vizier") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->HasQuestObjectScope())
            return new ScriptedAI(creature);
        return new SmartAI(creature);
    }
};
}

void AddSC_zone_dread_wastes()
{
    new npc_dread_wastes_malik();
    new npc_dread_wastes_gambit_vizier();
}
