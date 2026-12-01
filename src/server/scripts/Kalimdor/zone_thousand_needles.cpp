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
SDName: Thousand Needles
SD%Complete: 0
SDComment: Support for Quest:
SDCategory: Thousand Needles
EndScriptData */

/* ContentData
EndContentData */

#include "GameObjectAI.h"
#include "Group.h"
#include "Map.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PirateAccuracy.h"
#include "ScriptMgr.h"
#include "CombatAI.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 Horn = 203248;
constexpr uint32 HornSpawn = 40937;
constexpr uint32 HornArea = 5027;
constexpr uint32 Whrrrl = 41334;
constexpr uint32 WhrrrlLightning = 77435;
constexpr uint32 AllianceQuest = 25813;
constexpr uint32 HordeQuest = 25814;
constexpr uint32 LandingPoint = 1;
constexpr uint32 EncounterDuration = 120000;
constexpr uint32 TonyTwoTusk = 40958;
constexpr uint32 TonyTwoTuskSpawn = 141130;
Position const WhrrrlLanding{-5329.81f, -4372.95f, 122.773f, 3.0f};

struct npc_holdfast_tony_two_tusk : AggressorAI
{
    explicit npc_holdfast_tony_two_tusk(Creature* creature) : AggressorAI(creature) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!damage || !attacker || attacker->IsPlayer() || !attacker->IsControlledByPlayer() || me->hasLootRecipient() ||
            me->GetEntry() != TonyTwoTusk || me->GetMapId() != 1 || me->GetDBTableGUIDLow() != TonyTwoTuskSpawn)
            return;

        Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner)
            if (Unit* controller = attacker->GetAnyOwner())
                owner = controller->GetCharmerOrOwnerPlayerOrPlayerItself();

        // Establish the ordinary tap before a pet's first hit can also be lethal.
        if (owner && owner->IsInWorld() && owner->GetMap() == me->GetMap())
            me->SetLootRecipient(owner);
    }
};

uint32 ActiveHornQuest(Player const& player)
{
    for (uint32 quest : {AllianceQuest, HordeQuest})
        if (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return quest;
    return 0;
}

struct npc_thousand_needles_whrrrl : SmartAI
{
    explicit npc_thousand_needles_whrrrl(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!me->HasQuestObjectScope())
        {
            SmartAI::IsSummonedBy(summoner);
            return;
        }

        _landingTimeout = 10000;
        me->GetMotionMaster()->MoveLand(LandingPoint, me->GetHomePosition());
        me->CastSpell(me, WhrrrlLightning, true);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        SmartAI::MovementInform(type, point);
        Position const landing = me->GetHomePosition();
        if (!_landingTimeout || type != EFFECT_MOTION_TYPE || point != LandingPoint ||
            me->IsQuestObjectExpired() || me->GetExactDist(&landing) > 2.0f)
            return;

        _landingTimeout = 0;
        auto* summon = me->ToTempSummon();
        Player* owner = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        if (!owner || !owner->IsAlive() || !ActiveHornQuest(*owner))
        {
            me->DespawnOrUnsummon();
            return;
        }
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        SmartAI::IsSummonedBy(owner);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_landingTimeout)
        {
            SmartAI::UpdateAI(diff);
            return;
        }
        if (_landingTimeout > diff)
        {
            _landingTimeout -= diff;
            return;
        }
        _landingTimeout = 0;
        TC_LOG_ERROR("scripts", "Go Blow that Horn: Whrrrl did not reach the landing point");
        me->DespawnOrUnsummon();
    }

private:
    uint32 _landingTimeout = 0;
};

struct go_thousand_needles_horn : GameObjectAI
{
    explicit go_thousand_needles_horn(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        uint32 const quest = ActiveHornQuest(*player);
        if (!quest || !player->IsAlive() || player->IsSpectator() || _whrrrl || go->GetEntry() != Horn ||
            go->GetMapId() != 1 || go->GetAreaId() != HornArea || go->GetDBTableGUIDLow() != HornSpawn ||
            go->getLootState() != GO_READY || !go->isSpawned() || go->GetGOInfo()->GetLockId() != 1690 ||
            go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player))
            return true;

        Position landing = WhrrrlLanding;
        float const height = go->GetHeight(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ() + 4.0f, true, 12.0f);
        if (!std::isfinite(height) || std::abs(height - landing.GetPositionZ()) > 6.0f)
        {
            TC_LOG_ERROR("scripts", "Go Blow that Horn: no supporting ground at Whrrrl's landing point");
            return true;
        }
        landing.m_positionZ = height;
        Position start = landing;
        start.m_positionZ += 24.0f;
        Map* map = go->GetMap();
        auto spirit = std::make_unique<TempSummon>(nullptr, player, false);
        if (!spirit->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, go->GetPhaseMask(), Whrrrl,
            0, 0, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation()))
        {
            TC_LOG_ERROR("scripts", "Go Blow that Horn: could not create Whrrrl");
            return true;
        }
        spirit->SetPhaseId(go->GetPhases(), false);
        spirit->SetHomePosition(landing);
        player->BindQuestObject(quest, spirit.get(), false);
        if (Group* group = player->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (Player* member = reference->getSource(); member && member != player && member->IsInMap(go) &&
                    member->InSamePhase(go) && ActiveHornQuest(*member) && member->IsAtGroupRewardDistance(go))
                    spirit->AddPlayerInPersonnalVisibilityList(member->GetGUID());
        spirit->InitStats(EncounterDuration);
        spirit->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        spirit->SetReactState(REACT_PASSIVE);
        spirit->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        spirit->SetCanFly(true);
        spirit->SetDisableGravity(true);
        if (!map->AddToMap(static_cast<Creature*>(spirit.get())))
        {
            TC_LOG_ERROR("scripts", "Go Blow that Horn: could not publish Whrrrl");
            return true;
        }
        auto* published = spirit.release();
        _whrrrl = published->GetGUID();
        published->InitSummon();
        return false;
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!_whrrrl)
            return;
        Creature const* spirit = ObjectAccessor::GetCreature(*go, _whrrrl);
        if (spirit && spirit->IsAlive() && !spirit->IsQuestObjectExpired())
            return;

        _whrrrl.Clear();
        go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
        go->SetGoState(GO_STATE_READY);
        go->SetLootState(GO_READY);
    }

private:
    ObjectGuid _whrrrl;
};

constexpr uint32 RiverBoatOption = GOSSIP_ACTION_INFO_DEF + 1;
using PirateAccuracy::BoatZ;
// The route follows the water around the Speedbarge. Fire anchors use the
// extracted deck and pontoon heights at the marked X/Y, including upper decks.
Movement::PointsArray const RiverBoatRoute{
    {-6117.0f,-3892.0f,BoatZ}, {-6095.0f,-3912.0f,BoatZ}, {-6066.0f,-3871.0f,BoatZ},
    {-6062.0f,-3823.0f,BoatZ}, {-6072.0f,-3773.0f,BoatZ}, {-6116.0f,-3747.0f,BoatZ},
    {-6168.0f,-3751.0f,BoatZ}, {-6219.0f,-3781.0f,BoatZ}, {-6238.0f,-3830.0f,BoatZ},
    {-6229.0f,-3875.0f,BoatZ}, {-6208.0f,-3918.0f,BoatZ}, {-6160.0f,-3932.0f,BoatZ},
    {-6122.0f,-3916.0f,BoatZ}
};

Position const SpeedbargeFires[] = {
    {-6110.0f,-3880.0f,6.203f}, {-6120.0f,-3890.0f,6.192f}, {-6130.0f,-3890.0f,7.368f},
    {-6150.0f,-3890.0f,7.700f}, {-6160.0f,-3890.0f,4.906f}, {-6170.0f,-3890.0f,6.728f},
    {-6180.0f,-3880.0f,4.933f}, {-6190.0f,-3850.0f,20.034f}, {-6180.0f,-3830.0f,16.320f},
    {-6180.0f,-3800.0f,10.971f}, {-6170.0f,-3790.0f,29.416f}, {-6160.0f,-3790.0f,17.857f},
    {-6130.0f,-3800.0f,26.012f}, {-6120.0f,-3790.0f,25.805f}, {-6100.0f,-3820.0f,8.075f},
    {-6100.0f,-3830.0f,6.300f}, {-6100.0f,-3840.0f,6.227f}, {-6100.0f,-3850.0f,6.192f},
    {-6090.0f,-3860.0f,6.192f}, {-6100.0f,-3870.0f,11.135f}
};

// The fire cannon points away from the barge. The attackers approach from
// the outside of its patrol, at the same waterline as the existing rowboats.
Position const SouthseaApproaches[] = {
    {-6074,-3930,BoatZ}, {-6049,-3912,BoatZ}, {-6030,-3883,BoatZ}, {-6030,-3850,BoatZ},
    {-6027,-3817,BoatZ}, {-6038,-3783,BoatZ}, {-6060,-3744,BoatZ}, {-6090,-3720,BoatZ},
    {-6132,-3718,BoatZ}, {-6170,-3725,BoatZ}, {-6212,-3743,BoatZ}, {-6247,-3767,BoatZ},
    {-6265,-3802,BoatZ}, {-6268,-3840,BoatZ}, {-6260,-3874,BoatZ}, {-6244,-3910,BoatZ},
    {-6226,-3940,BoatZ}, {-6201,-3964,BoatZ}, {-6174,-3957,BoatZ}, {-6145,-3955,BoatZ}
};

class npc_pirate_accuracy_guide : public CreatureScript
{
public:
    npc_pirate_accuracy_guide() : CreatureScript("npc_pirate_accuracy_guide") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!PirateAccuracy::CanLaunch(*player, *creature))
            return false;
        uint32 const menu = PirateAccuracy::GetGuide(*player).Menu;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(menu);
        player->ADD_GOSSIP_ITEM_DB(menu, 0, GOSSIP_SENDER_MAIN, RiverBoatOption);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(menu, creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != RiverBoatOption)
            return false;
        if (PirateAccuracy::CanLaunch(*player, *creature))
        {
            player->CLOSE_GOSSIP_MENU();
            uint32 const spell = PirateAccuracy::GetCircleQuest(*player) ? PirateAccuracy::CircleLaunch : PirateAccuracy::Launch;
            player->CastSpell(creature, spell, true);
        }
        return true;
    }
};

struct npc_pirate_accuracy_boat : ScriptedAI
{
    explicit npc_pirate_accuracy_boat(Creature* creature) : ScriptedAI(creature), _rowboats(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (summoner && summoner->IsPlayer() && scope && scope->Owner == summoner->GetGUID())
        {
            _owner = summoner->GetGUID();
            _circle = me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == PirateAccuracy::CircleLaunch;
            me->SetReactState(REACT_PASSIVE);
            me->SetDisableGravity(true, false);
        }
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (!_owner.IsEmpty() && !_transferring)
            position = PirateAccuracy::DockExit;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty() || me->IsQuestObjectExpired())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        Unit* cannon = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(_circle ? 2 : 1) : nullptr;
        if (!player || !player->IsAlive() || player->IsBeingTeleported() || (_started &&
            PirateAccuracy::CannonRider(cannon, _circle) != player))
        {
            StopRide();
            return;
        }
        if (_started)
        {
            if (_rideRemaining <= diff)
            {
                player->ExitVehicle();
                StopRide();
            }
            else
                _rideRemaining -= diff;
            return;
        }
        if (_remaining <= diff)
        {
            TC_LOG_WARN("scripts", "Thousand Needles River Boat: the owner could not board cannon %u",
                _circle ? PirateAccuracy::FireCannon : PirateAccuracy::FrostCannon);
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            StopRide();
            return;
        }
        _remaining -= diff;

        if (PirateAccuracy::CannonRider(cannon, _circle) == player)
        {
            _transferring = false;
            if (!(_circle ? PublishRowboats() : PublishFires()))
            {
                TC_LOG_WARN("scripts", "Thousand Needles River Boat: fewer than fifteen targets were published for cannon %u",
                    cannon->GetEntry());
                player->ExitVehicle();
                StopRide();
                return;
            }

            _started = true;
            if (!_circle)
            {
                auto const& guide = PirateAccuracy::GetGuide(*player);
                if (!player->GetQuestObjectiveData(guide.Quest, guide.Entry))
                    player->KilledMonsterCredit(guide.Entry);
            }
            Movement::MoveSplineInit route(*me);
            Movement::PointsArray patrol = RiverBoatRoute;
            if (_circle)
            {
                auto closest = std::min_element(patrol.begin(), patrol.end(), [this](G3D::Vector3 const& a, G3D::Vector3 const& b)
                {
                    return me->GetExactDist2d(a.x, a.y) < me->GetExactDist2d(b.x, b.y);
                });
                std::rotate(patrol.begin(), closest, patrol.end());
            }
            route.MovebyPath(patrol);
            route.SetCyclic();
            route.SetUncompressed();
            route.SetVelocity(7.5f);
            route.Launch();
            return;
        }

        if (_nextBoard <= diff && cannon && cannon->GetVehicleKit() &&
            me->GetVehicleKit()->GetPassenger(0) == player)
        {
            _transferring = true;
            player->CastSpell(cannon, _circle ? PirateAccuracy::MoveToFireCannon : PirateAccuracy::MoveToFrostCannon, true);
            _transferring = false;
            _nextBoard = 500;
        }
        else if (_nextBoard > diff)
            _nextBoard -= diff;
    }

private:
    void StopRide()
    {
        _rowboats.DespawnAll();
        me->DespawnOrUnsummon();
    }

    bool PublishRowboats()
    {
        uint32 published = 0;
        for (Position point : SouthseaApproaches)
        {
            float const bottom = me->GetHeight(point.GetPositionX(), point.GetPositionY(), BoatZ, true, 50.0f);
            if (bottom >= BoatZ)
                continue;
            point.SetOrientation(point.GetAngle(-6148.0f, -3838.0f));
            if (auto rowboat = me->SummonCreature(PirateAccuracy::Rowboat, point, TEMPSUMMON_TIMED_DESPAWN, PirateAccuracy::Lifetime))
            {
                _rowboats.Summon(rowboat);
                rowboat->SetReactState(REACT_PASSIVE);
                rowboat->SetDisableGravity(true, false);
                rowboat->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            }
            else
                continue;
            ++published;
        }
        return published >= PirateAccuracy::RequiredRowboats;
    }

    bool PublishFires()
    {
        uint32 published = 0;
        for (Position fire : SpeedbargeFires)
        {
            float const ground = me->GetHeight(fire.GetPositionX(), fire.GetPositionY(), fire.GetPositionZ() + 0.5f, true, 3.0f);
            if (std::abs(ground - fire.GetPositionZ()) > 0.4f)
                continue;
            fire.m_positionZ = ground + 0.05f;
            // The boat owns its fires. Leaving or losing the boat removes the
            // firing course while preserving the player's accepted quest.
            if (me->SummonGameObject(PirateAccuracy::Fire, fire, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0))
                ++published;
        }
        return published >= PirateAccuracy::RequiredFires;
    }

    ObjectGuid _owner;
    SummonList _rowboats;
    uint32 _remaining = 8000;
    uint32 _nextBoard = 0;
    uint32 _rideRemaining = PirateAccuracy::Lifetime - 8000;
    bool _started = false;
    bool _transferring = false;
    bool _circle = false;
};

class player_pirate_accuracy : public PlayerScript
{
public:
    player_pirate_accuracy() : PlayerScript("player_pirate_accuracy") { }

    void OnBeforeLogout(Player* player) override
    {
        Unit* vehicle = player->GetVehicleBase();
        if (vehicle && PirateAccuracy::IsQuestVehicle(*vehicle))
        {
            player->ExitVehicle();
            player->StopMoving();
            player->UpdatePosition(PirateAccuracy::DockExit, true);
        }
    }
};
}

void AddSC_thousand_needles()
{
    RegisterGameObjectAI(go_thousand_needles_horn);
    RegisterCreatureAI(npc_thousand_needles_whrrrl);
    RegisterCreatureAI(npc_pirate_accuracy_boat);
    RegisterCreatureAI(npc_holdfast_tony_two_tusk);
    new npc_pirate_accuracy_guide();
    new player_pirate_accuracy();
}
