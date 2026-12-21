/*
Cosmetic toDo:
-- spell 74076 by 43359
-- spell 74070 by 43359 
-- spell 74072 by 43359
-- spell 74085 by 43359
*/

#include "ScriptPCH.h"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "GoblinEscapePods.h"
#include "Group.h"
#include "OldFriendsFlight.h"
#include "QuestObjectScope.h"
#include "ScriptedEscortAI.h"
#include "QuestData.h"
#include "SmartAI.h"
#include "SpellPackets.h"
#include "SurrenderOrElse.h"
#include "TemporarySummon.h"

enum isle_quests
{
    QUEST_DONT_GO_INTO_LIGHT                     = 14239,
    QUEST_MINER_TROUBLES                         = 14021, // Miner Troubles
    QUEST_CAPTURE_UNKNOWN                        = 14031, // Capturing the Unknown
    QUEST_WEED_WHACKER                           = 14236, // Weed Whacker
    QUEST_WARCHIEF_REVENGE                       = 14243, // Warchief's Revenge
    QUEST_CLUSTER_CLUCK                          = 24671, // Cluster Cluck
    QUEST_BIGGEST_EGG                            = 24744, // The Biggest Egg Ever
    QUEST_INVASION_IMMINENT                      = 24856, // Invasion Imminent!
    QUEST_IRRESTIBLE_POOL_PONY                   = 24864, // Irresistible Pool Pony
    QUEST_SURRENDER_OR_ELSE                      = 24868, // Surrender or Else!
    QUEST_ZOMBIES_VS_ROCKET_BOOTS                 = 24942,
    QUEST_CHILDREN_OF_TURTLE                     = 24954, // Children of a Turtle God
    QUEST_VOLCANOTH                              = 24958, // Volcanoth!
    QUEST_OLD_FRIENDS                            = 25023, // Old Friends
    QUEST_LETS_RIDE                              = 25100,
    QUEST_COLA_GIVE_YOU_IDEAS                    = 25110, // Kaja'Cola Gives You IDEAS! (TM)
    QUEST_MORALE_BOOST                           = 25122, // Morale Boost
    QUEST_WILD_MINE_CART_RIDE                    = 25184, // Wild Mine Cart Ride
    QUEST_ESCAPE_VELOCITY                        = 25214, // Escape Velocity
    QUEST_FINAL_CONFRONTATION                    = 25251, // Final Confrontation
};

enum isle_spells
{
    //Intro
    SPELL_SUMMON_DOC_ZAPNOZZLE                   = 69018, // Don't Go Into The Light!: Summon Doc Zapnozzle
    SPELL_NEAR_DEATH                             = 69010, // Near Death!
    SPELL_DOC_TO_CHAR                            = 69085, // Don't Go Into The Light!: Force Cast from Doc to Character + proc 69086
    SPELL_INTRO_VISUAL                           = 69085,
    SPELL_INTRO_RES                              = 69022,
    SPELL_INVISIBLE_INRO_DUMMY                   = 76354,
    SPELL_SUMMON_FRIGTNED_MINER                  = 68059,
    SPELL_SUMMON_ORE_CART                        = 68064,
    SPELL_VISUAL_ORE_CART_CHAIN                  = 68122,
    SPELL_VISUAL_CART_TRANSFORM                  = 68065,
    SPELL_PHOTO_VISUAL_SCREEN_EFFECT             = 70649, // Capturing The Unknown: Player's Screen Effect
    SPELL_PHOTO_VISUAL_BIND_SIGHT                = 70641, // Capturing The Unknown: Player's Bind Sight
    SPELL_PHOTO_SNAPSHOT                         = 68281, // KTC Snapflash
    SPELL_SHOOT                                  = 15620,
    SPELL_VISUAL_VILE_CAPTURE                    = 68295,
    SPELL_SUMMON_WW_CHANNEL_BUNNY                = 68216, // Weed Whacker: Summon Weed Whacker Channel Bunny
    SPELL_WEED_WHACKER                           = 68212, // Weed Whacker DMG aura
    SPELL_WEED_WHACKER_BUF                       = 68824, // Weed Whacker
    SPELL_PHASE_4                                = 67852,
    SPELL_PHASE_8                                = 67853,
    SPELL_TRALL_CHAIN_LIGHTING_RIGHT             = 68441,
    SPELL_TRALL_CHAIN_LIGHTING_LEFT              = 68440,
    SPELL_VISUAL_FLAME_AFTER_LIGHTING            = 42345,
    SPELL_VISUAL_UP_UP_ROCKET                    = 68813, // Up, Up & Away!: Force Cast from Sling Rocket
    SPELL_UP_UP_AWAY_KILL_CREDIT                 = 66127, // Up, Up & Away!: Kill Credit + Explosion
    SPELL_VISUAL_ROCKET_BLAST                    = 66110, // Rocket Scouting: Rocket Blast
    SPELL_REMOTE_CONTROL_FIREWORKS               = 71170, // Remote Control Fireworks
    SPELL_CC_FIREWORKS_VISUAL                    = 74177, // Cluster Cluck: Remote Control Fireworks Visual
    SPELL_PERMAMENT_DEATH                        = 29266,
    SPELL_FROST_NOWA                             = 11831,
    SPELL_FROSTBALL                              = 9672,
    SPELL_SUMMON_HATCHLONG1                      = 71919,
    SPELL_SUMMON_HATCHLONG2                      = 71918,
    SPELL_SUMMON_HATCHLONG3                      = 83115,
    SPELL_SUMMON_HATCHLONG4                      = 83116,
    SPELL_PONNY_AURA                             = 71914, // Surrender Or Else!: Faceless of the Deep - Beam Effect
    SPELL_SOE_FREEZE_ANIM                        = 72126, // Surrender Or Else!: Faceless of the Deep - Freeze Anim
    SPELL_SOE_ABSORPTION_SHIELD                  = 72055, // Absorption Shield
    SPELL_SOE_BEAM_EFFECT                        = 72076, 
    SPELL_SOE_STRANGE_TENTACLE                   = 71910, // Strange Tentacle: Base Effect
    SPELL_SHADOW_CRASH                           = 75903, // Shadow Crash
    SPELL_ENVELOPING_WINDS                       = 72518, // Enveloping Winds
    SPELL_ENVELOPING_WINDS_CAPTURED              = 72522, 
    SPELL_ZOMBIES_ROCKET_BOOTS_AICAST_ENTER      = 72897, // Zombies vs. Super Booster Rocket Boots: AICast on Enter Seat
    SPELL_ZVSBRB_SUMMON_BOOTS                    = 72889,
    SPELL_ZVSBRB_NEW_BOOTS                       = 72948, // Zombies vs. Super Booster Rocket Boots: New Boots from Gossip. ToDo: add gossip and item check
    SPELL_ZVSBRB_DAMAGE_AURA                     = 72885, // Zombies vs. Super Booster Rocket Boots: Damage - Trigger
    SPELL_OF_BIND                                = 73135, // Old Friends: Quest Accept & Bind
    SPELL_OF_SUMMON_BOMBER                       = 73105, // Old Friends: Summon Flying Bomber
    SPELL_LETS_RIDE_SUMMON_BASTIA                = 73532,
    SPELL_KCGYI_SUMMON_GREELY                    = 73603, // Kaja'Cola Gives You IDEAS! (TM): Summon Assistant Greely
    SPELL_FM_IZZY_FREED                          = 73613, // Free Their Minds: Izzy Freed
    SPELL_FM_GOOBER_FREED                        = 73614, // Free Their Minds: Gobber Freed
    SPELL_FM_ACE_FREED                           = 73602, 
    SPELL_EC_ON_INTERACT                         = 73947, // Escape Velocity: On Interact
    SPELL_EC_ROCKETS                             = 73948, // Escape Velocity: Rockets
};

enum isle_items
{
    ITEM_IRRESISTIBLE_POOL_PONY                   = 50602,
    ITEM_SUPER_BOOSTER_ROCKET_BOOTS                = 52013,
    ITEM_REMOTE_CONTROL_FIREWORKS                = 52712,
};

enum isle_npc
{
    NPC_DOC_ZAPNNOZZLE                           = 36608,
    NPC_GIZMO                                    = 36600, // Geargrinder Gizmo
    NPC_FRIGHTENED_MINER                         = 35813, // Frightened Miner
    NPC_FOREMAN_DAMPWICK                         = 35769, // Foreman Dampwick
    NPC_ORE_CART                                 = 35814, // Miner Troubles Ore Cart 35814
    NPC_QUEST_MINE_TROUBLES_CREDIT               = 35816,
    NPC_CLUSTER_CLUCK_KILL_CREDIT                = 38117, // Cluster Cluck Kill Credit
    NPC_RAPTOR                                   = 38187,
    NPC_BAMM_MEGABOMB                            = 38122, // Bamm Megabomb <Hunter Trainer>
    NPC_ASSISTANT_GREELY                         = 38124, // Assistant Greely
    NPC_ELM_PURPOSE_BUNNY                        = 24021, // ELM General Purpose Bunny (scale x0.01)
    NPC_NAGA_HATCHLING                           = 38412, // Naga Hatchling
    NPC_NAGA_HATCHLING2                          = 44578, // Naga Hatchling
    NPC_NAGA_HATCHLING3                          = 44579, // Naga Hatchling
    NPC_NAGA_HATCHLING4                          = 44580, // Naga Hatchling
    NPC_NAGA_KILL_CREDIT                         = 38413, // Naga Hatchling Kill Credit
    NPC_NAGA_PROTECTOR_HATCHLING                 = 38360,
    NPC_OOMLOT_SHAMAN                            = 38644, // Oomlot Shaman
    NPC_GOBLIN_ZOMBIE                            = 38753, // Goblin Zombie
    NPC_SUPER_BOOSTER_ROCKET_BOOTS                = 38802,
    NPC_BASTIA_2                                 = 39152,
    NPC_KCGYI_GREELY                             = 39199,
    NPC_MB_KEZAN_CITIZEN                         = 38745, //Kezan Citizen
    NPC_MB_KEZAN_CITIZEN2                        = 38409,
    NPC_MB_IZI                                   = 38647,
    NPC_MB_GOOBER                                = 38746,
    NPC_MB_ACE                                   = 38441,
};

enum isle_sound
{
    SOUND_HATCHLING                             = 3437,
    MUSIC_VOLCANO                               = 23722,
};

enum isle_go
{
    GO_KAJAMITE_ORE                             = 195622, // Kaja'mite Ore
    GO_RAPTOR_TRAP                              = 201972, // Raptor Trap
    GO_RAPTOR_EGG                               = 201974,
};

enum isle_events
{
    EVENT_THE_VERY_BEGINING_1                      = 1,
    EVENT_THE_VERY_BEGINING_2                      = 2,
    EVENT_THE_VERY_BEGINING_3                      = 3,
    EVENT_THE_VERY_BEGINING_4                      = 4,
    EVENT_THE_VERY_BEGINING_5                      = 5,
    EVENT_THE_VERY_BEGINING_6                      = 6,
    EVENT_THE_VERY_BEGINING_7                      = 7,
    EVENT_THE_VERY_BEGINING_8                      = 8,
    EVENT_THE_VERY_BEGINING_9                      = 9,
    EVENT_THE_VERY_BEGINING_10                     = 10,
    EVENT_THE_VERY_BEGINING_11                     = 11,
    EVENT_THE_VERY_BEGINING_12                     = 12,
    EVENT_THE_VERY_BEGINING_13                     = 13,

    EVENT_GENERIC_1                                = 1,
    EVENT_GENERIC_2                                = 2,
    EVENT_GENERIC_3                                = 3,
    EVENT_GENERIC_4                                = 4,
    EVENT_GENERIC_5                                = 5,
    EVENT_GENERIC_6                                = 6,

    EVENT_POINT_MINE                               = 1000,
};

enum isle_emote
{
    EMOTE_FIND_MINE                                = 396,
    EMOTE_FIND_MINING                              = 233,
    EMOTE_SAFE_ORC                                 = 66,
    EMOTE_HATCHLING                                = 35,
};

enum gizmo_text
{
    TEXT_GIZMO_QUEST                             = 1,
};


class npc_gizmo : public CreatureScript
{
    public:
        npc_gizmo() : CreatureScript("npc_gizmo") { }

    struct npc_gizmoAI : public ScriptedAI
    {
        npc_gizmoAI(Creature* creature) : ScriptedAI(creature)
        {
            me->m_invisibilityDetect.AddFlag(INVISIBILITY_UNK7);
            me->m_invisibilityDetect.AddValue(INVISIBILITY_UNK7, 100000);
        }

        EventMap events;
        GuidSet m_player_for_event;
        void Reset() override
        {
            m_player_for_event.clear();
            events.ScheduleEvent(EVENT_GENERIC_1, 1000);
        }

        void OnStartQuest(Player* player, Quest const* quest) override
        {
            if (!player || !quest || me->GetMapId() != GoblinEscapePods::MapId || me->GetDBTableGUIDLow() != 243173 ||
                (quest->GetQuestId() != GoblinEscapePods::MaleQuest && quest->GetQuestId() != GoblinEscapePods::FemaleQuest))
                return;

            sCreatureTextMgr->SendChat(me, TEXT_GIZMO_QUEST, player->GetGUID());
        }

        // Remove from conteiner for posibility repeat it.
        // If plr disconect or not finish quest.
        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            m_player_for_event.erase(guid);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who ? who->ToPlayer() : nullptr;
            if (player && player->HasAura(SPELL_NEAR_DEATH))
            {
                // waiting then plr finish movie.
                if (player->isWatchingMovie())
                    return;

                GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
                if (itr == m_player_for_event.end())
                {
                    //me->CastSpell(537.135f, 3272.25f, 0.18f, SPELL_SUMMON_DOC_ZAPNOZZLE, true);
                    Position pos;
                    pos.Relocate(537.135f, 3272.25f, 0.18f, 2.46f);
                    if (TempSummon* summon = me->GetMap()->SummonCreature(NPC_DOC_ZAPNNOZZLE, pos))
                    {
                        summon->AddPlayerInPersonnalVisibilityList(who->GetGUID());
                        summon->AI()->SetGUID(who->GetGUID(), 0);
                        summon->AI()->SetGUID(me->GetGUID(), 1);
                        m_player_for_event.insert(who->GetGUID());
                    }
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                events.ScheduleEvent(EVENT_GENERIC_1, 1000);
                if (Player* p = me->FindNearestPlayer(50.0f, true))
                    MoveInLineOfSight(p);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_gizmoAI(creature);
    }
};

namespace GoblinEscapePods
{
constexpr uint32 Survivor = 34748;
constexpr uint32 Gallywix = 35649;
constexpr uint32 SummonSurvivor = 66137;
constexpr uint32 SummonGallywix = 67845;

bool IsShorePod(GameObject const* pod)
{
    return pod && IsShorePod(pod->GetMapId(), pod->GetEntry(), pod->GetDBTableGUIDLow());
}

uint32 ActiveQuest(Player const* player)
{
    if (!player || player->getRace() != RACE_GOBLIN)
        return 0;
    uint32 const quest = player->getGender() == GENDER_FEMALE ? FemaleQuest : MaleQuest;
    return player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE ? quest : 0;
}

struct go_lost_isles_escape_pod : GameObjectAI
{
    explicit go_lost_isles_escape_pod(GameObject* object) : GameObjectAI(object) { }

    bool CanOpen(Player const* player) const
    {
        return ActiveQuest(player) && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
            go->IsInWorld() && go->isSpawned() && go->getLootState() == GO_READY &&
            !go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
            player->canSeeOrDetect(go) && go->IsWithinDistInMap(player, go->GetInteractionDistance()) &&
            player->IsWithinLOSInMap(go);
    }

    bool GossipUse(Player* player) override
    {
        if (!IsShorePod(go))
            return false;
        if (OpeningPlayer == player->GetGUID() && CanOpen(player))
        {
            OpeningPlayer.Clear();
            Rescue(*player);
        }
        return true;
    }

    ObjectGuid OpeningPlayer;

private:
    void Rescue(Player& player)
    {
        uint32 const quest = ActiveQuest(&player);
        bool const first = player.GetQuestObjectiveData(quest, Survivor) == 0;
        uint32 const entry = first ? Gallywix : Survivor;
        uint32 const spell = first ? SummonGallywix : SummonSurvivor;
        auto const* properties = sSummonPropertiesStore.LookupEntry(first ? 942 : 64);
        if (!properties)
            return;

        TempSummon* rescued = go->GetMap()->SummonCreature(entry, go->GetPosition(), properties, 15000,
            &player, go->GetGUID(), spell, 0, player.GetGUID());
        if (!rescued || !rescued->IsInWorld())
        {
            TC_LOG_ERROR("scripts", "Goblin Escape Pods: pod %llu could not publish creature %u", go->GetDBTableGUIDLow(), entry);
            return;
        }

        player.BindQuestObject(quest, rescued);
        rescued->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (first)
            rescued->MonsterSay(35947, LANG_UNIVERSAL, player.GetGUID());

        go->SetGoState(GO_STATE_ACTIVE);
        go->SetLootState(GO_JUST_DEACTIVATED, &player);
        // The quest counts a rescue even when the first occupant is Gallywix.
        player.KilledMonsterCredit(Survivor);
    }
};

class spell_lost_isles_escape_pod_opening : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_escape_pod_opening);

    static go_lost_isles_escape_pod* PodAI(GameObject* pod)
    {
        return IsShorePod(pod) ? dynamic_cast<go_lost_isles_escape_pod*>(pod->AI()) : nullptr;
    }

    SpellCastResult CheckCast()
    {
        auto* pod = PodAI(GetExplTargetGObj());
        if (!pod)
            return SPELL_CAST_OK;

        auto* player = GetCaster()->ToPlayer();
        if (!pod->CanOpen(player))
            return SPELL_FAILED_BAD_TARGETS;

        auto const attempt = player->GetQuestCancellationReceipt(ActiveQuest(player));
        if (!_attempt)
            _attempt = attempt;
        return _attempt && _attempt == attempt && !_attempt->load() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BeginOpening(SpellEffIndex effect)
    {
        auto* pod = PodAI(GetHitGObj());
        if (!pod)
            return;

        auto* player = GetCaster()->ToPlayer();
        if (!pod->CanOpen(player) || !_attempt || _attempt->load() ||
            _attempt != player->GetQuestCancellationReceipt(ActiveQuest(player)))
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        // EffectOpenLock validates the native lock before calling GameObject::Use.
        pod->OpeningPlayer = player->GetGUID();
    }

    void EndOpening()
    {
        if (auto* pod = PodAI(GetHitGObj()))
            pod->OpeningPlayer.Clear();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_escape_pod_opening::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_escape_pod_opening::BeginOpening, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
        AfterHit += SpellHitFn(spell_lost_isles_escape_pod_opening::EndOpening);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}



enum intro_text
{
    TEXT_INTRO_1                                   = 0,
    TEXT_INTRO_2                                   = 1,
    TEXT_INTRO_3                                   = 2,
    TEXT_INTRO_4                                   = 3,
    TEXT_INTRO_5                                   = 4,
};

class npc_doc_zapnnozzle : public CreatureScript
{
    public:
        npc_doc_zapnnozzle() : CreatureScript("npc_doc_zapnnozzle") { }

    struct npc_doc_zapnnozzleAI : public ScriptedAI
    {
        npc_doc_zapnnozzleAI(Creature* creature) : ScriptedAI(creature)
        {
            creature->m_invisibilityDetect.AddFlag(INVISIBILITY_UNK7);
            creature->m_invisibilityDetect.AddValue(INVISIBILITY_UNK7, 100000);
        }

        ObjectGuid plrGUID;
        ObjectGuid gizmoGUID;
        EventMap events;

        void Reset() override
        {
            plrGUID.Clear();
            gizmoGUID.Clear();
            events.Reset();
        }

        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            switch(id)
            {
                case 0: plrGUID = guid; break;
                case 1:
                    gizmoGUID = guid;
                    events.ScheduleEvent(EVENT_THE_VERY_BEGINING_1, 1000);
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_THE_VERY_BEGINING_1:
                        sCreatureTextMgr->SendChat(me, TEXT_INTRO_1, plrGUID);
                        events.ScheduleEvent(++eventId, 2000);
                        break;
                    case EVENT_THE_VERY_BEGINING_2:
                        events.ScheduleEvent(++eventId, 3000);
                        if (Creature* gizmo = Unit::GetCreature(*me, gizmoGUID))
                            sCreatureTextMgr->SendChat(gizmo, TEXT_INTRO_1, plrGUID);
                        break;
                    case EVENT_THE_VERY_BEGINING_3:
                        sCreatureTextMgr->SendChat(me, TEXT_INTRO_2, plrGUID);
                        events.ScheduleEvent(++eventId, 3000);
                        break;
                    case EVENT_THE_VERY_BEGINING_4:
                        if (Player* target = sObjectAccessor->GetPlayer(*me, plrGUID))
                            DoCast(target, SPELL_INTRO_VISUAL);
                        sCreatureTextMgr->SendChat(me, TEXT_INTRO_3, plrGUID);
                        events.ScheduleEvent(++eventId, 1000);
                        break;
                    case EVENT_THE_VERY_BEGINING_5:
                    case EVENT_THE_VERY_BEGINING_6:
                    case EVENT_THE_VERY_BEGINING_8:
                    case EVENT_THE_VERY_BEGINING_9:
                        if (Player* target = sObjectAccessor->GetPlayer(*me, plrGUID))
                            DoCast(target, SPELL_INTRO_RES);
                        events.ScheduleEvent(++eventId, 2500);
                        break;
                    case EVENT_THE_VERY_BEGINING_7:
                        if (Player* target = sObjectAccessor->GetPlayer(*me, plrGUID))
                            DoCast(target, SPELL_INTRO_RES);
                        events.ScheduleEvent(++eventId, 2000);
                        sCreatureTextMgr->SendChat(me, TEXT_INTRO_4, plrGUID);
                        break;
                    case EVENT_THE_VERY_BEGINING_10:
                        sCreatureTextMgr->SendChat(me, TEXT_INTRO_5, plrGUID);
                        events.ScheduleEvent(++eventId, 2000);
                        break;
                    case EVENT_THE_VERY_BEGINING_11:
                        me->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                        if (Player* target = sObjectAccessor->GetPlayer(*me, plrGUID))
                            target->RemoveAura(SPELL_NEAR_DEATH);
                        me->RemoveAura(SPELL_INVISIBLE_INRO_DUMMY);   
                        me->DespawnOrUnsummon(30000);
                        if (Creature* gizmo = Unit::GetCreature(*me, gizmoGUID))
                            gizmo->AI()->SetGUID(plrGUID, 0);
                        break;
                    default:
                        break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_doc_zapnnozzleAI(creature);
    }
};

// NPC_FOREMAN_DAMPWICK                         = 35769, //Foreman Dampwick

enum foreman_text
{
    TEXT_FOREMAN_0          = 0,
    TEXT_FOREMAN_1          = 1,
};

class npc_foreman_dampwick : public CreatureScript
{
    public:
        npc_foreman_dampwick() : CreatureScript("npc_foreman_dampwick") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    { 
        player->CLOSE_GOSSIP_MENU();
        if (action == 1)
        {
            if (player->GetQuestStatus(QUEST_MINER_TROUBLES) != QUEST_STATUS_INCOMPLETE)
                return true;

            player->IncompleteQuest(QUEST_MINER_TROUBLES);
            creature->AI()->OnStartQuest(player, sQuestDataStore->GetQuestTemplate(QUEST_MINER_TROUBLES));
        }
        return true;
    }

    struct npc_foreman_dampwickAI : public ScriptedAI
    {
        npc_foreman_dampwickAI(Creature* creature) : ScriptedAI(creature)
        {

        }

        void OnStartQuest(Player* player, Quest const* quest) override
        {
            if (!quest || quest->GetQuestId() != QUEST_MINER_TROUBLES || player->GetMapId() != 648)
                return;

            Position const point{492.4184f, 2976.321f, 8.040207f, 0.0f};
            auto const* properties = sSummonPropertiesStore.LookupEntry(2261);
            if (player->GetMap()->SummonCreature(NPC_FRIGHTENED_MINER, point, properties, 0, player,
                ObjectGuid::Empty, SPELL_SUMMON_FRIGTNED_MINER))
                sCreatureTextMgr->SendChat(me, TEXT_FOREMAN_0, player->GetGUID());
        }

        void OnQuestReward(Player* player, Quest const* quest) override
        {
            if (!quest || quest->GetQuestId() != QUEST_MINER_TROUBLES)
                return;

            sCreatureTextMgr->SendChat(me, TEXT_FOREMAN_1, player->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_foreman_dampwickAI(creature);
    }
};

enum miner_text
{
    TEXT_MINER_0      = 0,
    TEXT_MINER_1      = 1,
    TEXT_MINER_2      = 2,
    TEXT_MINER_3      = 3,
    TEXT_MINER_4      = 4,
    TEXT_MINER_5      = 5,
};

//! If something wrong loot ak SPELL_ATTR3_NO_INITIAL_AGGRO on spell.cpp
class npc_frightened_miner : public CreatureScript
{
public:
    npc_frightened_miner() : CreatureScript("npc_frightened_miner") {}

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_frightened_minerAI (creature);
    }

    struct npc_frightened_minerAI : public npc_escortAI
    {
        npc_frightened_minerAI(Creature* creature) : npc_escortAI(creature) {}

        ObjectGuid plrGUID;
        ObjectGuid cartGUID;
        ObjectGuid mineGUID;
        GuidSet minedOre;
        EventMap events;
        uint32 wpMine;

        void Reset() override
        {
            plrGUID.Clear();
            cartGUID.Clear();
            mineGUID.Clear();
            minedOre.clear();
            wpMine = 0;
            events.Reset();
            
        }

        void IsSummonedBy(Unit* summoner) override
        {
            Player* player = summoner ? summoner->ToPlayer() : nullptr;
            if (!player || !me->HasQuestObjectScope() || player->GetQuestStatus(QUEST_MINER_TROUBLES) != QUEST_STATUS_INCOMPLETE)
                return;

            plrGUID = player->GetGUID();
            Start(true, false, plrGUID);
            if (HasEscortState(STATE_ESCORT_ESCORTING))
                DoCast(me, SPELL_SUMMON_ORE_CART);
            else
                me->DespawnOrUnsummon();
        }

        void EnterEvadeMode() override
        {
            npc_escortAI::EnterEvadeMode();
            if (Creature* cart = Unit::GetCreature(*me, cartGUID))
                me->CastSpell(cart, SPELL_VISUAL_ORE_CART_CHAIN, true);
        }

        void JustSummoned(Creature* summon) override
        {
            if (summon->GetEntry() != NPC_ORE_CART || !summon->HasQuestObjectScope())
                return;

            summon->SetWalk(false);
            summon->SetSpeed(MOVE_RUN, 1.25f);
            summon->setFaction(35);
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            summon->SetReactState(REACT_PASSIVE);
            SetFollowerGUID(summon->GetGUID());
            //summon->GetMotionMaster()->MoveFollow(me, 1.0f, 0);
            cartGUID = summon->GetGUID();
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (me->IsQuestObjectExpired())
                return;

            if (Player* player = GetPlayerForEscort())
            {
                if (player->GetQuestStatus(QUEST_MINER_TROUBLES) == QUEST_STATUS_INCOMPLETE)
                    player->FailQuest(QUEST_MINER_TROUBLES);
                player->CancelQuestObjects(QUEST_MINER_TROUBLES);
            }
        }

        void SearchMine()
        {
            std::list<GameObject*> nearbyOre;
            me->GetGameObjectListWithEntryInGrid(nearbyOre, GO_KAJAMITE_ORE, 20.0f);
            GameObject* mine = nullptr;
            for (GameObject* ore : nearbyOre)
                if (ore->isSpawned() && !minedOre.count(ore->GetGUID()) && (!mine || me->GetDistance(ore) < me->GetDistance(mine)))
                    mine = ore;

            if (mine)
            {
                mineGUID = mine->GetGUID();
                SetEscortPaused(true);

                events.Reset();

                //Position pos;
                //pos = mine->GetNearPosition(1.0f, 0.0f);
                me->GetMotionMaster()->MovePoint(EVENT_POINT_MINE, mine->m_positionX, mine->m_positionY, mine->m_positionZ);
                me->HandleEmoteCommand(EMOTE_FIND_MINE);
            }else if (HasEscortState(STATE_ESCORT_PAUSED))
                SetEscortPaused(false);
        }
        
        void MovementInform(uint32 moveType, uint32 pointId) override
        {
            if (pointId == EVENT_POINT_MINE)
            {
                if (moveType == POINT_MOTION_TYPE && !mineGUID.IsEmpty() && HasEscortState(STATE_ESCORT_PAUSED))
                {
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_FIND_MINING);
                    events.RescheduleEvent(EVENT_GENERIC_1, 10000);
                }
                return;
            }
            if (HasEscortState(STATE_ESCORT_PAUSED))
                SearchMine();

            npc_escortAI::MovementInform(moveType, pointId);
        }

        void WaypointReached(uint32 pointId) override
        {            
            switch(pointId)
            {
                case 1:
                    sCreatureTextMgr->SendChat(me, TEXT_MINER_0, plrGUID);
                    if (Creature* cart = Unit::GetCreature(*me, cartGUID))
                        me->CastSpell(cart, SPELL_VISUAL_ORE_CART_CHAIN, true);
                    break;
                case 7:
                    sCreatureTextMgr->SendChat(me, TEXT_MINER_1, plrGUID);
                    break;
                case 10:
                case 14:
                case 17:
                case 22:
                    wpMine = pointId;
                    SearchMine();
                    break;
                case 23:
                    sCreatureTextMgr->SendChat(me, TEXT_MINER_5, plrGUID);
                    if (!me->IsQuestObjectExpired())
                        if (Player* player = GetPlayerForEscort())
                            if (player->GetQuestStatus(QUEST_MINER_TROUBLES) == QUEST_STATUS_INCOMPLETE)
                                player->KilledMonsterCredit(NPC_QUEST_MINE_TROUBLES_CREDIT);
                    break;
                case 24:
                    me->SetWalk(false);
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    // emotes only when in vehicle.
                    case EVENT_GENERIC_1:
                    {
                        uint32 text = 0;
                        switch(wpMine)
                        {
                            case 10: text = TEXT_MINER_2; break;
                            case 14: text = TEXT_MINER_3; break;
                            case 17: text = TEXT_MINER_4; break;
                        }
                        me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
                        SetEscortPaused(false);
                        if (text)
                            sCreatureTextMgr->SendChat(me, text, plrGUID);
                        if (GameObject* go = ObjectAccessor::GetGameObject(*me, mineGUID))
                        {
                            minedOre.insert(go->GetGUID());
                            if (Player* player = GetPlayerForEscort())
                            {
                                WorldPackets::GameObject::GoCustomAnim anim;
                                anim.ObjectGUID = go->GetGUID();
                                anim.PlayAsDespawn = true;
                                player->SendDirectMessage(anim.Write());
                            }
                        }
                        mineGUID.Clear();
                        break;
                    }
                }
            }
        }
    };
};


/*
DELETE FROM `spell_scripts` WHERE id = 68279;
INSERT INTO `spell_scripts` (`id`, `effIndex`, `delay`, `command`, `datalong`, `datalong2`, `dataint`, `x`, `y`, `z`, `o`) VALUES 
('68279', '0', '0', '15', '70649', '2', '0', '0', '0', '0', '0'),
('68279', '0', '1', '15', '70641', '3', '0', '0', '0', '0', '0'),
('68279', '0', '2', '15', '68281', '3', '0', '0', '0', '0', '0');
*/


/*-- on hit 68279 add aura  70649 on player
-- and cast 70641 on creature target witch add this aura - bind sight
-- and start channel 68281 on target witch add this aura
*/
class spell_photo_capturing : public SpellScriptLoader
{
public:
    spell_photo_capturing() : SpellScriptLoader("spell_photo_capturing") { }

    class spell_photo_capturing_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_photo_capturing_SpellScript);

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            Unit* caster =  GetCaster();
            if (!caster)
                return;

            Unit* target = GetHitUnit();
            if (!target || target->GetTypeId() != TYPEID_PLAYER)
                return;

            if (target->GetTypeId() == TYPEID_PLAYER &&
                target->ToPlayer()->GetQuestStatus(QUEST_CAPTURE_UNKNOWN) != QUEST_STATUS_INCOMPLETE)
                return;

            target->CastSpell(target, SPELL_PHOTO_VISUAL_SCREEN_EFFECT, true);
            target->CastSpell(caster, SPELL_PHOTO_VISUAL_BIND_SIGHT, true);
            target->CastSpell(caster, SPELL_PHOTO_SNAPSHOT, true);
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_photo_capturing_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_photo_capturing_SpellScript();
    }
};

//Capturing The Unknown: KTC Snapflash Effect
class spell_ctu_snap_effect : public SpellScriptLoader
{
public:
    spell_ctu_snap_effect() : SpellScriptLoader("spell_ctu_snap_effect") { }

    class spell_ctu_snap_effect_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_ctu_snap_effect_SpellScript);

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            Unit* caster =  GetCaster();
            if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
                return;

            if (caster->GetTypeId() == TYPEID_PLAYER &&
                caster->ToPlayer()->GetQuestStatus(QUEST_CAPTURE_UNKNOWN) != QUEST_STATUS_INCOMPLETE)
                return;

            Unit* target = GetHitUnit();
            if (!target)
                return;

            for (int32 i = INVISIBILITY_UNK5; i < INVISIBILITY_UNK10; ++i)
            {
                if (target->m_invisibility.HasFlag((InvisibilityType)i))
                {
                    caster->m_invisibilityDetect.DelFlag((InvisibilityType)i);
                    break;
                }
            }
            caster->UpdateObjectVisibility();
            caster->RemoveAurasDueToSpell(SPELL_PHOTO_VISUAL_SCREEN_EFFECT);
            caster->ToPlayer()->KilledMonsterCredit(target->GetEntry());
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_ctu_snap_effect_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_ctu_snap_effect_SpellScript();
    }
};

//Orc Scout
class npc_orc_scout : public CreatureScript
{
    public:
        npc_orc_scout() : CreatureScript("npc_orc_scout") { }

    struct npc_orc_scoutAI : public Scripted_NoMovementAI
    {
        npc_orc_scoutAI(Creature* creature) : Scripted_NoMovementAI(creature) { }

        uint32 check;
        void Reset() override
        {
            check = 5000;
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType dmgType) override
        {
            // God mode.
            damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            UpdateVictim();

            if (check <= diff)
            {
                Unit * target = me->getVictim();
                if (!target)
                {
                    target = me->SelectNearestTargetInAttackDistance(50.0f);
                    AttackStart(target);
                }
                if (target)
                    DoCast(target, SPELL_SHOOT);
                check = 5000;
            }else
                check -= diff;

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_orc_scoutAI(creature);
    }
};

//Strangle Vine
class npc_strangle_vine : public CreatureScript
{
    public:
        npc_strangle_vine() : CreatureScript("npc_strangle_vine") { }

    struct npc_strangle_vineAI : public Scripted_NoMovementAI
    {
        npc_strangle_vineAI(Creature* creature) : Scripted_NoMovementAI(creature) { }

        void Reset() override
        {

        }

        void OnCharmed(bool /*apply*/) override
        {
        }

        void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
        {
            if (passenger->GetTypeId() != TYPEID_UNIT)
                return;
            if (apply)
                passenger->CastSpell(passenger, SPELL_VISUAL_VILE_CAPTURE, true);
            else
            {
                passenger->RemoveAura(SPELL_VISUAL_VILE_CAPTURE);
                sCreatureTextMgr->SendChat(passenger->ToCreature(), TEXT_GENERIC_0);
                passenger->HandleEmoteCommand(EMOTE_SAFE_ORC);
                passenger->GetMotionMaster()->MovePoint(0, 606.6343f, 2785.689f, 88.11332f);
                passenger->ToCreature()->DespawnOrUnsummon(15000);
            }
                
        }

        void UpdateAI(uint32 diff) override
        {
            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_strangle_vineAI(creature);
    }
};

//Weed Whacker 
class spell_weed_whacker : public SpellScriptLoader
{
public:
    spell_weed_whacker() : SpellScriptLoader("spell_weed_whacker") { }

    class spell_weed_whacker_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_weed_whacker_SpellScript);

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            Unit* caster =  GetCaster();
            if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
                return;

            if (caster->GetTypeId() == TYPEID_PLAYER &&
                caster->ToPlayer()->GetQuestStatus(QUEST_WEED_WHACKER) != QUEST_STATUS_INCOMPLETE)
                return;

            if (caster->HasAura(SPELL_WEED_WHACKER))
            {
                caster->RemoveAura(SPELL_WEED_WHACKER);
                caster->RemoveAura(SPELL_WEED_WHACKER_BUF);
            }else
            {
                //caster->CastSpell(caster, 68216, true); // summon bunny
                //bunny cast channel on plr 68214 
                //if (TempSummon* summon = caster->GetMap()->SummonCreature(35903, *caster))
                //{
                //    summon->CastSpell(caster, 68214, true);
                //    summon->CastSpell(caster, 68217, true);
                //}

                caster->CastSpell(caster, SPELL_WEED_WHACKER, true);
                caster->CastSpell(caster, SPELL_WEED_WHACKER_BUF, true);
            }
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_weed_whacker_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_weed_whacker_SpellScript();
    }
};

/*
ServerToClient: SMSG_ON_MONSTER_MOVE (0x6E17) Length: 182 ConnectionIndex: 2 Time: 08/07/2012 10:46:08.603 Type: Unknown Opcode Type Number: 69708
GUID: Full: 0xF1508EE900066DF4 Type: Vehicle Entry: 36585 Low: 421364
Toggle AnimTierInTrans: False
Position: X: 867.7984 Y: 2821.093 Z: 108.3891
Move Ticks: 33381247
Spline Type: Normal (0)
Spline Flags: Walkmode, Parabolic (35651584)
Move Time: 47733
Vertical Speed: 7.431631
Async-time in ms: 45413
Waypoints: 32
Waypoint Endpoint: X: 1079.168 Y: 3239.45 Z: 81.53538
[0] Waypoint: X: 1080.983 Y: 3235.022 Z: 82.71225
[1] Waypoint: X: 1080.983 Y: 3222.522 Z: 86.21225
[2] Waypoint: X: 1071.483 Y: 3201.772 Z: 88.21225
[3] Waypoint: X: 1064.483 Y: 3190.772 Z: 88.96225
[4] Waypoint: X: 1047.733 Y: 3181.772 Z: 89.71225
[5] Waypoint: X: 1032.233 Y: 3166.522 Z: 89.71225
[6] Waypoint: X: 1020.983 Y: 3152.772 Z: 87.71225
[7] Waypoint: X: 1009.983 Y: 3138.272 Z: 83.96225
[8] Waypoint: X: 1000.733 Y: 3123.272 Z: 81.21225
[9] Waypoint: X: 991.7334 Y: 3115.522 Z: 80.21225
[10] Waypoint: X: 977.4834 Y: 3112.022 Z: 79.71225
[11] Waypoint: X: 954.7334 Y: 3111.522 Z: 80.71225
[12] Waypoint: X: 936.7334 Y: 3109.522 Z: 81.46225
[13] Waypoint: X: 921.7334 Y: 3100.772 Z: 79.46225
[14] Waypoint: X: 910.2334 Y: 3091.522 Z: 77.71225
[15] Waypoint: X: 891.2334 Y: 3076.522 Z: 75.71225
[16] Waypoint: X: 875.9834 Y: 3058.272 Z: 71.96225
[17] Waypoint: X: 867.2334 Y: 3040.272 Z: 68.21225
[18] Waypoint: X: 859.2334 Y: 3017.522 Z: 66.46225
[19] Waypoint: X: 861.9834 Y: 2996.522 Z: 65.96225
[20] Waypoint: X: 868.4834 Y: 2978.772 Z: 64.96225
[21] Waypoint: X: 879.2334 Y: 2964.772 Z: 63.96225
[22] Waypoint: X: 898.9834 Y: 2944.772 Z: 64.46225
[23] Waypoint: X: 916.2334 Y: 2930.272 Z: 64.96225
[24] Waypoint: X: 925.7334 Y: 2916.772 Z: 65.96225
[25] Waypoint: X: 926.2334 Y: 2893.772 Z: 69.46225
[26] Waypoint: X: 911.9834 Y: 2882.772 Z: 71.21225
[27] Waypoint: X: 897.9834 Y: 2867.772 Z: 74.46225
[28] Waypoint: X: 894.7334 Y: 2858.522 Z: 77.21225
[29] Waypoint: X: 892.2334 Y: 2848.022 Z: 83.96225
[30] Waypoint: X: 886.2334 Y: 2836.772 Z: 92.21225
*/
class npc_bastia : public CreatureScript
{
public:
    npc_bastia() : CreatureScript("npc_bastia") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_bastiaAI (creature);
    }

    struct npc_bastiaAI : public npc_escortAI
    {
        npc_bastiaAI(Creature* creature) : npc_escortAI(creature) {}

        bool PlayerOn;
        void Reset() override
        {
             PlayerOn       = false;
        }

        void OnCharmed(bool /*apply*/) override
        {
        }


        void PassengerBoarded(Unit* who, int8 seat, bool apply) override
        {
            Player* rider = who->ToPlayer();
            if (!apply || !rider)
                return;

            if (auto* bastia = CoastRide())
            {
                if (seat != 0 || bastia->GetSummonerGUID() != rider->GetGUID() || !HasRideQuest(*rider) ||
                    HasEscortState(STATE_ESCORT_ESCORTING))
                    return;

                _attempt = rider->GetQuestCancellationReceipt(QUEST_LETS_RIDE);
                if (!_attempt || _attempt->load(std::memory_order_acquire))
                    return;
                _departure = me->GetPosition();
            }

            PlayerOn = true;
            Start(false, true, rider->GetGUID());
        }

        void UpdateLifecycle(uint32 diff) override
        {
            auto* bastia = CoastRide();
            if (!bastia || _arrived)
                return;

            Unit* summoner = bastia->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            auto* vehicle = me->GetVehicleKit();
            Unit* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
            if (owner && HasRideQuest(*owner))
            {
                if (_attempt && owner == passenger && !_attempt->load(std::memory_order_acquire))
                    return;
                if (!_attempt && !passenger && diff < _boardingGrace)
                {
                    _boardingGrace -= diff;
                    return;
                }
            }

            if (passenger)
                passenger->ExitVehicle();
            if (_attempt && owner && owner->IsAlive() && owner->IsInWorld() && !owner->GetVehicle() && !owner->HasPendingTeleport())
                owner->NearTeleportTo(_departure);
            me->DespawnOrUnsummon();
        }

        void WaypointReached(uint32 i) override
        {
            switch(i)
            {
                case 20:
                    if (me->GetEntry() == NPC_BASTIA_2)
                        return;
                    //no break
                case 48:    // for NPC_BASTIA_2
                    if (Player* player = GetPlayerForEscort())
                    {
                        if (CoastRide())
                        {
                            if (!_attempt || _attempt->load(std::memory_order_acquire) || player->GetVehicleBase() != me ||
                                !HasRideQuest(*player))
                                return;
                            _arrived = true;
                        }
                        SetEscortPaused(true);
                        player->ExitVehicle();
                    }
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            
            if (PlayerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, 0);
                PlayerOn = false;
            }
        }

    private:
        TempSummon* CoastRide() const
        {
            return me->GetMapId() == 648 && me->GetEntry() == NPC_BASTIA_2 &&
                me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SPELL_LETS_RIDE_SUMMON_BASTIA ? me->ToTempSummon() : nullptr;
        }

        static bool HasRideQuest(Player const& rider)
        {
            auto const status = rider.GetQuestStatus(QUEST_LETS_RIDE);
            return rider.IsAlive() && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
        }

        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        Position _departure;
        uint32 _boardingGrace = 2000;
        bool _arrived = false;
    };
};

class npc_gyrochoppa : public CreatureScript
{
public:
    npc_gyrochoppa() : CreatureScript("npc_gyrochoppa") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_gyrochoppaAI (creature);
    }

    struct npc_gyrochoppaAI : public npc_escortAI
    {
        npc_gyrochoppaAI(Creature* creature) : npc_escortAI(creature) {}

        bool PlayerOn;
        void Reset() override
        {
             PlayerOn       = false;
        }

        void OnCharmed(bool /*apply*/) override
        {
        }


        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (!apply || who->GetTypeId() != TYPEID_PLAYER)
                return;

             PlayerOn = true;
             Start(false, true, who->GetGUID());
             who->ToPlayer()->PlayDistanceSound(16422, who->ToPlayer());
        }

        void WaypointReached(uint32 i) override
        {
            switch(i)
            {
                case 6:
                    if (Player* player = GetPlayerForEscort())
                    {
                        SetEscortPaused(true);
                        player->ExitVehicle();
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
                    }
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            
            if (PlayerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, 0);
                PlayerOn = false;
            }
        }
    };
};

// Meet Me Up Top: Quest Phase Controller Aura
// castom phaser. Blizz use it for remove phase 8 | 4 by i did it by removing them at spell_area... so just set phase logic
class spell_mmut_phase_controller : public SpellScriptLoader
{
    public:
        spell_mmut_phase_controller() : SpellScriptLoader("spell_mmut_phase_controller") { }

        class spell_mmut_phase_controller_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_mmut_phase_controller_AuraScript);

            void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
            {
                Unit* owner = GetUnitOwner();
                if (!owner || owner->GetTypeId() != TYPEID_PLAYER)
                    return;

                owner->ToPlayer()->GetPhaseMgr().RegisterPhasingAuraEffect(aurEff);    
                owner->UpdateObjectVisibility();
            }

            void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
            {
                Unit* owner = GetUnitOwner();
                if (!owner  || owner->GetTypeId() != TYPEID_PLAYER)
                    return;

                owner->ToPlayer()->GetPhaseMgr().UnRegisterPhasingAuraEffect(aurEff);
                owner->UpdateObjectVisibility();
            }

            void Register() override
            {
                AfterEffectApply += AuraEffectRemoveFn(spell_mmut_phase_controller_AuraScript::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
                AfterEffectRemove += AuraEffectRemoveFn(spell_mmut_phase_controller_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_mmut_phase_controller_AuraScript();
        }
};


//Chain Lightning trall
class spell_trall_chain_lightning : public SpellScriptLoader
{
public:
    spell_trall_chain_lightning() : SpellScriptLoader("spell_trall_chain_lightning") { }

    class spell_trall_chain_lightning_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_trall_chain_lightning_SpellScript);

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            Unit* caster =  GetCaster();
            if (!caster)
                return;

            Unit* target = GetHitUnit();
            if (!target || target->GetTypeId() == TYPEID_PLAYER)
                return;

            if (944.0f > target->GetPositionX() || 1030.0f < target->GetPositionX())
                target->CastSpell(target, SPELL_VISUAL_FLAME_AFTER_LIGHTING, true);
        }

        void FilterTargets(std::list<WorldObject*>& targets)
        {
            Unit* caster =  GetCaster();
            if (!caster)
                return;

            for (std::list<WorldObject*>::iterator itr = targets.begin(); itr != targets.end();)
            {
                if (983.0f < (*itr)->GetPositionX())    //left
                {
                    if (m_scriptSpellId == SPELL_TRALL_CHAIN_LIGHTING_LEFT)
                        ++itr;
                    else
                        targets.erase(itr++);
                }else
                {
                    if (m_scriptSpellId == SPELL_TRALL_CHAIN_LIGHTING_RIGHT)
                        ++itr;
                    else
                        targets.erase(itr++);
                }
            }
        }

        void Register() override
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_trall_chain_lightning_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
            OnEffectHitTarget += SpellEffectFn(spell_trall_chain_lightning_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_trall_chain_lightning_SpellScript();
    }
};

class npc_cyclone_of_the_elements : public CreatureScript
{
public:
    npc_cyclone_of_the_elements() : CreatureScript("npc_cyclone_of_the_elements") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_cyclone_of_the_elementsAI (creature);
    }

    struct npc_cyclone_of_the_elementsAI : public npc_escortAI
    {
        npc_cyclone_of_the_elementsAI(Creature* creature) : npc_escortAI(creature) {}

        bool _playerOn = false;
        bool _returning = false;
        uint32 _nextWaypoint = 0;
        Position _launch;

        void Reset() override
        {
            _playerOn = false;
            _returning = false;
            _nextWaypoint = 0;
        }

        void OnCharmed(bool /*apply*/) override
        {

        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (!apply || who->GetTypeId() != TYPEID_PLAYER)
                return;

            _playerOn = true;
            if (HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            _launch = me->GetPosition();
            Start(false, true, who->GetGUID());
            who->ToPlayer()->PlayDistanceSound(16424, who->ToPlayer());
        }

        void UpdateLifecycle(uint32 /*diff*/) override
        {
            auto* summon = me->ToTempSummon();
            if (!summon || me->GetMapId() != 648 || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 68408)
                return;

            Unit* summoner = summon->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (owner && owner->IsAlive())
            {
                QuestStatus const status = owner->GetQuestStatus(QUEST_WARCHIEF_REVENGE);
                if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
                    return;

                if (owner->GetVehicleBase() == me)
                {
                    owner->ExitVehicle();
                    // The patrol flies over both ships and water. Return an interrupted driver to the actual launch point.
                    if (owner->IsInWorld() && !owner->HasPendingTeleport())
                        owner->NearTeleportTo(_launch);
                }
            }

            me->DespawnOrUnsummon();
        }

        void MovementInform(uint32 movementType, uint32 point) override
        {
            npc_escortAI::MovementInform(movementType, point);
            // The escort advances its iterator after WaypointReached. Select the next leg afterward.
            if (_nextWaypoint)
            {
                SetCurentWP(_nextWaypoint);
                _nextWaypoint = 0;
            }
        }

        void WaypointReached(uint32 point) override
        {
            Player* rider = GetPlayerForEscort();
            if (rider && rider->GetVehicleBase() != me)
                rider = nullptr;

            if (point == 34)
            {
                if (rider)
                    rider->ExitVehicle();
                return;
            }
            if (_returning)
                return;

            if (rider && rider->GetQuestStatus(QUEST_WARCHIEF_REVENGE) == QUEST_STATUS_COMPLETE)
            {
                sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, rider->GetGUID());
                _nextWaypoint = 26;
                _returning = true;
            }
            else if (point == 25)
                _nextWaypoint = 4;
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);

            if (_playerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, 0);
                _playerOn = false;
            }
        }
    };
};

class npc_sling_rocket : public CreatureScript
{
public:
    npc_sling_rocket() : CreatureScript("npc_sling_rocket") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_sling_rocketAI (creature);
    }

    struct npc_sling_rocketAI : public npc_escortAI
    {
        npc_sling_rocketAI(Creature* creature) : npc_escortAI(creature) {}

        bool _playerOn = false;
        bool _landed = false;
        Position _launch;
        std::shared_ptr<QuestCancellationReceipt const> _attempt;

        void Reset() override
        {
            _playerOn = false;
            _landed = false;
            _attempt.reset();
        }

        void OnCharmed(bool /*apply*/) override
        {

        }

        void PassengerBoarded(Unit* who, int8 seat, bool apply) override
        {
            Player* rider = who ? who->ToPlayer() : nullptr;
            if (!rider || seat != 0)
                return;

            // This seat moves the player's camera through the script, without native vehicle charm.
            if (!apply)
            {
                if (rider->GetUnitBeingMoved() == me)
                    rider->SetClientControl(rider, true);
                _playerOn = false;
                return;
            }

            auto* rocket = OriginalRocket();
            if (!rocket || rocket->GetSummonerGUID() != rider->GetGUID() || !rider->IsAlive() ||
                rider->GetQuestStatus(14244) != QUEST_STATUS_INCOMPLETE || HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            _attempt = rider->GetQuestCancellationReceipt(14244);
            _launch = me->GetPosition();
            _playerOn = true;
            Start(false, true, rider->GetGUID());
            rider->PlayDistanceSound(2304, rider);
            me->CastSpell(me, SPELL_VISUAL_ROCKET_BLAST, true);
        }

        void UpdateLifecycle(uint32 /*diff*/) override
        {
            auto* rocket = OriginalRocket();
            if (!rocket || _landed)
                return;

            Unit* summoner = rocket->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (owner && owner->IsAlive())
            {
                bool const eligible = owner->GetQuestStatus(14244) == QUEST_STATUS_INCOMPLETE;
                if (eligible && (!_attempt || (!_attempt->load(std::memory_order_acquire) && owner->GetVehicleBase() == me)))
                    return;

                if (_attempt)
                {
                    if (owner->GetVehicleBase() == me)
                        owner->ExitVehicle();
                    if (owner->IsInWorld() && !owner->GetVehicle() && !owner->HasPendingTeleport())
                        owner->NearTeleportTo(_launch);
                }
            }

            me->DespawnOrUnsummon();
        }

        void CalcExitVehiclePos(Position& position) override
        {
            float x, y, z;
            if (_landed && GetWaypointPosition(8, x, y, z))
                position.Relocate(x, y, z, position.GetOrientation());
        }

        void WaypointReached(uint32 i) override
        {
            switch(i)
            {
                case 6:
                case 7:
                    me->CastSpell(me, SPELL_VISUAL_UP_UP_ROCKET, true);
                    break;
                case 8:
                    if (Player* rider = GetPlayerForEscort(); rider && rider->IsAlive() &&
                        rider->GetVehicleBase() == me && me->GetVehicleKit()->GetPassenger(0) == rider &&
                        rider->GetQuestStatus(14244) == QUEST_STATUS_INCOMPLETE && _attempt &&
                        !_attempt->load(std::memory_order_acquire))
                    {
                        _landed = true;
                        rider->ExitVehicle();
                        if (!rider->GetVehicle())
                            rider->CastSpell(rider, SPELL_UP_UP_AWAY_KILL_CREDIT, true);
                    }
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            
            if (_playerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, 0);
                _playerOn = false;
            }
        }

    private:
        TempSummon* OriginalRocket()
        {
            return me->GetMapId() == 648 && me->GetEntry() == 36505 &&
                me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 68804 ? me->ToTempSummon() : nullptr;
        }
    };
};

namespace
{
constexpr uint32 OilQuest = 25207, OilCredit = 39393, OilPlatform = 4952;
constexpr uint32 OilButton = 205061, OilButtonSpawn = 101806, OilFire = 202614;
constexpr uint32 OilController = 39383, OilControllerSpell = 73888, OilControllerProperties = 942;
constexpr uint32 OilFireDetection = 73893, OilCameraShake = 73905;
constexpr uint32 OilBlasts[] = {73904, 73890, 73891};
constexpr uint32 OilBlastDelays[] = {0, 550, 1700};

bool IsOilPlatformObject(GameObject const* object, uint32 entry)
{
    return object && object->GetMapId() == 648 && object->GetAreaId() == OilPlatform &&
        object->GetEntry() == entry && object->GetDBTableGUIDLow();
}

bool CanOperateOilButton(Player& player, GameObject const* button)
{
    return IsOilPlatformObject(button, OilButton) && button->GetDBTableGUIDLow() == OilButtonSpawn &&
        button->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && button->GetGOInfo()->spellCaster.spell == 73892 &&
        button->isSpawned() && !button->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && button->InSamePhase(&player) && player.canSeeOrDetect(button) &&
        button->IsWithinDistInMap(&player, button->GetInteractionDistance()) && button->IsWithinLOSInMap(&player);
}

void SendOilBlast(Player& player, ObjectGuid const& controllerGuid, Position const& target, uint32 spell)
{
    if (!player.IsAlive() || player.HasPendingTeleport() || player.GetMapId() != 648 ||
        player.GetQuestStatus(OilQuest) != QUEST_STATUS_COMPLETE || !player.HasAura(OilFireDetection))
        return;

    Creature* controller = player.GetMap()->GetCreature(controllerGuid);
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    if (!controller || controller->IsQuestObjectExpired() || !info)
        return;

    WorldPackets::Spells::PlaySpellVisual visual;
    visual.Source = controllerGuid;
    visual.TargetPosition = target;
    visual.SpellVisualID = info->GetSpellVisual(controller);
    if (spell == OilCameraShake)
        visual.Target = player.GetGUID();
    if (visual.SpellVisualID)
        player.SendDirectMessage(visual.Write());
}

void ShowOilExplosion(Player& player, ObjectGuid const& buttonGuid)
{
    if (!player.IsInWorld() || !player.IsAlive() || player.HasPendingTeleport() || player.GetMapId() != 648 ||
        player.GetQuestStatus(OilQuest) != QUEST_STATUS_COMPLETE ||
        player.GetQuestObjectiveData(OilQuest, OilCredit) != 1 || player.HasAura(OilFireDetection))
        return;
    auto* button = player.GetMap()->GetGameObject(buttonGuid);
    if (!IsOilPlatformObject(button, OilButton) || !button->isSpawned() || !button->InSamePhase(&player) ||
        !button->IsWithinDistInMap(&player, INTERACTION_DISTANCE * 3.f))
        return;

    auto const* summon = sSpellMgr->GetSpellInfo(OilControllerSpell);
    auto const* detection = sSpellMgr->GetSpellInfo(OilFireDetection);
    auto const* properties = sSummonPropertiesStore.LookupEntry(OilControllerProperties);
    if (!summon || !detection || !properties || summon->GetDuration(DIFFICULTY_NONE) <= 0 ||
        !summon->GetEffect(EFFECT_0, DIFFICULTY_NONE) ||
        summon->GetEffect(EFFECT_0, DIFFICULTY_NONE)->MiscValue != OilController)
        return;

    // The button's native 73900 has already credited the player and eligible group.
    // Publish only the summon effect of 73888, whose other effect would repeat that credit.
    auto* controller = player.GetMap()->SummonCreature(OilController, button->GetPosition(), properties,
        summon->GetDuration(DIFFICULTY_NONE), &player, buttonGuid, OilControllerSpell, 0, player.GetGUID());
    if (!controller)
        return;
    player.BindQuestObject(OilQuest, controller);

    TriggerCastData cast;
    cast.triggerFlags = TRIGGERED_FULL_MASK;
    cast.auraDuration = 30000;
    SpellCastTargets targets;
    targets.SetUnitTarget(&player);
    player.CastSpell(targets, detection, nullptr, cast);
    player.UpdateVisibilityForPlayer();

    auto const controllerGuid = controller->GetGUID();
    SendOilBlast(player, controllerGuid, player.GetPosition(), OilCameraShake);
    std::list<GameObject*> fires;
    button->GetGameObjectListWithEntryInGrid(fires, OilFire, 180.f);
    fires.remove_if([button](GameObject const* fire)
    {
        return !IsOilPlatformObject(fire, OilFire) || !fire->isSpawned() || !button->InSamePhase(fire);
    });
    fires.sort([button](GameObject const* first, GameObject const* second)
    {
        return button->GetExactDist(first) < button->GetExactDist(second);
    });
    if (fires.empty())
        return;

    // Launch from existing platform fire placements at increasing distances from the button.
    for (uint32 i = 0; i < std::size(OilBlasts); ++i)
    {
        auto fire = fires.begin();
        std::advance(fire, i * (fires.size() - 1) / (std::size(OilBlasts) - 1));
        Position const position = (*fire)->GetPosition();
        if (OilBlastDelays[i])
            player.AddQuestDelayedEvent(OilQuest, OilBlastDelays[i], [&player, controllerGuid, position, spell = OilBlasts[i]]
            {
                SendOilBlast(player, controllerGuid, position, spell);
            });
        else
            SendOilBlast(player, controllerGuid, position, OilBlasts[i]);
    }
}

struct go_lost_isles_oil_button : GameObjectAI
{
    explicit go_lost_isles_oil_button(GameObject* button) : GameObjectAI(button) { }

    bool GossipUse(Player* player) override
    {
        if (!IsOilPlatformObject(go, OilButton))
            return false;
        if (!CanOperateOilButton(*player, go) || player->GetQuestStatus(OilQuest) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->AddQuestDelayedEvent(OilQuest, 250, [player, guid = go->GetGUID()]
        {
            ShowOilExplosion(*player, guid);
        });
        return false;
    }
};

struct go_lost_isles_oil_fire : GameObjectAI
{
    explicit go_lost_isles_oil_fire(GameObject* fire) : GameObjectAI(fire)
    {
        if (IsOilPlatformObject(fire, OilFire))
        {
            fire->m_invisibility.AddFlag(INVISIBILITY_UNK4);
            fire->m_invisibility.AddValue(INVISIBILITY_UNK4, 1);
        }
    }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (!IsOilPlatformObject(go, OilFire))
            return true;
        auto const* player = seer->ToPlayer();
        return player && player->GetQuestStatus(OilQuest) == QUEST_STATUS_COMPLETE && player->HasAura(OilFireDetection);
    }
};
}

class go_lost_isles_town_plunger : public GameObjectScript
{
public:
    go_lost_isles_town_plunger() : GameObjectScript("go_lost_isles_town_plunger") { }

    bool OnGossipHello(Player* player, GameObject* plunger) override
    {
        if (plunger->GetMapId() != 648 || plunger->GetEntry() != 201938 || plunger->GetDBTableGUIDLow() != 63398)
            return false;

        return !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(14245) != QUEST_STATUS_INCOMPLETE || !plunger->InSamePhase(player) ||
            !plunger->IsWithinDistInMap(player, plunger->GetInteractionDistance()) || !plunger->IsWithinLOSInMap(player);
    }
};

namespace
{
constexpr uint32 MineDisposalQuest = 25058;
constexpr uint32 MineDisposalLauncher = 52280;
constexpr uint32 LandMine = 202472;

bool IsLookoutMine(GameObject const* mine)
{
    return mine && mine->GetEntry() == LandMine && mine->GetMapId() == 648 && mine->GetDBTableGUIDLow();
}

class LookoutLandMineAI : public GameObjectAI
{
public:
    explicit LookoutLandMineAI(GameObject* mine) : GameObjectAI(mine) { }

    bool GossipUse(Player* player) override
    {
        if (player->GetGUID() != _grenadier)
            return true;
        _grenadier.Clear();
        return false;
    }

    void Detonate(Player* player)
    {
        _grenadier = player->GetGUID();
        go->Use(player);
        _grenadier.Clear();
    }

private:
    ObjectGuid _grenadier;
};
}

class go_lost_isles_land_mine : public GameObjectScript
{
public:
    go_lost_isles_land_mine() : GameObjectScript("go_lost_isles_land_mine") { }

    GameObjectAI* GetAI(GameObject* mine) const override
    {
        return IsLookoutMine(mine) ? new LookoutLandMineAI(mine) : nullptr;
    }
};

class spell_lost_isles_mine_impact : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_mine_impact);

    void Detonate(SpellEffIndex effect)
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || player->GetMapId() != 648)
            return;

        PreventHitDefaultEffect(effect);
        auto* mine = GetHitGObj();
        auto const* launcher = GetCastItem();
        if (!IsLookoutMine(mine) || !launcher || launcher->GetEntry() != MineDisposalLauncher ||
            player->GetItemByGuid(launcher->GetGUID()) != launcher || !Player::IsInventoryPos(launcher->GetBagSlot(), launcher->GetSlot()) ||
            !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(MineDisposalQuest) != QUEST_STATUS_INCOMPLETE ||
            !mine->isSpawned() || mine->getLootState() != GO_READY || !mine->InSamePhase(player))
            return;

        if (auto* controller = dynamic_cast<LookoutLandMineAI*>(mine->AI()))
            controller->Detonate(player);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_mine_impact::Detonate, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
    }
};

namespace
{
constexpr uint32 MineMap = 648, Blastshadow = 39194, Delicia = 39195;
constexpr uint32 SoulstoneQuest = 25123, SoulstoneChest = 202574, SummonSoulstoneChest = 73703;
constexpr std::pair<uint32, uint32> BlastshadowPlacements[] = {{242607, 242608}, {242657, 242656}};

bool CanUseBlastshadowCorpse(Player const& player, Creature& boss)
{
    return boss.getDeathState() == CORPSE &&
        (boss.GetLootRecipient() == &player ||
            (player.GetGroup() && boss.GetLootRecipientGroup() == player.GetGroup()));
}

bool CanReceiveSoulstoneChest(Player* player, Creature* boss)
{
    return player && boss && boss->IsInWorld() && boss->GetMapId() == MineMap && boss->GetEntry() == Blastshadow &&
        std::ranges::any_of(BlastshadowPlacements, [boss](auto const& placement) { return placement.first == boss->GetDBTableGUIDLow(); }) &&
        player->IsInWorld() && player->CanContact() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetMap() == boss->GetMap() && boss->InSamePhase(player) &&
        player->GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE &&
        CanUseBlastshadowCorpse(*player, *boss) && player->IsAtGroupRewardDistance(boss);
}
}

struct npc_lost_isles_blastshadow_encounter : SmartAI
{
    explicit npc_lost_isles_blastshadow_encounter(Creature* creature) : SmartAI(creature) { }

    void EnterCombat(Unit* enemy) override
    {
        SmartAI::EnterCombat(enemy);
        if (!enemy)
            return;

        if (auto* partner = FindPartner(); partner && partner->IsAIEnabled &&
            !partner->isInCombat() && !partner->getVictim() &&
            partner->IsValidAttackTarget(enemy) && partner->canStartAttack(enemy, true))
            partner->AI()->AttackStart(enemy);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (me->GetEntry() != Blastshadow)
            return;

        if (auto* companion = FindPartner())
            // Use her ordinary death and corpse handling without transferring the boss's tap.
            companion->Kill(companion);

        if (Group* group = me->GetLootRecipientGroup())
        {
            for (auto* reference = group->GetFirstMember(); reference; reference = reference->next())
                SummonStoneFor(reference->getSource());
        }
        else
            SummonStoneFor(me->GetLootRecipient());
    }

private:
    void SummonStoneFor(Player* player)
    {
        if (CanReceiveSoulstoneChest(player, me))
            me->CastSpell(me, SummonSoulstoneChest, true, nullptr, nullptr, player->GetGUID());
    }

    Creature* FindPartner() const
    {
        if (me->GetMapId() != MineMap || me->GetCharmerGUID())
            return nullptr;

        // Two separate copies of the encounter share the room and the creature templates.
        for (auto const& [bossSpawn, companionSpawn] : BlastshadowPlacements)
        {
            ObjectGuid partnerGuid;
            if (me->GetEntry() == Blastshadow && me->GetDBTableGUIDLow() == bossSpawn)
                partnerGuid = ObjectGuid::Create<HighGuid::Creature>(MineMap, Delicia, companionSpawn);
            else if (me->GetEntry() == Delicia && me->GetDBTableGUIDLow() == companionSpawn)
                partnerGuid = ObjectGuid::Create<HighGuid::Creature>(MineMap, Blastshadow, bossSpawn);
            else
                continue;

            auto* partner = me->GetMap()->GetCreature(partnerGuid);
            if (partner && partner->IsAlive() && partner->IsInWorld() && !partner->IsDespawn() &&
                !partner->GetCharmerGUID() && partner->InSamePhase(me))
                return partner;
            return nullptr;
        }
        return nullptr;
    }
};

class spell_lost_isles_summon_soulstone : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_summon_soulstone);

    void SummonChest(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* boss = GetCaster()->ToCreature();
        auto* original = GetOriginalCaster();
        auto* player = original ? original->ToPlayer() : nullptr;
        auto const* position = GetHitDest();
        if (!position || !CanReceiveSoulstoneChest(player, boss))
            return;

        std::list<GameObject*> nearby;
        boss->GetGameObjectListWithEntryInGrid(nearby, SoulstoneChest, 15.f);
        if (std::ranges::any_of(nearby, [boss, player](GameObject const* chest)
        {
            return chest->GetSpellId() == SummonSoulstoneChest && chest->GetSummonerGUID() == boss->GetGUID() &&
                chest->HasQuestObjectScope() && chest->CanTargetQuestObject(player);
        }))
            return;

        auto* map = boss->GetMap();
        Position location = position->GetPosition();
        location.SetOrientation(boss->GetOrientation());
        G3D::Quat rotation(G3D::Matrix3::fromEulerAnglesZYX(location.GetOrientation(), 0.f, 0.f));
        auto chest = std::make_unique<GameObject>();
        if (!chest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), SoulstoneChest, map,
            boss->GetPhaseMask(), location, rotation, 100, GO_STATE_READY))
            return;

        chest->SetPhaseId(boss->GetPhases(), false);
        chest->SetSummonerGUID(boss->GetGUID());
        chest->SetRespawnTime(GetSpellInfo()->GetDuration() / IN_MILLISECONDS);
        chest->SetSpellId(SummonSoulstoneChest);
        player->BindQuestObject(SoulstoneQuest, chest.get());
        if (!chest->EnableQuestScopedCollision())
            return;
        if (!map->AddToMap(chest.get()))
        {
            chest->CleanupsBeforeDelete();
            return;
        }

        GetSpell()->ExecuteLogEffectSummonObject(effect, chest.release());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_lost_isles_summon_soulstone::SummonChest, EFFECT_0, SPELL_EFFECT_SUMMON_OBJECT_WILD);
    }
};

class spell_lost_isles_destroy_soulstone : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_destroy_soulstone);

    static constexpr uint32 Soulstone = 52481;
    static constexpr uint32 Credit = 39276;

    bool CanUse(Player* player, Creature* boss)
    {
        Item const* stone = GetCastItem();
        return player && player->GetMapId() == MineMap && player->IsAlive() && player->CanContact() &&
            !player->IsSpectator() && !player->HasPendingTeleport() &&
            player->GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE &&
            stone && stone->GetEntry() == Soulstone && stone->IsInWorld() &&
            Player::IsInventoryPos(stone->GetBagSlot(), stone->GetSlot()) &&
            player->GetItemByGuid(stone->GetGUID()) == stone &&
            boss && boss->GetEntry() == Blastshadow && boss->GetDBTableGUIDLow() &&
            boss->IsInWorld() && boss->InSamePhase(player);
    }

    SpellCastResult CheckTarget()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetExplTargetUnit();
        auto* boss = target ? target->ToCreature() : nullptr;
        if (!CanUse(player, boss))
            return SPELL_FAILED_BAD_TARGETS;
        if (boss->IsAlive())
            return SPELL_FAILED_TARGET_NOT_DEAD;
        if (!CanUseBlastshadowCorpse(*player, *boss))
            return SPELL_FAILED_BAD_TARGETS;

        _attempt = player->GetQuestCancellationReceipt(SoulstoneQuest);
        _corpse = boss->GetGUID();
        _corpseExpiry = boss->GetRemoveCorpseDelay();
        return _attempt ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void DestroySoulstone(SpellEffIndex)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* boss = GetHitCreature();
        if (!CanUse(player, boss) || !CanUseBlastshadowCorpse(*player, *boss) ||
            boss->GetGUID() != _corpse || boss->GetRemoveCorpseDelay() != _corpseExpiry ||
            !_attempt || _attempt->load(std::memory_order_acquire) ||
            player->GetQuestCancellationReceipt(SoulstoneQuest) != _attempt)
            return;

        uint32 const before = player->GetItemCount(Soulstone, false);
        GetSpell()->TakeCastItem(true);
        if (before && player->GetItemCount(Soulstone, false) == before - 1)
            player->RewardPlayerAndGroupAtEvent(Credit, player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_destroy_soulstone::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_destroy_soulstone::DestroySoulstone, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _corpse;
    uint32 _corpseExpiry = 0;
};

class npc_wild_clucker : public CreatureScript
{
public:
    npc_wild_clucker() : CreatureScript("npc_wild_clucker") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_wild_cluckerAI (creature);
    }

    struct npc_wild_cluckerAI : public npc_escortAI
    {
        npc_wild_cluckerAI(Creature* creature) : npc_escortAI(creature) {}

        void Reset() override
        {

        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id != SPELL_REMOTE_CONTROL_FIREWORKS || !me->IsAlive() || me->getVictim() ||
                HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            Player* player = caster->ToPlayer();
            if (!player || player->GetQuestStatus(QUEST_CLUSTER_CLUCK) != QUEST_STATUS_INCOMPLETE ||
                !player->HasItemCount(ITEM_REMOTE_CONTROL_FIREWORKS, 1, false))
                return;

            Start(false, true);
            if (!HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            me->SendPlaySound(6820, false);
            me->CastSpell(me, SPELL_CC_FIREWORKS_VISUAL, true);
            player->KilledMonsterCredit(NPC_CLUSTER_CLUCK_KILL_CREDIT);
        }

        void WaypointReached(uint32 i) override
        {
            switch(i)
            {
                case 12:
                    me->DespawnOrUnsummon(1000);
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
        }
    };
};

class npc_wild_clucker_egg : public CreatureScript
{
    public:
        npc_wild_clucker_egg() : CreatureScript("npc_wild_clucker_egg") { }

    struct npc_wild_clucker_eggAI : public Scripted_NoMovementAI
    {
        npc_wild_clucker_eggAI(Creature* creature) : Scripted_NoMovementAI(creature)
        { 
            me->SetLevel(6);
        }

        void Reset() override
        {
            if (GameObject* mine = me->FindNearestGameObject(GO_RAPTOR_TRAP, 20.0f))
                me->GetMotionMaster()->MovePoint(EVENT_POINT_MINE, mine->m_positionX, mine->m_positionY, mine->m_positionZ);

            
            if (Unit* target = me->FindNearestCreature(NPC_RAPTOR, 100.0f, true))
            {
                if (target->GetTypeId() == TYPEID_UNIT)
                {
                    me->CombatStart(target, true);
                    target->AddThreat(me, 10000);
                }
            }
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (attacker->GetTypeId() != TYPEID_UNIT)
                return;

            if (GameObject* trap = me->FindNearestGameObject(GO_RAPTOR_TRAP, 20.0f))
            {
                trap->SendCustomAnim(0);                
                trap->SetLootState(GO_JUST_DEACTIVATED);
                constexpr uint32 eggLifetimeSeconds = 30;
                trap->SummonGameObject(GO_RAPTOR_EGG, trap->m_positionX, trap->m_positionY, trap->m_positionZ,
                    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, eggLifetimeSeconds);
                attacker->CastSpell(attacker, SPELL_PERMAMENT_DEATH, true);
                attacker->ToCreature()->DespawnOrUnsummon(10000);
                me->DespawnOrUnsummon();
            }
        }

        void UpdateAI(uint32 diff) override
        {

        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_wild_clucker_eggAI(creature);
    }
};

enum eventCooking
{
    EVENT_COOOKING_1        = 1,
    EVENT_COOOKING_2        = 2,
    EVENT_COOOKING_3        = 3,
    EVENT_COOOKING_4        = 4,
    EVENT_COOOKING_5        = 5,
    EVENT_COOOKING_6        = 6,
};

class npc_hobart_grapplehammer : public CreatureScript
{
    public:
        npc_hobart_grapplehammer() : CreatureScript("npc_hobart_grapplehammer") { }

    struct npc_hobart_grapplehammerAI : public ScriptedAI
    {
        npc_hobart_grapplehammerAI(Creature* creature) : ScriptedAI(creature)
        {

        }

        EventMap events;

        void Reset() override
        {
            events.Reset();
        }

        void OnStartQuest(Player* player, Quest const* quest) override
        {
            if (!quest)
                return;
            
            switch(quest->GetQuestId())
            {
                case QUEST_CLUSTER_CLUCK:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
                    break;
                case QUEST_BIGGEST_EGG:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_2, player->GetGUID());
                    break;
                case QUEST_INVASION_IMMINENT:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_5, player->GetGUID());
                    break;
                case QUEST_CHILDREN_OF_TURTLE:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_6, player->GetGUID());
                    break;
                case QUEST_VOLCANOTH:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_7, player->GetGUID());
                    break;
                default:
                    break;
            }
        }

        void OnQuestReward(Player* player, Quest const* quest) override
        {
            if (!quest)
                return;

            switch(quest->GetQuestId())
            {
                case QUEST_CLUSTER_CLUCK:
                    if (Creature* target = me->FindNearestCreature(NPC_BAMM_MEGABOMB, 100.0f, true))
                        sCreatureTextMgr->SendChat(target, TEXT_GENERIC_0, player->GetGUID());
                    break;
                case QUEST_BIGGEST_EGG:
                    events.ScheduleEvent(EVENT_COOOKING_1, 1000);
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_COOOKING_1:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3);
                        events.ScheduleEvent(EVENT_COOOKING_2, 3000);
                        break;
                    case EVENT_COOOKING_2:
                        events.ScheduleEvent(EVENT_COOOKING_3, 7000);
                        if (Creature* target = me->FindNearestCreature(NPC_ASSISTANT_GREELY, 100.0f, true))
                            sCreatureTextMgr->SendChat(target, TEXT_GENERIC_0);
                        break;
                    case EVENT_COOOKING_3:
                        events.ScheduleEvent(EVENT_COOOKING_4, 6000);
                        if (Creature* target = me->FindNearestCreature(NPC_ASSISTANT_GREELY, 100.0f, true))
                            sCreatureTextMgr->SendChat(target, TEXT_GENERIC_1);
                        break;
                    case EVENT_COOOKING_4:
                    {
                        // 
                        events.ScheduleEvent(EVENT_COOOKING_5, 5000);
                        if (Creature* target = me->FindNearestCreature(NPC_ELM_PURPOSE_BUNNY, 100.0f, true))
                            target->AI()->SetData(EVENT_COOOKING_1, true);
                        if (Creature* target = me->FindNearestCreature(NPC_ASSISTANT_GREELY, 100.0f, true))
                            sCreatureTextMgr->SendChat(target, TEXT_GENERIC_2);
                        break;
                    }
                    case EVENT_COOOKING_5:
                        events.ScheduleEvent(EVENT_COOOKING_6, 5000);
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_4);
                        break;
                    case EVENT_COOOKING_6:
                        if (Creature* target = me->FindNearestCreature(NPC_ELM_PURPOSE_BUNNY, 100.0f, true))
                            target->AI()->SetData(EVENT_COOOKING_1, false);
                        break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_hobart_grapplehammerAI(creature);
    }
};

static bool CanLurePoolPonyHatchlings(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->HasAura(SPELL_PONNY_AURA) &&
        player->GetQuestStatus(QUEST_IRRESTIBLE_POOL_PONY) == QUEST_STATUS_INCOMPLETE &&
        player->HasItemCount(ITEM_IRRESISTIBLE_POOL_PONY, 1, false);
}

class npc_vashjelan_siren : public CreatureScript
{
    public:
        npc_vashjelan_siren() : CreatureScript("npc_vashjelan_siren") { }

    struct npc_vashjelan_sirenAI : public ScriptedAI
    {
        npc_vashjelan_sirenAI(Creature* creature) : ScriptedAI(creature){}
        EventMap events;

        void Reset() override
        {
            events.Reset();
        }

        void JustDied(Unit* killer) override
        {
            Player* player = killer ? killer->GetAffectingPlayer() : nullptr;
            if (!CanLurePoolPonyHatchlings(player))
                return;

            for (uint32 entry : {NPC_NAGA_HATCHLING, NPC_NAGA_HATCHLING2, NPC_NAGA_HATCHLING3, NPC_NAGA_HATCHLING4})
            {
                std::list<Creature*> hatchlings;
                me->GetCreatureListWithEntryInGrid(hatchlings, entry, 25.0f);
                for (Creature* hatchling : hatchlings)
                    if (hatchling->IsAIEnabled)
                        hatchling->AI()->SetGUID(player->GetGUID(), EVENT_GENERIC_1);
            }
        }

        void EnterCombat(Unit* /*victim*/) override
        {
            events.ScheduleEvent(EVENT_GENERIC_1, 3000);
            events.ScheduleEvent(EVENT_GENERIC_2, 4000);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_GENERIC_1:
                        me->CastSpell(me, SPELL_FROST_NOWA, true);
                        break;
                    case EVENT_GENERIC_2:
                        if (Unit *target = me->getVictim())
                            me->CastSpell(target, SPELL_FROSTBALL, true);
                        events.ScheduleEvent(EVENT_GENERIC_2, 3000);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_vashjelan_sirenAI(creature);
    }
};

const uint32 sum_hat[4] = {SPELL_SUMMON_HATCHLONG1, SPELL_SUMMON_HATCHLONG2, SPELL_SUMMON_HATCHLONG3, SPELL_SUMMON_HATCHLONG4};

class npc_naga_hatchling : public CreatureScript
{
    public:
        npc_naga_hatchling() : CreatureScript("npc_naga_hatchling") { }

    struct npc_naga_hatchlingAI : public ScriptedAI
    {
        npc_naga_hatchlingAI(Creature* creature) : ScriptedAI(creature){}
        EventMap events;
        ObjectGuid plrGUID;
        bool collected = false;

        void Reset() override
        {
            events.Reset();
            ClearLure();
        }

        void JustRespawned() override
        {
            collected = false;
            Reset();
        }

        void ClearLure()
        {
            plrGUID.Clear();
            events.CancelEvent(EVENT_GENERIC_1);
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }

        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            if (id != EVENT_GENERIC_1 || collected || !me->IsAlive())
                return;

            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!CanLurePoolPonyHatchlings(player) || !me->IsInMap(player))
                return;
            if (!plrGUID.IsEmpty() && CanLurePoolPonyHatchlings(ObjectAccessor::GetPlayer(*me, plrGUID)))
                return;

            plrGUID = guid;
            events.RescheduleEvent(EVENT_GENERIC_1, 20000);
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            me->GetMotionMaster()->MovePoint(EVENT_GENERIC_1, player->GetPositionX(), player->GetPositionY(), player->GetPositionZ());
        }

        bool CanCollect(Player const* player) const
        {
            return !collected && me->IsAlive() && CanLurePoolPonyHatchlings(player) && plrGUID == player->GetGUID() &&
                me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && me->IsWithinDistInMap(player, INTERACTION_DISTANCE);
        }

        void OnSpellClick(Unit* clicker) override
        {
            Player* player = clicker ? clicker->ToPlayer() : nullptr;
            if (!CanCollect(player))
                return;

            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            if (player->CastSpell(player, sum_hat[urand(0, 3)], true) != SPELL_CAST_OK)
            {
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                return;
            }

            collected = true;
            ClearLure();
            me->PlayDistanceSound(SOUND_HATCHLING);
            me->HandleEmoteCommand(EMOTE_HATCHLING);
            player->KilledMonsterCredit(NPC_NAGA_KILL_CREDIT);
            me->DespawnOrUnsummon(100);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != POINT_MOTION_TYPE)
                return;
            me->PlayDistanceSound(SOUND_HATCHLING);
            me->HandleEmoteCommand(EMOTE_HATCHLING);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!CanLurePoolPonyHatchlings(player) || collected)
                return;

            if (me->FindNearestCreature(NPC_NAGA_PROTECTOR_HATCHLING, 25.0f, true))
                return;

            SetGUID(player->GetGUID(), EVENT_GENERIC_1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (plrGUID.IsEmpty())
                return;

            events.Update(diff);
            if (events.ExecuteEvent() == EVENT_GENERIC_1 || !CanLurePoolPonyHatchlings(ObjectAccessor::GetPlayer(*me, plrGUID)))
                ClearLure();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_naga_hatchlingAI(creature);
    }
};

class condition_pool_pony_hatchling_owner : public ConditionScript
{
public:
    condition_pool_pony_hatchling_owner() : ConditionScript("condition_pool_pony_hatchling_owner") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        WorldObject* clicker = source.mConditionTargets[0];
        Creature* hatchling = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToCreature() : nullptr;
        auto ai = hatchling && hatchling->IsAIEnabled ? CAST_AI(npc_naga_hatchling::npc_naga_hatchlingAI, hatchling->AI()) : nullptr;
        return ai && ai->CanCollect(clicker ? clicker->ToPlayer() : nullptr);
    }
};

enum Phases
{
    PHASE_INTRO = 1,
    PHASE_COMBAT,
};

namespace SurrenderOrElse
{
    static Player* EscortOwner(Creature* actor, uint32 spell)
    {
        auto* summon = actor->ToTempSummon();
        auto scope = actor->GetQuestObjectScope().lock();
        if (!summon || !scope || scope->Cancelled || actor->GetMapId() != MapId ||
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != spell || summon->GetSummonerGUID() != scope->Owner)
            return nullptr;

        auto* owner = ObjectAccessor::GetPlayer(*actor, scope->Owner);
        return owner && owner->IsAlive() && owner->GetQuestStatus(SurrenderOrElse::Quest) == QUEST_STATUS_INCOMPLETE
            ? owner : nullptr;
    }

    static Creature* FindAce(Player& owner)
    {
        for (ObjectGuid const& guid : *owner.GetSummonList(Ace))
            if (auto* ace = owner.GetMap()->GetCreature(guid); ace && ace->IsAlive() && !ace->IsDespawn() &&
                EscortOwner(ace, SummonAce) == &owner)
                return ace;
        return nullptr;
    }

    struct npc_surrender_ace : SmartAI
    {
        explicit npc_surrender_ace(Creature* creature) : SmartAI(creature) { }

        void IsSummonedBy(Unit*) override
        {
            me->SetReactState(REACT_PASSIVE);
            _events.ScheduleEvent(Opening, 1000);
        }

        void UpdateAI(uint32 diff) override
        {
            auto* owner = EscortOwner(me, SummonAce);
            if (!owner || !owner->IsInWorld())
            {
                me->DespawnOrUnsummon();
                return;
            }

            SmartAI::UpdateAI(diff);
            _events.Update(diff);
            switch (_events.ExecuteEvent())
            {
                case Opening:
                    Speak(0, *owner);
                    _events.ScheduleEvent(Ready, 8000);
                    break;
                case Ready:
                    Speak(1, *owner);
                    _events.ScheduleEvent(Start, 6000);
                    break;
                case Start:
                    if (!StartPath(true, Path, false, owner))
                    {
                        TC_LOG_WARN("scripts", "Surrender or Else: Ace could not start waypoint path %u", Path);
                        me->DespawnOrUnsummon();
                    }
                    break;
                default:
                    break;
            }
        }

        void MovementInform(uint32 type, uint32 point) override
        {
            SmartAI::MovementInform(type, point);
            auto* owner = EscortOwner(me, SummonAce);
            if (type != POINT_MOTION_TYPE || !owner || _leaving || point <= _lastSpokenPoint)
                return;

            switch (point)
            {
                case 5: Speak(2, *owner); break;
                case 8: Speak(6, *owner); break;
                case 11: Speak(3, *owner); break;
                case 17: Speak(7, *owner); break;
                case 19: Speak(4, *owner); break;
                default: return;
            }
            _lastSpokenPoint = point;
            if (point == 19 && _threatened)
                Leave(*owner);
        }

        void DoAction(int32 action) override
        {
            if (action != FacelessThreatened || _threatened)
                return;
            _threatened = true;
            if (_lastSpokenPoint == 19)
                if (auto* owner = EscortOwner(me, SummonAce))
                    Leave(*owner);
        }

    private:
        enum Event : uint32 { Opening = 1, Ready, Start };
        EventMap _events;
        uint32 _lastSpokenPoint = 0;
        bool _threatened = false;
        bool _leaving = false;

        void Speak(uint8 group, Player const& owner)
        {
            sCreatureTextMgr->SendChat(me, group, owner.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        void Leave(Player& owner)
        {
            _leaving = true;
            Speak(5, owner);
            for (ObjectGuid const& guid : *owner.GetSummonList(Hatchling))
                if (auto* hatchling = owner.GetMap()->GetCreature(guid); hatchling && EscortOwner(hatchling, SummonHatchlings) == &owner)
                    hatchling->DespawnOrUnsummon(4000);
            me->DespawnOrUnsummon(4000);
        }
    };

    struct npc_surrender_hatchling : ScriptedAI
    {
        explicit npc_surrender_hatchling(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit*) override
        {
            me->SetReactState(REACT_PASSIVE);
            auto* owner = EscortOwner(me, SummonHatchlings);
            auto* ace = owner ? FindAce(*owner) : nullptr;
            if (!ace)
            {
                me->DespawnOrUnsummon();
                return;
            }
            me->GetMotionMaster()->MoveFollow(ace, 2.0f + float(me->GetGUIDLow() % 4),
                float(M_PI) * (0.75f + float(me->GetGUIDLow() % 5) * 0.125f));
        }
    };
}

class npc_faceless_of_the_deep : public CreatureScript
{
    public:
        npc_faceless_of_the_deep() : CreatureScript("npc_faceless_of_the_deep") { }

    struct npc_faceless_of_the_deepAI : public ScriptedAI
    {
        npc_faceless_of_the_deepAI(Creature* creature) : ScriptedAI(creature){}
        EventMap events;
        ObjectGuid playerGUID;
        void Reset() override
        {
            events.Reset();
            playerGUID.Clear();
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        }


        void EnterCombat(Unit* /*victim*/) override
        {
            me->SetCanFly(false);
            me->SetDisableGravity(false);
        }

        void JustDied(Unit* /*killer*/) override
        {
            events.Reset();
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player *player = who->ToPlayer();
            if (!player || events.IsInPhase(PHASE_INTRO) || events.IsInPhase(PHASE_COMBAT))
                return;

            if (player->GetQuestStatus(QUEST_SURRENDER_OR_ELSE) != QUEST_STATUS_INCOMPLETE)
                return;

            me->CastSpell(me, SPELL_SOE_ABSORPTION_SHIELD, true);
            playerGUID = who->GetGUID();
            events.SetPhase(PHASE_INTRO);
            events.ScheduleEvent(EVENT_GENERIC_1, 300, 0, PHASE_INTRO);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            me->GetMotionMaster()->MovePoint(EVENT_GENERIC_1, 132.3455f,  1938.528f,  17.56664f);
            //events.ScheduleEvent(EVENT_GENERIC_2, 1000, 0, PHASE_INTRO);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            
            if (type != POINT_MOTION_TYPE || pointId != EVENT_GENERIC_1)
                return;
            
            if (Player* target = sObjectAccessor->GetPlayer(*me, playerGUID))
                me->SetFacingToObject(target);
            events.ScheduleEvent(EVENT_GENERIC_2, 1000, 0, PHASE_INTRO);
            me->CastSpell(me, SPELL_SOE_STRANGE_TENTACLE, true);
        }

        void UpdateAI(uint32 diff) override
        {
            if (events.IsInPhase(PHASE_COMBAT) && !UpdateVictim())
                return;

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_GENERIC_1:
                        me->CastSpell(me, SPELL_SOE_BEAM_EFFECT, true);
                        me->CastSpell(me, SPELL_SOE_BEAM_EFFECT, true);
                        me->CastSpell(me, SPELL_SOE_BEAM_EFFECT, true);
                        events.ScheduleEvent(EVENT_GENERIC_1, 300, 0, PHASE_INTRO);
                        break;
                    case EVENT_GENERIC_2:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0);
                        events.ScheduleEvent(EVENT_GENERIC_3, 3000, 0, PHASE_INTRO);
                        break;
                    case EVENT_GENERIC_3:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_1);
                        events.ScheduleEvent(EVENT_GENERIC_4, 6000, 0, PHASE_INTRO);
                        break;
                    case EVENT_GENERIC_4:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_2);
                        if (auto* owner = ObjectAccessor::GetPlayer(*me, playerGUID))
                            if (auto* ace = SurrenderOrElse::FindAce(*owner); ace && ace->AI() && ace->IsWithinDistInMap(me, 65.0f))
                                ace->AI()->DoAction(SurrenderOrElse::FacelessThreatened);
                        events.ScheduleEvent(EVENT_GENERIC_5, 6000);
                        break;
                    case EVENT_GENERIC_5:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3, playerGUID);
                        events.SetPhase(PHASE_COMBAT);
                        if (Player* target = sObjectAccessor->GetPlayer(*me, playerGUID))
                        {
                            events.ScheduleEvent(EVENT_GENERIC_6, 6000, 0, PHASE_COMBAT);
                            me->RemoveAura(SPELL_SOE_ABSORPTION_SHIELD);
                            me->RemoveAura(SPELL_SOE_STRANGE_TENTACLE);
                            me->RemoveAura(SPELL_SOE_FREEZE_ANIM);
                            me->GetMotionMaster()->MoveJump(167.6672f, 1944.108f, 5.213703f, 10, 15);
                            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                        }else
                            EnterEvadeMode();
                        break;
                    case EVENT_GENERIC_6:
                        events.ScheduleEvent(EVENT_GENERIC_6, 6000, 0, PHASE_COMBAT);
                        if (Player* target = sObjectAccessor->GetPlayer(*me, playerGUID))
                            me->CastSpell(target, SPELL_SHADOW_CRASH, false);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_faceless_of_the_deepAI(creature);
    }
};

#define MAX_OMLOT_WP_TICK    15
class npc_omlot_warrior : public CreatureScript
{
public:
    npc_omlot_warrior() : CreatureScript("npc_omlot_warrior") {}

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_omlot_warriorAI (creature);
    }

    struct npc_omlot_warriorAI : public npc_escortAI
    {
        npc_omlot_warriorAI(Creature* creature) : npc_escortAI(creature) {}
        EventMap events;

        void Reset() override
        {
            events.Reset();
            me->setActive(true);
            Start(false, false);
            if (me->GetPositionY() < 2285.0f)
            {
                switch(me->GetGUID().GetCounter()%3)
                {
                    case 0:
                        SetNextWaypoint(urand(0, 15), true, false);
                        break;
                    case 1:
                        SetNextWaypoint(urand(26, 41), true, false);
                        break;
                    default:
                        SetNextWaypoint(urand(51, 66), true, false);
                        break;
                }
                
            }
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            events.ScheduleEvent(EVENT_GENERIC_1, urand(20000, 40000));
        }    

        void WaypointReached(uint32 pointId) override
        {
            switch(pointId)
            {
                case 25:
                case 50:
                case 78:
                    SetEscortPaused(true);
                    break;
                default:
                    break;
            }
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (attacker->GetTypeId() != TYPEID_PLAYER)
                damage *= 100;
        }

        void DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType /*damageType*/) override
        { 
            damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                events.ScheduleEvent(EVENT_GENERIC_1, 25000);
                
                if (Unit* victim = me->getVictim())
                {
                    if (me->GetPositionY() < 2340.0f && victim->GetTypeId() != TYPEID_PLAYER)
                    {
                        victim->DealDamage(me, me->GetHealth(), NULL, NODAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                        return;
                    }
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};


class npc_goblin_captive : public CreatureScript
{
public:
    npc_goblin_captive() : CreatureScript("npc_goblin_captive") {}

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_goblin_captiveAI (creature);
    }

    struct npc_goblin_captiveAI : public npc_escortAI
    {
        npc_goblin_captiveAI(Creature* creature) : npc_escortAI(creature) {}
        EventMap events;
        ObjectGuid sharMan;
        void Reset() override
        {
            sharMan.Clear();

            events.Reset();

            Position pos = me->GetNearPosition(4.0f, 0.0f);

            if (TempSummon* summon = me->SummonCreature(NPC_OOMLOT_SHAMAN, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1000))
            {
                sharMan = summon->GetGUID();
                summon->CastSpell(me, SPELL_ENVELOPING_WINDS, true);
            }
        }    

        void SummonedCreatureDespawn(Creature* /*summon*/) override
        {
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0);
            Start(false, true);
            me->RemoveAura(SPELL_ENVELOPING_WINDS_CAPTURED); 
        }

        void WaypointReached(uint32 pointId) override
        {
        }
    };
};

class npc_super_booster_rocket_boots : public CreatureScript
{
    public:
        npc_super_booster_rocket_boots() : CreatureScript("npc_super_booster_rocket_boots") { }

    struct npc_super_booster_rocket_bootsAI : public ScriptedAI
    {
        npc_super_booster_rocket_bootsAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {

        }

        void OnCharmed(bool /*apply*/) override
        {
        }

        void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
        {
            Player* rider = passenger->ToPlayer();
            if (!rider || seat != 0)
                return;

            if (!apply)
            {
                rider->RemoveAura(SPELL_ZVSBRB_DAMAGE_AURA);
                return;
            }

            if (auto* boots = GetQuestBoots())
            {
                if (boots->GetSummonerGUID() != rider->GetGUID() || !HasBootsQuest(*rider))
                    return;
                if (!_attempt)
                    _attempt = rider->GetQuestCancellationReceipt(QUEST_ZOMBIES_VS_ROCKET_BOOTS);
                if (!_attempt || _attempt->load(std::memory_order_acquire))
                    return;
            }

            rider->CastSpell(rider, SPELL_ZVSBRB_DAMAGE_AURA, true);
        }

        void UpdateLifecycle(uint32 diff) override
        {
            auto* boots = GetQuestBoots();
            if (!boots)
                return;

            Unit* summoner = boots->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            auto* vehicle = me->GetVehicleKit();
            Unit* rider = vehicle ? vehicle->GetPassenger(0) : nullptr;
            if (owner && HasBootsQuest(*owner))
            {
                if (_attempt && rider == owner && !_attempt->load(std::memory_order_acquire))
                    return;
                if (!_attempt && !rider && diff < _boardingGrace)
                {
                    _boardingGrace -= diff;
                    return;
                }
            }

            if (rider)
            {
                rider->RemoveAura(SPELL_ZVSBRB_DAMAGE_AURA);
                rider->ExitVehicle();
            }
            me->DespawnOrUnsummon();
        }

        void UpdateAI(uint32 diff) override
        {
            DoMeleeAttackIfReady();
        }

    private:
        TempSummon* GetQuestBoots() const
        {
            return me->GetMapId() == 648 && me->GetEntry() == NPC_SUPER_BOOSTER_ROCKET_BOOTS &&
                me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SPELL_ZVSBRB_SUMMON_BOOTS ? me->ToTempSummon() : nullptr;
        }

        static bool HasBootsQuest(Player const& rider)
        {
            auto const status = rider.GetQuestStatus(QUEST_ZOMBIES_VS_ROCKET_BOOTS);
            return rider.IsAlive() && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
                rider.HasItemCount(ITEM_SUPER_BOOSTER_ROCKET_BOOTS, 1, false);
        }

        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        uint32 _boardingGrace = 2000;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_super_booster_rocket_bootsAI(creature);
    }
};

class npc_sassy_hardwrench : public CreatureScript
{
    public:
        npc_sassy_hardwrench() : CreatureScript("npc_sassy_hardwrench") { }

    struct npc_sassy_hardwrenchAI : public ScriptedAI
    {
        npc_sassy_hardwrenchAI(Creature* creature) : ScriptedAI(creature)
        {

        }

        GuidSet m_player_for_event;
        void Reset() override
        {
            m_player_for_event.clear();
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (who->GetTypeId() != TYPEID_PLAYER)
                return;

            GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
            if (itr != m_player_for_event.end())
                return;
            m_player_for_event.insert(who->GetGUID());
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, who->GetGUID());
        }

        void OnStartQuest(Player* player, Quest const* quest) override
        {
            if (!quest || quest->GetQuestId() != QUEST_OLD_FRIENDS || !player || !player->IsAlive())
                return;

            Unit* base = me->GetVehicleBase();
            Creature* caveBomber = base ? base->ToCreature() : nullptr;
            if (!caveBomber || caveBomber->GetDBTableGUIDLow() != OldFriendsFlight::CaveBomberSpawn ||
                caveBomber->GetEntry() != OldFriendsFlight::CaveBomber || caveBomber->GetMapId() != OldFriendsFlight::Map)
                return;

            me->CastSpell(player, SPELL_OF_BIND, true);
            player->PlayDistanceSound(MUSIC_VOLCANO, player);
            player->CastSpell(player, SPELL_OF_SUMMON_BOMBER, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_sassy_hardwrenchAI(creature);
    }
};

class npc_flying_bomber : public CreatureScript
{
public:
    npc_flying_bomber() : CreatureScript("npc_flying_bomber") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_flying_bomberAI (creature);
    }

    struct npc_flying_bomberAI : public npc_escortAI
    {
        npc_flying_bomberAI(Creature* creature) : npc_escortAI(creature) { }

        void OnCharmed(bool /*apply*/) override { }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (apply && who->IsPlayer() && me->HasQuestObjectScope() && me->CanTargetQuestObject(who))
                _rider = who->GetGUID();
        }

        void CalcExitVehiclePos(Position& pos) override
        {
            if (!_arrived)
                return;

            float ground = me->GetHeight(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), true, 15.0f);
            if (ground > INVALID_HEIGHT && ground <= pos.GetPositionZ())
                pos.m_positionZ = ground;
        }

        void WaypointReached(uint32 point) override
        {
            Player* player = GetPlayerForEscort();
            if (!player || player->GetVehicleBase() != me)
                return;

            if (point == 25)
            {
                _arrived = true;
                SetEscortPaused(true);
                player->ExitVehicle();
                me->DespawnOrUnsummon(1000);
                return;
            }

            Unit* passenger = me->GetVehicleKit()->GetPassenger(0);
            if (!passenger || passenger->GetEntry() != OldFriendsFlight::Sassy)
                return;

            static constexpr uint32 cues[] = {1, 9, 14, 15, 20, 23};
            auto cue = std::find(std::begin(cues), std::end(cues), point);
            if (cue != std::end(cues))
                sCreatureTextMgr->SendChat(passenger->ToCreature(), uint8(cue - std::begin(cues)), player->GetGUID(),
                    CHAT_MSG_MONSTER_YELL, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_arrived)
                return;

            Player* player = ObjectAccessor::GetPlayer(*me, _rider);
            if (player && player->GetVehicleBase() == me)
            {
                if (HasEscortState(STATE_ESCORT_ESCORTING))
                {
                    npc_escortAI::UpdateAI(diff);
                    return;
                }

                Unit* passenger = me->GetVehicleKit()->GetPassenger(0);
                if (passenger && passenger->GetEntry() == OldFriendsFlight::Sassy)
                {
                    Start(false, true, player->GetGUID());
                    player->SetClientControl(me, 0);
                    return;
                }
            }

            if (HasEscortState(STATE_ESCORT_ESCORTING) || _boardingTime <= diff)
            {
                me->DespawnOrUnsummon();
                return;
            }
            _boardingTime -= diff;
        }

    private:
        ObjectGuid _rider;
        uint32 _boardingTime = 15000;
        bool _arrived = false;
    };
};
namespace
{
bool CanHaveMineAssistant(Player const& player)
{
    return player.GetMapId() == 648 && player.GetAreaId() == 4924 &&
        player.GetQuestRewardStatus(QUEST_COLA_GIVE_YOU_IDEAS) &&
        player.GetQuestStatus(QUEST_WILD_MINE_CART_RIDE) != QUEST_STATUS_COMPLETE &&
        !player.GetQuestRewardStatus(QUEST_WILD_MINE_CART_RIDE);
}

class MineAssistantAI : public SmartAI
{
public:
    explicit MineAssistantAI(Creature* creature) : SmartAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (TempSummon* assistant = me->ToTempSummon())
        {
            Unit* summoner = assistant->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (!owner || !CanHaveMineAssistant(*owner))
            {
                assistant->UnSummon();
                return;
            }
            if (owner->IsAlive() && !me->isInCombat() &&
                me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
        }
        SmartAI::UpdateAI(diff);
    }
};

class npc_lost_isles_mine_assistant : public CreatureScript
{
public:
    npc_lost_isles_mine_assistant() : CreatureScript("npc_lost_isles_mine_assistant") { }

    CreatureAI* GetAI(Creature* creature) const override { return new MineAssistantAI(creature); }
};

class player_lost_isles_mine_assistant : public PlayerScript
{
public:
    player_lost_isles_mine_assistant() : PlayerScript("player_lost_isles_mine_assistant") { }

    void OnQuestComplete(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_WILD_MINE_CART_RIDE || player->GetMapId() != 648)
            return;

        auto const assistants = *player->GetSummonList(NPC_KCGYI_GREELY);
        for (ObjectGuid const& guid : assistants)
            if (auto* creature = ObjectAccessor::GetCreature(*player, guid))
                if (auto* assistant = creature->ToTempSummon(); assistant && assistant->GetSummonerGUID() == player->GetGUID())
                    assistant->UnSummon();
    }
};
}

// Kaja'Cola Gives You IDEAS! (TM): Dummy To Assistant Greely
class spell_kcgyi_assistant_greely : public SpellScriptLoader
{
public:
    spell_kcgyi_assistant_greely() : SpellScriptLoader("spell_kcgyi_assistant_greely") { }

    class spell_kcgyi_assistant_greely_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_kcgyi_assistant_greely_SpellScript);

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            Player* player = GetCaster()->ToPlayer();
            if (!player || !GetHitUnit() || !CanHaveMineAssistant(*player))
                return;

            // The follow-up actor is a personal TempSummon. It need not enter m_Controlled.
            if (std::ranges::any_of(*player->GetSummonList(NPC_KCGYI_GREELY), [player](ObjectGuid const& guid)
            {
                Creature const* assistant = ObjectAccessor::GetCreature(*player, guid);
                return assistant && assistant->IsAlive() && !assistant->IsDespawn();
            }))
                return;

            player->CastSpell(player, SPELL_KCGYI_SUMMON_GREELY, true);
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_kcgyi_assistant_greely_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_kcgyi_assistant_greely_SpellScript();
    }
};

//Kaja'Cola Zero-One
class spell_cola_zero_one : public SpellScriptLoader
{
public:
    spell_cola_zero_one() : SpellScriptLoader("spell_cola_zero_one") { }

    class spell_cola_zero_one_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_cola_zero_one_SpellScript);

        bool CanRescue(Player const* player, Creature const* target)
        {
            if (!player || !player->IsAlive() || player->GetMapId() != 648 || player->GetZoneId() != 4720 ||
                player->GetQuestStatus(QUEST_MORALE_BOOST) != QUEST_STATUS_INCOMPLETE || !target ||
                !target->IsAlive() || !target->IsInWorld() || target->IsDespawn() || !target->InSamePhase(player))
                return false;

            switch (target->GetEntry())
            {
                case NPC_MB_KEZAN_CITIZEN:
                case NPC_MB_KEZAN_CITIZEN2:
                    return player->GetQuestObjectiveData(QUEST_MORALE_BOOST, NPC_MB_KEZAN_CITIZEN2) < 6;
                case NPC_MB_IZI:
                case NPC_MB_GOOBER:
                case NPC_MB_ACE:
                    return !player->GetQuestObjectiveData(QUEST_MORALE_BOOST, target->GetEntry());
                default:
                    return false;
            }
        }

        SpellCastResult CheckRescue()
        {
            auto const* item = GetCastItem();
            auto* target = GetExplTargetUnit();
            return item && item->GetEntry() == 52484 &&
                CanRescue(GetCaster()->ToPlayer(), target ? target->ToCreature() : nullptr)
                ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        }

        void HandleScript(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);

            auto* caster = GetCaster()->ToPlayer();
            auto* target = GetHitCreature();
            if (!CanRescue(caster, target))
                return;

            switch (target->GetEntry())
            {
                case NPC_MB_KEZAN_CITIZEN:
                case NPC_MB_KEZAN_CITIZEN2:
                    sCreatureTextMgr->SendChat(target, TEXT_GENERIC_0, caster->GetGUID());
                    caster->KilledMonsterCredit(NPC_MB_KEZAN_CITIZEN2);
                    target->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
                    target->GetMotionMaster()->MoveFollow(caster, 1.0f, 0);
                    target->DespawnOrUnsummon(5000);
                    break;
                case NPC_MB_IZI:
                    caster->CastSpell(caster, SPELL_FM_IZZY_FREED, true);
                    caster->KilledMonsterCredit(NPC_MB_IZI);
                    target->DespawnOrUnsummon();
                    break;
                case NPC_MB_GOOBER:
                    caster->CastSpell(caster, SPELL_FM_GOOBER_FREED, true);
                    caster->KilledMonsterCredit(NPC_MB_GOOBER);
                    target->DespawnOrUnsummon();
                    break;
                case NPC_MB_ACE:
                    caster->CastSpell(caster, SPELL_FM_ACE_FREED, true);
                    caster->KilledMonsterCredit(NPC_MB_ACE);
                    target->DespawnOrUnsummon();
                    break;
            }
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(spell_cola_zero_one_SpellScript::CheckRescue);
            OnEffectHitTarget += SpellEffectFn(spell_cola_zero_one_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_cola_zero_one_SpellScript();
    }
};

class npc_footbomb_uniform : public CreatureScript
{
public:
    npc_footbomb_uniform() : CreatureScript("npc_footbomb_uniform") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_footbomb_uniformAI (creature);
    }

    struct npc_footbomb_uniformAI : public npc_escortAI
    {
        npc_footbomb_uniformAI(Creature* creature) : npc_escortAI(creature) {}

        bool PlayerOn;
        void Reset() override
        {
             PlayerOn       = false;
        }

        void OnCharmed(bool /*apply*/) override
        {
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (!apply || who->GetTypeId() != TYPEID_PLAYER)
                return;

             PlayerOn = true;
             Start(false, true, who->GetGUID());
        }

        void WaypointReached(uint32 i) override
        {
            if (i == 12)
            {
                if (Player* player = GetPlayerForEscort())
                {
                    SetEscortPaused(true);
                    player->ExitVehicle();
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            
            if (PlayerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, 0);
                PlayerOn = false;
            }
        }
    };
};

class npc_captured_goblin : public CreatureScript
{
    public:
        npc_captured_goblin() : CreatureScript("npc_captured_goblin") { }

    struct npc_captured_goblinAI : public Scripted_NoMovementAI
    {
        npc_captured_goblinAI(Creature* creature) : Scripted_NoMovementAI(creature) { }

        EventMap events;
        bool launched = false;

        void CorpseRemoved(uint32& /*respawnDelay*/) override
        {
            events.Reset();
            launched = false;
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            Player* player = caster->ToPlayer();
            if (launched || spell->Id != SPELL_EC_ON_INTERACT || !player || !player->IsAlive() ||
                !me->IsAlive() || !me->InSamePhase(player) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
                player->GetQuestStatus(QUEST_ESCAPE_VELOCITY) != QUEST_STATUS_INCOMPLETE)
                return;

            if (me->CastSpell(me, SPELL_EC_ROCKETS, true) != SPELL_CAST_OK)
                return;

            launched = true;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
            player->KilledMonsterCredit(me->GetEntry());
            events.ScheduleEvent(EVENT_GENERIC_1, 3000);
        }

        void MovementInform(uint32 moveType, uint32 pointId) override
        {
            if (launched && moveType == POINT_MOTION_TYPE && pointId == EVENT_POINT_MINE)
                me->DespawnOrUnsummon(0);
        }

        void UpdateAI(uint32 diff) override
        {

            events.Update(diff);

            if (events.ExecuteEvent() != EVENT_GENERIC_1)
                return;

            me->GetMotionMaster()->MovePoint(EVENT_POINT_MINE, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 200.0f);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_captured_goblinAI(creature);
    }
};

enum princePhases
{
    PHASE_PRINCE_COMBAT = 1,
    PHASE_PRINCE_FINAL,
};

const uint32 prince_spells[5] = {81000, 74003, 74005, 74000, 74004};
class npc_trade_prince_gallywix_final : public CreatureScript
{
    public:
        npc_trade_prince_gallywix_final() : CreatureScript("npc_trade_prince_gallywix_final") { }

    struct npc_trade_prince_gallywix_finalAI : public ScriptedAI
    {
        npc_trade_prince_gallywix_finalAI(Creature* creature) : ScriptedAI(creature){}
        EventMap events;
        ObjectGuid playerGUID;
        void Reset() override
        {
            playerGUID.Clear();
            events.Reset();
            me->SetCreateHealth(98260);
            me->SetMaxHealth(98260);
            me->setFaction(14);
        }

        void EnterCombat(Unit* victim) override
        {
            if (events.GetPhaseMask())
                sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3);
            else
                sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0);
            events.ScheduleEvent(EVENT_GENERIC_5, 3000, 0, PHASE_PRINCE_COMBAT);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player *player = who->ToPlayer();
            if (!player || events.IsInPhase(PHASE_PRINCE_COMBAT))
                return;
            
            if (player->GetQuestStatus(QUEST_FINAL_CONFRONTATION) != QUEST_STATUS_INCOMPLETE)
                return;

            events.SetPhase(PHASE_PRINCE_COMBAT);
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_2);
            playerGUID = who->GetGUID();
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            // God mode.
            if (!events.IsInPhase(PHASE_PRINCE_COMBAT))
            {
                damage = 0;
                return;
            }

            if (damage >= me->GetHealth())
            {
                damage = 0;
                events.SetPhase(PHASE_PRINCE_FINAL);
                sCreatureTextMgr->SendChat(me, TEXT_GENERIC_4);
                events.ScheduleEvent(EVENT_GENERIC_1, 3000, 0, PHASE_PRINCE_FINAL);
                if (Player* target = sObjectAccessor->GetPlayer(*me, playerGUID))
                    target->KilledMonsterCredit(me->GetEntry());
                me->setFaction(2239);
            }                
        }

        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
        {
            damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (events.IsInPhase(PHASE_PRINCE_COMBAT) && !UpdateVictim())
                return;

            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_GENERIC_1:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_5);
                        events.ScheduleEvent(EVENT_GENERIC_2, 3000, 0, PHASE_PRINCE_FINAL);
                        break;
                    case EVENT_GENERIC_2:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_6);
                        events.ScheduleEvent(EVENT_GENERIC_3, 3000, 0, PHASE_PRINCE_FINAL);
                        break;
                    case EVENT_GENERIC_3:
                        // trall say miss text
                        //sCreatureTextMgr->SendChat(trall, TEXT_GENERIC_1);
                        events.ScheduleEvent(EVENT_GENERIC_4, 6000, 0, PHASE_PRINCE_FINAL);
                        me->DespawnOrUnsummon(1000);
                        break;
                    case EVENT_GENERIC_4:
                        // trall say miss text
                        //sCreatureTextMgr->SendChat(trall, TEXT_GENERIC_2);
                        break;
                    case EVENT_GENERIC_5:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3);
                        if (Unit * target = me->getVictim())
                            me->CastSpell(target, prince_spells[urand(0, 4)], false);
                        events.ScheduleEvent(EVENT_GENERIC_5, 4000, 0, PHASE_PRINCE_COMBAT);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_trade_prince_gallywix_finalAI(creature);
    }
};

void AddSC_lost_isles_mine_cart();
void AddSC_lost_isles_final_confrontation();

void AddSC_lost_isles_intro()
{
    using GoblinEscapePods::go_lost_isles_escape_pod;
    using GoblinEscapePods::spell_lost_isles_escape_pod_opening;
    new npc_gizmo();
    RegisterGameObjectAI(go_lost_isles_escape_pod);
    RegisterSpellScript(spell_lost_isles_escape_pod_opening);
    new npc_doc_zapnnozzle();
}

void AddSC_lost_isle()
{
    RegisterGameObjectAI(go_lost_isles_oil_button);
    RegisterGameObjectAI(go_lost_isles_oil_fire);
    AddSC_lost_isles_mine_cart();
    AddSC_lost_isles_final_confrontation();
    AddSC_lost_isles_intro();
    new npc_foreman_dampwick();
    new npc_frightened_miner();
    new spell_photo_capturing();
    new spell_ctu_snap_effect();
    new npc_orc_scout();
    new npc_strangle_vine();
    new spell_weed_whacker();
    new npc_bastia();
    new npc_gyrochoppa();
    new spell_mmut_phase_controller();
    new spell_trall_chain_lightning();
    new npc_cyclone_of_the_elements();
    new npc_sling_rocket();
    new go_lost_isles_town_plunger();
    new go_lost_isles_land_mine();
    RegisterSpellScript(spell_lost_isles_mine_impact);
    RegisterCreatureAI(npc_lost_isles_blastshadow_encounter);
    RegisterSpellScript(spell_lost_isles_summon_soulstone);
    RegisterSpellScript(spell_lost_isles_destroy_soulstone);
    new npc_wild_clucker();
    new npc_wild_clucker_egg();
    new npc_hobart_grapplehammer();
    new npc_vashjelan_siren();
    new npc_naga_hatchling();
    using SurrenderOrElse::npc_surrender_ace;
    using SurrenderOrElse::npc_surrender_hatchling;
    RegisterCreatureAI(npc_surrender_ace);
    RegisterCreatureAI(npc_surrender_hatchling);
    new condition_pool_pony_hatchling_owner();
    new npc_faceless_of_the_deep();
    new npc_omlot_warrior();
    new npc_goblin_captive();
    new npc_super_booster_rocket_boots();
    new npc_sassy_hardwrench();
    new npc_flying_bomber();
    new npc_lost_isles_mine_assistant();
    new player_lost_isles_mine_assistant();
    new spell_kcgyi_assistant_greely();
    new spell_cola_zero_one();
    new npc_footbomb_uniform();
    new npc_captured_goblin();
    //new npc_trade_prince_gallywix_final();
}
