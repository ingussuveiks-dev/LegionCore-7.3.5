/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* ScriptData
SDName: Stranglethorn_Vale
SD%Complete: 100
SDComment: Quest support: 592
SDCategory: Stranglethorn Vale
EndScriptData */

/* ContentData
mob_yenniku
EndContentData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointManager.h"

#include <map>
#include <mutex>
#include <optional>

/*######
## mob_yenniku
######*/

class mob_yenniku : public CreatureScript
{
public:
    mob_yenniku() : CreatureScript("mob_yenniku") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_yennikuAI (creature);
    }

    struct mob_yennikuAI : public ScriptedAI
    {
        mob_yennikuAI(Creature* creature) : ScriptedAI(creature)
        {
            bReset = false;
        }

        uint32 Reset_Timer;
        bool bReset;

        void Reset()
        {
            Reset_Timer = 0;
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_NONE);
        }

        void SpellHit(Unit* caster, const SpellInfo* spell)
        {
            if (caster->GetTypeId() == TYPEID_PLAYER)
            {
                                                                //Yenniku's Release
                if (!bReset && CAST_PLR(caster)->GetQuestStatus(592) == QUEST_STATUS_INCOMPLETE && spell->Id == 3607)
                {
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_STUN);
                    me->CombatStop();                   //stop combat
                    me->DeleteThreatList();             //unsure of this
                    me->setFaction(83);                 //horde generic

                    bReset = true;
                    Reset_Timer = 60000;
                }
            }
            return;
        }

        void EnterCombat(Unit* /*who*/) {}

        void UpdateAI(uint32 diff)
        {
            if (bReset)
            {
                if (Reset_Timer <= diff)
                {
                    EnterEvadeMode();
                    bReset = false;
                    me->setFaction(28);                     //troll, bloodscalp
                    return;
                }
                else Reset_Timer -= diff;

                if (me->isInCombat() && me->getVictim())
                {
                    if (me->getVictim()->GetTypeId() == TYPEID_PLAYER)
                    {
                        Unit* victim = me->getVictim();
                        if (CAST_PLR(victim)->GetTeam() == HORDE)
                        {
                            me->CombatStop();
                            me->DeleteThreatList();
                        }
                    }
                }
             }

            //Return since we have no target
            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

/*######
##
######*/

namespace LashtailEscape
{
void Begin(Player& player, uint32 quest);
}

namespace LashtailVision
{
constexpr uint32 TeleportIn = 79845;
constexpr uint32 SummonHatchling = 79834;
constexpr uint32 SummonMandokir = 79838;
constexpr uint32 VisionAura = 79821;
constexpr uint32 Hatchling = 42840;
constexpr uint32 Mandokir = 42842;
constexpr uint32 VisionPhase = 234;
constexpr uint32 MapId = 0;
constexpr uint32 RitualTimeout = 5 * MINUTE * IN_MILLISECONDS;
Position const Entrance{-12161.7f, -1818.5f, 94.0228f, 2.99907f};
Position const Route[] = {
    {-12240.8f, -1830.15f, 131.736f},
    {-12197.2f, -1913.19f, 130.684f},
    {-12167.8f, -1927.25f, 153.73f}
};

struct Branch
{
    uint32 Priestess;
    uint32 Spawn;
    uint32 Menu;
    uint32 Quest;
    uint32 EscapeQuest;
};

constexpr Branch Branches[] = {
    {42812, 144979, 42752, 26359, 26362},
    {44017, 343678, 50738, 26773, 26775}
};

enum class Stage { Entry, Boarding, Walking, Outro, Returning };

struct Trip
{
    uint32 Quest;
    Position Origin;
    std::shared_ptr<QuestCancellationReceipt const> Attempt;
    Stage Current = Stage::Entry;
    uint32 Elapsed = 0;
    uint32 RouteIndex = 0;
    ObjectGuid Camera;
    ObjectGuid Guide;
    bool FinishedStory = false;
};

std::unordered_map<ObjectGuid, Trip> Trips;
std::recursive_mutex Lock;

bool Eligible(Player const& player, Trip const& trip)
{
    return player.IsAlive() && player.GetMapId() == MapId && trip.Attempt &&
        !trip.Attempt->load(std::memory_order_acquire) &&
        player.GetQuestStatus(trip.Quest) == QUEST_STATUS_INCOMPLETE;
}

TempSummon* FindActor(Player const& player, ObjectGuid guid, uint32 entry)
{
    auto actor = ObjectAccessor::GetObjectInWorld(guid, static_cast<Creature*>(nullptr));
    auto summon = actor ? actor->ToTempSummon() : nullptr;
    if (!summon || actor->GetGUID() != guid || actor->GetEntry() != entry || actor->GetMapId() != MapId ||
        summon->GetSummonerGUID() != player.GetGUID() || !summon->HasQuestObjectScope())
        return nullptr;
    return summon;
}

void Cleanup(Player& player, Trip& trip)
{
    if (auto camera = FindActor(player, trip.Camera, Hatchling))
    {
        if (player.GetVehicleBase() == camera)
            player.ExitVehicle();
        camera->UnSummon();
    }
    if (auto guide = FindActor(player, trip.Guide, Mandokir))
        guide->UnSummon();
    player.RemoveAurasDueToSpell(VisionAura);
    player.RemoveAurasDueToSpell(SummonHatchling);
    player.RemoveAurasDueToSpell(TeleportIn);
}

void Return(Player& player, Trip& trip, bool finished)
{
    trip.Current = Stage::Returning;
    trip.Elapsed = 0;
    trip.FinishedStory = finished;
    Cleanup(player, trip);
    if (player.GetMapId() == MapId && !player.IsBeingTeleportedFar() && !player.GetVehicle())
        player.NearTeleportTo(trip.Origin, true);
}

TempSummon* PublishActor(Player& player, Trip const& trip, Position const& where, uint32 spell, uint32 entry)
{
    auto info = sSpellMgr->GetSpellInfo(spell);
    auto effect = info ? info->GetEffect(EFFECT_0) : nullptr;
    auto properties = effect ? sSummonPropertiesStore.LookupEntry(effect->MiscValueB) : nullptr;
    if (!effect || effect->MiscValue != int32(entry) || !properties)
        return nullptr;

    auto actor = player.GetMap()->SummonCreature(entry, where, properties, RitualTimeout, &player,
        ObjectGuid::Empty, spell, 0, player.GetGUID());
    if (!actor)
        return nullptr;
    player.BindQuestObject(trip.Quest, actor, false);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    if (entry == Mandokir)
        actor->SetPhaseId({VisionPhase}, true);
    actor->setActive(true);
    return actor;
}

bool Walk(TempSummon& mandokir, uint32 index)
{
    PathGenerator path(&mandokir);
    if (!path.CalculatePath(Route[index]) || path.GetPathType() != PATHFIND_NORMAL)
    {
        TC_LOG_WARN("scripts", "See Raptor: Mandokir could not find a walking path for leg %u (type %u)", index + 1, uint32(path.GetPathType()));
        return false;
    }
    mandokir.GetMotionMaster()->MovePoint(index + 1, Route[index], true, 3.0f);
    return true;
}

void Update(Player& player, uint32 diff)
{
    std::lock_guard<std::recursive_mutex> guard(Lock);
    auto itr = Trips.find(player.GetGUID());
    if (itr == Trips.end())
        return;
    auto& trip = itr->second;
    trip.Elapsed += diff;
    if (trip.Current == Stage::Returning)
    {
        if (player.GetMapId() == MapId && !player.IsBeingTeleported() && player.GetExactDist(&trip.Origin) < 3.0f)
        {
            // A real completed walk and an acknowledged return are both required.
            if (trip.FinishedStory && Eligible(player, trip))
                player.KilledMonsterCredit(Hatchling);
            Trips.erase(itr);
        }
        else if (trip.Elapsed >= 10000)
            Trips.erase(itr);
        return;
    }
    if (!Eligible(player, trip) || trip.Elapsed >= RitualTimeout)
    {
        Return(player, trip, false);
        return;
    }
    if (trip.Current == Stage::Entry)
    {
        if (!player.IsBeingTeleported() && player.GetExactDist(&Entrance) < 3.0f)
        {
            trip.Current = Stage::Boarding;
            trip.Elapsed = 0;
            player.CastSpell(&player, SummonHatchling, true);
        }
        else if (trip.Elapsed >= 8000)
            Return(player, trip, false);
        return;
    }

    auto camera = FindActor(player, trip.Camera, Hatchling);
    if (!camera || !camera->IsAlive() || camera->IsQuestObjectExpired())
    {
        Return(player, trip, false);
        return;
    }
    if (trip.Current == Stage::Boarding)
    {
        if (camera->GetVehicleKit()->GetPassenger(0) == &player && player.GetVehicleBase() == camera)
        {
            camera->CastSpell(&player, VisionAura, true);
            camera->SetPhaseId({VisionPhase}, true);
            auto guide = PublishActor(player, trip, camera->GetPosition(), SummonMandokir, Mandokir);
            if (guide)
                trip.Guide = guide->GetGUID();
            if (!guide || !player.HasAura(VisionAura) || !Walk(*guide, 0))
            {
                Return(player, trip, false);
                return;
            }
            guide->AI()->Talk(0, player.GetGUID());
            camera->GetMotionMaster()->MoveFollow(guide, 1.5f, float(M_PI));
            trip.Current = Stage::Walking;
            trip.Elapsed = 0;
        }
        else if (trip.Elapsed >= 5000)
            Return(player, trip, false);
        return;
    }

    auto guide = FindActor(player, trip.Guide, Mandokir);
    if (player.GetVehicleBase() != camera || !guide || !guide->IsAlive() || !player.HasAura(VisionAura))
    {
        Return(player, trip, false);
        return;
    }
    if (trip.Current == Stage::Outro)
    {
        if (trip.Elapsed >= 6500)
            Return(player, trip, true);
        return;
    }
    if (guide->GetExactDist(&Route[trip.RouteIndex]) > 1.2f || camera->GetExactDist(guide) > 8.0f)
        return;
    if (trip.RouteIndex == 0)
    {
        guide->HandleEmoteCommand(EMOTE_ONESHOT_DANCE);
        guide->AI()->Talk(1, player.GetGUID());
    }
    else if (trip.RouteIndex == 1)
        guide->AI()->Talk(2, player.GetGUID());
    if (++trip.RouteIndex == std::size(Route))
    {
        guide->SetFacingToObject(camera);
        guide->AI()->Talk(3, player.GetGUID());
        trip.Current = Stage::Outro;
        trip.Elapsed = 0;
    }
    else if (!Walk(*guide, trip.RouteIndex))
        Return(player, trip, false);
}

struct npc_lashtail_ritual_priestess : ScriptedAI
{
    explicit npc_lashtail_ritual_priestess(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || option > 1 || me->GetMapId() != MapId || !player->IsAlive() || player->IsMounted() ||
            player->GetVehicle() || player->isInCombat() || player->isInFlight() || player->IsBeingTeleported() ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->InSamePhase(me) || !player->IsWithinLOSInMap(me))
            return;
        auto& gossip = player->PlayerTalkClass->GetGossipMenu();
        if (gossip.GetMenuId() != menu || !gossip.GetItem(option))
            return;
        auto branch = std::find_if(std::begin(Branches), std::end(Branches), [&](Branch const& candidate)
        {
            return menu == candidate.Menu && me->GetEntry() == candidate.Priestess && me->GetDBTableGUIDLow() == candidate.Spawn;
        });
        if (branch == std::end(Branches))
            return;
        if (option == 1)
        {
            LashtailEscape::Begin(*player, branch->EscapeQuest);
            return;
        }
        if (player->GetQuestStatus(branch->Quest) != QUEST_STATUS_INCOMPLETE)
            return;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        if (Trips.count(player->GetGUID()))
            return;
        auto attempt = player->GetQuestCancellationReceipt(branch->Quest);
        if (!attempt || attempt->load(std::memory_order_acquire))
            return;
        Trips.emplace(player->GetGUID(), Trip{branch->Quest, player->GetPosition(), attempt});
        if (player->CastSpell(player, TeleportIn, true) == SPELL_CAST_OK)
            player->CLOSE_GOSSIP_MENU();
        else
            Trips.erase(player->GetGUID());
    }
};

class spell_lashtail_vision_hatchling : public SpellScript
{
    PrepareSpellScript(spell_lashtail_vision_hatchling);

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto player = GetCaster()->ToPlayer();
        auto destination = GetHitDest();
        if (!player || !destination || destination->GetExactDist(&Entrance) >= 1.0f)
            return;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Trips.find(player->GetGUID());
        if (itr == Trips.end() || !Eligible(*player, itr->second) || itr->second.Current != Stage::Boarding ||
            itr->second.Camera || player->GetVehicle() || player->GetExactDist(&Entrance) >= 3.0f)
            return;
        auto camera = PublishActor(*player, itr->second, *destination, SummonHatchling, Hatchling);
        if (!camera || !camera->GetVehicleKit())
        {
            if (camera)
                camera->UnSummon();
            return;
        }
        itr->second.Camera = camera->GetGUID();
        player->EnterVehicle(camera, 0, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_lashtail_vision_hatchling::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class player_lashtail_vision : public PlayerScript
{
public:
    player_lashtail_vision() : PlayerScript("player_lashtail_vision") { }

    void OnUpdate(Player* player, uint32 diff) override { Update(*player, diff); }

    void OnBeforeLogout(Player* player) override { Remove(player, true); }
    void OnMapChanged(Player* player) override { Remove(player, false); }

private:
    static void Remove(Player* player, bool logout)
    {
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Trips.find(player->GetGUID());
        if (itr == Trips.end())
            return;
        if (logout)
            Return(*player, itr->second, false);
        else
            Cleanup(*player, itr->second);
        Trips.erase(itr);
    }
};
}

namespace LashtailEscape
{
constexpr uint32 Phase = 235;
constexpr uint32 MindControl = 79975;
constexpr uint32 HideRider = 80533;
constexpr uint32 Soldier = 42871;
constexpr uint32 TanShang = 42881;
constexpr uint32 Tenjiyu = 42882;
constexpr uint32 Chiyu = 42883;
constexpr uint32 Hexxer = 42884;
constexpr uint32 Mandokir = 42941;
constexpr uint32 TikiBunny = 42922;
constexpr uint32 Food = 58249;
constexpr uint32 Twig = 58250;
constexpr uint32 Skull = 58251;
constexpr uint32 Net = 80074;
constexpr uint32 BiteNet = 80022;
constexpr uint32 LightTiki = 80046;
constexpr uint32 DropSkull = 80049;
constexpr uint32 TwigVisual = 80108;
constexpr uint32 SkullVisual = 80114;
constexpr uint32 Lifetime = 25 * MINUTE * IN_MILLISECONDS;
constexpr uint32 ReboardTimeout = 8000;
constexpr uint32 PatrolPathPrefix = 7000000;
constexpr uint32 PatrolGuids[]{316969, 316970, 316971, 316988, 316989, 317038, 317039, 317040, 317044, 317045, 317046};

struct Checkpoint
{
    uint32 Actor;
    uint32 Summon;
    uint32 Teleport;
};

constexpr Checkpoint Checkpoints[] = {
    {42870, 79952, 80119}, {42930, 80123, 80120}, {42931, 80124, 80121}, {42932, 80125, 80122}
};

enum Formation : uint8
{
    Helpers, Patrols, Sleepers, Tikis, Crushers, Bridges, Finale, FormationCount
};

struct Prop
{
    uint32 Entry;
    Position Spot;
};

Prop const Props[] = {
    {204111, {-12143.2f, -1818.82f, 85.4113f, 3.3685f}},
    {204111, {-12091.9f, -1799.26f, 80.023f, 0.0f}},
    {204111, {-12047.7f, -1755.63f, 56.556f, 0.680677f}},
    {204111, {-11869.8f, -1301.52f, 77.2488f, 0.0f}},
    {204112, {-12127.5f, -1819.03f, 80.5281f, 4.18879f}},
    {204112, {-12054.3f, -1784.55f, 65.8225f, 3.22886f}},
    {204112, {-12064.2f, -1695.88f, 43.6756f, 4.97419f}},
    {204112, {-11891.3f, -1318.66f, 76.781f, 4.57276f}},
    {204113, {-11941.1f, -1641.04f, 42.5345f, 2.82743f}},
    {204113, {-11953.9f, -1532.11f, 39.9584f, 2.82743f}}
};

enum class Stage { Entry, Boarding, Active, Switching, Netted, FinalBoarding, FinalSpeech, Returning };

struct Run
{
    uint32 Quest;
    Position Origin;
    std::shared_ptr<QuestCancellationReceipt const> Attempt;
    Map* CourseMap;
    uint8 CheckpointIndex = 0;
    Stage Current = Stage::Entry;
    uint32 StageTime = 0;
    uint32 TotalTime = 0;
    uint32 CheckTime = 0;
    uint32 OutcomeLine = 0;
    uint32 PendingObjective = 0;
    Position SwitchPosition;
    ObjectGuid Vehicle;
    ObjectGuid Captor;
    ObjectGuid GossipActor;
    std::array<GuidList, FormationCount> Formations;
    GuidList Skulls;
    GuidList Objects;
    std::unordered_map<ObjectGuid, uint32> DistractedUntil;
    std::unordered_map<ObjectGuid, uint32> PatrolRoutes;
    bool Escaped = false;
};

std::unordered_map<ObjectGuid, Run> Runs;
std::recursive_mutex Lock;

bool Eligible(Player const& player, Run const& run)
{
    return player.IsAlive() && player.GetMapId() == LashtailVision::MapId && run.Attempt &&
        !run.Attempt->load(std::memory_order_acquire) && player.GetQuestStatus(run.Quest) == QUEST_STATUS_INCOMPLETE;
}

TempSummon* FindActor(Player const& player, ObjectGuid guid)
{
    auto actor = guid ? ObjectAccessor::GetObjectInWorld(guid, static_cast<Creature*>(nullptr)) : nullptr;
    auto summon = actor ? actor->ToTempSummon() : nullptr;
    return summon && summon->GetMapId() == LashtailVision::MapId && summon->GetSummonerGUID() == player.GetGUID() &&
        summon->HasQuestObjectScope() ? summon : nullptr;
}

Player* GetDriver(Unit* caster)
{
    if (!caster)
        return nullptr;
    if (auto player = caster->ToPlayer())
        return player;
    auto vehicle = caster->GetVehicleKit();
    auto driver = vehicle ? vehicle->GetPassenger(0) : nullptr;
    return driver ? driver->ToPlayer() : nullptr;
}

TempSummon* CurrentVehicle(Player& player, Run const& run)
{
    auto body = FindActor(player, run.Vehicle);
    if (!body || !body->IsAlive() || body->IsQuestObjectExpired() || player.GetVehicleBase() != body ||
        !body->GetVehicleKit() || body->GetVehicleKit()->GetPassenger(0) != &player)
        return nullptr;
    return body;
}

void RemoveItems(Player& player)
{
    for (uint32 item : {Food, Twig, Skull})
        if (auto count = player.GetItemCount(item))
            player.DestroyItemCount(item, count, true);
}

void ClearVehicle(Player& player, Run& run)
{
    if (auto body = FindActor(player, run.Vehicle))
    {
        if (player.GetVehicleBase() == body)
            player.ExitVehicle();
        body->UnSummon();
    }
    run.Vehicle.Clear();
    player.RemoveAurasDueToSpell(HideRider);
    player.RemoveAurasDueToSpell(MindControl);
}

void Cleanup(Player& player, Run& run)
{
    ClearVehicle(player, run);
    for (auto& group : run.Formations)
    {
        for (auto guid : group)
            if (auto actor = FindActor(player, guid))
                actor->UnSummon();
        group.clear();
    }
    for (auto guid : run.Skulls)
        if (auto skull = FindActor(player, guid))
            skull->UnSummon();
    run.Skulls.clear();
    if (auto map = run.CourseMap)
        for (auto guid : run.Objects)
            if (auto object = map->GetGameObject(guid); object && object->HasQuestObjectScope())
                object->Delete();
    run.Objects.clear();
    run.PatrolRoutes.clear();
    RemoveItems(player);
    player.RemoveAurasDueToSpell(TwigVisual);
    player.RemoveAurasDueToSpell(SkullVisual);
    for (auto const& checkpoint : Checkpoints)
        player.RemoveAurasDueToSpell(checkpoint.Teleport);
}

void Return(Player& player, Run& run, bool escaped)
{
    run.Escaped = escaped;
    run.Current = Stage::Returning;
    run.StageTime = 0;
    Cleanup(player, run);
    if (player.GetMapId() == LashtailVision::MapId && !player.IsBeingTeleportedFar() && !player.GetVehicle())
        player.NearTeleportTo(run.Origin, true);
}

TempSummon* Publish(Player& player, Run const& run, uint32 entry, Position const& position,
    SummonPropertiesEntry const* properties, uint32 spell = 0)
{
    auto actor = player.GetMap()->SummonCreature(entry, position, properties, Lifetime, &player,
        ObjectGuid::Empty, spell, 0, player.GetGUID());
    if (!actor)
        return nullptr;
    player.BindQuestObject(run.Quest, actor, false);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    if (!spell)
        actor->SetPhaseId({Phase}, true);
    return actor;
}

bool SpawnProp(Player& player, Run& run, Prop const& prop)
{
    auto map = player.GetMap();
    auto object = std::make_unique<GameObject>();
    float halfAngle = prop.Spot.GetOrientation() / 2.0f;
    G3D::Quat rotation(0.0f, 0.0f, std::sin(halfAngle), std::cos(halfAngle));
    if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), prop.Entry, map,
        player.GetPhaseMask(), prop.Spot, rotation, 100, GO_STATE_READY))
        return false;
    object->SetPhaseId({Phase}, false);
    player.BindQuestObject(run.Quest, object.get());
    if (!object->EnableQuestScopedCollision())
        return false;
    object->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    object->SetSpawnedByDefault(false);
    object->SetRespawnTime(Lifetime / IN_MILLISECONDS);
    if (!map->AddToMap(object.get()))
        return false;
    run.Objects.push_back(object.release()->GetGUID());
    return true;
}

bool PublishCourse(Player& player, Run& run)
{
    auto properties = sSummonPropertiesStore.LookupEntry(64);
    if (!properties)
        return false;
    for (uint8 formation = 0; formation < FormationCount; ++formation)
    {
        auto rows = sObjectMgr->GetSummonGroup(Checkpoints[0].Actor, SUMMONER_TYPE_CREATURE, formation);
        if (!rows || rows->empty())
            return false;
        for (auto const& row : *rows)
        {
            auto actor = Publish(player, run, row.entry, row.pos, properties);
            if (!actor)
                return false;
            run.Formations[formation].push_back(actor->GetGUID());
            if (formation == Sleepers)
            {
                actor->setFaction(35);
                actor->SetStandState(UNIT_STAND_STATE_SLEEP);
                actor->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }
        }
    }
    for (uint8 index = 0; index < std::size(PatrolGuids); ++index)
    {
        auto rows = sObjectMgr->GetSummonGroup(Checkpoints[0].Actor, SUMMONER_TYPE_CREATURE, 10 + index);
        uint32 path = PatrolPathPrefix + PatrolGuids[index];
        if (!rows || rows->size() != 1 || !sWaypointMgr->GetPath(path))
            return false;
        auto const& row = rows->front();
        auto actor = Publish(player, run, row.entry, row.pos, properties);
        if (!actor)
            return false;
        auto group = PatrolGuids[index] == 316988 || PatrolGuids[index] == 316989 ? Bridges : Patrols;
        run.Formations[group].push_back(actor->GetGUID());
        run.PatrolRoutes.emplace(actor->GetGUID(), path);
        actor->GetMotionMaster()->MovePath(path, true);
    }
    return std::all_of(std::begin(Props), std::end(Props), [&](Prop const& prop) { return SpawnProp(player, run, prop); });
}

bool Board(Player& player, Run& run, Position const& where)
{
    auto const& checkpoint = Checkpoints[run.CheckpointIndex];
    auto spell = sSpellMgr->GetSpellInfo(checkpoint.Summon);
    auto effect = spell ? spell->GetEffect(EFFECT_0) : nullptr;
    auto properties = effect ? sSummonPropertiesStore.LookupEntry(effect->MiscValueB) : nullptr;
    if (!effect || effect->MiscValue != int32(checkpoint.Actor) || !properties || properties->ID != 1201)
        return false;
    auto body = Publish(player, run, checkpoint.Actor, where, properties, checkpoint.Summon);
    if (!body || !body->GetVehicleKit())
    {
        if (body)
            body->UnSummon();
        return false;
    }
    run.Vehicle = body->GetGUID();
    run.Current = Stage::Boarding;
    run.StageTime = 0;
    player.EnterVehicle(body, 0, true);
    return true;
}

void Begin(Player& player, uint32 quest)
{
    std::lock_guard<std::recursive_mutex> guard(Lock);
    if (Runs.count(player.GetGUID()) || player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE)
        return;
    auto attempt = player.GetQuestCancellationReceipt(quest);
    if (!attempt || attempt->load(std::memory_order_acquire))
        return;
    Run run{quest, player.GetPosition(), attempt, player.GetMap()};
    for (uint32 objective : {TanShang, Tenjiyu, Chiyu})
    {
        if (!player.GetQuestObjectiveData(quest, objective))
            break;
        ++run.CheckpointIndex;
    }
    RemoveItems(player);
    uint32 teleport = Checkpoints[run.CheckpointIndex].Teleport;
    auto destination = sSpellMgr->GetSpellTargetPosition(teleport);
    if (!destination || destination->target_mapId != LashtailVision::MapId)
        return;
    Runs.emplace(player.GetGUID(), std::move(run));
    if (player.CastSpell(&player, teleport, true) == SPELL_CAST_OK)
        player.CLOSE_GOSSIP_MENU();
    else
        Runs.erase(player.GetGUID());
}

Creature* FindFormationActor(Player const& player, Run const& run, Formation formation, uint32 entry)
{
    for (auto guid : run.Formations[formation])
        if (auto actor = FindActor(player, guid); actor && actor->GetEntry() == entry && actor->IsAlive() && !actor->IsQuestObjectExpired())
            return actor;
    return nullptr;
}

void SetStage(Run& run, Stage stage)
{
    run.Current = stage;
    run.StageTime = 0;
}

void RestartAtCheckpoint(Player& player, Run& run)
{
    Cleanup(player, run);
    run.DistractedUntil.clear();
    run.Captor.Clear();
    run.GossipActor.Clear();
    SetStage(run, Stage::Entry);
    if (player.GetVehicle() || player.CastSpell(&player, Checkpoints[run.CheckpointIndex].Teleport, true) != SPELL_CAST_OK)
        Return(player, run, false);
}

bool Arrived(Player const& player, uint32 spell)
{
    auto destination = sSpellMgr->GetSpellTargetPosition(spell);
    return destination && !player.IsBeingTeleported() && player.GetMapId() == destination->target_mapId &&
        player.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) < 3.0f;
}

void CheckCourse(Player& player, Run& run, TempSummon& body)
{
    if (body.IsInWater())
    {
        RestartAtCheckpoint(player, run);
        return;
    }
    for (auto itr = run.DistractedUntil.begin(); itr != run.DistractedUntil.end();)
    {
        if (run.TotalTime < itr->second)
        {
            ++itr;
            continue;
        }
        if (auto actor = FindActor(player, itr->first))
        {
            actor->GetMotionMaster()->Clear();
            auto route = run.PatrolRoutes.find(itr->first);
            if (route != run.PatrolRoutes.end())
                actor->GetMotionMaster()->MovePath(route->second, true);
            else
                actor->GetMotionMaster()->MoveTargetedHome();
        }
        itr = run.DistractedUntil.erase(itr);
    }
    if (run.CheckpointIndex == 3)
        if (auto hexxer = FindFormationActor(player, run, Finale, Hexxer);
            hexxer && body.GetExactDist(hexxer) < 10.0f && body.IsWithinLOSInMap(hexxer))
        {
            auto mandokir = FindFormationActor(player, run, Finale, Mandokir);
            if (!mandokir)
            {
                Return(player, run, false);
                return;
            }
            SetStage(run, Stage::FinalBoarding);
            body.StopMoving();
            body.SetControlled(true, UNIT_STATE_ROOT);
            hexxer->AddAura(80193, &body);
            mandokir->AddAura(80194, &body);
            return;
        }

    for (Formation formation : {Patrols, Crushers, Bridges})
        for (auto guid : run.Formations[formation])
        {
            auto actor = FindActor(player, guid);
            auto distracted = run.DistractedUntil.find(guid);
            if (!actor || !actor->IsAlive() || (distracted != run.DistractedUntil.end() && run.TotalTime < distracted->second) ||
                body.GetExactDist(actor) > 6.0f || !actor->HasInArc(float(M_PI), &body) || !actor->IsWithinLOSInMap(&body))
                continue;
            run.Captor = guid;
            actor->AI()->Talk(0, player.GetGUID());
            // Only the vehicle seen by this guard may receive its area net.
            if (!actor->AddAura(Net, &body))
            {
                TC_LOG_WARN("scripts", "Be Raptor: guard %u could not net its own hatchling", actor->GetEntry());
                Return(player, run, false);
                return;
            }
            SetStage(run, Stage::Netted);
            return;
        }
}

void Update(Player& player, uint32 diff)
{
    std::lock_guard<std::recursive_mutex> guard(Lock);
    auto itr = Runs.find(player.GetGUID());
    if (itr == Runs.end())
        return;
    auto& run = itr->second;
    run.TotalTime += diff;
    run.StageTime += diff;
    if (run.Current == Stage::Returning)
    {
        if (player.GetMapId() == LashtailVision::MapId && !player.IsBeingTeleported() && player.GetExactDist(&run.Origin) < 3.0f)
        {
            if (run.Escaped && Eligible(player, run))
                player.KilledMonsterCredit(Hexxer);
            Runs.erase(itr);
        }
        else if (run.StageTime >= ReboardTimeout)
            Runs.erase(itr);
        return;
    }
    if (!Eligible(player, run) || run.TotalTime >= Lifetime)
    {
        Return(player, run, false);
        return;
    }

    if (run.Current == Stage::Entry || run.Current == Stage::Switching)
    {
        uint32 teleport = Checkpoints[run.CheckpointIndex].Teleport;
        bool switching = run.Current == Stage::Switching;
        bool ready = switching ? !player.IsBeingTeleported() && !player.GetVehicle() : Arrived(player, teleport);
        if (ready)
        {
            Position const& position = switching ? run.SwitchPosition : player.GetPosition();
            if (!Board(player, run, position))
            {
                TC_LOG_WARN("scripts", "Be Raptor: checkpoint %u failed to publish its native hatchling", run.CheckpointIndex + 1);
                Return(player, run, false);
            }
        }
        else if (run.StageTime >= ReboardTimeout)
            Return(player, run, false);
        return;
    }

    auto body = CurrentVehicle(player, run);
    if (run.Current == Stage::Boarding)
    {
        if (body)
        {
            body->CastSpell(&player, MindControl, true);
            player.CastSpell(&player, HideRider, true);
            body->SetPhaseId({Phase}, true);
            if (!player.HasAura(MindControl) || (run.Formations[Helpers].empty() && !PublishCourse(player, run)))
            {
                TC_LOG_WARN("scripts", "Be Raptor: checkpoint %u could not phase or publish the course", run.CheckpointIndex + 1);
                Return(player, run, false);
                return;
            }
            if (run.PendingObjective)
            {
                auto teacher = FindFormationActor(player, run, Helpers, run.PendingObjective);
                if (run.PendingObjective == Tenjiyu)
                {
                    if (!player.HasItemCount(Food, 1))
                    {
                        Return(player, run, false);
                        return;
                    }
                    player.DestroyItemCount(Food, 1, true);
                    if (teacher)
                        teacher->AI()->Talk(1, player.GetGUID());
                }
                if (teacher)
                    teacher->AI()->Talk(run.PendingObjective == Tenjiyu ? 2 : 0, player.GetGUID());
                player.KilledMonsterCredit(run.PendingObjective);
                run.PendingObjective = 0;
            }
            player.VehicleSpellInitialize();
            SetStage(run, Stage::Active);
        }
        else if (run.StageTime >= ReboardTimeout)
            Return(player, run, false);
        return;
    }
    if (!body || !player.HasAura(MindControl))
    {
        Return(player, run, false);
        return;
    }

    if (run.Current == Stage::Netted)
    {
        if (!body->HasAura(Net) || run.StageTime >= 5000)
            RestartAtCheckpoint(player, run);
        return;
    }
    if (run.Current == Stage::FinalBoarding || run.Current == Stage::FinalSpeech)
    {
        auto hexxer = FindFormationActor(player, run, Finale, Hexxer);
        auto mandokir = FindFormationActor(player, run, Finale, Mandokir);
        auto vehicle = body->GetVehicleKit();
        bool seated = hexxer && mandokir && vehicle->GetPassenger(1) == hexxer && vehicle->GetPassenger(2) == mandokir;
        if (!seated)
        {
            if (!hexxer || !mandokir || run.Current == Stage::FinalSpeech || run.StageTime >= ReboardTimeout)
                Return(player, run, false);
            return;
        }
        if (run.Current == Stage::FinalBoarding)
        {
            run.OutcomeLine = 0;
            SetStage(run, Stage::FinalSpeech);
        }
        constexpr uint32 Times[]{0, 3500, 7000, 10500, 13000, 16500, 19000, 23000, 28000, 33000};
        constexpr uint8 Speakers[]{0, 0, 0, 1, 0, 1, 1, 0, 0};
        constexpr uint8 Groups[]{0, 1, 2, 0, 3, 1, 2, 4, 5};
        if (run.StageTime >= Times[run.OutcomeLine])
        {
            if (run.OutcomeLine == std::size(Speakers))
                Return(player, run, true);
            else
            {
                auto speaker = Speakers[run.OutcomeLine] ? mandokir : hexxer;
                speaker->AI()->Talk(Groups[run.OutcomeLine], player.GetGUID());
                ++run.OutcomeLine;
            }
        }
        return;
    }
    run.CheckTime += diff;
    if (run.CheckTime >= 250)
    {
        run.CheckTime = 0;
        CheckCourse(player, run, *body);
    }
}

bool NearActor(TempSummon const& body, WorldObject const& actor, float range)
{
    return body.GetExactDist(&actor) <= range && body.InSamePhase(&actor) && body.IsWithinLOSInMap(&actor) &&
        !actor.IsQuestObjectExpired();
}

struct npc_lashtail_escape_raptor : ScriptedAI
{
    explicit npc_lashtail_escape_raptor(Creature* creature) : ScriptedAI(creature) { }

    void sGossipHello(Player* player) override
    {
        if (!player)
            return;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player->GetGUID());
        if (itr == Runs.end() || !Eligible(*player, itr->second) || itr->second.Current != Stage::Active)
            return;
        auto& run = itr->second;
        auto body = CurrentVehicle(*player, run);
        if (!body || !NearActor(*body, *me, INTERACTION_DISTANCE) || FindActor(*player, me->GetGUID()) != me)
            return;
        if (me->GetEntry() == Soldier)
        {
            auto const& sleepers = run.Formations[Sleepers];
            if (run.CheckpointIndex == 1 && !player->HasItemCount(Food, 1) &&
                std::find(sleepers.begin(), sleepers.end(), me->GetGUID()) != sleepers.end() &&
                me->getStandState() == UNIT_STAND_STATE_SLEEP)
                player->CastSpell(player, 80080, true);
            player->CLOSE_GOSSIP_MENU();
        }
        else
            run.GossipActor = me->GetGUID();
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || menu != me->GetCreatureTemplate()->GossipMenuId ||
            menu != player->PlayerTalkClass->GetGossipMenu().GetMenuId() || !player->PlayerTalkClass->GetGossipMenu().GetItem(option))
            return;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player->GetGUID());
        if (itr == Runs.end() || !Eligible(*player, itr->second) || itr->second.Current != Stage::Active)
            return;
        auto& run = itr->second;
        auto body = CurrentVehicle(*player, run);
        if (!body || run.GossipActor != me->GetGUID() || FindActor(*player, me->GetGUID()) != me ||
            !NearActor(*body, *me, INTERACTION_DISTANCE))
            return;
        run.GossipActor.Clear();
        player->CLOSE_GOSSIP_MENU();
        uint32 const objective[]{TanShang, Tenjiyu, Chiyu};
        if (me->GetEntry() == Tenjiyu && run.CheckpointIndex == 1 && option == 0)
        {
            me->AI()->Talk(0, player->GetGUID());
            return;
        }
        if (run.CheckpointIndex >= std::size(objective) || me->GetEntry() != objective[run.CheckpointIndex] ||
            (me->GetEntry() == Tenjiyu ? option != 1 || !player->HasItemCount(Food, 1) : option != 0))
            return;
        run.SwitchPosition = body->GetPosition();
        run.PendingObjective = me->GetEntry();
        ++run.CheckpointIndex;
        ClearVehicle(*player, run);
        SetStage(run, Stage::Switching);
    }
};

struct go_lashtail_escape_supply : GameObjectAI
{
    explicit go_lashtail_escape_supply(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (!go->HasQuestObjectScope())
            return false;
        if (!player)
            return true;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player->GetGUID());
        if (itr == Runs.end() || !Eligible(*player, itr->second) || itr->second.Current != Stage::Active)
            return true;
        auto& run = itr->second;
        auto body = CurrentVehicle(*player, run);
        bool brazier = go->GetEntry() == 204111;
        uint32 item = brazier ? Twig : Skull;
        if (!body || !go->isSpawned() || run.CheckpointIndex < (brazier ? 2 : 3) || player->HasItemCount(item, 1) ||
            std::find(run.Objects.begin(), run.Objects.end(), go->GetGUID()) == run.Objects.end() ||
            !body->InSamePhase(go) || body->GetExactDist(go) > go->GetInteractionDistance())
            return true;

        // A skullpile's model can enclose its own click point. Other models
        // must still block interaction, and the clicked pile stays solid.
        DynamicTreeCallback collision;
        collision.filter = [target = go](GameObject const* model) { return model != target; };
        Position from = body->GetHitSpherePointFor(go->GetPosition());
        Position to = go->GetHitSpherePointFor(body->GetPosition());
        if (!body->GetMap()->isInLineOfSight(from.GetPositionX(), from.GetPositionY(), from.GetPositionZ() + 2.0f,
            to.GetPositionX(), to.GetPositionY(), to.GetPositionZ() + 2.0f, body->GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &collision, body))
            return true;
        player->CastSpell(player, brazier ? 80083 : 80111, true);
        if (player->HasItemCount(item, 1))
            body->CastSpell(body, brazier ? TwigVisual : SkullVisual, true);
        return true;
    }
};

Creature* FindTiki(Player const& player, Run const& run, TempSummon& body)
{
    Creature* nearest = nullptr;
    auto map = player.FindMap();
    if (!map)
        return nullptr;
    for (auto guid : run.Formations[Tikis])
        if (auto tiki = FindActor(player, guid); tiki && NearActor(body, *tiki, 10.0f) &&
            (!nearest || body.GetExactDist(tiki) < body.GetExactDist(nearest)))
            for (auto objectGuid : run.Objects)
                if (auto object = map->GetGameObject(objectGuid); object && object->GetEntry() == 204112 &&
                    !object->IsQuestObjectExpired() && tiki->GetExactDist(object) < 2.0f)
                {
                    nearest = tiki;
                    break;
                }
    return nearest;
}

void Distract(Player& player, Run& run, Creature& decoy, bool fire)
{
    for (Formation formation : {Patrols, Crushers, Bridges})
        for (auto guid : run.Formations[formation])
        {
            auto actor = FindActor(player, guid);
            if (!actor || !NearActor(*actor, decoy, fire ? 28.0f : 8.0f) || (!fire && formation != Bridges))
                continue;
            run.DistractedUntil[guid] = run.TotalTime + (fire ? 14000 : 8000);
            if (fire)
            {
                actor->AI()->Talk(1, player.GetGUID());
                actor->GetMotionMaster()->Clear();
                actor->GetMotionMaster()->MoveFollow(&decoy, 2.5f, float(M_PI));
            }
            else
            {
                actor->GetMotionMaster()->Clear();
                actor->StopMoving();
                actor->AI()->Talk(2, player.GetGUID());
                actor->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
            }
        }
}

class spell_lashtail_escape_ability : public SpellScript
{
    PrepareSpellScript(spell_lashtail_escape_ability);

    SpellCastResult Check()
    {
        auto player = GetDriver(GetCaster());
        if (!player)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player->GetGUID());
        if (itr == Runs.end() || !Eligible(*player, itr->second))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        auto& run = itr->second;
        auto body = CurrentVehicle(*player, run);
        // Some native buttons, including Light Tiki Fire, are cast by the
        // charmer. Resolve them back to the same acknowledged driver seat.
        Unit* expectedCaster = GetSpellInfo()->HasAttribute(SPELL_ATTR6_CAST_BY_CHARMER) ? static_cast<Unit*>(player) : body;
        if (!body || player->GetUnitBeingMoved() != body || GetCaster() != expectedCaster)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        switch (GetSpellInfo()->Id)
        {
            case BiteNet:
                if (run.CheckpointIndex >= 1 && run.Current == Stage::Netted)
                    return SPELL_CAST_OK;
                break;
            case LightTiki:
                if (run.Current == Stage::Active && run.CheckpointIndex >= 2 && player->HasItemCount(Twig, 1) && FindTiki(*player, run, *body))
                    return SPELL_CAST_OK;
                break;
            case DropSkull:
                if (run.Current == Stage::Active && run.CheckpointIndex == 3 && player->HasItemCount(Skull, 1))
                    return SPELL_CAST_OK;
                break;
        }
        return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Suppress(SpellEffIndex effect) { PreventHitDefaultEffect(effect); }

    void Cast()
    {
        if (Check() != SPELL_CAST_OK)
            return;
        auto& player = *GetDriver(GetCaster());
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player.GetGUID());
        if (itr == Runs.end())
            return;
        auto& run = itr->second;
        auto body = CurrentVehicle(player, run);
        if (!body)
            return;
        if (GetSpellInfo()->Id == BiteNet)
        {
            body->RemoveAurasDueToSpell(Net);
            if (run.Captor)
                run.DistractedUntil[run.Captor] = run.TotalTime + 6500;
            run.Captor.Clear();
            SetStage(run, Stage::Active);
        }
        else if (GetSpellInfo()->Id == LightTiki)
        {
            if (auto tiki = FindTiki(player, run, *body))
            {
                player.DestroyItemCount(Twig, 1, true);
                player.RemoveAurasDueToSpell(TwigVisual);
                body->RemoveAurasDueToSpell(TwigVisual);
                tiki->AddAura(LightTiki, tiki);
                Distract(player, run, *tiki, true);
            }
        }
        else if (auto properties = sSummonPropertiesStore.LookupEntry(64))
        {
            auto skull = Publish(player, run, 42927, body->GetPosition(), properties, DropSkull);
            if (skull && SpawnProp(player, run, {204114, body->GetPosition()}))
            {
                run.Skulls.push_back(skull->GetGUID());
                skull->SetPhaseId({Phase}, true);
                player.DestroyItemCount(Skull, 1, true);
                player.RemoveAurasDueToSpell(SkullVisual);
                body->RemoveAurasDueToSpell(SkullVisual);
                Distract(player, run, *skull, false);
                skull->DespawnOrUnsummon(8000);
                if (auto object = player.GetMap()->GetGameObject(run.Objects.back()))
                    object->SetRespawnTime(8);
            }
            else if (skull)
                skull->UnSummon();
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lashtail_escape_ability::Check);
        OnEffectHit += SpellEffectFn(spell_lashtail_escape_ability::Suppress, EFFECT_ALL, SPELL_EFFECT_ANY);
        OnEffectHitTarget += SpellEffectFn(spell_lashtail_escape_ability::Suppress, EFFECT_ALL, SPELL_EFFECT_ANY);
        AfterCast += SpellCastFn(spell_lashtail_escape_ability::Cast);
    }
};

class player_lashtail_escape : public PlayerScript
{
public:
    player_lashtail_escape() : PlayerScript("player_lashtail_escape") { }
    void OnUpdate(Player* player, uint32 diff) override { Update(*player, diff); }
    void OnBeforeLogout(Player* player) override { Remove(*player, true); }
    void OnMapChanged(Player* player) override { Remove(*player, false); }

private:
    static void Remove(Player& player, bool logout)
    {
        std::lock_guard<std::recursive_mutex> guard(Lock);
        auto itr = Runs.find(player.GetGUID());
        if (itr == Runs.end())
            return;
        if (logout)
            Return(player, itr->second, false);
        else
            Cleanup(player, itr->second);
        Runs.erase(itr);
    }
};
}

namespace
{
constexpr uint32 AllianceHunterRevenge = 29115;
constexpr uint32 HordeHunterRevenge = 29227;
constexpr uint64 MautiDecoySpawn = 5234900;
constexpr uint32 MautiChaseSpell = 96747;
constexpr uint32 BwembaEntry = 52234;
constexpr uint32 BwembaSummon = 96591;
constexpr uint32 MautiEntry = 52372;
constexpr uint64 MautiLairSpawn = 5237200;
constexpr uint32 KilnaraApparition = 52390;
constexpr uint32 LairCredit = 52911;
constexpr uint32 InspectionCredit = 52384;

uint32 HunterRevengeFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceHunterRevenge : HordeHunterRevenge;
}

uint32 MautiQuestFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? 29120 : 29230;
}

Creature* FindBwemba(Player& player)
{
    for (auto const& guid : *player.GetSummonList(BwembaEntry))
        if (auto spirit = ObjectAccessor::GetCreature(player, guid); spirit && spirit->IsInWorld() && spirit->IsAlive())
            if (auto summon = spirit->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID())
                return spirit;
    return nullptr;
}

bool AtMautiLair(Player const& player, Creature const& mauti, float range)
{
    return player.IsInWorld() && player.IsAlive() && !player.isGameMaster() && player.InSamePhase(&mauti) &&
        player.IsWithinDistInMap(&mauti, range) && player.IsWithinLOSInMap(&mauti);
}

Creature* BwembaAtLair(Player& player, Creature const& mauti)
{
    auto spirit = FindBwemba(player);
    return spirit && spirit->IsWithinDistInMap(&mauti, 20.0f) && player.InSamePhase(spirit) ? spirit : nullptr;
}

Creature* RecoverBwemba(Player& player, Creature const& mauti)
{
    if (!FindBwemba(player))
    {
        // The native aura can survive briefly after the follower disappeared.
        player.RemoveAurasDueToSpell(BwembaSummon);
        player.CastSpell(&player, BwembaSummon, true);
    }
    return BwembaAtLair(player, mauti);
}

struct npc_stranglethorn_mauti_decoy : public SmartAI
{
    explicit npc_stranglethorn_mauti_decoy(Creature* creature) : SmartAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        return !IsPlacedDecoy() || Eligible(target->GetCharmerOrOwnerPlayerOrPlayerItself());
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (IsPlacedDecoy() && !Eligible(attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr))
        {
            damage = 0;
            return;
        }
        SmartAI::DamageTaken(attacker, damage, type);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        auto player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!IsPlacedDecoy() || !Eligible(player))
            return;

        CompleteRevenge(*player);
        if (Group* group = player->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (auto member = reference->getSource(); member && member != player && Eligible(member))
                    CompleteRevenge(*member);
    }

private:
    bool IsPlacedDecoy() const
    {
        return me->GetMapId() == 0 && me->GetDBTableGUIDLow() == MautiDecoySpawn;
    }

    bool Eligible(Player const* player) const
    {
        return player && player->IsInWorld() && !player->GetCorpse() && !player->isGameMaster() &&
            player->InSamePhase(me) && player->IsAtGroupRewardDistance(me) &&
            player->GetQuestStatus(HunterRevengeFor(*player)) == QUEST_STATUS_INCOMPLETE;
    }

    void CompleteRevenge(Player& player)
    {
        uint32 const quest = HunterRevengeFor(player);
        // The real decoy death is the original objective-free quest's event.
        auto info = sQuestDataStore->GetQuestTemplate(quest);
        if (!info || !info->GetObjectives().empty())
            return;
        player.CompleteQuest(quest);
        if (player.IsAlive() && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            player.CastSpell(&player, MautiChaseSpell, true);
    }
};

class spell_stranglethorn_mauti_trail_offer : public SpellScript
{
    PrepareSpellScript(spell_stranglethorn_mauti_trail_offer);

    void SelectRecipient(WorldObject*& target)
    {
        // The original effects address the caster's master. A self-cast from
        // the actual quest reward has no master and needs the rewarded player.
        if (!target)
            if (auto player = GetCaster()->ToPlayer(); player && player->GetQuestRewardStatus(HunterRevengeFor(*player)))
                target = player;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_stranglethorn_mauti_trail_offer::SelectRecipient, EFFECT_ALL, TARGET_UNIT_MASTER);
    }
};

struct npc_stranglethorn_mauti_apparition : public SmartAI
{
    explicit npc_stranglethorn_mauti_apparition(Creature* creature) : SmartAI(creature) { }

    void AttachToCorpse(Creature const& body)
    {
        _corpse = body.GetGUID();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!GetParticipants())
        {
            me->DespawnOrUnsummon();
            return;
        }
        SmartAI::UpdateAI(diff);
    }

    void SetData(uint32 id, uint32 value) override
    {
        auto participants = GetParticipants();
        if (!participants)
            return;
        auto [owner, bwemba] = *participants;
        if (id == InspectionCredit && value == 1)
        {
            if (owner->GetQuestStatus(MautiQuestFor(*owner)) == QUEST_STATUS_INCOMPLETE)
                owner->KilledMonsterCredit(InspectionCredit);
            return;
        }
        if (value == BwembaEntry || value == KilnaraApparition)
            sCreatureTextMgr->SendChat(value == BwembaEntry ? bwemba : me, uint8(id), owner->GetGUID(),
                CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

private:
    std::optional<std::pair<Player*, Creature*>> GetParticipants() const
    {
        auto body = ObjectAccessor::GetCreature(*me, _corpse);
        auto apparition = me->ToTempSummon();
        auto summoner = apparition ? apparition->GetSummoner() : nullptr;
        auto owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!body || body->GetDBTableGUIDLow() != MautiLairSpawn || body->getDeathState() != CORPSE ||
            !owner || me->IsQuestObjectExpired() || !me->CanTargetQuestObject(owner) || !AtMautiLair(*owner, *body, 20.0f))
            return {};
        if (auto bwemba = BwembaAtLair(*owner, *body))
            return std::pair{owner, bwemba};
        return {};
    }

    ObjectGuid _corpse;
};

struct npc_stranglethorn_mauti_lair : public SmartAI
{
    explicit npc_stranglethorn_mauti_lair(Creature* creature) : SmartAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        return !IsPlacedMauti() || CanHunt(target->GetCharmerOrOwnerPlayerOrPlayerItself());
    }

    void Reset() override
    {
        _inspections.clear();
        _check = 0;
        SmartAI::Reset();
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (IsPlacedMauti() && !CanHunt(attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr))
        {
            damage = 0;
            return;
        }
        SmartAI::DamageTaken(attacker, damage, type);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!IsPlacedMauti() || !CheckDue(diff))
            return;
        std::list<Player*> visitors;
        me->GetPlayerListInGrid(visitors, 20.0f);
        for (auto player : visitors)
            DiscoverLair(*player);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        auto player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!IsPlacedMauti() || !CanHunt(player))
            return;
        RememberDeath(*player);
        if (Group* group = player->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (auto member = reference->getSource(); member && member != player && member->IsInWorld() &&
                    !member->GetCorpse() && !member->isGameMaster() && member->InSamePhase(me) &&
                    member->IsAtGroupRewardDistance(me) && member->GetQuestStatus(MautiQuestFor(*member)) == QUEST_STATUS_INCOMPLETE)
                    RememberDeath(*member);
        _check = 0;
    }

    void UpdateCorpseAI(uint32 diff) override
    {
        if (_inspections.empty() || !CheckDue(diff))
            return;
        for (auto itr = _inspections.begin(); itr != _inspections.end();)
        {
            auto player = ObjectAccessor::GetPlayer(*me, itr->first);
            auto const& receipt = itr->second.Receipt;
            if (!receipt || receipt->load() || (player && player->GetQuestStatus(MautiQuestFor(*player)) != QUEST_STATUS_INCOMPLETE))
            {
                itr = _inspections.erase(itr);
                continue;
            }
            if (player && player->GetQuestCancellationReceipt(MautiQuestFor(*player)) == receipt &&
                AtMautiLair(*player, *me, 20.0f) && itr->second.Failures < 3 &&
                !ObjectAccessor::GetCreature(*me, itr->second.Apparition) &&
                RecoverBwemba(*player, *me))
            {
                itr->second.Apparition = StartInspection(*player);
                if (itr->second.Apparition.IsEmpty() && ++itr->second.Failures == 3)
                    TC_LOG_WARN("scripts", "Mauti: failed to publish Kilnara's inspection three times for player %u", player->GetGUIDLow());
            }
            ++itr;
        }
    }

private:
    struct Inspection
    {
        std::shared_ptr<QuestCancellationReceipt const> Receipt;
        ObjectGuid Apparition;
        uint8 Failures = 0;
    };

    bool IsPlacedMauti() const
    {
        return me->GetMapId() == 0 && me->GetDBTableGUIDLow() == MautiLairSpawn;
    }

    bool CheckDue(uint32 diff)
    {
        if (_check > diff)
        {
            _check -= diff;
            return false;
        }
        _check = 1000;
        return true;
    }

    bool CanHunt(Player const* player) const
    {
        return player && AtMautiLair(*player, *me, 50.0f) &&
            player->GetQuestStatus(MautiQuestFor(*player)) == QUEST_STATUS_INCOMPLETE;
    }

    void DiscoverLair(Player& player)
    {
        if (!AtMautiLair(player, *me, 20.0f) || player.GetQuestRewardStatus(MautiQuestFor(player)))
            return;
        uint32 const first = player.GetTeam() == ALLIANCE ? 29116 : 29228;
        uint32 const alternate = player.GetTeam() == ALLIANCE ? 29118 : 29229;
        auto const firstStatus = player.GetQuestStatus(first);
        auto const alternateStatus = player.GetQuestStatus(alternate);
        if (firstStatus == QUEST_STATUS_NONE && alternateStatus == QUEST_STATUS_NONE)
            return;
        if (RecoverBwemba(player, *me) && (firstStatus == QUEST_STATUS_INCOMPLETE || alternateStatus == QUEST_STATUS_INCOMPLETE))
            player.KilledMonsterCredit(LairCredit);
    }

    void RememberDeath(Player& player)
    {
        _inspections.emplace(player.GetGUID(), Inspection{player.GetQuestCancellationReceipt(MautiQuestFor(player)), {}});
    }

    ObjectGuid StartInspection(Player& player)
    {
        auto apparition = std::make_unique<TempSummon>(nullptr, &player, false);
        auto const site = me->GetPosition();
        auto map = me->GetMap();
        if (!apparition->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
            me->GetPhaseMask(), KilnaraApparition, 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(),
            site.GetPositionZ(), site.GetAngle(&player)))
            return {};
        apparition->SetPhaseId(me->GetPhases(), false);
        apparition->AddPlayerInPersonnalVisibilityList(player.GetGUID());
        player.BindQuestObject(MautiQuestFor(player), apparition.get());
        apparition->SetReactState(REACT_PASSIVE);
        apparition->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        apparition->InitStats(30000);
        if (!map->AddToMap(static_cast<Creature*>(apparition.get())))
            return {};
        apparition->InitSummon();
        auto published = apparition.release();
        if (auto ai = dynamic_cast<npc_stranglethorn_mauti_apparition*>(published->AI()))
        {
            ai->AttachToCorpse(*me);
            return published->GetGUID();
        }
        published->DespawnOrUnsummon();
        TC_LOG_WARN("scripts", "Mauti: the original apparition did not initialize its inspection script");
        return {};
    }

    std::map<ObjectGuid, Inspection> _inspections;
    uint32 _check = 0;
};
}

void AddSC_stranglethorn_vale()
{
    new mob_yenniku();
    using namespace LashtailVision;
    RegisterCreatureAI(npc_lashtail_ritual_priestess);
    RegisterSpellScript(spell_lashtail_vision_hatchling);
    new LashtailVision::player_lashtail_vision();
    using namespace LashtailEscape;
    RegisterCreatureAI(npc_lashtail_escape_raptor);
    RegisterGameObjectAI(go_lashtail_escape_supply);
    RegisterSpellScript(spell_lashtail_escape_ability);
    new player_lashtail_escape();
    RegisterCreatureAI(npc_stranglethorn_mauti_decoy);
    RegisterSpellScript(spell_stranglethorn_mauti_trail_offer);
    RegisterCreatureAI(npc_stranglethorn_mauti_lair);
    RegisterCreatureAI(npc_stranglethorn_mauti_apparition);
}
