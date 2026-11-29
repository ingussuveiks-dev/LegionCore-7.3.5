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
#include "GossipDef.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

#include <mutex>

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
};

constexpr Branch Branches[] = {
    {42812, 144979, 42752, 26359},
    {44017, 343678, 50738, 26773}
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
        if (!player || option != 0 || me->GetMapId() != MapId || !player->IsAlive() || player->IsMounted() ||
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
        if (branch == std::end(Branches) || player->GetQuestStatus(branch->Quest) != QUEST_STATUS_INCOMPLETE)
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

void AddSC_stranglethorn_vale()
{
    new mob_yenniku();
    using namespace LashtailVision;
    RegisterCreatureAI(npc_lashtail_ritual_priestess);
    RegisterSpellScript(spell_lashtail_vision_hatchling);
    new LashtailVision::player_lashtail_vision();
}
