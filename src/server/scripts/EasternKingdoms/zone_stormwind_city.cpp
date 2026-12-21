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
SDName: Stormwind_City
SD%Complete: 0
SDComment:
SDCategory: Stormwind City
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "MoveSpline.h"
#include "Player.h"
#include "SpellMgr.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 ImposterQuest = 37689;
constexpr uint32 LionRestPhase = 7434;
constexpr uint32 FirstGrapple = 111183;
constexpr uint32 SecondGrapple = 111189;
constexpr uint64 FirstGrappleSpawn = 11711853;
constexpr uint64 SecondGrappleSpawn = 11711854;
constexpr uint32 FirstGrappleJump = 221316;
constexpr uint32 SecondGrappleJump = 221506;

class spell_stormwind_imposter_grapple final : public SpellScript
{
    PrepareSpellScript(spell_stormwind_imposter_grapple);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({FirstGrappleJump, SecondGrappleJump});
    }

    Creature const* GetGrapple(Player const& player)
    {
        auto* target = GetExplTargetUnit();
        auto* grapple = target ? target->ToCreature() : nullptr;
        if (!grapple || grapple->GetGUID() != GetOriginalTargetGUID() || !grapple->IsAlive() ||
            !grapple->IsInMap(&player) || !grapple->InSamePhase(&player) || !grapple->HasPhaseId(LionRestPhase) ||
            !grapple->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
            return nullptr;

        uint32 const entry = grapple->GetEntry();
        if ((entry == FirstGrapple && grapple->GetDBTableGUIDLow() == FirstGrappleSpawn) ||
            (entry == SecondGrapple && grapple->GetDBTableGUIDLow() == SecondGrappleSpawn))
            return grapple;

        return nullptr;
    }

    SpellCastResult CheckGrapple()
    {
        Player const* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || player->GetMapId() != 0 || player->getClass() != CLASS_ROGUE ||
            !player->HasPhaseId(LionRestPhase) || player->GetQuestStatus(ImposterQuest) != QUEST_STATUS_INCOMPLETE ||
            player->IsSpectator() || player->HasPendingTeleport() || player->GetVehicle() || player->isInFlight() ||
            !player->movespline->Finalized())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return GetGrapple(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void LaunchGrapple()
    {
        if (CheckGrapple() != SPELL_CAST_OK)
            return;

        auto* player = GetCaster()->ToPlayer();
        auto const* grapple = GetGrapple(*player);
        bool const isSecond = grapple->GetEntry() == SecondGrapple;
        uint32 const jump = isSecond ? SecondGrappleJump : FirstGrappleJump;
        auto const* landing = sSpellMgr->GetSpellTargetPosition(jump);
        if (!landing || landing->target_mapId != player->GetMapId() ||
            player->IsWithinDist3d(landing->target_X, landing->target_Y, landing->target_Z, 1.0f, false))
            return;

        uint32 const previousSpline = player->movespline->GetId();
        if (player->CastSpell(player, jump, true) != SPELL_CAST_OK || !isSecond ||
            player->movespline->Finalized() || player->movespline->GetId() == previousSpline)
            return;

        auto const& destination = player->movespline->FinalDestination();
        if (destination.fuzzyEq(G3D::Vector3(landing->target_X, landing->target_Y, landing->target_Z)) &&
            !player->GetQuestObjectiveData(ImposterQuest, SecondGrapple))
            player->KilledMonsterCredit(SecondGrapple, grapple->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormwind_imposter_grapple::CheckGrapple);
        AfterCast += SpellCastFn(spell_stormwind_imposter_grapple::LaunchGrapple);
    }
};
}

class npc_102585_jace_for_dh_questline : public CreatureScript
{
public:
    npc_102585_jace_for_dh_questline() : CreatureScript("npc_102585_jace_for_dh_questline") { }

    struct npc_102585_jace_for_dh_questlineAI : ScriptedAI
    {
        npc_102585_jace_for_dh_questlineAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;

        void MoveInLineOfSight(Unit* who) override
        {
            if (events.Empty())
                events.ScheduleEvent(EVENT_1, 2000);

            if (who->GetTypeId() != TYPEID_PLAYER)
                return;

            Player* player = who->ToPlayer();

            if (player->GetQuestStatus(39691) != QUEST_STATUS_INCOMPLETE)
                return;

            player->KilledMonsterCredit(102585);
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case EVENT_1:
                    events.ScheduleEvent(EVENT_1, 2000);

                    std::list<Player*> list;
                    me->GetPlayerListInGrid(list, 20.0f);
                    for (Player* player : list)
                        if (player->HasAura(188501) && player->GetQuestStatus(44471) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(102563);

                    break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_102585_jace_for_dh_questlineAI(creature);
    }
};

void AddSC_stormwind_city()
{
    new npc_102585_jace_for_dh_questline();
    RegisterSpellScript(spell_stormwind_imposter_grapple);
}
