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
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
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
Position const WhrrrlLanding{-5329.81f, -4372.95f, 122.773f, 3.0f};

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
}

void AddSC_thousand_needles()
{
    RegisterGameObjectAI(go_thousand_needles_horn);
    RegisterCreatureAI(npc_thousand_needles_whrrrl);
}
