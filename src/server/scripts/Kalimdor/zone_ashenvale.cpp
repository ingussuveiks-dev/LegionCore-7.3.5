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
SDName: Ashenvale
SD%Complete: 70
SDComment: Quest support: 6544, 6482
SDCategory: Ashenvale Forest
EndScriptData */

/* ContentData
npc_torek
npc_ruul_snowhoof
EndContentData */

#include "../QuestItemChestAI.h"
#include "Item.h"
#include "CombatAI.h"
#include "DartolRod.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "OtaWenUprising.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

/*####
# npc_torek
####*/

enum TorekSays
{
    SAY_READY                  = 0,
    SAY_MOVE                   = 1,
    SAY_PREPARE                = 2,
    SAY_WIN                    = 3,
    SAY_END                    = 4,
};

enum TorekSpells
{
    SPELL_REND                  = 11977,
    SPELL_THUNDERCLAP           = 8078,
};

enum TorekMisc
{
    QUEST_TOREK_ASSULT          = 6544,

    ENTRY_SPLINTERTREE_RAIDER   = 12859,
    ENTRY_DURIEL                = 12860,
    ENTRY_SILVERWING_SENTINEL   = 12896,
    ENTRY_SILVERWING_WARRIOR    = 12897,
};

class npc_torek : public CreatureScript
{
    public:

        npc_torek() : CreatureScript("npc_torek")
        {
        }

        struct npc_torekAI : public npc_escortAI
        {
            npc_torekAI(Creature* creature) : npc_escortAI(creature) {}

            uint32 Rend_Timer;
            uint32 Thunderclap_Timer;
            bool Completed;

            void WaypointReached(uint32 waypointId)
            {
                if (Player* player = GetPlayerForEscort())
                {
                    switch (waypointId)
                    {
                        case 1:
                            Talk(SAY_MOVE, player->GetGUID());
                            break;
                        case 8:
                            Talk(SAY_PREPARE, player->GetGUID());
                            break;
                        case 19:
                            //TODO: verify location and creatures amount.
                            me->SummonCreature(ENTRY_DURIEL, 1776.73f, -2049.06f, 109.83f, 1.54f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                            me->SummonCreature(ENTRY_SILVERWING_SENTINEL, 1774.64f, -2049.41f, 109.83f, 1.40f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                            me->SummonCreature(ENTRY_SILVERWING_WARRIOR, 1778.73f, -2049.50f, 109.83f, 1.67f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                            break;
                        case 20:
                            DoScriptText(SAY_WIN, me, player);
                            Completed = true;
                            player->GroupEventHappens(QUEST_TOREK_ASSULT, me);
                            break;
                        case 21:
                            Talk(SAY_END, player->GetGUID());
                            break;
                    }
                }
            }

            void Reset()
            {
                Rend_Timer = 5000;
                Thunderclap_Timer = 8000;
                Completed = false;
            }

            void EnterCombat(Unit* /*who*/)
            {
            }

            void JustSummoned(Creature* summoned)
            {
                summoned->AI()->AttackStart(me);
            }

            void UpdateAI(uint32 diff)
            {
                npc_escortAI::UpdateAI(diff);

                if (!UpdateVictim())
                    return;

                if (Rend_Timer <= diff)
                {
                    DoCast(me->getVictim(), SPELL_REND);
                    Rend_Timer = 20000;
                } else Rend_Timer -= diff;

                if (Thunderclap_Timer <= diff)
                {
                    DoCast(me, SPELL_THUNDERCLAP);
                    Thunderclap_Timer = 30000;
                } else Thunderclap_Timer -= diff;
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_torekAI(creature);
        }

        bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
        {
            if (quest->GetQuestId() == QUEST_TOREK_ASSULT)
            {
                //TODO: find companions, make them follow Torek, at any time (possibly done by core/database in future?)
                creature->AI()->Talk(SAY_READY, player->GetGUID());
                creature->setFaction(113);

                if (npc_escortAI* pEscortAI = CAST_AI(npc_torekAI, creature->AI()))
                    pEscortAI->Start(true, true, player->GetGUID());
            }

            return true;
        }
};

/*####
# npc_ruul_snowhoof
####*/

enum RuulSnowhoof
{
    NPC_THISTLEFUR_URSA         = 3921,
    NPC_THISTLEFUR_TOTEMIC      = 3922,
    NPC_THISTLEFUR_PATHFINDER   = 3926,

    QUEST_FREEDOM_TO_RUUL       = 6482,

    GO_CAGE                     = 178147
};

Position const RuulSnowhoofSummonsCoord[6] =
{
    {3449.218018f, -587.825073f, 174.978867f, 4.714445f},
    {3446.384521f, -587.830872f, 175.186279f, 4.714445f},
    {3444.218994f, -587.835327f, 175.380600f, 4.714445f},
    {3508.344482f, -492.024261f, 186.929031f, 4.145029f},
    {3506.265625f, -490.531006f, 186.740128f, 4.239277f},
    {3503.682373f, -489.393799f, 186.629684f, 4.349232f}
};

class npc_ruul_snowhoof : public CreatureScript
{
    public:
        npc_ruul_snowhoof() : CreatureScript("npc_ruul_snowhoof") { }

        struct npc_ruul_snowhoofAI : public npc_escortAI
        {
            npc_ruul_snowhoofAI(Creature* creature) : npc_escortAI(creature) { }

            void WaypointReached(uint32 waypointId)
            {
                Player* player = GetPlayerForEscort();
                if (!player)
                    return;

                switch (waypointId)
                {
                    case 0:
                        me->SetUInt32Value(UNIT_FIELD_BYTES_1, 0);
                        if (GameObject* Cage = me->FindNearestGameObject(GO_CAGE, 20))
                            Cage->SetGoState(GO_STATE_ACTIVE);
                        break;
                    case 13:
                        me->SummonCreature(NPC_THISTLEFUR_TOTEMIC, RuulSnowhoofSummonsCoord[0], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        me->SummonCreature(NPC_THISTLEFUR_URSA, RuulSnowhoofSummonsCoord[1], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        me->SummonCreature(NPC_THISTLEFUR_PATHFINDER, RuulSnowhoofSummonsCoord[2], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        break;
                    case 19:
                        me->SummonCreature(NPC_THISTLEFUR_TOTEMIC, RuulSnowhoofSummonsCoord[3], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        me->SummonCreature(NPC_THISTLEFUR_URSA, RuulSnowhoofSummonsCoord[4], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        me->SummonCreature(NPC_THISTLEFUR_PATHFINDER, RuulSnowhoofSummonsCoord[5], TEMPSUMMON_DEAD_DESPAWN, 60000);
                        break;
                    case 21:
                        player->GroupEventHappens(QUEST_FREEDOM_TO_RUUL, me);
                        break;
                }
            }

            void EnterCombat(Unit* /*who*/) {}

            void Reset()
            {
                if (GameObject* Cage = me->FindNearestGameObject(GO_CAGE, 20))
                    Cage->SetGoState(GO_STATE_READY);
            }

            void JustSummoned(Creature* summoned)
            {
                summoned->AI()->AttackStart(me);
            }

            void UpdateAI(uint32 diff)
            {
                npc_escortAI::UpdateAI(diff);
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_ruul_snowhoofAI(creature);
        }

        bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
        {
            if (quest->GetQuestId() == QUEST_FREEDOM_TO_RUUL)
            {
                creature->setFaction(113);

                if (npc_escortAI* pEscortAI = CAST_AI(npc_ruul_snowhoofAI, (creature->AI())))
                    pEscortAI->Start(true, false, player->GetGUID());
            }

            return true;
        }
};

enum Muglash
{
    SAY_MUG_START1          = -1800054,
    SAY_MUG_START2          = -1800055,
    SAY_MUG_BRAZIER         = -1800056,
    SAY_MUG_BRAZIER_WAIT    = -1800057,
    SAY_MUG_ON_GUARD        = -1800058,
    SAY_MUG_REST            = -1800059,
    SAY_MUG_DONE            = -1800060,
    SAY_MUG_GRATITUDE       = -1800061,
    SAY_MUG_PATROL          = -1800062,
    SAY_MUG_RETURN          = -1800063,

    QUEST_VORSHA            = 6641,

    GO_NAGA_BRAZIER         = 178247,

    NPC_WRATH_RIDER         = 3713,
    NPC_WRATH_SORCERESS     = 3717,
    NPC_WRATH_RAZORTAIL     = 3712,

    NPC_WRATH_PRIESTESS     = 3944,
    NPC_WRATH_MYRMIDON      = 3711,
    NPC_WRATH_SEAWITCH      = 3715,

    NPC_VORSHA              = 12940,
    NPC_MUGLASH             = 12717
};

Position const FirstNagaCoord[3] =
{
    {3603.504150f, 1122.631104f, 1.635f, 0.0f},         // rider
    {3589.293945f, 1148.664063f, 5.565f, 0.0f},         // sorceress
    {3609.925537f, 1168.759521f, -1.168f, 0.0f}         // razortail
};

Position const SecondNagaCoord[3] =
{
    {3609.925537f, 1168.759521f, -1.168f, 0.0f},        // witch
    {3645.652100f, 1139.425415f, 1.322f, 0.0f},         // priest
    {3583.602051f, 1128.405762f, 2.347f, 0.0f}          // myrmidon
};

Position const VorshaCoord = {3633.056885f, 1172.924072f, -5.388f, 0.0f};

class npc_muglash : public CreatureScript
{
    public:
        npc_muglash() : CreatureScript("npc_muglash") { }

        struct npc_muglashAI : public npc_escortAI
        {
            npc_muglashAI(Creature* creature) : npc_escortAI(creature) { }

            uint8 WaveId;
            uint32 EventTimer;
            bool IsBrazierExtinguished;

            void JustSummoned(Creature* summoned)
            {
                summoned->AI()->AttackStart(me);
            }

            void WaypointReached(uint32 waypointId)
            {
                if (Player* player = GetPlayerForEscort())
                {
                    switch (waypointId)
                    {
                        case 0:
                            DoScriptText(SAY_MUG_START2, me, player);
                            break;
                        case 24:
                            DoScriptText(SAY_MUG_BRAZIER, me, player);

                            if (GameObject* go = GetClosestGameObjectWithEntry(me, GO_NAGA_BRAZIER, INTERACTION_DISTANCE*2))
                            {
                                go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
                                SetEscortPaused(true);
                            }
                            break;
                        case 25:
                            DoScriptText(SAY_MUG_GRATITUDE, me);
                            player->GroupEventHappens(QUEST_VORSHA, me);
                            break;
                        case 26:
                            DoScriptText(SAY_MUG_PATROL, me);
                            break;
                        case 27:
                            DoScriptText(SAY_MUG_RETURN, me);
                            break;
                    }
                }
            }

            void EnterCombat(Unit* /*who*/)
            {
                if (Player* player = GetPlayerForEscort())
                    if (HasEscortState(STATE_ESCORT_PAUSED))
                    {
                        if (urand(0, 1))
                            DoScriptText(SAY_MUG_ON_GUARD, me, player);
                        return;
                    }
            }

            void Reset()
            {
                EventTimer = 10000;
                WaveId = 0;
                IsBrazierExtinguished = false;
            }

            void JustDied(Unit* /*killer*/)
            {
                if (HasEscortState(STATE_ESCORT_ESCORTING))
                    if (Player* player = GetPlayerForEscort())
                        player->FailQuest(QUEST_VORSHA);
            }

            void DoWaveSummon()
            {
                switch (WaveId)
                {
                    case 1:
                        me->SummonCreature(NPC_WRATH_RIDER,     FirstNagaCoord[0], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        me->SummonCreature(NPC_WRATH_SORCERESS, FirstNagaCoord[1], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        me->SummonCreature(NPC_WRATH_RAZORTAIL, FirstNagaCoord[2], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        break;
                    case 2:
                        me->SummonCreature(NPC_WRATH_PRIESTESS, SecondNagaCoord[0], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        me->SummonCreature(NPC_WRATH_MYRMIDON,  SecondNagaCoord[1], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        me->SummonCreature(NPC_WRATH_SEAWITCH,  SecondNagaCoord[2], TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        break;
                    case 3:
                        me->SummonCreature(NPC_VORSHA, VorshaCoord, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
                        break;
                    case 4:
                        SetEscortPaused(false);
                        DoScriptText(SAY_MUG_DONE, me);
                        break;
                }
            }

            void UpdateAI(uint32 uiDiff)
            {
                npc_escortAI::UpdateAI(uiDiff);

                if (!me->getVictim())
                {
                    if (HasEscortState(STATE_ESCORT_PAUSED) && IsBrazierExtinguished)
                    {
                        if (EventTimer < uiDiff)
                        {
                            ++WaveId;
                            DoWaveSummon();
                            EventTimer = 10000;
                        }
                        else
                            EventTimer -= uiDiff;
                    }
                    return;
                }
                DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_muglashAI(creature);
        }

        bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
        {
            if (quest->GetQuestId() == QUEST_VORSHA)
            {
                if (npc_muglashAI* pEscortAI = CAST_AI(npc_muglashAI, creature->AI()))
                {
                    DoScriptText(SAY_MUG_START1, creature);
                    creature->setFaction(113);

                    pEscortAI->Start(true, false, player->GetGUID());
                }
            }
            return true;
        }
};

class go_naga_brazier : public GameObjectScript
{
    public:
        go_naga_brazier() : GameObjectScript("go_naga_brazier") { }

        bool OnGossipHello(Player* /*player*/, GameObject* go)
        {
            if (Creature* creature = GetClosestCreatureWithEntry(go, NPC_MUGLASH, INTERACTION_DISTANCE*2))
            {
                if (npc_muglash::npc_muglashAI* pEscortAI = CAST_AI(npc_muglash::npc_muglashAI, creature->AI()))
                {
                    DoScriptText(SAY_MUG_BRAZIER_WAIT, creature);

                    pEscortAI->IsBrazierExtinguished = true;
                    return false;
                }
            }

            return true;
        }
};

struct go_ashenvale_satyrnaar_fel_wood : QuestItemChestAI
{
    explicit go_ashenvale_satyrnaar_fel_wood(GameObject* object) : QuestItemChestAI(object, 26454, 24081) { }
};

struct npc_ashenvale_durak : ScriptedAI
{
    explicit npc_ashenvale_durak(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _owner.Clear();
        _receipt.reset();
        _stage = Stage::Idle;
        _delay = 0;
        _casts = 0;
        me->RemoveAurasDueToSpell(RevealSpell);
        me->RestoreFaction();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (_stage != Stage::Idle || menu != Durak || option != 0 || !me->IsAlive() ||
            !player->IsAlive() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            player->GetQuestObjectiveData(QuestId, Durak) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE))
            return;

        _receipt = player->GetQuestCancellationReceipt(QuestId);
        if (!_receipt)
            return;

        _owner = player->GetGUID();
        _stage = Stage::SecondLine;
        _delay = 5000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        player->PlayerTalkClass->SendCloseGossip();
        Talk(0, _owner);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (_stage != Stage::Combat || !HasCurrentAttempt(owner, 60.0f) || !player ||
            (player != owner && (!owner->GetGroup() || owner->GetGroup() != player->GetGroup())))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Idle)
            return;

        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (_stage == Stage::Combat)
        {
            if (!HasCurrentAttempt(owner, 60.0f))
                EnterEvadeMode();
            else if (UpdateVictim())
                DoMeleeAttackIfReady();
            return;
        }

        if (!HasCurrentAttempt(owner, 25.0f) || !owner->IsAlive())
        {
            Reset();
            return;
        }

        if (_delay > diff)
        {
            _delay -= diff;
            return;
        }

        switch (_stage)
        {
            case Stage::SecondLine:
                Talk(1, _owner);
                _stage = Stage::ThirdLine;
                _delay = 6000;
                break;
            case Stage::ThirdLine:
                Talk(2, _owner);
                _stage = Stage::Reveal;
                _delay = 6000;
                break;
            case Stage::Reveal:
                Reveal(owner);
                break;
            default:
                break;
        }
    }

private:
    enum class Stage { Idle, SecondLine, ThirdLine, Reveal, Combat };
    static constexpr uint32 QuestId = 13842;
    static constexpr uint32 Durak = 44414;
    static constexpr uint32 Persuaded = 44416;
    static constexpr uint32 RevealSpell = 82969;

    bool HasCurrentAttempt(Player* owner, float distance) const
    {
        return owner && _receipt && !_receipt->load() && me->IsWithinDistInMap(owner, distance) &&
            owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            owner->GetQuestCancellationReceipt(QuestId) == _receipt;
    }

    void Reveal(Player* owner)
    {
        if (!me->HasAura(RevealSpell, me->GetGUID()))
            DoCastSelf(RevealSpell, true);
        if (!me->HasAura(RevealSpell, me->GetGUID()))
        {
            if (++_casts < 3)
                _delay = 300;
            else
            {
                TC_LOG_WARN("scripts", "Durak 44414: native transform 82969 failed to apply after three attempts");
                Reset();
            }
            return;
        }

        // The Legion spell transforms the display. The actor's original entry
        // must survive for the separate, native death objective.
        owner->RewardPlayerAndGroupAtEvent(Persuaded, owner);
        _stage = Stage::Combat;
        me->setFaction(14);
        me->SetReactState(REACT_DEFENSIVE);
        me->SetLootRecipient(owner);
        AttackStart(owner);
    }

    Stage _stage = Stage::Idle;
    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    uint32 _delay = 0;
    uint8 _casts = 0;
};

class spell_ashenvale_siphon_felfire : public AuraScript
{
    PrepareAuraScript(spell_ashenvale_siphon_felfire);

    static constexpr uint32 QuestId = 13730;
    static constexpr uint32 Canister = 45478;
    static constexpr uint32 FelFire = 33736;
    static constexpr uint32 Credit = 63566;

    bool Validate(SpellInfo const* spell) override
    {
        auto effect = spell->GetEffect(EFFECT_0);
        return effect && effect->TriggerSpell == Credit && ValidateSpellInfo({Credit});
    }

    void CaptureAttempt(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Unit* caster = GetCaster())
            if (Player* player = caster->ToPlayer(); player && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
                _attempt = player->GetQuestCancellationReceipt(QuestId);
    }

    void FinishSiphon(AuraEffect const* effect)
    {
        // The native trigger is self-targeted; its caster must be the player
        // holding the canister, or the fire casts it on itself.
        PreventDefaultAction();
        Unit* caster = GetCaster();
        Unit* fire = GetTarget();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !player->IsAlive() || !fire || !fire->IsCreature() || fire->GetEntry() != FelFire || !fire->IsAlive() ||
            !_attempt || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            player->GetQuestCancellationReceipt(QuestId) != _attempt ||
            !player->IsWithinDistInMap(fire, GetSpellInfo()->GetMaxRange(GetSpellInfo()->IsPositive())) ||
            !player->IsWithinLOSInMap(fire))
            return;

        Item* item = player->GetItemByGuid(GetAura()->GetCastItemGUID());
        if (item && item->GetEntry() == Canister && Player::IsInventoryPos(item->GetPos()))
            player->CastSpell(player, Credit, true, item, effect);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_ashenvale_siphon_felfire::CaptureAttempt, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ashenvale_siphon_felfire::FinishSiphon, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

namespace
{
constexpr uint32 AstranaarQuest = 13646;
constexpr uint32 Avana = 33445;
constexpr uint32 Nightsaber = 33451;
constexpr uint32 RideNightsaber = 63151;
constexpr uint64 AvanaNightsaberSpawn = 146731858;
constexpr uint32 NightsaberVehicle = 349;

bool CanRequestNightsaber(Player const& player)
{
    if (!player.IsAlive() || player.GetVehicle() || player.HasPendingTeleport())
        return false;

    // Avana can carry players who are taking another authored route to
    // Astranaar, or who have already delivered Avana's message to Luara.
    for (uint32 quest : {AstranaarQuest, 13645u, 1020u, 26474u})
        if (player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE)
            return true;

    return player.GetQuestRewardStatus(AstranaarQuest);
}

struct npc_ashenvale_avana_nightsaber : VehicleAI
{
    explicit npc_ashenvale_avana_nightsaber(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        TempSummon* summon = me->ToTempSummon();
        if (!summon || seat != 0 || summon->GetSummonerGUID() != passenger->GetGUID())
            return;

        if (!apply)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        auto* player = passenger->ToPlayer();
        WPPath const* path = sSmartWaypointMgr->GetPath(Nightsaber);
        if (!player || !path || path->size() != 17)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        Movement::PointsArray points;
        points.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (uint32 index = 1; index <= path->size(); ++index)
        {
            auto waypoint = path->find(index);
            if (waypoint == path->end())
            {
                me->DespawnOrUnsummon(100);
                return;
            }
            points.emplace_back(waypoint->second->x, waypoint->second->y, waypoint->second->z);
        }
        Movement::MoveSplineInit movement(*me);
        movement.MovebyPath(points);
        movement.SetWalk(false);
        if (movement.Launch() <= 0)
        {
            me->DespawnOrUnsummon(100);
            return;
        }
        _spline = me->movespline->GetId();
        player->SetClientControl(me, false);
    }

    void SetGUID(ObjectGuid const& /*guid*/, int32 quest) override { _quest = quest; }

    void UpdateAI(uint32 diff) override
    {
        if (!_spline)
        {
            VehicleAI::UpdateAI(diff);
            return;
        }

        TempSummon* summon = me->ToTempSummon();
        Player* owner = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (!owner || !owner->IsAlive() || owner->GetVehicleBase() != me ||
            (_quest && owner->FindQuestSlot(_quest) >= MAX_QUEST_LOG_SIZE && !owner->GetQuestRewardStatus(_quest)) ||
            me->movespline->GetId() != _spline || me->movespline->Finalized())
        {
            if (owner && owner->GetVehicleBase() == me)
                owner->ExitVehicle();
            me->DespawnOrUnsummon(100);
        }
    }

private:
    uint32 _spline = 0;
    uint32 _quest = 0;
};

class script_ashenvale_avana_nightsaber : public CreatureScript
{
public:
    script_ashenvale_avana_nightsaber() : CreatureScript("npc_ashenvale_avana_nightsaber") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->ToTempSummon() && creature->GetVehicleKit())
            return new npc_ashenvale_avana_nightsaber(creature);
        return new SmartAI(creature);
    }
};

struct npc_ashenvale_sentinel_avana : SmartAI
{
    explicit npc_ashenvale_sentinel_avana(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 10339 || option != 0)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        if (!player || me->GetEntry() != Avana || !CanRequestNightsaber(*player) ||
            player->PlayerTalkClass->GetGossipMenu().GetMenuId() != menu ||
            !player->PlayerTalkClass->GetGossipMenu().GetItem(option) ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->InSamePhase(me))
            return;

        CreatureData const* spawn = sObjectMgr->GetCreatureData(AvanaNightsaberSpawn);
        if (!spawn || spawn->id != Nightsaber || spawn->mapid != me->GetMapId())
            return;

        std::list<Creature*> nearby;
        me->GetCreatureListWithEntryInGrid(nearby, Nightsaber, 30.0f);
        for (Creature* actor : nearby)
            if (TempSummon* summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == player->GetGUID())
                return;

        Position const start{spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
        TempSummon* saber = me->GetMap()->SummonCreature(Nightsaber, start, nullptr, 180000, player,
            ObjectGuid::Empty, 0, NightsaberVehicle, player->GetGUID());
        if (!saber || !saber->GetVehicleKit())
        {
            if (saber)
                saber->DespawnOrUnsummon();
            return;
        }

        for (uint32 quest : {AstranaarQuest, 13645u, 1020u, 26474u})
            if (player->FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE)
            {
                player->BindQuestObject(quest, saber);
                saber->AI()->SetGUID(player->GetGUID(), quest);
                break;
            }

        player->CLOSE_GOSSIP_MENU();
        if (player->CastSpell(saber, RideNightsaber, true) != SPELL_CAST_OK)
            saber->DespawnOrUnsummon();
    }
};
}

namespace
{
constexpr uint32 DefendTheTree = 13935;
constexpr uint32 HalanniaEntry = 34377;
constexpr uint32 HalanniaSpawn = 112277;
constexpr uint32 ShadumbraMenu = 10506;
constexpr uint32 ShadeOfShadumbra = 3831;
constexpr uint32 SummonShadumbra = 61872;
constexpr uint32 ShadumbraProperties = 1821;
constexpr uint32 RideShadumbra = 65396;
constexpr uint32 ShadumbraPhase = 170;
constexpr uint32 ShadumbraDefeatReturn = 65405;

bool CanInvokeShadumbra(Player const& player, Creature const& halannia)
{
    return player.IsAlive() && player.GetQuestStatus(DefendTheTree) == QUEST_STATUS_INCOMPLETE &&
        !player.GetVehicle() && !player.IsMounted() && !player.isInFlight() &&
        halannia.GetEntry() == HalanniaEntry && halannia.GetDBTableGUIDLow() == HalanniaSpawn &&
        halannia.GetMapId() == 1 && player.IsWithinDistInMap(&halannia, INTERACTION_DISTANCE) &&
        player.InSamePhase(&halannia) && player.IsWithinLOSInMap(&halannia);
}

struct npc_ashenvale_halannia : ScriptedAI
{
    explicit npc_ashenvale_halannia(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || menu != ShadumbraMenu || option != 0 || !CanInvokeShadumbra(*player, *me) ||
            player->PlayerTalkClass->GetGossipMenu().GetMenuId() != menu ||
            !player->PlayerTalkClass->GetGossipMenu().GetItem(option))
            return;

        if (player->CastSpell(me, SummonShadumbra, true) == SPELL_CAST_OK)
            player->CLOSE_GOSSIP_MENU();
    }
};

struct npc_ashenvale_shadumbra : ScriptedAI
{
    explicit npc_ashenvale_shadumbra(Creature* creature) : ScriptedAI(creature) { }

    void UpdateLifecycle(uint32 diff) override
    {
        auto summon = me->ToTempSummon();
        auto vehicle = me->GetVehicleKit();
        if (!summon || !vehicle || !me->HasQuestObjectScope())
            return;

        // The native possessed AI can be active during a boarding callback.
        // Read the real driver from the kit on the original AI's lifecycle.
        auto driver = vehicle->GetPassenger(0);
        if (me->IsAlive() && driver && driver->GetGUID() == summon->GetSummonerGUID())
        {
            if (!_boarded)
            {
                _boarded = true;
                me->SetPhaseMask(2, false);
                me->SetPhaseId({ShadumbraPhase}, true);
                Talk(0, driver->GetGUID());
            }
            return;
        }

        if (!_boarded && _boardingGrace > diff)
        {
            _boardingGrace -= diff;
            return;
        }

        auto summoner = summon->GetSummoner();
        if (auto owner = summoner ? summoner->ToPlayer() : nullptr)
        {
            if (_boarded && !me->IsAlive() && owner->IsAlive() && owner->GetQuestStatus(DefendTheTree) == QUEST_STATUS_INCOMPLETE)
            {
                if (owner->GetVehicleBase() == me)
                    owner->ExitVehicle();
                me->CastSpell(owner, ShadumbraDefeatReturn, true);
            }
            owner->RemoveAurasDueToSpell(RideShadumbra);
        }
        summon->UnSummon();
    }

    void DamageTakenAfterScaling(Unit* /*attacker*/, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!_warned && me->HealthBelowPctDamaged(25, damage))
        {
            _warned = true;
            Talk(1, me->GetOwnerGUID());
        }
        else if (_warned && me->HealthAbovePct(50))
            _warned = false;
    }

private:
    uint32 _boardingGrace = 1000;
    bool _boarded = false;
    bool _warned = false;
};

class spell_ashenvale_invoke_shadumbra : public SpellScript
{
    PrepareSpellScript(spell_ashenvale_invoke_shadumbra);

    bool Validate(SpellInfo const* info) override
    {
        auto effect = info->GetEffect(EFFECT_0);
        return effect && effect->MiscValue == ShadeOfShadumbra && effect->MiscValueB == ShadumbraProperties &&
            uint32(effect->CalcValue()) == RideShadumbra && ValidateSpellInfo({RideShadumbra, ShadumbraDefeatReturn});
    }

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto player = GetCaster()->ToPlayer();
        auto halannia = player ? player->FindNearestCreature(HalanniaEntry, INTERACTION_DISTANCE) : nullptr;
        auto destination = GetHitDest();
        if (!halannia || !destination || !CanInvokeShadumbra(*player, *halannia))
            return;

        for (auto guid : *player->GetSummonList(ShadeOfShadumbra))
            if (auto shade = player->GetMap()->GetCreature(guid); shade && shade->IsAlive() && !shade->IsDespawn() &&
                shade->HasQuestObjectScope() && !shade->IsQuestObjectExpired())
                return;

        auto properties = sSummonPropertiesStore.LookupEntry(ShadumbraProperties);
        if (!properties || properties->Control != SUMMON_CATEGORY_VEHICLE)
            return;
        TempSummon* shade = player->GetMap()->SummonCreature(ShadeOfShadumbra, *destination, properties, 15 * MINUTE * IN_MILLISECONDS,
            player, halannia->GetGUID(), SummonShadumbra, 0, player->GetGUID());
        if (!shade)
            return;
        if (!shade->GetVehicleKit())
        {
            shade->UnSummon();
            return;
        }

        player->BindQuestObject(DefendTheTree, shade, false);
        shade->SetOwnerGUID(player->GetGUID());
        shade->SetCreatorGUID(player->GetGUID());
        shade->setFaction(player->getFaction());
        if (player->CastSpell(shade, RideShadumbra, true) != SPELL_CAST_OK)
            shade->UnSummon();
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_ashenvale_invoke_shadumbra::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_ashenvale_exit_shadumbra : public SpellScript
{
    PrepareSpellScript(spell_ashenvale_exit_shadumbra);

    void Leave(SpellEffIndex /*index*/)
    {
        auto player = GetHitPlayer();
        if (!player)
            return;

        auto shade = player->GetVehicleCreatureBase();
        if (shade && shade->GetEntry() == ShadeOfShadumbra && shade->GetOwnerGUID() == player->GetGUID() &&
            shade->HasQuestObjectScope())
            player->ExitVehicle();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ashenvale_exit_shadumbra::Leave, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
}

namespace
{
using namespace OtaWenUprising;

class npc_ashenvale_ota_wen : public CreatureScript
{
public:
    npc_ashenvale_ota_wen() : CreatureScript("npc_ashenvale_ota_wen") { }

    bool OnGossipHello(Player* player, Creature* ota) override
    {
        if (!CanSpeak(*player, *ota))
        {
            if (ota->GetDBTableGUIDLow() != OtaSpawn || !player->HasAura(Disguise) ||
                player->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE)
                return false;

            SendPage(*player, *ota, 10538, 14577);
            return true;
        }

        SendPage(*player, *ota, 10537, 14575, true);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* ota, uint32 sender, uint32 action) override
    {
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        if (sender != OtaSpawn || action != menu.GetMenuId() || !menu.GetItem(0) || !CanSpeak(*player, *ota))
            return false;

        if (action == 10537)
        {
            SendPage(*player, *ota, 10539, 14576, true);
            return true;
        }

        if (action != 10539)
            return false;

        bool alreadySaw = player->HasAura(Reveal);
        if (ota->CastSpell(player, Signal, true) == SPELL_CAST_OK && player->HasAura(Reveal) && StartUprising(*player, *ota))
        {
            Aura* reveal = player->GetAura(Reveal);
            reveal->SetMaxDuration(Duration);
            reveal->SetDuration(Duration);
            player->KilledMonsterCredit(Credit);
            SendPage(*player, *ota, 10538, 14577);
        }
        else if (!alreadySaw)
            player->RemoveAurasDueToSpell(Reveal);

        return true;
    }

private:
    static void SendPage(Player& player, Creature& ota, uint32 menuId, uint32 textId, bool choice = false)
    {
        player.PlayerTalkClass->ClearMenus();
        auto& menu = player.PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(menuId);
        if (choice)
            menu.AddMenuItem(menuId, 0, OtaSpawn, menuId);
        player.PlayerTalkClass->SendGossipMenu(textId, ota.GetGUID());
    }

    static bool StartUprising(Player& player, Creature& ota)
    {
        auto properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties)
            return false;

        // Captive positions inside the cage, and positions just west of the entrance.
        std::array<Position, 3> const inside{{{2363.51f, -1186.64f, 88.55f}, {2370.07f, -1182.44f, 88.65f}, {2379.59f, -1188.61f, 88.65f}}};
        std::array<Position, 3> const outside{{{2346.35f, -1195.14f, 88.74f}, {2346.35f, -1192.14f, 88.74f}, {2347.80f, -1198.14f, 88.74f}}};
        std::array<TempSummon*, 3> rebels{};
        std::array<TempSummon*, 3> defenders{};
        auto create = [&](uint32 entry, Position point)
        {
            point.m_positionZ = ota.GetMap()->GetHeight(ota.GetPhases(), point.GetPositionX(), point.GetPositionY(),
                point.GetPositionZ() + 2.0f, true, 5.0f, nullptr, &player);
            if (!std::isfinite(point.GetPositionZ()) || point.GetPositionZ() <= INVALID_HEIGHT)
                return static_cast<TempSummon*>(nullptr);
            return ota.GetMap()->SummonCreature(entry, point, properties, Duration, &player, ota.GetGUID(), Signal);
        };
        auto cancel = [&]
        {
            for (auto actors : {&rebels, &defenders})
                for (TempSummon* actor : *actors)
                    if (actor)
                        actor->DespawnOrUnsummon();
        };
        for (std::size_t i = 0; i < rebels.size(); ++i)
        {
            rebels[i] = create(Rebel, inside[i]);
            defenders[i] = create(Defender, outside[i]);
            if (!rebels[i] || !defenders[i] || !rebels[i]->IsInWorld() || !defenders[i]->IsInWorld())
            {
                cancel();
                return false;
            }
        }

        for (auto actors : {&rebels, &defenders})
            for (TempSummon* actor : *actors)
            {
                actor->CastSpell(actor, Hidden, true);
                actor->CastSpell(actor, Reveal, true);
                if (!actor->HasAura(Hidden) || !actor->HasAura(Reveal))
                {
                    cancel();
                    return false;
                }
            }

        for (std::size_t i = 0; i < rebels.size(); ++i)
        {
            rebels[i]->AI()->AttackStart(defenders[i]);
            defenders[i]->AI()->AttackStart(rebels[i]);
            if (rebels[i]->getVictim() != defenders[i])
            {
                cancel();
                return false;
            }
        }
        return true;
    }
};
}

namespace
{
class npc_ashenvale_raene_rod_recovery : public CreatureScript
{
public:
    npc_ashenvale_raene_rod_recovery() : CreatureScript("npc_ashenvale_raene_rod_recovery") { }

    CreatureAI* GetAI(Creature* creature) const override { return new SmartAI(creature); }

    bool OnGossipHello(Player* player, Creature* raene) override
    {
        if (!CanReplace(*player, *raene))
            return false;

        player->PrepareGossipMenu(raene, raene->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM_DB(3897, 0, DartolRod::RaeneSpawn, DartolRod::Rod);
        player->SendPreparedGossip(raene);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* raene, uint32 sender, uint32 action) override
    {
        if (sender != DartolRod::RaeneSpawn || action != DartolRod::Rod)
            return false;
        if (!CanReplace(*player, *raene))
            return true;

        ItemPosCountVec slots;
        auto result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, slots, DartolRod::Rod, 1);
        if (result != EQUIP_ERR_OK)
        {
            player->SendEquipError(result, nullptr, nullptr, DartolRod::Rod);
            return true;
        }

        if (auto item = player->StoreNewItem(slots, DartolRod::Rod, true))
        {
            player->SendNewItem(item, 1, true, false);
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
        }
        return true;
    }

private:
    static bool CanReplace(Player const& player, Creature const& raene)
    {
        return raene.GetEntry() == DartolRod::Raene && raene.GetDBTableGUIDLow() == DartolRod::RaeneSpawn &&
            raene.GetMapId() == 1 && raene.GetZoneId() == 331 && raene.IsAlive() && player.IsAlive() &&
            player.GetTeam() == ALLIANCE && player.GetQuestRewardStatus(DartolRod::QuestId) &&
            !player.GetQuestRewardStatus(DartolRod::Adornment) && !player.HasItemCount(DartolRod::Rod, 1, true) &&
            player.IsWithinDistInMap(&raene, INTERACTION_DISTANCE) && player.InSamePhase(&raene);
    }
};
}

void AddSC_ashenvale()
{
    new npc_torek();
    new npc_ruul_snowhoof();
    new npc_muglash();
    new go_naga_brazier();
    RegisterGameObjectAI(go_ashenvale_satyrnaar_fel_wood);
    RegisterCreatureAI(npc_ashenvale_durak);
    RegisterAuraScript(spell_ashenvale_siphon_felfire);
    RegisterCreatureAI(npc_ashenvale_sentinel_avana);
    new script_ashenvale_avana_nightsaber();
    RegisterCreatureAI(npc_ashenvale_halannia);
    RegisterCreatureAI(npc_ashenvale_shadumbra);
    RegisterSpellScript(spell_ashenvale_invoke_shadumbra);
    RegisterSpellScript(spell_ashenvale_exit_shadumbra);
    new npc_ashenvale_ota_wen();
    new npc_ashenvale_raene_rod_recovery();
}
