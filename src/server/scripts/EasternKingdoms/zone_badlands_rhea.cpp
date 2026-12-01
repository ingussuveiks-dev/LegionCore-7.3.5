#include "BadlandsRhea.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include <memory>

namespace
{
using namespace BadlandsRhea;

constexpr uint32 SceneRhea = 46955, Mirror = 46956, Dragon = 46957, Egg = 206505;
constexpr uint32 SummonCamera = 87435, SummonRhea = 87433, SummonMirror = 87434, SummonDragon = 87442;
constexpr uint32 ClonePlayer = 87439, Sanctuary = 87441, Witness = 87446, Flame = 87455, HoldEgg = 87457, DragonPose = 87458;
constexpr uint32 SceneProperties = 2993, CameraProperties = 3118, SceneLifetime = 110 * IN_MILLISECONDS;
constexpr uint32 Replay = GOSSIP_ACTION_INFO_DEF + 1;

Position const TrailStart{-6507.0f, -2410.0f, 294.2f, 5.6f};
Position const CaveEntrance{-6482.0f, -2458.0f, 306.1f, 5.12f};
Position const NotePosition{-6474.0f, -2481.0f, 306.0f, 2.0f};
Position const EggPosition{-6468.1f, -2484.5f, 306.0f, 1.4f};
Position const CameraStart{-6506.0f, -2414.0f, 306.5f, 5.2f};
Position const CaveView{-6484.5f, -2456.5f, 309.0f, 5.1f};
Position const EggView{-6477.0f, -2477.0f, 308.2f, 5.5f};
Position const DragonExit{-6428.0f, -2453.0f, 372.0f, 0.6f};
Position const Return{-6480.0f, -2448.0f, 305.0f, 5.4f};

struct npc_badlands_rhea_camera;

TempSummon* FindCamera(Player& player)
{
    for (auto guid : *player.GetSummonList(Camera))
        if (auto c = player.GetMap()->GetCreature(guid); c && c->IsAlive() && !c->IsDespawn() &&
            !c->IsQuestObjectExpired() && c->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonCamera)
            return c->ToTempSummon();
    return nullptr;
}

void ReleaseCamera(Player& player)
{
    auto viewpoint = player.GetViewpoint();
    if (viewpoint && viewpoint->GetEntry() == Camera)
    {
        player.SetViewpoint(viewpoint, false);
        viewpoint = nullptr;
    }
    else if (!viewpoint && player.GetGuidValue(PLAYER_FIELD_FARSIGHT_OBJECT).GetEntry() == Camera)
    {
        player.SetGuidValue(PLAYER_FIELD_FARSIGHT_OBJECT, ObjectGuid::Empty);
        player.SetSeer(&player);
    }
    player.RemoveAurasDueToSpell(PhaseAura);
    if (!player.GetVehicleBase() && !viewpoint)
        player.SetClientControl(&player, true);
}

GameObject* PublishObject(Player& player, uint32 quest, uint32 entry, uint32 spell, Position position, uint32 seconds, bool tracked)
{
    float z = player.GetMap()->GetHeight(player.GetPhases(), position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ() + 1.0f, true, 6.0f, nullptr, &player);
    if (z > INVALID_HEIGHT)
        position.m_positionZ = z;
    auto object = std::make_unique<GameObject>();
    auto rotation = G3D::Quat(G3D::Matrix3::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f));
    if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, player.GetMap(),
        player.GetPhaseMask(), position, rotation, 100, GO_STATE_READY))
        return nullptr;
    if (!tracked)
        object->SetPhaseId({307}, false);
    player.BindQuestObject(quest, object.get());
    if (!object->EnableQuestScopedCollision())
        return nullptr;
    object->SetSpellId(spell);
    object->SetRespawnTime(seconds);
    object->SetSpawnedByDefault(false);
    object->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    if (tracked)
        player.AddGameObject(object.get());
    if (!player.GetMap()->AddToMap(object.get()))
    {
        if (tracked)
            player.RemoveGameObject(object.get(), false);
        return nullptr;
    }
    return object.release();
}

struct npc_badlands_rhea_camera : PassiveAI
{
    explicit npc_badlands_rhea_camera(Creature* creature) : PassiveAI(creature) { }

    bool Start(Player& viewer)
    {
        auto rhea = Summon(viewer, SceneRhea, SummonRhea, TrailStart);
        auto mirror = Summon(viewer, Mirror, SummonMirror, CaveEntrance);
        if (rhea)
            _rhea = rhea->GetGUID();
        if (mirror)
            _mirror = mirror->GetGUID();
        if (!rhea || !mirror || !viewer.AddAura(ClonePlayer, mirror))
            return false;
        viewer.CastSpell(&viewer, Sanctuary, true);
        viewer.SetClientControl(&viewer, false);
        viewer.SetViewpoint(me, true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MoveSmoothFlyPath(1, CaveView, 12.0f);
        rhea->GetMotionMaster()->MovePoint(1, CaveEntrance, true, 4.2f);
        _stage = Stage::Approach;
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Idle || _stage == Stage::Closed)
            return;
        auto summoner = me->ToTempSummon()->GetSummoner();
        auto viewer = summoner ? summoner->ToPlayer() : nullptr;
        if (!viewer || !CanWatch(*viewer) || !viewer->HasAura(PhaseAura) || viewer->GetViewpoint() != me)
            return Close(viewer);
        if (_remaining <= diff)
        {
            TC_LOG_WARN("scripts", "Rhea's Gift timed out before its original cave sequence finished");
            return Close(viewer);
        }
        _remaining -= diff;
        auto rhea = Actor(_rhea);
        auto mirror = Actor(_mirror);
        if (!rhea || !mirror)
            return Fail(viewer, "the cave actors disappeared");
        switch (_stage)
        {
            case Stage::Approach:
                if (!rhea->IsWithinDist3d(&CaveEntrance, 3.0f) || !me->IsWithinDist3d(&CaveView, 4.0f))
                    return;
                if (auto note = PublishObject(*viewer, GiftFor(*viewer), Note, SummonNote, NotePosition, 110, false))
                {
                    note->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
                    _props.push_back(note->GetGUID());
                }
                else
                    return Fail(viewer, "the cave note could not be placed");
                rhea->AI()->Talk(0, viewer->GetGUID());
                rhea->GetMotionMaster()->MovePoint(2, EggPosition, true, 2.8f);
                me->GetMotionMaster()->MoveSmoothFlyPath(2, EggView, 4.1f);
                _stage = Stage::Collect;
                break;
            case Stage::Collect:
                if (!rhea->IsWithinDist3d(&EggPosition, 2.5f) || !me->IsWithinDist3d(&EggView, 3.0f))
                    return;
                if (!CollectEgg(*viewer, *rhea))
                    return Fail(viewer, "the egg pickup did not finish");
                if (auto dragon = Summon(*viewer, Dragon, SummonDragon, CaveEntrance))
                {
                    _dragon = dragon->GetGUID();
                    dragon->CastSpell(dragon, DragonPose, true);
                    dragon->SetFacingTo(rhea);
                    me->SetFacingTo(dragon);
                }
                else
                    return Fail(viewer, "Deathwing could not be summoned");
                _stage = Stage::Confront;
                _cueTime = 5000;
                break;
            case Stage::Confront:
                if (_cueTime > diff)
                {
                    _cueTime -= diff;
                    return;
                }
                if (auto dragon = Actor(_dragon))
                    Confront(*viewer, *rhea, *mirror, *dragon);
                else
                    Fail(viewer, "Deathwing disappeared before the confrontation");
                break;
            case Stage::Flight:
                if (auto dragon = Actor(_dragon); dragon && dragon->IsWithinDist3d(&DragonExit, 5.0f))
                {
                    if (!mirror->HasAura(Witness) || !rhea->HasAura(HoldEgg))
                        return Fail(viewer, "the egg or witness receipt was missing");
                    viewer->KilledMonsterCredit(Rhea);
                    Close(viewer, true);
                }
                break;
            default:
                break;
        }
    }

    void Close(Player* viewer, bool completed = false)
    {
        if (_stage == Stage::Closed)
            return;
        _stage = Stage::Closed;
        if (viewer)
        {
            ReleaseCamera(*viewer);
            if (completed && viewer->GetMapId() == MapId && !viewer->IsBeingTeleported())
                viewer->NearTeleportTo(Return, true);
        }
        for (auto guid : {_rhea, _mirror, _dragon})
            if (auto actor = Actor(guid))
                actor->ToTempSummon()->UnSummon();
        for (auto guid : _props)
            if (auto object = me->GetMap()->GetGameObject(guid))
                object->Delete();
        me->ToTempSummon()->UnSummon();
    }

private:
    enum class Stage { Idle, Approach, Collect, Confront, Flight, Closed };

    void Fail(Player* viewer, char const* reason)
    {
        TC_LOG_WARN("scripts", "Rhea's Gift could not finish: %s", reason);
        Close(viewer);
    }

    TempSummon* Summon(Player& viewer, uint32 entry, uint32 spell, Position const& position)
    {
        auto actor = me->GetMap()->SummonCreature(entry, position, sSummonPropertiesStore.LookupEntry(SceneProperties),
            SceneLifetime, me, ObjectGuid::Empty, spell, 0, viewer.GetGUID());
        if (!actor)
            return nullptr;
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        actor->SetPhaseId({307}, true);
        actor->setActive(true);
        return actor;
    }

    Creature* Actor(ObjectGuid guid) const
    {
        if (guid.IsEmpty())
            return nullptr;
        auto scope = me->GetQuestObjectScope().lock();
        auto actor = me->GetMap()->GetCreature(guid);
        return scope && actor && actor->GetQuestObjectScope().lock() == scope && !actor->IsDespawn() ? actor : nullptr;
    }

    bool CollectEgg(Player& viewer, Creature& rhea)
    {
        auto egg = PublishObject(viewer, GiftFor(viewer), Egg, 87460, EggPosition, 110, false);
        if (!egg)
            return false;
        _props.push_back(egg->GetGUID());
        rhea.AI()->Talk(2, viewer.GetGUID());
        rhea.CastSpell(&rhea, HoldEgg, true);
        egg->SetGoState(GO_STATE_ACTIVE);
        return rhea.HasAura(HoldEgg);
    }

    void Confront(Player& viewer, Creature& rhea, Creature& mirror, Creature& dragon)
    {
        switch (_cue++)
        {
            case 0:
                rhea.AI()->Talk(3, viewer.GetGUID());
                dragon.AI()->Talk(0, viewer.GetGUID());
                _cueTime = 7500;
                break;
            case 1:
                dragon.AI()->Talk(1, viewer.GetGUID());
                rhea.AI()->Talk(4, viewer.GetGUID());
                _cueTime = 8000;
                break;
            case 2:
                dragon.AI()->Talk(2, viewer.GetGUID());
                _cueTime = 4000;
                break;
            default:
                dragon.AI()->Talk(3, viewer.GetGUID());
                dragon.CastSpell(&dragon, Flame, true);
                if (!rhea.AddAura(Witness, &mirror))
                    return Fail(&viewer, "Rhea could not reach the player mirror");
                dragon.RemoveAurasDueToSpell(DragonPose);
                dragon.SetCanFly(true);
                dragon.SetDisableGravity(true);
                dragon.GetMotionMaster()->MoveSmoothFlyPath(3, DragonExit, 14.0f);
                me->GetMotionMaster()->MoveSmoothFlyPath(4, Return, 8.0f);
                _stage = Stage::Flight;
                break;
        }
    }

    ObjectGuid _rhea, _mirror, _dragon;
    GuidList _props;
    Stage _stage = Stage::Idle;
    uint32 _remaining = SceneLifetime, _cueTime = 0;
    uint8 _cue = 0;
};

bool IsClutchRhea(Creature const& giver)
{
    return giver.GetMapId() == MapId && giver.GetAreaId() == ClutchArea && giver.GetEntry() == Rhea && giver.GetDBTableGUIDLow() == ClutchRhea;
}

void BeginGift(Player& player, Creature const& giver)
{
    if (!IsClutchRhea(giver) || !CanWatch(player) || !giver.IsWithinDistInMap(&player, INTERACTION_DISTANCE) ||
        player.IsBeingTeleported() || player.isInCombat() || player.GetViewpoint() || player.GetVehicleBase() || FindCamera(player))
        return;
    auto cameraProperties = sSummonPropertiesStore.LookupEntry(CameraProperties);
    if (!cameraProperties || !sSummonPropertiesStore.LookupEntry(SceneProperties))
        return;
    if (!player.AddAura(PhaseAura, &player))
        return;
    auto camera = player.GetMap()->SummonCreature(Camera, CameraStart, cameraProperties, SceneLifetime,
        &player, ObjectGuid::Empty, SummonCamera, 0, player.GetGUID());
    auto scene = camera ? CAST_AI(npc_badlands_rhea_camera, camera->AI()) : nullptr;
    if (!scene)
    {
        TC_LOG_WARN("scripts", "Rhea's Gift could not publish the original event camera");
        ReleaseCamera(player);
        if (camera)
            camera->UnSummon();
        return;
    }
    player.BindQuestObject(GiftFor(player), camera);
    camera->SetPhaseId({307}, true);
    camera->setActive(true);
    if (!scene->Start(player))
    {
        TC_LOG_WARN("scripts", "Rhea's Gift could not publish the original cave actors and mirror");
        scene->Close(&player);
    }
}

class npc_badlands_rhea : public CreatureScript
{
public:
    npc_badlands_rhea() : CreatureScript("npc_badlands_rhea") { }

    bool OnQuestAccept(Player* player, Creature* giver, Quest const* quest) override
    {
        if (quest->Id == GiftFor(*player))
            BeginGift(*player, *giver);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* giver) override
    {
        if (!IsClutchRhea(*giver) || !CanWatch(*player) || FindCamera(*player))
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(giver->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I am ready to watch again.", GOSSIP_SENDER_MAIN, Replay);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(giver), giver->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* giver, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != Replay || !IsClutchRhea(*giver))
            return false;
        player->CLOSE_GOSSIP_MENU();
        BeginGift(*player, *giver);
        return true;
    }
};

class player_badlands_rhea_recovery : public PlayerScript
{
public:
    player_badlands_rhea_recovery() : PlayerScript("player_badlands_rhea_recovery") { }

    void OnLogin(Player* player) override
    {
        if (player->HasAura(PhaseAura))
            ReleaseCamera(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!player->HasAura(PhaseAura))
            return;
        auto camera = FindCamera(*player);
        if (auto scene = camera ? CAST_AI(npc_badlands_rhea_camera, camera->AI()) : nullptr)
            scene->Close(player);
        else
            ReleaseCamera(*player);
    }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->HasAura(PhaseAura) && !FindCamera(*player))
            ReleaseCamera(*player);
        if (player->GetMapId() != MapId || player->GetQuestStatus(Devastation) != QUEST_STATUS_COMPLETE ||
            !player->IsAlive() || player->GetZoneId() != ZoneId || !player->GetQuestRewardStatus(GiftFor(*player)) ||
            !player->IsWithinDist3d(&NotePosition, 60.0f) || player->GetGameObject(SummonNote))
            return;
        PublishObject(*player, Devastation, Note, SummonNote, NotePosition, 600, true);
    }
};

class spell_badlands_rhea_witness : public SpellScript
{
    PrepareSpellScript(spell_badlands_rhea_witness);

    void SkipUnverifiedCredit(SpellEffIndex effect)
    {
        // The native target-105 effect does not establish that the camera and actors
        // played the scene. The controller checks their actual arrival and the mirror aura.
        PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_badlands_rhea_witness::SkipUnverifiedCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};
}

void AddSC_badlands_rhea()
{
    new npc_badlands_rhea();
    RegisterCreatureAI(npc_badlands_rhea_camera);
    new player_badlands_rhea_recovery();
    RegisterSpellScript(spell_badlands_rhea_witness);
}
