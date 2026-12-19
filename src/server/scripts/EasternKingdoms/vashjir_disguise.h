#ifndef LEGIONCORE_VASHJIR_DISGUISE_SCRIPT_H
#define LEGIONCORE_VASHJIR_DISGUISE_SCRIPT_H

#include "DynamicObject.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "VashjirDisguise.h"
#include "vashjir_fuel_station.h"

namespace VashjirDisguise
{
constexpr uint32 MapId = 0;
constexpr uint32 Avatar = 41814;
constexpr uint32 AvatarSpell = 77988;
constexpr uint32 AvatarProperties = 3053;
constexpr uint32 Mirror = 77996;
constexpr uint32 Screen = 78004;
constexpr uint32 Camera = 87746;
constexpr uint32 Lifetime = 60000;
constexpr uint32 GossipMenu = 25987;
constexpr uint32 ChargePoint = 1;

struct Actor
{
    uint32 Entry;
    uint32 Spell;
    uint32 Properties;
    float Forward;
    float Right;
    float Height;
};

struct Route
{
    uint32 Quest;
    uint32 Engineer;
    uint64 Spawn;
    uint32 Transfer;
    uint32 ReplayText;
    std::array<Actor, 6> Actors;
};

constexpr Route Alliance{AllianceQuest, 41666, 159236, 77986, 41660, {{
    {41840, 78008, 942, 0.f, 0.f, 1.65f},
    {41837, 78021, 2961, 4.f, -3.f, 0.f},
    {41884, 78083, 942, 8.f, 1.5f, 0.f},
    {41889, 78085, 2961, 5.f, 3.5f, 0.f},
    {47090, 87752, 2961, 7.f, -4.f, 0.f},
    {47094, 87760, 2961, 7.f, 3.5f, 0.f}
}}};
constexpr Route Horde{HordeQuest, 41669, 159239, 78112, 41662, {{
    {41840, 78008, 942, 0.f, 0.f, 1.65f},
    {41852, 78022, 2961, 4.f, -3.f, 0.f},
    {41886, 78084, 942, 8.f, 1.5f, 0.f},
    {41887, 78086, 2961, 5.f, 3.5f, 0.f},
    {47107, 87787, 2961, 7.f, -4.f, 0.f},
    {47111, 87792, 2961, 7.f, 3.5f, 0.f}
}}};

struct Speech
{
    uint32 At;
    size_t ActorIndex;
    uint32 AllianceText;
    uint32 HordeText;
};

constexpr std::array<Speech, 10> Lines{{
    {300, 1, 41637, 41637},
    {2100, 2, 41672, 41672},
    {3900, 3, 41673, 41674},
    {7200, 0, 41651, 41651},
    {11400, 1, 41639, 41643},
    {15200, 0, 41654, 41649},
    {19900, 2, 41756, 41756},
    {24600, 0, 41647, 41655},
    {28900, 1, 41645, 41642},
    {32500, 2, 41757, 41757}
}};

inline Route const& For(Player const& player) { return player.GetTeam() == HORDE ? Horde : Alliance; }

inline Position Offset(Position const& origin, float forward, float right, float height)
{
    float const orientation = origin.GetOrientation();
    return {origin.GetPositionX() + std::cos(orientation) * forward - std::sin(orientation) * right,
        origin.GetPositionY() + std::sin(orientation) * forward + std::cos(orientation) * right,
        origin.GetPositionZ() + height, orientation};
}

inline Creature* ActiveScene(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Avatar))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() && creature->GetAI() &&
            creature->ToTempSummon() && creature->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return creature;
    return nullptr;
}

struct npc_vashjir_disguise_avatar : ScriptedAI
{
    explicit npc_vashjir_disguise_avatar(Creature* creature) : ScriptedAI(creature) { }

    void Start(Player& player, Route const& route, Position const& destination, bool replay)
    {
        _route = &route;
        _origin = player.GetPosition();
        _destination = destination;
        _replay = replay;
        if (!player.GetQuestRewardStatus(route.Quest))
            _attempt = player.GetQuestCancellationReceipt(route.Quest);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        me->SetDisableGravity(true);
        if (player.CastSpell(&player, route.Transfer, true) != SPELL_CAST_OK || !GoingTo(player, _destination))
            Cancel(&player);
    }

    void RestoreBeforeLogout(Player& player)
    {
        ClearPresentation(player);
        if (player.GetMap() == me->GetMap() && (!player.HasPendingTeleport() ||
            GoingTo(player, _destination) || GoingTo(player, _origin)))
        {
            player.SetSemaphoreTeleportNear(false);
            player.GetMap()->PlayerRelocation(&player, _origin.GetPositionX(), _origin.GetPositionY(),
                _origin.GetPositionZ(), _origin.GetOrientation());
        }
        RemoveScene();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_route || _finished)
            return;
        _elapsed += diff;
        auto* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        if (!Valid(player) || _elapsed >= 55000)
        {
            Cancel(player);
            return;
        }
        if (_returning)
        {
            if (player->HasPendingTeleport())
                return;
            if (player->GetExactDist(&_origin) <= 1.f && !_replay)
            {
                if (auto* status = player->getQuestStatus(_route->Quest); status && status->Status == QUEST_STATUS_INCOMPLETE)
                {
                    status->SavedScriptData |= StoryWatched;
                    player->CompleteQuest(_route->Quest);
                }
            }
            RemoveScene();
            return;
        }
        if (!_playing)
        {
            if (!player->HasPendingTeleport() && player->GetExactDist(&_destination) <= 1.f)
            {
                if (!Play(*player))
                    Cancel(player);
            }
            else if (_elapsed >= 8000 || !GoingTo(*player, _destination))
                Cancel(player);
            return;
        }
        auto* camera = CameraObject();
        if (!camera || player->GetExactDist(&_destination) > 3.f || player->GetViewpoint() != camera || !player->HasAura(Screen))
        {
            Cancel(player);
            return;
        }
        _played += diff;
        while (_nextLine < Lines.size() && _played >= Lines[_nextLine].At)
        {
            auto const& line = Lines[_nextLine++];
            if (auto* speaker = me->GetMap()->GetCreature(_actors[line.ActorIndex]))
            {
                CreatureTextEntry message{};
                message.BroadcastTextID = _route == &Horde ? line.HordeText : line.AllianceText;
                sCreatureTextMgr->SendText(speaker, &message, player->GetGUID(), CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            }
        }
        auto* guard = me->GetMap()->GetCreature(_actors[2]);
        auto* merciless = me->GetMap()->GetCreature(_actors[0]);
        if (!guard || !merciless)
        {
            Cancel(player);
            return;
        }
        if (_played >= 36000 && !_charging)
        {
            _charging = true;
            auto const target = Offset(me->GetPosition(), 0.75f, 0.f, 0.f);
            guard->GetMotionMaster()->MoveCharge(target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), 10.f, ChargePoint);
        }
        else if (_charging && guard->movespline->Finalized() && me->GetExactDist(guard) <= 1.5f)
        {
            merciless->DespawnOrUnsummon();
            me->HandleEmoteCommand(EMOTE_ONESHOT_KNOCKDOWN);
            ClearPresentation(*player);
            player->NearTeleportTo(_origin);
            _returning = GoingTo(*player, _origin);
            if (!_returning)
                Cancel(player);
        }
        else if (_played >= 40000)
            Cancel(player);
    }

private:
    static bool GoingTo(Player& player, Position const& position)
    {
        return player.IsBeingTeleportedNear() && player.GetTeleportDest().GetMapId() == MapId &&
            player.GetTeleportDest().GetExactDist(&position) < 0.1f;
    }

    bool Valid(Player* player) const
    {
        if (!player || !player->IsInWorld() || !player->IsAlive() || player->GetMap() != me->GetMap())
            return false;
        if (!_attempt)
            return _replay && player->GetQuestRewardStatus(_route->Quest);
        if (_attempt->load(std::memory_order_acquire) || player->GetQuestCancellationReceipt(_route->Quest) != _attempt)
            return false;
        return _replay ? player->GetQuestStatus(_route->Quest) == QUEST_STATUS_COMPLETE :
            player->GetQuestStatus(_route->Quest) == QUEST_STATUS_INCOMPLETE;
    }

    DynamicObject* CameraObject() const { return me->GetMap()->GetDynamicObject(_camera); }

    bool Play(Player& player)
    {
        auto* map = me->GetMap();
        auto const avatar = me->GetPosition();
        for (size_t index = 0; index < _route->Actors.size(); ++index)
        {
            auto const& actor = _route->Actors[index];
            auto site = Offset(avatar, actor.Forward, actor.Right, actor.Height);
            site.SetOrientation(site.GetAngle(&avatar));
            auto* properties = sSummonPropertiesStore.LookupEntry(actor.Properties);
            auto* summon = properties ? map->SummonCreature(actor.Entry, site, properties, Lifetime, &player,
                me->GetGUID(), actor.Spell, 0, player.GetGUID()) : nullptr;
            if (!summon)
                return false;
            _actors[index] = summon->GetGUID();
            summon->SetReactState(REACT_PASSIVE);
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            summon->SetDisableGravity(true);
            if (index == 1 || index == 3)
                summon->CastSpell(summon, 78087, true);
        }
        if (!player.AddAura(Mirror, me) || !player.AddAura(Screen, &player))
            return false;
        Position cameraSite = Offset(avatar, -6.f, -2.f, 2.4f);
        cameraSite.SetOrientation(cameraSite.GetAngle(&avatar));
        auto camera = std::make_unique<DynamicObject>(true);
        camera->AddPlayerInPersonnalVisibilityList(player.GetGUID());
        if (!camera->CreateDynamicObject(sObjectMgr->GetGenerator<HighGuid::DynamicObject>()->Generate(), &player,
            Camera, cameraSite, 1.f, DYNAMIC_OBJECT_FARSIGHT_FOCUS))
            return false;
        camera->SetDuration(Lifetime);
        _camera = camera->GetGUID();
        player.SetClientControl(&player, false);
        player.SetViewpoint(camera.get(), true);
        player.SetSeer(camera.release());
        player.UpdateVisibilityForPlayer();
        _playing = true;
        return true;
    }

    void ClearPresentation(Player& player)
    {
        if (auto* camera = CameraObject())
        {
            if (player.GetViewpoint() == camera)
                player.SetViewpoint(camera, false);
            camera->Remove();
        }
        if (_playing)
        {
            player.SetSeer(&player);
            player.SetClientControl(&player, true);
            _playing = false;
        }
        player.RemoveAurasDueToSpell(Screen);
    }

    void RemoveScene()
    {
        _finished = true;
        for (auto const& guid : _actors)
            if (auto* actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    void Cancel(Player* player)
    {
        if (player && player->GetMap() == me->GetMap())
        {
            ClearPresentation(*player);
            if (player->IsAlive() && (GoingTo(*player, _destination) ||
                (!player->HasPendingTeleport() && player->GetExactDist(&_destination) <= 3.f)))
                player->NearTeleportTo(_origin);
        }
        RemoveScene();
    }

    Route const* _route = nullptr;
    Position _origin;
    Position _destination;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    std::array<ObjectGuid, 6> _actors{};
    ObjectGuid _camera;
    uint32 _elapsed = 0;
    uint32 _played = 0;
    size_t _nextLine = 0;
    bool _replay = false;
    bool _playing = false;
    bool _charging = false;
    bool _returning = false;
    bool _finished = false;
};

inline bool CanStart(Player& player, Creature& engineer)
{
    auto const& route = For(player);
    return player.IsAlive() && player.GetMapId() == MapId && engineer.GetEntry() == route.Engineer &&
        engineer.GetDBTableGUIDLow() == route.Spawn && engineer.IsAlive() && player.IsWithinDistInMap(&engineer, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(&engineer) && !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() &&
        !player.GetViewpoint() && !player.isInCombat() && !ActiveScene(player);
}

inline void Begin(Player& player, Creature& engineer, bool replay)
{
    if (!CanStart(player, engineer))
        return;
    auto const& route = For(player);
    auto const* target = sSpellMgr->GetSpellTargetPosition(route.Transfer);
    auto const* properties = sSummonPropertiesStore.LookupEntry(AvatarProperties);
    if (!target || target->target_mapId != MapId || !properties)
        return;
    Position const destination{target->target_X, target->target_Y, target->target_Z, target->target_Orientation};
    Position avatar = Offset(destination, 1.5f, 0.f, 0.f);
    avatar.SetOrientation(player.GetAngle(&engineer));
    auto* summon = player.GetMap()->SummonCreature(Avatar, avatar, properties, Lifetime, &player, engineer.GetGUID(),
        AvatarSpell, 0, player.GetGUID());
    if (!summon)
        return;
    if (auto* scene = dynamic_cast<npc_vashjir_disguise_avatar*>(summon->GetAI()))
        scene->Start(player, route, destination, replay);
    else
        summon->DespawnOrUnsummon();
}

class npc_vashjir_disguise_engineer : public CreatureScript
{
public:
    npc_vashjir_disguise_engineer() : CreatureScript("npc_vashjir_disguise_engineer") { }

    bool OnQuestAccept(Player* player, Creature* engineer, ::Quest const* quest) override
    {
        auto const& route = For(*player);
        if (quest->GetQuestId() == route.Quest && player->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE)
            Begin(*player, *engineer, false);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* engineer) override
    {
        auto const& route = For(*player);
        bool const canReplay = CanStart(*player, *engineer);
        if (canReplay)
            if (auto const* status = player->getQuestStatus(route.Quest);
                status && status->Status == QUEST_STATUS_COMPLETE && !(status->SavedScriptData & StoryWatched))
                player->IncompleteQuest(route.Quest);
        bool const offerReplay = canReplay && (player->IsActiveQuest(route.Quest) || player->GetQuestRewardStatus(route.Quest)) &&
            sBroadcastTextStore.LookupEntry(route.ReplayText);

        auto fuel = VashjirFuelStation::Products.size();
        if (VashjirFuelStation::AtEngineer(*player, *engineer))
        {
            VashjirFuelStation::RepairLegacyStatus(*player);
            fuel = VashjirFuelStation::EvaluationIndex(*player);
        }
        bool const offerFuel = fuel < VashjirFuelStation::Products.size();
        if (!offerReplay && !offerFuel)
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(engineer->GetGUID());
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(GossipMenu);
        if (offerReplay)
            VashjirFuelStation::AddOption(*player, 0, route.ReplayText, route.Quest);
        if (offerFuel)
            VashjirFuelStation::AddOption(*player, 1, VashjirFuelStation::ReviewOptions[fuel], VashjirFuelStation::Review + uint32(fuel));
        uint32 const text = offerFuel ? (player->GetTeam() == HORDE ? 16106 : 16105) : player->GetGossipTextId(engineer);
        player->PlayerTalkClass->SendGossipMenu(text, engineer->GetGUID());
        return true;
    }

    struct EngineerAI : ScriptedAI
    {
        explicit EngineerAI(Creature* creature) : ScriptedAI(creature) { }

        void sGossipSelect(Player* player, uint32 menuId, uint32 index) override
        {
            auto const& route = For(*player);
            auto const& menu = player->PlayerTalkClass->GetGossipMenu();
            if (menuId != GossipMenu || menu.GetMenuId() != GossipMenu || menu.GetMenuItemSender(index) != GOSSIP_SENDER_MAIN)
                return;
            auto const action = menu.GetMenuItemAction(index);
            if (index == 1)
            {
                VashjirFuelStation::Evaluate(*player, *me, action);
                return;
            }
            if (index != 0 || action != route.Quest || !CanStart(*player, *me) ||
                (!player->IsActiveQuest(route.Quest) && !player->GetQuestRewardStatus(route.Quest)))
                return;
            player->PlayerTalkClass->SendCloseGossip();
            player->PlayerTalkClass->ClearMenus();
            Begin(*player, *me, player->GetQuestStatus(route.Quest) != QUEST_STATUS_INCOMPLETE);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new EngineerAI(creature); }
};

class player_vashjir_disguise : public PlayerScript
{
public:
    player_vashjir_disguise() : PlayerScript("player_vashjir_disguise") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* active = ActiveScene(*player))
            if (auto* scene = dynamic_cast<npc_vashjir_disguise_avatar*>(active->GetAI()))
                scene->RestoreBeforeLogout(*player);
    }

    void OnLogin(Player* player, bool) override
    {
        player->RemoveAurasDueToSpell(Screen);
    }
};
}

#endif
