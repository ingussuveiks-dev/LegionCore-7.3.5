#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "NordrassilSummit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

namespace
{
using namespace NordrassilSummit;

constexpr uint32 ReadyMenu = 54313;
constexpr uint32 SceneLifetime = 320000;
constexpr uint32 ActorLifetime = SceneLifetime + 15000;
constexpr uint32 SceneProperties = 64;
Position const Trailhead{5304.90f, -3503.37f, 1578.97f, 0.39f};
Position const Summit{5345.17f, -3488.45f, 1569.77f, 0.39f};

enum Role : uint8
{
    Shaman, Companion, Dreamer, Timeless, Spellweaver, Lifebinder, Druid,
    Stranger, FlameDruid, LackeyFirst, LackeySecond, LackeyThird,
    Air, Water, Earth, Fire, RoleCount
};

enum class Cue : uint8 { Speak, Welcome, Land, Ritual, Meteor, Hold, Split, Reveal, Depart, FlyAway, Finish };

struct Moment
{
    uint32 Wait;
    Cue Action;
    Role Speaker;
    uint32 Text;
};

// Reuse the client's localized dialogue and sounds. Each transition checks its live actors.
constexpr Moment Scene[] = {
    {0, Cue::Welcome, Shaman, 52264},
    {7000, Cue::Speak, Companion, 52259},
    {9000, Cue::Land, Druid, 52272},
    {6000, Cue::Speak, Shaman, 52266},
    {7000, Cue::Speak, Dreamer, 52269},
    {7500, Cue::Speak, Druid, 52273},
    {8500, Cue::Ritual, Timeless, 52277},
    {11000, Cue::Meteor, Shaman, 52267},
    {5500, Cue::Speak, Stranger, 52278},
    {6500, Cue::Hold, Stranger, 52279},
    {5500, Cue::Speak, Shaman, 52268},
    {4500, Cue::Speak, Stranger, 52280},
    {6500, Cue::Speak, Stranger, 52281},
    {8000, Cue::Speak, Stranger, 52290},
    {11500, Cue::Split, Stranger, 52291},
    {10200, Cue::Speak, Druid, 52274},
    {4200, Cue::Speak, Stranger, 52282},
    {2600, Cue::Reveal, Stranger, 52283},
    {6600, Cue::Speak, Druid, 52275},
    {5500, Cue::Speak, Stranger, 52284},
    {8500, Cue::Depart, Stranger, 52292},
    {9000, Cue::FlyAway, Druid, 52276},
    {10000, Cue::Speak, Companion, 52260},
    {6500, Cue::Speak, Dreamer, 52293},
    {6500, Cue::Speak, Companion, 52261},
    {4000, Cue::Finish, Companion, 0}
};

bool CanWatch(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() && !player.isInFlight() &&
        !player.isInCombat() && player.GetMapId() == MapId && player.GetZoneId() == ZoneId &&
        player.GetExactDist(Trailhead) < 16.0f && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE;
}

bool PlaceOnGround(Player const& owner, Position& site)
{
    float z = owner.GetMap()->GetHeight(owner.GetPhases(), site.GetPositionX(), site.GetPositionY(),
        site.GetPositionZ() + 4.0f, true, 12.0f, nullptr, &owner);
    if (z <= INVALID_HEIGHT || std::abs(z - site.GetPositionZ()) > 10.0f)
        return false;
    site.m_positionZ = z;
    return true;
}

TempSummon* MakeActor(Player& owner, uint32 entry, Position const& site, uint32 summonSpell = 0)
{
    uint32 propertiesId = SceneProperties;
    if (summonSpell)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(summonSpell);
        auto const* effect = spell ? spell->GetEffect(EFFECT_0) : nullptr;
        if (!effect || effect->Effect != SPELL_EFFECT_SUMMON || effect->MiscValue != int32(entry))
            return nullptr;
        propertiesId = effect->MiscValueB;
    }
    auto const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Map* map = owner.GetMap();
    auto actor = std::make_unique<TempSummon>(properties, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(), entry, 0,
            owner.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return nullptr;
    actor->SetHomePosition(site);
    actor->SetPhaseId(owner.GetPhases(), false);
    owner.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, summonSpell);
    actor->InitStats(ActorLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    actor->setActive(true);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

struct npc_nordrassil_summit_camera final : ScriptedAI
{
    explicit npc_nordrassil_summit_camera(Creature* creature) : ScriptedAI(creature) { }

    bool Begin(Player& owner)
    {
        if (!CanWatch(owner) || owner.GetViewpoint() || !me->HasQuestObjectScope())
            return false;

        _shamanMark = Summit.GetPositionWithOffset({-5.0f, 1.0f, 0.0f, 0.4f});
        _aggraMark = Summit.GetPositionWithOffset({-4.0f, -2.0f, 0.0f, 0.6f});
        _druidMark = Summit.GetPositionWithOffset({2.0f, 4.0f, 0.0f, 3.8f});
        Position shamanStart = Trailhead.GetPositionWithOffset({2.0f, 0.0f, 0.0f, 0.0f});
        Position aggraStart = Trailhead.GetPositionWithOffset({3.0f, -3.0f, 0.0f, 0.0f});
        if (!PlaceOnGround(owner, _shamanMark) || !PlaceOnGround(owner, _aggraMark) || !PlaceOnGround(owner, _druidMark) ||
            !PlaceOnGround(owner, shamanStart) || !PlaceOnGround(owner, aggraStart))
            return false;

        if (!Spawn(owner, Shaman, 54168, shamanStart) || !Spawn(owner, Companion, 54171, aggraStart) ||
            !SpawnGround(owner, Dreamer, 54172, {5.0f, -4.5f, 0.0f, 2.7f}) ||
            !SpawnGround(owner, Timeless, 54174, {8.0f, -1.5f, 0.0f, 3.1f}) ||
            !SpawnGround(owner, Spellweaver, 54175, {7.0f, 4.0f, 0.0f, 3.3f}) ||
            !SpawnGround(owner, Lifebinder, 54176, {4.0f, 7.0f, 0.0f, 3.6f}))
            return false;
        _cameraDestination = Summit.GetPositionWithOffset({-11.0f, -8.0f, 7.0f, 0.0f});
        owner.PlayerTalkClass->SendCloseGossip();
        owner.SetViewpoint(me, true);
        owner.SetSeer(me);
        owner.UpdateVisibilityForPlayer();
        MoveCamera(_cameraDestination, Summit, 3.0f);

        Actor(Shaman)->SetWalk(true);
        Actor(Companion)->SetWalk(true);
        Actor(Shaman)->GetMotionMaster()->MovePoint(1, _shamanMark, true);
        Actor(Companion)->GetMotionMaster()->MovePoint(1, _aggraMark, true);
        _started = true;
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_started)
            return;
        auto owner = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        _age += diff;
        if (!owner || !CanWatch(*owner) || me->IsQuestObjectExpired() || owner->GetViewpoint() != me || owner->m_seer != me ||
            _age >= SceneLifetime)
        {
            Stop(owner);
            return;
        }

        if (_moment == 0)
        {
            if (!Actor(Shaman) || !Actor(Companion) || _age > 35000)
            {
                Stop(owner);
                return;
            }
            if (!Arrived(*Actor(Shaman), _shamanMark) || !Arrived(*Actor(Companion), _aggraMark) ||
                !Arrived(*me, _cameraDestination))
                return;
        }

        _wait += diff;
        auto const& moment = Scene[_moment];
        if (_wait < moment.Wait)
            return;
        if (moment.Action == Cue::Land && Actor(Druid) && !Arrived(*Actor(Druid), _druidMark))
        {
            if (_wait > moment.Wait + 12000)
                Stop(owner);
            return;
        }
        if (moment.Action == Cue::Finish && (!Actor(Druid) || !Arrived(*Actor(Druid), _druidExit) || !Arrived(*me, _cameraDestination)))
        {
            if (_wait > moment.Wait + 12000)
                Stop(owner);
            return;
        }

        _wait = 0;
        ++_moment;
        if (!Run(*owner, moment))
            Stop(owner);
    }

private:
    static bool Arrived(Creature const& actor, Position const& site)
    {
        return actor.movespline->Finalized() && actor.GetExactDist(site) < 3.0f;
    }

    Creature* Actor(Role role) const
    {
        auto actor = me->GetMap()->GetCreature(_actors[role]);
        return actor && actor->IsInWorld() && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
            actor->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock() ? actor : nullptr;
    }

    bool Spawn(Player& owner, Role role, uint32 entry, Position const& site, uint32 spell = 0)
    {
        if (TempSummon* actor = MakeActor(owner, entry, site, spell))
        {
            _actors[role] = actor->GetGUID();
            return true;
        }
        return false;
    }

    bool SpawnGround(Player& owner, Role role, uint32 entry, Position const& offset, uint32 spell = 0)
    {
        Position site = Summit.GetPositionWithOffset(offset);
        return PlaceOnGround(owner, site) && Spawn(owner, role, entry, site, spell);
    }

    void MoveCamera(Position const& site, Position const& subject, float speed)
    {
        _cameraDestination = site;
        me->SetDisableGravity(true);
        me->SetFacingTo(me->GetAngle(subject));
        Movement::MoveSplineInit shot(*me);
        shot.MoveTo(site, false);
        shot.SetFacing(site.GetAngle(subject));
        shot.SetFly();
        shot.SetVelocity(speed);
        shot.Launch();
    }

    void Fly(Creature& actor, Position const& site)
    {
        actor.SetCanFly(true);
        actor.SetDisableGravity(true);
        actor.GetMotionMaster()->MovePoint(2, site, false);
    }

    bool Welcome(Player& owner)
    {
        if (!Spawn(owner, Druid, 52796, Summit.GetPositionWithOffset({13.0f, 4.0f, 11.0f, 3.5f}), 100939))
            return false;
        Fly(*Actor(Druid), _druidMark);
        return true;
    }

    bool Ambush(Player& owner)
    {
        if (!SpawnGround(owner, Stranger, 54241, {-1.0f, 5.0f, 0.0f, 4.5f}, 101074) ||
            !SpawnGround(owner, FlameDruid, 54245, {-2.0f, 8.0f, 0.0f, 4.4f}, 101081) ||
            !SpawnGround(owner, LackeyFirst, 54243, {-5.0f, 6.0f, 0.0f, 5.1f}, 101075) ||
            !SpawnGround(owner, LackeySecond, 54243, {-2.0f, 12.0f, 0.0f, 4.6f}, 101076) ||
            !SpawnGround(owner, LackeyThird, 54243, {3.0f, 10.0f, 0.0f, 4.5f}, 101077))
            return false;
        for (auto role : {Stranger, FlameDruid, LackeyFirst, LackeySecond, LackeyThird})
        {
            auto* actor = Actor(role);
            actor->CastSpell(actor->GetPosition(), 101011, true);
            actor->CastSpell(actor, 101013, true);
            uint32 birth = role == Stranger ? 101028 : role == FlameDruid ? 101084 : 101080;
            if (actor->CastSpell(actor, birth, true) != SPELL_CAST_OK || !actor->HasAura(birth))
                return false;
        }
        MoveCamera(Summit.GetPositionWithOffset({-8.5f, -10.0f, 5.8f, 0.0f}), Summit, 2.5f);
        return true;
    }

    bool Scatter(Player& owner)
    {
        auto* shaman = Actor(Shaman);
        auto* stranger = Actor(Stranger);
        if (!shaman || !stranger || !Spawn(owner, Air, 54297, Summit.GetPositionWithOffset({-4.0f, 2.0f, 2.5f, 0.0f}), 101141) ||
            !Spawn(owner, Water, 54300, Summit.GetPositionWithOffset({-5.0f, 0.0f, 2.5f, 0.0f}), 101145) ||
            !Spawn(owner, Earth, 54301, Summit.GetPositionWithOffset({-6.0f, 2.0f, 2.5f, 0.0f}), 101147) ||
            !Spawn(owner, Fire, 54302, Summit.GetPositionWithOffset({-5.0f, 4.0f, 2.5f, 0.0f}), 101148))
            return false;
        stranger->CastSpell(stranger, 101078, true);
        shaman->DespawnOrUnsummon();
        Fly(*Actor(Air), Summit.GetPositionWithOffset({-20.0f, 8.0f, 19.0f, 0.0f}));
        Fly(*Actor(Water), Summit.GetPositionWithOffset({-16.0f, -14.0f, 18.0f, 0.0f}));
        Fly(*Actor(Earth), Summit.GetPositionWithOffset({11.0f, -14.0f, 18.0f, 0.0f}));
        Fly(*Actor(Fire), Summit.GetPositionWithOffset({4.0f, 23.0f, 19.0f, 0.0f}));
        return true;
    }

    bool Run(Player& owner, Moment const& moment)
    {
        auto* speaker = Actor(moment.Speaker);
        if (!speaker || (moment.Text && !sBroadcastTextStore.LookupEntry(moment.Text)))
            return false;
        switch (moment.Action)
        {
            case Cue::Welcome:
                if (!Welcome(owner))
                    return false;
                break;
            case Cue::Land:
                speaker->SetDisableGravity(false);
                speaker->SetCanFly(false);
                speaker->CastSpell(speaker, 100954, true);
                if (speaker->CastSpell(speaker, 100953, true) != SPELL_CAST_OK || !speaker->HasAura(100953))
                    return false;
                break;
            case Cue::Ritual:
                if (auto* aggra = Actor(Companion); aggra && aggra->CastSpell(aggra, 101180, true) == SPELL_CAST_OK && aggra->HasAura(101180))
                    break;
                return false;
            case Cue::Meteor:
                if (auto* aggra = Actor(Companion))
                    aggra->RemoveAurasDueToSpell(101180);
                else
                    return false;
                if (!Ambush(owner))
                    return false;
                break;
            case Cue::Hold:
                for (auto role : {Shaman, Companion, Dreamer, Timeless, Spellweaver, Lifebinder, Druid})
                    if (auto* witness = Actor(role))
                        witness->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_STUN);
                    else
                        return false;
                break;
            case Cue::Split:
                if (!Scatter(owner))
                    return false;
                if (auto* druid = Actor(Druid))
                    druid->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
                else
                    return false;
                break;
            case Cue::Reveal:
                for (auto role : {Stranger, FlameDruid, LackeyFirst, LackeySecond, LackeyThird})
                {
                    if (auto* intruder = Actor(role))
                    {
                        intruder->RemoveAurasDueToSpell(role == Stranger ? 101028 : role == FlameDruid ? 101084 : 101080);
                        uint32 reveal = role == Stranger ? 101014 : role == FlameDruid ? 101064 : 101065;
                        if (intruder->CastSpell(intruder, reveal, true) != SPELL_CAST_OK || !intruder->HasAura(reveal))
                            return false;
                    }
                    else
                        return false;
                }
                break;
            case Cue::Depart:
                for (auto role : {Stranger, FlameDruid, LackeyFirst, LackeySecond, LackeyThird, Air, Water, Earth, Fire})
                    if (auto* actor = Actor(role))
                        actor->DespawnOrUnsummon(3000);
                for (auto role : {Companion, Dreamer, Timeless, Spellweaver, Lifebinder})
                    if (auto* witness = Actor(role))
                        witness->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
                    else
                        return false;
                break;
            case Cue::FlyAway:
                _druidExit = Summit.GetPositionWithOffset({22.0f, 4.0f, 16.0f, 0.0f});
                speaker->RemoveAurasDueToSpell(100953);
                Fly(*speaker, _druidExit);
                break;
            case Cue::Speak:
            case Cue::Finish:
                break;
        }

        if (moment.Text)
        {
            CreatureTextEntry line{};
            line.BroadcastTextID = moment.Text;
            sCreatureTextMgr->SendText(speaker, &line, owner.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        }
        if (moment.Action == Cue::Finish)
        {
            owner.KilledMonsterCredit(WitnessCredit);
            Stop(&owner);
        }
        return true;
    }

    void Stop(Player* owner)
    {
        _started = false;
        if (owner)
        {
            owner->CancelQuestObjects(QuestId);
            return;
        }
        for (auto const& guid : _actors)
            if (auto* actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<ObjectGuid, RoleCount> _actors{};
    Position _cameraDestination;
    Position _shamanMark;
    Position _aggraMark;
    Position _druidMark;
    Position _druidExit;
    uint32 _age = 0;
    uint32 _wait = 0;
    size_t _moment = 0;
    bool _started = false;
};

class npc_nordrassil_summit_thrall final : public CreatureScript
{
public:
    npc_nordrassil_summit_thrall() : CreatureScript("npc_nordrassil_summit_thrall") { }

    bool OnGossipHello(Player* player, Creature* thrall) override
    {
        if (!CanStart(*player, *thrall))
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(thrall->GetGUID());
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(ReadyMenu);
        menu.AddMenuItem(ReadyMenu, 0, ReadyMenu, ReadyMenu);
        player->PlayerTalkClass->SendGossipMenu(ReadyMenu, thrall->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* thrall, uint32 sender, uint32 action) override
    {
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        if (sender != ReadyMenu || action != ReadyMenu || menu.GetMenuId() != ReadyMenu || !menu.GetItem(0) ||
            !CanStart(*player, *thrall))
            return false;

        auto* camera = MakeActor(*player, Camera, Trailhead.GetPositionWithOffset({-3.0f, -5.0f, 4.5f, 0.0f}));
        auto* scene = camera ? dynamic_cast<npc_nordrassil_summit_camera*>(camera->AI()) : nullptr;
        if (!scene || !scene->Begin(*player))
            player->CancelQuestObjects(QuestId);
        return true;
    }

private:
    static bool CanStart(Player& player, Creature const& thrall)
    {
        return thrall.IsAlive() && thrall.GetDBTableGUIDLow() == ThrallSpawn && CanWatch(player) && !player.GetViewpoint() &&
            player.IsWithinDistInMap(&thrall, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&thrall) && player.InSamePhase(&thrall);
    }
};
}

void AddSC_nordrassil_summit()
{
    new npc_nordrassil_summit_thrall();
    RegisterCreatureAI(npc_nordrassil_summit_camera);
}
