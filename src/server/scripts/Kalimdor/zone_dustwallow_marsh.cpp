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
SDName: Dustwallow_Marsh
SD%Complete: 95
SDComment: Quest support: 1270, 1222, 27245
SDCategory: Dustwallow Marsh
EndScriptData */

/* ContentData
npc_stinky
go_blackhoof_cage
EndContentData */

#include "ScriptMgr.h"
#include "Group.h"
#include "MokMorokkChallenge.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "SpellScript.h"
#include "ScriptSystem.h"
#include "SmartAI.h"

/*######
## npc_stinky
######*/

enum Stinky
{
    QUEST_STINKYS_ESCAPE_H                       = 1270,
    QUEST_STINKYS_ESCAPE_A                       = 1222,
    SAY_QUEST_ACCEPTED                           = -1000507,
    SAY_STAY_1                                   = -1000508,
    SAY_STAY_2                                   = -1000509,
    SAY_STAY_3                                   = -1000510,
    SAY_STAY_4                                   = -1000511,
    SAY_STAY_5                                   = -1000512,
    SAY_STAY_6                                   = -1000513,
    SAY_QUEST_COMPLETE                           = -1000514,
    SAY_ATTACKED_1                               = -1000515,
    EMOTE_DISAPPEAR                              = -1000516
};

class npc_stinky : public CreatureScript
{
public:
   npc_stinky() : CreatureScript("npc_stinky") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_stinkyAI(creature);
    }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
    {
         if (quest->GetQuestId() == QUEST_STINKYS_ESCAPE_H || quest->GetQuestId() == QUEST_STINKYS_ESCAPE_A)
         {
             if (npc_stinkyAI* pEscortAI = CAST_AI(npc_stinky::npc_stinkyAI, creature->AI()))
             {
                 creature->setFaction(FACTION_ESCORT_N_NEUTRAL_ACTIVE);
                 creature->SetStandState(UNIT_STAND_STATE_STAND);
                 DoScriptText(SAY_QUEST_ACCEPTED, creature);
                 pEscortAI->Start(false, false, player->GetGUID());
             }
         }
         return true;
    }

    struct npc_stinkyAI : public npc_escortAI
    {
       npc_stinkyAI(Creature* creature) : npc_escortAI(creature) { }

        void WaypointReached(uint32 waypointId)
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 7:
                    DoScriptText(SAY_STAY_1, me, player);
                    break;
                case 11:
                    DoScriptText(SAY_STAY_2, me, player);
                    break;
                case 25:
                    DoScriptText(SAY_STAY_3, me, player);
                    break;
                case 26:
                    DoScriptText(SAY_STAY_4, me, player);
                    break;
                case 27:
                    DoScriptText(SAY_STAY_5, me, player);
                    break;
                case 28:
                    DoScriptText(SAY_STAY_6, me, player);
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                case 29:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    break;
                case 37:
                    DoScriptText(SAY_QUEST_COMPLETE, me, player);
                    me->SetSpeed(MOVE_RUN, 1.2f, true);
                    me->SetWalk(false);
                    if (player->GetQuestStatus(QUEST_STINKYS_ESCAPE_H))
                        player->GroupEventHappens(QUEST_STINKYS_ESCAPE_H, me);
                    if (player->GetQuestStatus(QUEST_STINKYS_ESCAPE_A))
                        player->GroupEventHappens(QUEST_STINKYS_ESCAPE_A, me);
                    break;
                case 39:
                    DoScriptText(EMOTE_DISAPPEAR, me);
                    break;
            }
        }

        void EnterCombat(Unit* who)
        {
            DoScriptText(SAY_ATTACKED_1, me, who);
        }

        void Reset() {}

        void JustDied(Unit* /*killer*/)
        {
            Player* player = GetPlayerForEscort();
            if (player && HasEscortState(STATE_ESCORT_ESCORTING))
            {
                if (player->GetQuestStatus(QUEST_STINKYS_ESCAPE_H))
                    player->FailQuest(QUEST_STINKYS_ESCAPE_H);

                if (player->GetQuestStatus(QUEST_STINKYS_ESCAPE_A))
                    player->FailQuest(QUEST_STINKYS_ESCAPE_A);
            }
        }

       void UpdateAI(uint32 uiDiff)
        {
            npc_escortAI::UpdateAI(uiDiff);

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

enum SpellScripts
{
    SPELL_OOZE_ZAP              = 42489,
    SPELL_OOZE_ZAP_CHANNEL_END  = 42485,
    SPELL_OOZE_CHANNEL_CREDIT   = 42486,
    SPELL_ENERGIZED             = 42492,
};

class spell_ooze_zap : public SpellScriptLoader
{
    public:
        spell_ooze_zap() : SpellScriptLoader("spell_ooze_zap") { }

        class spell_ooze_zap_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_ooze_zap_SpellScript);

            bool Validate(SpellInfo const* /*SpellInfo*/)
            {
                if (!sSpellMgr->GetSpellInfo(SPELL_OOZE_ZAP))
                    return false;
                return true;
            }

            SpellCastResult CheckRequirement()
            {
                if (!GetCaster()->HasAura(GetSpellInfo()->Effects[EFFECT_1]->CalcValue()))
                    return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW; // This is actually correct

                if (!GetExplTargetUnit())
                    return SPELL_FAILED_BAD_TARGETS;

                return SPELL_CAST_OK;
            }

            void HandleDummy(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                if (GetHitUnit())
                    GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
            }

            void Register()
            {
                OnEffectHitTarget += SpellEffectFn(spell_ooze_zap_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
                OnCheckCast += SpellCheckCastFn(spell_ooze_zap_SpellScript::CheckRequirement);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_ooze_zap_SpellScript();
        }
};

class spell_ooze_zap_channel_end : public SpellScriptLoader
{
    public:
        spell_ooze_zap_channel_end() : SpellScriptLoader("spell_ooze_zap_channel_end") { }

        class spell_ooze_zap_channel_end_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_ooze_zap_channel_end_SpellScript);

            bool Validate(SpellInfo const* /*SpellInfo*/)
            {
                if (!sSpellMgr->GetSpellInfo(SPELL_OOZE_ZAP_CHANNEL_END))
                    return false;
                return true;
            }

            void HandleDummy(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                if (Player* player = GetCaster()->ToPlayer())
                    player->CastSpell(player, SPELL_OOZE_CHANNEL_CREDIT, true);
                GetHitUnit()->Kill(GetHitUnit());
            }

            void Register()
            {
                OnEffectHitTarget += SpellEffectFn(spell_ooze_zap_channel_end_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_ooze_zap_channel_end_SpellScript();
        }
};

class spell_energize_aoe : public SpellScriptLoader
{
    public:
        spell_energize_aoe() : SpellScriptLoader("spell_energize_aoe") { }

        class spell_energize_aoe_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_energize_aoe_SpellScript);

            bool Validate(SpellInfo const* /*SpellInfo*/)
            {
                if (!sSpellMgr->GetSpellInfo(SPELL_ENERGIZED))
                    return false;
                return true;
            }

            void FilterTargets(std::list<WorldObject*>& targets)
            {
                for (std::list<WorldObject*>::iterator itr = targets.begin(); itr != targets.end();)
                {
                    if ((*itr)->GetTypeId() == TYPEID_PLAYER && (*itr)->ToPlayer()->GetQuestStatus(GetSpellInfo()->Effects[EFFECT_1]->CalcValue()) == QUEST_STATUS_INCOMPLETE)
                        ++itr;
                    else
                        targets.erase(itr++);
                }
                targets.push_back(GetCaster());
            }

            void HandleScript(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                GetCaster()->CastSpell(GetCaster(), uint32(GetEffectValue()), true);
            }

            void Register()
            {
                OnEffectHitTarget += SpellEffectFn(spell_energize_aoe_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_energize_aoe_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_energize_aoe_SpellScript::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_energize_aoe_SpellScript();
        }
};

/*######
## go_blackhoof_cage
######*/

enum PrisonersOfTheGrimTotems
{
    NPC_THERAMORE_PRISONER                          = 23720,
    SAY_FREE                                        = 0,
};

class go_blackhoof_cage : public GameObjectScript
{
public:
    go_blackhoof_cage() : GameObjectScript("go_blackhoof_cage") { }

    bool OnGossipHello(Player* player, GameObject* go)
    {
        if (Creature* prisoner = go->FindNearestCreature(NPC_THERAMORE_PRISONER, 1.0f))
        {
            go->UseDoorOrButton();
            if (player)
                player->KilledMonsterCredit(NPC_THERAMORE_PRISONER, ObjectGuid::Empty);

            prisoner->AI()->Talk(SAY_FREE); // We also emote cry here (handled in creature_text.emote)
            prisoner->DespawnOrUnsummon(6000);
        }
        return true;
    }
};

namespace
{
constexpr uint32 ProofOfTreachery = 27240;
constexpr uint32 ReturnToJaina = 27241;
constexpr uint32 TheramoreTeleport = 6719;
constexpr uint32 TravelOption = ProofOfTreachery;
Position const CourtArrival{-8366.41f, 236.44f, 156.34f, 5.39f};

class npc_theramore_court_travel : public CreatureScript
{
    static uint32 ActiveTravelQuest(Player const& player, Creature const& guide)
    {
        if (player.GetTeam() != ALLIANCE || !player.IsAlive() || player.IsSpectator() ||
            !guide.IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(&guide))
            return 0;
        if (guide.GetEntry() == 4968 && guide.GetDBTableGUIDLow() == 93014 && guide.GetMapId() == 1 && player.IsActiveQuest(ProofOfTreachery))
            return ProofOfTreachery;
        if (guide.GetEntry() == 2708 && guide.GetDBTableGUIDLow() == 265100 && guide.GetMapId() == 0 && player.IsActiveQuest(ReturnToJaina))
            return ReturnToJaina;
        return 0;
    }

public:
    npc_theramore_court_travel() : CreatureScript("npc_theramore_court_travel") { }

    bool OnGossipHello(Player* player, Creature* guide) override
    {
        uint32 const quest = ActiveTravelQuest(*player, *guide);
        if (!quest)
            return false;
        player->PrepareGossipMenu(guide, guide->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, quest == ProofOfTreachery ?
            "I am ready to travel to Stormwind." : "Please send me to Theramore.", GOSSIP_SENDER_MAIN, TravelOption);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(guide), guide->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* guide, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != TravelOption)
            return false;
        uint32 const quest = ActiveTravelQuest(*player, *guide);
        if (!quest)
            return true;
        player->CLOSE_GOSSIP_MENU();
        if (quest == ProofOfTreachery)
            player->TeleportTo(0, &CourtArrival);
        else
            player->CastSpell(player, TheramoreTeleport, true);
        return true;
    }
};
}

namespace
{
using namespace MokMorokkChallenge;
constexpr uint32 MokMorokk = 4500;
constexpr uint32 MokMorokkSpawn = 92199;
constexpr uint32 MokMorokkChallengeText = 1515;
constexpr uint32 MokMorokkRetreatText = 1523;
constexpr uint32 IntroDelay = 3000;
constexpr uint32 DuelTimeout = 180000;
constexpr float DuelRange = 60.0f;

struct npc_dustwallow_mok_morokk : SmartAI
{
    explicit npc_dustwallow_mok_morokk(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() == QuestId)
            BeginChallenge(*player);
    }

    void sGossipHello(Player* player) override
    {
        BeginChallenge(*player);
        SmartAI::sGossipHello(player);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        if (_owner.IsEmpty())
        {
            SmartAI::DamageTakenAfterScaling(attacker, damage, type);
            return;
        }

        Player* owner = FindOwner();
        Player* participant = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!participant && attacker)
            if (Unit* controller = attacker->GetAnyOwner())
                participant = controller->GetCharmerOrOwnerPlayerOrPlayerItself();

        if (_stage != Stage::Fighting || !owner || !participant || !CanParticipate(*participant) ||
            (participant != owner && !participant->IsInSameGroupWith(owner)))
        {
            damage = 0;
            return;
        }

        uint64 const health = me->GetHealth(attacker);
        uint64 const threshold = std::max<uint64>(1, me->GetMaxHealth(attacker) / 4);
        if (!damage || (health > threshold && damage < health - threshold))
            return;

        damage = 0;
        Surrender(*owner);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty())
        {
            SmartAI::UpdateAI(diff);
            return;
        }

        if (_stage == Stage::Retreating)
        {
            if (diff >= _remaining)
                EnterEvadeMode();
            else
                _remaining -= diff;
            return;
        }

        Player* owner = FindOwner();
        if (!owner || (_stage == Stage::Fighting && diff >= _remaining))
        {
            EnterEvadeMode();
            return;
        }

        if (_stage == Stage::Intro && diff >= _remaining)
        {
            _stage = Stage::Fighting;
            _remaining = DuelTimeout;
            me->setFaction(16);
            AttackStart(owner);
            if (me->getVictim() != owner)
                EnterEvadeMode();
            return;
        }

        _remaining -= diff;
        if (_stage == Stage::Fighting)
            SmartAI::UpdateAI(diff);
    }

    void EnterEvadeMode() override
    {
        if (!_owner.IsEmpty())
        {
            _owner.Clear();
            _attempt.reset();
            me->RestoreFaction();
            if (_addedRetreatProtection)
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            _addedRetreatProtection = false;
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            me->SetFullHealth();
        }
        SmartAI::EnterEvadeMode();
    }

private:
    enum class Stage { Intro, Fighting, Retreating };

    bool CanParticipate(Player const& player) const
    {
        Group const* group = player.GetGroup();
        return player.IsAlive() && !player.IsSpectator() && player.GetTeam() == HORDE &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE &&
            me->IsWithinDistInMap(&player, DuelRange) &&
            me->GetHomePosition().GetExactDist(&player) <= DuelRange &&
            (!group || !group->isRaidGroup());
    }

    void BeginChallenge(Player& player)
    {
        if (me->GetEntry() != MokMorokk || me->GetDBTableGUIDLow() != MokMorokkSpawn || me->GetMapId() != 1 ||
            !_owner.IsEmpty() || me->isInCombat() || me->HasUnitState(UNIT_STATE_EVADE) ||
            !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(&player))
            return;

        Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        if (!quest || !quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) || !quest->GetObjectives().empty())
            return;
        if (auto const* progress = player.getQuestStatus(QuestId); progress && progress->Status == QUEST_STATUS_COMPLETE &&
            !(progress->SavedScriptData & Victory))
            player.IncompleteQuest(QuestId);

        if (!CanParticipate(player))
            return;

        _attempt = player.GetQuestCancellationReceipt(QuestId);
        if (!_attempt || _attempt->load())
            return;

        _owner = player.GetGUID();
        _stage = Stage::Intro;
        _remaining = IntroDelay;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        me->MonsterSay(MokMorokkChallengeText, LANG_UNIVERSAL, _owner);
    }

    Player* FindOwner() const
    {
        Player* owner = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _owner) : nullptr;
        return owner && CanParticipate(*owner) ? owner : nullptr;
    }

    void Surrender(Player& owner)
    {
        _stage = Stage::Retreating;
        _addedRetreatProtection = !me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->CombatStop(true);
        me->getThreatManager().clearReferences();
        me->RemoveAllAuras();
        me->RestoreFaction();
        me->SetHealth(std::min(me->GetHealth(), std::max<uint64>(1, me->GetMaxHealth() / 4)));
        me->MonsterYell(MokMorokkRetreatText, LANG_UNIVERSAL, _owner);

        Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        auto complete = [quest](Player& player)
        {
            if (QuestStatusData* progress = player.getQuestStatus(QuestId))
            {
                progress->SavedScriptData |= Victory;
                player.CompleteQuest(QuestId);
                if (player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
                    player.SendQuestComplete(quest);
            }
        };
        if (Group* group = owner.GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->getSource(); member && member != &owner && CanParticipate(*member) &&
                    member->IsAtGroupRewardDistance(me))
                    complete(*member);
        complete(owner);

        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveIdle();
        Movement::MoveSplineInit retreat(*me);
        retreat.Path() = {{}, {-3138.49f, -2864.64f, 34.76f}, {-3128.08f, -2847.37f, 34.72f}, {-3108.94f, -2839.60f, 34.28f}};
        retreat.SetWalk(false);
        _remaining = retreat.Launch() + 500;
    }

    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    Stage _stage = Stage::Intro;
    uint32 _remaining = 0;
    bool _addedRetreatProtection = false;
};
}

void AddSC_dustwallow_mok_morokk()
{
    RegisterCreatureAI(npc_dustwallow_mok_morokk);
}

void AddSC_dustwallow_marsh()
{
    new npc_stinky();
    new spell_ooze_zap();
    new spell_ooze_zap_channel_end();
    new spell_energize_aoe();
    new npc_theramore_court_travel();
    AddSC_dustwallow_mok_morokk();
    //new go_blackhoof_cage();
}
