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

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "BlazeOfGlory.h"
#include "BlackrockForgeworker.h"
#include "BlackrockQuarryWarning.h"
#include "CombatAI.h"
#include "ConditionMgr.h"
#include "QuestData.h"
#include "UmbralHallsYrel.h"
#include "TanaanKhadgarEscort.h"
#include "TanaanTankEscort.h"
#include "TanaanAriokEscort.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "WorldbreakerTurret.h"

#include <deque>
#include <mutex>
#include <unordered_map>

enum misc
{
    SPELL_UPDATE_PHASE_SHIFT = 82238,
};

enum __data
{
    SPELL_CHAIN_LIGHT = 15305,    //Chain Lightning
    SPELL_COMMAND_EARTH = 167470,   //Command Earth
    SPELL_COMMAND_LIGHT = 167014,   //Command Lightning
    SPELL_SAVAGERY = 167432,   //Savagery
    SPELL_PROTECTOR = 166114,
};

const uint32 spells[3] = { SPELL_CHAIN_LIGHT, SPELL_COMMAND_EARTH, SPELL_COMMAND_LIGHT };

namespace
{
    constexpr uint32 TanaanIntroMap = 1265;
    constexpr uint32 QuarryThrall = 78553;
    constexpr ObjectGuid::LowType QuarryThrallSpawn = 258959;

    void StartQuarryBlessings(Player& player, Creature const& giver, uint32 questId)
    {
        using namespace BlackrockQuarryWarning;
        bool const horde = player.GetTeam() == HORDE;
        if (questId != (horde ? HordeQuest : AllianceQuest) || giver.GetMapId() != TanaanIntroMap ||
            giver.GetDBTableGUIDLow() != (horde ? QuarryThrallSpawn : 258958))
            return;

        struct Blessing { uint32 Spell; uint32 Broadcast; uint32 Delay; };
        constexpr Blessing blessings[] = {{169097, 86025, 1000}, {169096, 86026, 5000},
            {169095, 86027, 9000}, {169098, 86028, 13000}};

        for (auto blessing : blessings)
            player.AddQuestDelayedEvent(questId, blessing.Delay, [recipient = &player, questId, blessing]()
            {
                if (!recipient->IsInWorld() || !recipient->IsAlive() || recipient->GetMapId() != TanaanIntroMap ||
                    recipient->GetAreaId() != 7043 || recipient->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
                    return;

                ObjectGuid const thrallGuid = ObjectGuid::Create<HighGuid::Creature>(TanaanIntroMap, QuarryThrall, QuarryThrallSpawn);
                Creature* thrall = recipient->GetMap()->GetCreature(thrallGuid);
                if (!thrall || !thrall->IsAlive() || thrall->isInCombat() || !recipient->IsWithinDistInMap(thrall, 60.0f))
                    return;

                if (thrall->CastSpell(thrall, blessing.Spell, true) != SPELL_CAST_OK)
                    return;

                CreatureTextEntry line{};
                line.BroadcastTextID = blessing.Broadcast;
                line.type = CHAT_MSG_MONSTER_YELL;
                sCreatureTextMgr->SendText(thrall, &line, recipient->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            });
    }

    void SendQuarryRally(Player& player, uint32 entry, ObjectGuid::LowType spawn)
    {
        ObjectGuid const speakerGuid = ObjectGuid::Create<HighGuid::Creature>(TanaanIntroMap, entry, spawn);
        Creature* speaker = player.GetMap()->GetCreature(speakerGuid);
        if (speaker && speaker->IsAlive() && player.InSamePhase(speaker))
            sCreatureTextMgr->SendChat(speaker, 3, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }
}

class npc_tanaan_quarry_forgeworker : public CreatureScript
{
    static constexpr uint32 CarrierSpawn = 259005;
    static constexpr uint32 PickupPoint = 0;
    static constexpr uint32 RackPoint = 6;

    struct CarrierAI : AggressorAI
    {
        using AggressorAI::AggressorAI;

        void InitializeAI() override
        {
            AggressorAI::InitializeAI();
            TakeWeapons();
        }

        void JustRespawned() override
        {
            AggressorAI::JustRespawned();
            TakeWeapons();
        }

        void EnterEvadeMode() override
        {
            bool const carrying = me->HasAura(BlackrockForgeworker::CarryingWeapons);
            AggressorAI::EnterEvadeMode();
            if (carrying && !me->isInCombat())
                TakeWeapons();
        }

        void MovementInform(uint32 type, uint32 point) override
        {
            if (type != WAYPOINT_MOTION_TYPE || me->GetWaypointPath() != CarrierSpawn)
                return;

            if (point == PickupPoint)
                TakeWeapons();
            else if (point == RackPoint) // Recorded arrival beside weapon rack spawn 105934.
                me->RemoveAurasDueToSpell(BlackrockForgeworker::CarryingWeapons);
        }

    private:
        void TakeWeapons()
        {
            if (me->IsAlive() && !me->HasAura(BlackrockForgeworker::CarryingWeapons) &&
                me->CastSpell(me, BlackrockForgeworker::CarryingWeapons, true) != SPELL_CAST_OK)
                TC_LOG_WARN("scripts", "Blackrock Forgeworker %u could not apply the carried weapon bundle", me->GetGUIDLow());
        }
    };

public:
    npc_tanaan_quarry_forgeworker() : CreatureScript("npc_tanaan_quarry_forgeworker") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == BlackrockForgeworker::MapId && creature->GetDBTableGUIDLow() == CarrierSpawn &&
            creature->GetWaypointPath() == CarrierSpawn)
            return new CarrierAI(creature);
        return nullptr;
    }
};

class player_blackrock_quarry_warning : public PlayerScript
{
public:
    player_blackrock_quarry_warning() : PlayerScript("player_blackrock_quarry_warning") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace BlackrockQuarryWarning;
        if (player->GetMapId() != TanaanIntroMap || player->GetAreaId() != 7043 || !player->IsInWorld() ||
            !player->IsAlive() || player->HasPendingTeleport() || player->GetSession()->PlayerLoading() || player->GetSession()->PlayerLogout())
            return;

        bool const alliance = player->GetTeam() == ALLIANCE;
        uint32 const questId = alliance ? AllianceQuest : HordeQuest;
        if (player->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE || player->HasHeardBlackrockQuarryWarning(questId) ||
            !player->HasItemCount(112337, 30))
            return;

        // The original warning is heard on the approach back to the quarry questgiver.
        ObjectGuid const giverGuid = ObjectGuid::Create<HighGuid::Creature>(TanaanIntroMap,
            alliance ? 78554 : 78553, alliance ? 258958 : 258959);
        Creature const* giver = player->GetMap()->GetCreature(giverGuid);
        if (!giver || !giver->IsAlive() || !player->IsWithinDistInMap(giver, 65.0f))
            return;

        constexpr uint32 blackhand = 83949;
        uint8 warningGroup = 0;
        if (!sCreatureTextMgr->HasBroadCastText(blackhand, 85429, warningGroup))
            return;

        if (TempSummon* speaker = player->SummonCreature(blackhand, *player, TEMPSUMMON_TIMED_DESPAWN, 5000, 0, player->GetGUID()))
        {
            player->BindQuestObject(questId, speaker);
            sCreatureTextMgr->SendChat(speaker, warningGroup, player->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            player->RecordBlackrockQuarryWarning(questId);
        }
    }
};

struct arena_friendly_classAI : public ScriptedAI
{
    EventMap events;

    arena_friendly_classAI(Creature* creature) : ScriptedAI(creature)
    {
    }

    enum data
    {
        EVENT_COMBAT_SPELL_1 = 1,
        EVENT_COMBAT_SAVAGERY = 2,
        EVENT_BEGIN_1,
    };

    void Reset() override
    {

    }

    void JustRespawned() override
    {
        ScriptedAI::JustRespawned();
        switch (me->GetCurrentAreaID())
        {
            case 7037:
                events.RescheduleEvent(EVENT_BEGIN_1, 1000);
            case 7040:  //arena
                me->setFaction(2580);
                break;
        }
    }

    void EnterEvadeMode() override
    {
        events.CancelEvent(EVENT_COMBAT_SPELL_1);
        events.CancelEvent(EVENT_COMBAT_SAVAGERY);
        ScriptedAI::EnterEvadeMode();
    }

    void EnterCombat(Unit* /*victim*/) override
    {
        events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
        events.RescheduleEvent(EVENT_COMBAT_SAVAGERY, 1000);
    }
};

class mob_wod_thrall : public CreatureScript
{
public:
    mob_wod_thrall() : CreatureScript("mob_wod_thrall") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_thrallAI(creature);
    }

    struct mob_wod_thrallAI : public arena_friendly_classAI
    {
        mob_wod_thrallAI(Creature* creature) : arena_friendly_classAI(creature)
        {
        }

        void sQuestAccept(Player* player, Quest const* quest) override
        {
            StartQuarryBlessings(*player, *me, quest->GetQuestId());
        }

        void OnQuestReward(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == 35005 && me->GetMapId() == TanaanIntroMap &&
                me->GetDBTableGUIDLow() == 258959 && player->GetTeam() == HORDE)
                SendQuarryRally(*player, 78996, 258955);
        }

        void UpdateAI(uint32 diff) override
        {
            UpdateVictim();

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_COMBAT_SPELL_1:
                    {
                        if (Unit* victim = me->getVictim())
                            me->CastSpell(victim, spells[urand(0, 2)], false);
                        events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
                        break;
                    }
                    case EVENT_COMBAT_SAVAGERY:
                        me->CastSpell(me, SPELL_SAVAGERY, false);
                        events.RescheduleEvent(EVENT_COMBAT_SAVAGERY, 30000);
                        break;
                    case EVENT_BEGIN_1:
                        events.RescheduleEvent(EVENT_BEGIN_1, 60000);
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_1, ObjectGuid::Empty);
                        me->CastSpell(me, SPELL_PROTECTOR, false);
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

class npc_tanaan_quarry_maraad : public CreatureScript
{
public:
    npc_tanaan_quarry_maraad() : CreatureScript("npc_tanaan_quarry_maraad") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        StartQuarryBlessings(*player, *creature, quest->GetQuestId());
        return false;
    }

    bool OnQuestReward(Player* player, Creature* creature, Quest const* quest, uint32 /*reward*/) override
    {
        if (quest->GetQuestId() == 35019 && creature->GetMapId() == TanaanIntroMap &&
            creature->GetDBTableGUIDLow() == 258958 && player->GetTeam() == ALLIANCE)
            SendQuarryRally(*player, 79537, 258990);
        return false;
    }
};

class mob_wod_cordona_welsong : public CreatureScript
{
public:
    mob_wod_cordona_welsong() : CreatureScript("mob_wod_cordona_welsong") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_cordona_welsongAI(creature);
    }

    struct mob_wod_cordona_welsongAI : public arena_friendly_classAI
    {
        mob_wod_cordona_welsongAI(Creature* creature) : arena_friendly_classAI(creature)
        {
        }

        void UpdateAI(uint32 diff) override
        {
            UpdateVictim();

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case EVENT_COMBAT_SPELL_1:
                {
                    if (Unit* victim = me->getVictim())
                        me->CastSpell(victim, 166911, false);
                    events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
                    break;
                }
                case EVENT_COMBAT_SAVAGERY:
                    me->CastSpell(me, SPELL_SAVAGERY, false);
                    events.RescheduleEvent(EVENT_COMBAT_SAVAGERY, 30000);
                    break;

                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

class mob_wod_archimage_khadgar : public CreatureScript
{
public:
    mob_wod_archimage_khadgar() : CreatureScript("mob_wod_archimage_khadgar") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_archimage_khadgarAI(creature);
    }

    struct mob_wod_archimage_khadgarAI : public arena_friendly_classAI
    {
        mob_wod_archimage_khadgarAI(Creature* creature) : arena_friendly_classAI(creature)
        {
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

class mob_wod_olin_oberhind : public CreatureScript
{
public:
    mob_wod_olin_oberhind() : CreatureScript("mob_wod_olin_oberhind") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_olin_oberhindAI(creature);
    }

    struct mob_wod_olin_oberhindAI : public arena_friendly_classAI
    {
        mob_wod_olin_oberhindAI(Creature* creature) : arena_friendly_classAI(creature)
        {
        }

        void UpdateAI(uint32 diff) override
        {
            UpdateVictim();

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case EVENT_COMBAT_SPELL_1:
                {
                    if (Unit* victim = me->getVictim())
                        me->CastSpell(victim, 166969, false);
                    events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
                    break;
                }
                case EVENT_COMBAT_SAVAGERY:
                    me->CastSpell(me, SPELL_SAVAGERY, false);
                    events.RescheduleEvent(EVENT_COMBAT_SAVAGERY, 30000);
                    break;

                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

class mob_wod_intro_enemy_at_portal : public CreatureScript
{
public:
    mob_wod_intro_enemy_at_portal() : CreatureScript("mob_wod_intro_enemy_at_portal") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_intro_enemy_at_portalAI(creature);
    }

    struct mob_wod_intro_enemy_at_portalAI : public ScriptedAI
    {
        mob_wod_intro_enemy_at_portalAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        void Reset()
        {
            if (me->getVictim() || me->IsInEvadeMode())
                return;

            std::list<Unit*> list;
            me->GetAttackableUnitListInRange(list, 70.0f);
            for (auto enemy : list)
            {
                if (enemy->ToPlayer())
                    continue;
                me->AI()->AttackStart(enemy);
                break;
            }
        }

        void MoveInLineOfSight(Unit* /*who*/) override {};
        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
        {
            if (victim->ToPlayer())
                damage /= 10;
            else
                damage = 0;
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (attacker->ToPlayer())
            {
                damage *= 2;
                return;
            }
            damage /= 2;
        }
    };
};

class mob_wod_intro_guldan : public CreatureScript
{
public:
    mob_wod_intro_guldan() : CreatureScript("mob_wod_intro_guldan") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_intro_guldanAI(creature);
    }

    struct mob_wod_intro_guldanAI : public ScriptedAI
    {

        enum data
        {
            SPELL_SCENE_INTRO       = 163807,
            SPELL_PORTAL_CREDIT     = 166319,
            QUEST_PORTAL_ENERGY     = 34393,
            OBJECTIVE_PORTAL_CREDIT = 82573,
        };

        mob_wod_intro_guldanAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        void Reset()
        {
        }

        void MoveInLineOfSight(Unit* who)
        {
            Player *player = who->ToPlayer();
            if (!player || !me->IsWithinDistInMap(who, 51.0f) || who->GetPositionZ() > 79.0f)
                return;

            if (player->GetQuestStatus(QUEST_PORTAL_ENERGY) != QUEST_STATUS_INCOMPLETE)
                return;

            if (player->HasAura(SPELL_SCENE_INTRO) || player->GetQuestObjectiveData(QUEST_PORTAL_ENERGY, OBJECTIVE_PORTAL_CREDIT))
                return;

            player->CastSpell(player, SPELL_PORTAL_CREDIT, true);
            player->CastSpell(player, SPELL_SCENE_INTRO, false);
            return;
        }
    };
};

class mob_wod_frostwolf_slave : public CreatureScript
{
public:
    mob_wod_frostwolf_slave() : CreatureScript("mob_wod_frostwolf_slave") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_frostwolf_slaveAI(creature);
    }

    struct mob_wod_frostwolf_slaveAI : public ScriptedAI
    {

        mob_wod_frostwolf_slaveAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        enum data
        {
            QUEST1 = 34421,
            QUEST2 = 35240,
        };

        GuidSet players;

        void Reset()
        {
        }

        void SetGUID(ObjectGuid const& guid, int32 /*id*/ = 0)
        {
            players.insert(guid);
        }

        void MoveInLineOfSight(Unit* who)
        {
            Player *player = who->ToPlayer();
            if (!player || !me->IsWithinDistInMap(who, 51.0f) || who->GetPositionZ() > 79.0f)
                return;

            if (player->GetQuestStatus(QUEST1) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(QUEST2) != QUEST_STATUS_INCOMPLETE)
                return;

            auto data = players.find(who->GetGUID());
            if (data != players.end())
                return;

            players.insert(who->GetGUID());
            sCreatureTextMgr->SendChat(me, 0, who->GetGUID());

            // already trigered player for nearest
            std::list<Creature*> creatureList;
            me->GetCreatureListWithEntryInGrid(creatureList, me->GetEntry(), 50);
            for (auto c : creatureList)
                c->AI()->SetGUID(who->GetGUID(), 0);
        }
    };
};

// 159126 - eastern
class go_wod_slaves_cage : public GameObjectScript
{
public:
    go_wod_slaves_cage() : GameObjectScript("go_wod_slaves_cage") { }

    struct go_wod_slaves_cageAI : public GameObjectAI
    {
        go_wod_slaves_cageAI(GameObject* go) : GameObjectAI(go)
        {

        }
        
        bool GossipUse(Player* /*player*/) override { return true; }

        bool GossipHello(Player* player, bool isUse) override
        {
            if (!isUse || !player->IsAlive() || !go->isSpawned() || !player->InSamePhase(go) ||
                !go->IsWithinDistInMap(player, go->GetInteractionDistance()))
                return true;

            bool const alliance = player->GetTeam() == ALLIANCE;
            uint32 const quest = alliance ? 35240 : 34421;
            bool const eastern = go->GetEntry() == 229353;
            uint32 const credit = alliance ? (eastern ? 85142 : 82871) : (eastern ? 78529 : 85141);
            uint32 const sceneSpell = eastern ? 159126 : 159127;
            if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
                !player->GetQuestObjectiveData(quest, credit) &&
                player->CastSpell(player, sceneSpell, true) == SPELL_CAST_OK)
                player->KilledMonsterCredit(credit, ObjectGuid::Empty);

            return true;
        }

    };

    GameObjectAI* GetAI(GameObject* go) const
    {
        return new go_wod_slaves_cageAI(go);
    }
};

class mob_wod_ariok : public CreatureScript
{
public:
    mob_wod_ariok() : CreatureScript("mob_wod_ariok") { }

    struct ContactAI : ScriptedAI
    {
        explicit ContactAI(Creature* creature) : ScriptedAI(creature) { }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            using namespace TanaanAriokEscort;
            auto player = viewer ? viewer->ToPlayer() : nullptr;
            return !player || (!player->GetQuestRewardStatus(QuestId) && !player->GetQuestObjectiveData(QuestId, Ariok));
        }

        void sGossipSelect(Player* player, uint32 menu, uint32 option) override
        {
            using namespace TanaanAriokEscort;
            auto const& choices = player->PlayerTalkClass->GetGossipMenu();
            if (menu != 16641 || option != 0 || choices.GetMenuId() != menu || !choices.GetItem(option) ||
                !CanAct(*player) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
                !me->IsWithinLOSInMap(player) || !me->InSamePhase(player) || player->GetQuestObjectiveData(QuestId, Ariok))
                return;

            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
            player->CastSpell(player, TanaanAriokEscort::Talk, true);
            if (NeedsCompanion(*player))
                player->CastSpell(player, Controller, true);
            player->UpdateVisibilityForPlayer();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return creature->GetMapId() == TanaanAriokEscort::MapId && creature->GetDBTableGUIDLow() == TanaanAriokEscort::ContactSpawn
            ? new ContactAI(creature) : nullptr;
    }
};

class mob_wod_ariok_mover : public CreatureScript
{
public:
    mob_wod_ariok_mover() : CreatureScript("mob_wod_ariok_mover") { }

    struct EscortAI : ScriptedAI
    {
        explicit EscortAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            using namespace TanaanAriokEscort;
            auto player = summoner->ToPlayer();
            auto summon = me->ToTempSummon();
            if (!player || !summon || !IsCompanion(*summon, *player) || !NeedsCompanion(*player))
            {
                me->DespawnOrUnsummon();
                return;
            }

            me->setFaction(player->getFaction());
            me->SetReactState(REACT_DEFENSIVE);
            me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
            if (!player->GetQuestObjectiveData(QuestId, EscortCredit))
            {
                _dialogue.ScheduleEvent(1, 2000);
                _dialogue.ScheduleEvent(2, 8000);
                _dialogue.ScheduleEvent(3, 15000);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            using namespace TanaanAriokEscort;
            auto summon = me->ToTempSummon();
            auto unit = summon ? summon->GetSummoner() : nullptr;
            auto player = unit ? unit->ToPlayer() : nullptr;
            if (!player || !IsCompanion(*summon, *player) || !NeedsCompanion(*player) || !player->HasAura(Controller))
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (!me->InSamePhase(player) || !me->IsWithinDistInMap(player, 65.0f))
            {
                _separated += diff;
                if (_separated >= 6000)
                    me->DespawnOrUnsummon();
                return;
            }
            _separated = 0;
            _dialogue.Update(diff);
            while (uint32 event = _dialogue.ExecuteEvent())
                SayToOwner(*player, uint8(event - 1));

            if (!me->isInCombat() && player->isInCombat())
                if (Unit* attacker = player->getAttackerForHelper(); attacker && me->IsWithinDistInMap(attacker, 15.0f) &&
                    me->IsValidAttackTarget(attacker) && me->IsWithinLOSInMap(attacker))
                    AttackStart(attacker);
            if (me->isInCombat())
            {
                if (UpdateVictim())
                    DoMeleeAttackIfReady();
            }
            else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));

            if (!CanAct(*player) || player->GetQuestObjectiveData(QuestId, EscortCredit) || !NearAltar(*player) ||
                !NearAltar(*me) || !me->IsWithinDistInMap(player, 20.0f) || !me->IsWithinLOSInMap(player))
                return;

            if (player->CastSpell(player, ReachAltar, true) == SPELL_CAST_OK &&
                player->GetQuestObjectiveData(QuestId, EscortCredit))
            {
                SayToOwner(*player, 3);
                _dialogue.ScheduleEvent(5, 5000);
                player->CastSpell(player, Eye, true);
                player->UpdateVisibilityForPlayer();
            }
        }

        void DoAction(int32 action) override
        {
            if (action == TanaanAriokEscort::OrbCredit)
                if (auto summon = me->ToTempSummon())
                    if (auto unit = summon->GetSummoner())
                        if (auto player = unit->ToPlayer(); player && TanaanAriokEscort::IsCompanion(*summon, *player))
                            SayToOwner(*player, 5);
        }

    private:
        void SayToOwner(Player const& player, uint8 group)
        {
            if (auto text = sCreatureTextMgr->GetTextGroup(TanaanAriokEscort::Companion, group); text && !text->empty())
                sCreatureTextMgr->SendText(me, &text->front(), player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        EventMap _dialogue;
        uint32 _separated = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new EscortAI(creature); }
};

class npc_wod_blood_ritual_orb : public CreatureScript
{
public:
    npc_wod_blood_ritual_orb() : CreatureScript("npc_wod_blood_ritual_orb") { }

    struct OrbAI : ScriptedAI
    {
        explicit OrbAI(Creature* creature) : ScriptedAI(creature) { }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            using namespace TanaanAriokEscort;
            uint32 const bit = OrbBit(*me);
            auto player = viewer ? viewer->ToPlayer() : nullptr;
            return !bit || !player || (player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
                player->GetQuestObjectiveData(QuestId, Ariok) && player->GetQuestObjectiveData(QuestId, EscortCredit) &&
                !(player->GetAriokProgress() & bit));
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new OrbAI(creature); }
};

class spell_wod_destroying : public SpellScriptLoader
{
public:
    spell_wod_destroying() : SpellScriptLoader("spell_wod_destroying") { }

    class DestroyingSpell : public SpellScript
    {
        PrepareSpellScript(DestroyingSpell);

        bool CanDestroy(Player* player, Creature* orb) const
        {
            using namespace TanaanAriokEscort;
            if (!player || !orb || !orb->IsAlive() || !CanAct(*player) || !player->GetQuestObjectiveData(QuestId, Ariok) ||
                !player->GetQuestObjectiveData(QuestId, EscortCredit) ||
                player->GetQuestObjectiveData(QuestId, OrbCredit) >= 3 || !orb->InSamePhase(player) ||
                !orb->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !orb->IsWithinLOSInMap(player))
                return false;

            uint32 const bit = OrbBit(*orb);
            return bit && !(player->GetAriokProgress() & bit);
        }

        SpellCastResult CheckCast()
        {
            auto target = GetOriginalTarget();
            return CanDestroy(GetCaster()->ToPlayer(), target ? target->ToCreature() : nullptr)
                ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        }

        void RemoveUnselectedOrbs(std::list<WorldObject*>& targets)
        {
            ObjectGuid const clicked = GetOriginalTargetGUID();
            targets.remove_if([clicked](WorldObject const* target) { return target->GetGUID() != clicked; });
        }

        void PreventSelfCredit(SpellEffIndex effect) { PreventHitDefaultEffect(effect); }

        void DestroySelectedOrb(SpellEffIndex effect)
        {
            using namespace TanaanAriokEscort;
            PreventHitDefaultEffect(effect);
            auto player = GetCaster()->ToPlayer();
            auto orb = GetHitCreature();
            if (!CanDestroy(player, orb) || orb->GetGUID() != GetOriginalTargetGUID() || !player->MarkAriokProgress(OrbBit(*orb)))
                return;

            orb->DestroyForPlayer(player);
            if (player->GetQuestObjectiveData(QuestId, OrbCredit) == 3)
            {
                for (auto const& guid : *player->GetSummonList(Companion))
                    if (auto actor = player->GetMap()->GetCreature(guid); actor && actor->ToTempSummon() &&
                        IsCompanion(*actor->ToTempSummon(), *player) && actor->AI())
                        actor->AI()->DoAction(OrbCredit);
                player->RemoveAurasDueToSpell(Controller);
                player->RemoveAurasDueToSpell(Eye);
                player->CastSpell(player, Reveal, true);
            }
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(DestroyingSpell::CheckCast);
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(DestroyingSpell::RemoveUnselectedOrbs, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
            OnEffectHitTarget += SpellEffectFn(DestroyingSpell::PreventSelfCredit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT2);
            OnEffectHitTarget += SpellEffectFn(DestroyingSpell::DestroySelectedOrb, EFFECT_1, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override { return new DestroyingSpell(); }
};

class scene_ariok_reveal : public SceneTriggerScript
{
public:
    scene_ariok_reveal() : SceneTriggerScript("scene_ariok_reveal") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string type) override
    {
        using namespace TanaanAriokEscort;
        if (scene->MiscValue != RevealScene || !player->HasAura(Reveal))
            return false;

        if (type == "FreeCamera" || type == "complete")
            player->CastSpell(player, ReleaseCamera, true);

        if (!InStory(*player) || player->GetQuestObjectiveData(QuestId, OrbCredit) != 3 || (player->GetAriokProgress() & FinishedReveal))
            return true;
        if (type == "Teleport" && player->HasAura(Camera) && !player->HasPendingTeleport() &&
            player->GetPositionZ() < 75.0f && NearAltar(*player))
        {
            float const x = UpperAltar.GetPositionX(), y = UpperAltar.GetPositionY(), z = UpperAltar.GetPositionZ();
            float const floor = player->GetHeight(x, y, z + 2.0f, true, 5.0f);
            if (std::abs(floor - z) < 3.0f)
                player->NearTeleportTo(x, y, floor, UpperAltar.GetOrientation());
        }
        if (type == "complete" && player->MarkAriokProgress(FinishedReveal) && NearAltar(*player))
            player->CastSpell(player, March, true);
        return true;
    }
};

class player_ariok_escort : public PlayerScript
{
public:
    player_ariok_escort() : PlayerScript("player_ariok_escort") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace TanaanAriokEscort;
        if (!InStory(*player))
        {
            if (player->HasAura(Camera))
                player->CastSpell(player, ReleaseCamera, true);
            return;
        }

        if (!CanAct(*player))
            return;

        {
            std::lock_guard guard(_mutex);
            auto& elapsed = _elapsed[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }

        if (NeedsCompanion(*player))
        {
            for (auto const& guid : *player->GetSummonList(Companion))
                if (auto actor = player->GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                    actor->ToTempSummon() && IsCompanion(*actor->ToTempSummon(), *player))
                    return;

            player->CastSpell(player, player->HasAura(Controller) ? Summon : Controller, true);
            return;
        }

        if (player->GetQuestObjectiveData(QuestId, OrbCredit) != 3 || !player->GetQuestObjectiveData(QuestId, Ariok) ||
            !player->GetQuestObjectiveData(QuestId, EscortCredit))
            return;

        if (NearAltar(*player) && !(player->GetAriokProgress() & FinishedReveal) && !player->HasAura(Reveal))
            player->CastSpell(player, Reveal, true);

        if (player->GetAreaId() == BridgeArea && !player->GetQuestObjectiveData(QuestId, BridgeCredit))
            if (auto receiver = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, ReceiverSpawn));
                receiver && receiver->IsAlive() && receiver->IsWithinDistInMap(player, 18.0f) && receiver->InSamePhase(player) &&
                receiver->IsWithinLOSInMap(player))
                player->CastSpell(player, ReachBridge, true);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        if (player->HasAura(TanaanAriokEscort::Camera))
            player->RemoveAurasDueToSpell(TanaanAriokEscort::Camera);
        std::lock_guard guard(_mutex);
        _elapsed.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _elapsed;
};

class mob_khadgar_q34425 : public CreatureScript
{
public:
    mob_khadgar_q34425() : CreatureScript("mob_khadgar_q34425") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new mob_khadgar_q34425AI(creature);
    }

    struct mob_khadgar_q34425AI : public npc_escortAI
    {
        mob_khadgar_q34425AI(Creature* creature) : npc_escortAI(creature) { }

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void IsSummonedBy(Unit* summoner) override
        {
            auto const player = summoner ? summoner->ToPlayer() : nullptr;
            auto const summon = me->ToTempSummon();
            if (!player || !summon || !TanaanKhadgarEscort::IsEscort(*summon, *player))
            {
                me->DespawnOrUnsummon();
                return;
            }

            SetDespawnAtEnd(false);
            me->CastSpell(me, 165864, false);
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
        }

        void WaypointReached(uint32 waypointId) override
        {
            if (waypointId == 3)
                _arrived = true;
        }

        void UpdateAI(uint32 diff) override
        {
            auto const summon = me->ToTempSummon();
            auto const player = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
            if (!player || !TanaanKhadgarEscort::NeedsEscort(*player) ||
                !TanaanKhadgarEscort::IsEscort(*summon, *player) || diff >= _remaining)
            {
                me->DespawnOrUnsummon();
                return;
            }

            _remaining -= diff;
            if (_departure && diff >= _departure)
            {
                _departure = 0;
                sCreatureTextMgr->SendChat(me, TEXT_GENERIC_1, player->GetGUID());
                Start(false, true, player->GetGUID());
            }
            else if (_departure)
                _departure -= diff;

            npc_escortAI::UpdateAI(diff);
            if (_arrived && !player->GetVehicle() && !player->IsFlying() &&
                me->IsWithinDistInMap(player, 16.0f) && me->IsWithinLOSInMap(player))
            {
                player->KilledMonsterCredit(TanaanKhadgarEscort::Khadgar);
                me->DespawnOrUnsummon(1000);
            }
        }

    private:
        uint32 _departure = 8000;
        uint32 _remaining = 75000;
        bool _arrived = false;
    };
};

//! enable phase_definitions for zone 7025 ID 18 phases - 3266 3394 3395 3396 3481 3693 3694 3712 3824 3833 3834 4006 4017 4150 4151 4200
//! was done by spell 165867 withch prock with trigger and witch prock - 82238 with change phase. and by using condition CONDITION_SCENE_TRIGER_EVENT i did it.
//! so. this script just like example for future possible scripting. But. I think. Blizz all has done by spell prock at triger scene.
class sceneTrigger_q34425 : public SceneTriggerScript
{
public:
    sceneTrigger_q34425() : SceneTriggerScript("sceneTrigger_q34425")
    {}

    bool OnTrigger(Player* player, SpellScene const* trigger, std::string type) override
    {
        return false;
    }
};

namespace
{
constexpr uint32 ArenaQuest = 34429;
constexpr uint32 ArenaEntrance = 82139;
constexpr uint32 ArenaEscape = 82140;
constexpr uint32 ArenaCombatants = 82066;
constexpr uint32 ArenaHiddenKills = 82142;
constexpr uint32 ArenaEscapeSceneSpell = 165549;
Position const ArenaCenter(4402.40283f, -2826.07812f, 5.3684f, 0.0f);
Position const ArenaCaveEntrance[] = {
    {4512.51221f, -2655.97217f, 0.90809f, 0.0f},
    {4511.83496f, -2648.04688f, 1.07215f, 0.0f},
    {4511.50244f, -2643.04858f, 1.54061f, 0.0f},
    {4511.66f, -2637.52f, 1.58302f, 0.0f}
};

bool HasActiveArenaQuest(Player const* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && player->GetMapId() == 1265 &&
        player->GetQuestStatus(ArenaQuest) == QUEST_STATUS_INCOMPLETE;
}

bool HasEnteredArena(Player const* player)
{
    return HasActiveArenaQuest(player) && player->GetQuestObjectiveData(ArenaQuest, ArenaEntrance);
}

void RestoreRecordedArenaKills(Player* player)
{
    // Older attempts recorded the same deaths only in the visible counter.
    int32 const recorded = std::min(99, player->GetQuestObjectiveData(ArenaQuest, ArenaCombatants));
    if (player->GetQuestObjectiveData(ArenaQuest, ArenaHiddenKills) >= recorded)
        return;

    if (Quest const* quest = sQuestDataStore->GetQuestTemplate(ArenaQuest))
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.ObjectID == ArenaHiddenKills)
            {
                player->SetQuestObjectiveData(quest, &objective, recorded);
                break;
            }
}

bool AtArenaCaveEntrance(Player const& player)
{
    for (Position const& entrance : ArenaCaveEntrance)
        if (player.GetExactDist(entrance) <= 8.0f)
            return true;
    return false;
}

class scene_arena_entry : public SceneTriggerScript
{
public:
    scene_arena_entry() : SceneTriggerScript("scene_arena_entry") { }

    bool OnTrigger(Player* player, SpellScene const* /*scene*/, std::string type) override
    {
        return !HasActiveArenaQuest(player) || (type != "Phase" && type != "Credit") ||
            player->HasPendingTeleport() || player->GetExactDist(ArenaCenter) > 35.0f;
    }
};

class spell_arena_escape_credit : public SpellScriptLoader
{
public:
    spell_arena_escape_credit() : SpellScriptLoader("spell_arena_escape_credit") { }

    class EscapeSpell : public SpellScript
    {
        PrepareSpellScript(EscapeSpell);

        void AwardArrival(SpellEffIndex effect)
        {
            auto const player = GetHitPlayer();
            if (!player || player->GetMapId() != 1265)
                return;

            PreventHitDefaultEffect(effect);
            if (!HasEnteredArena(player) || player->HasPendingTeleport() || !AtArenaCaveEntrance(*player) ||
                player->GetQuestObjectiveData(ArenaQuest, ArenaCombatants) < 99)
                return;

            RestoreRecordedArenaKills(player);
            if (player->GetQuestObjectiveData(ArenaQuest, ArenaHiddenKills) == 99)
                player->KilledMonsterCredit(ArenaEscape);
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(EscapeSpell::AwardArrival, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new EscapeSpell();
    }
};
}

class mob_arena_combatant_q34429 : public CreatureScript
{
public:
    mob_arena_combatant_q34429() : CreatureScript("mob_arena_combatant_q34429") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_arena_combatant_q34429AI(creature);
    }

    struct mob_arena_combatant_q34429AI : public ScriptedAI
    {

        mob_arena_combatant_q34429AI(Creature* creature) : ScriptedAI(creature)
        {
        }

        enum data
        {
            SPELL_SUMMON = 167314,
        };

        void Reset()
        {
            if (me->getVictim() || me->IsInEvadeMode())
                return;

            std::list<Unit*> list;
            me->GetAttackableUnitListInRange(list, 70.0f);
            for (auto enemy : list)
            {
                if (enemy->ToPlayer())
                    continue;
                me->AI()->AttackStart(enemy);
                break;
            }
        }

        void MoveInLineOfSight(Unit* /*who*/) override {};
        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
        {
            if (victim->ToPlayer())
                damage /= 10;
            else
                damage = 0;
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (attacker->ToPlayer())
            {
                damage *= 2;
                return;
            }
            damage /= 2;
        }

        void JustDied(Unit* /*killer*/)
        {
            std::list<Player*> lList;
            me->GetPlayerListInGrid(lList, 200.0f);
            for (auto player : lList)
            {
                if (HasEnteredArena(player) && player->InSamePhase(me) && player->GetExactDist(ArenaCenter) <= 55.0f &&
                    player->GetQuestObjectiveData(ArenaQuest, ArenaCombatants) < 99)
                {
                    RestoreRecordedArenaKills(player);
                    player->KilledMonsterCredit(ArenaCombatants);
                    player->KilledMonsterCredit(ArenaHiddenKills);
                    if (player->GetQuestObjectiveData(ArenaQuest, ArenaHiddenKills) == 99)
                        player->CastSpell(player, ArenaEscapeSceneSpell, true);
                }
            }

            std::list<Creature*> creatureList;
            me->GetAliveCreatureListWithEntryInGrid(creatureList, me->GetEntry(), 20.0f);
            if (creatureList.size() < 20)
                me->CastSpell(me, SPELL_SUMMON, false);

        }
    };
};

class sceneTrigger_q34429 : public SceneTriggerScript
{
public:
    sceneTrigger_q34429() : SceneTriggerScript("sceneTrigger_q34429")
    {}

    enum data
    {
        SPELL_PHASE = 167960,
        SPELL_CREDIT_ESCAPE = 165265,
    };

    bool OnTrigger(Player* player, SpellScene const* /*trigger*/, std::string type) override
    {
        if (!HasEnteredArena(player) || player->GetQuestObjectiveData(ArenaQuest, ArenaCombatants) < 99)
            return true;

        RestoreRecordedArenaKills(player);
        if (type == "Update" && !player->HasPendingTeleport() && player->GetExactDist(ArenaCenter) <= 55.0f)
            player->CastSpell(player, SPELL_PHASE, false);
        else if (type == "Hundred" && player->GetQuestObjectiveData(ArenaQuest, ArenaCombatants) == 99)
            player->KilledMonsterCredit(ArenaCombatants);
        else if (type == "Credit" && AtArenaCaveEntrance(*player))
            player->CastSpell(player, SPELL_CREDIT_ESCAPE, false);
        return true;
    }
};

//- NPC 78994
class mob_wod_irel : public CreatureScript
{
public:
    mob_wod_irel() : CreatureScript("mob_wod_irel") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_irelAI(creature);
    }

    enum data
    {
        SPELL_CREDIT = 160774,
        OBJECTIVE_CREDIT = 79593,
        Q_H = 34737,
        Q_A = 34431,
    };

    struct mob_wod_irelAI : public ScriptedAI
    {
        mob_wod_irelAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        void Reset()
        {
        }

        void MoveInLineOfSight(Unit* who)
        {
            Player *player = who->ToPlayer();
            if (!player || !me->IsWithinDistInMap(who, 25.0f))
                return;
            
            if (player->GetQuestStatus(player->GetTeam() == ALLIANCE ? Q_A : Q_H) != QUEST_STATUS_INCOMPLETE)
                return;

            if (player->GetQuestObjectiveData(player->GetTeam() == ALLIANCE ? Q_A : Q_H, OBJECTIVE_CREDIT))
                return;

            player->CastSpell(player, SPELL_CREDIT, true);
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
            return;
        }
    };
};

class mob_wod_q34434_q34740 : public CreatureScript
{
public:
    mob_wod_q34434_q34740() : CreatureScript("mob_wod_q34434_q34740") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new mob_wod_q34434_q34740AI(creature);
    }

    struct mob_wod_q34434_q34740AI : public ScriptedAI
    {
        mob_wod_q34434_q34740AI(Creature* creature) : ScriptedAI(creature) { }

        enum Events : uint8
        {
            FirstWarning = 1,
            SecondWarning,
            CheckArrival
        };

        void OnCharmed(bool /*apply*/) override { }

        void IsSummonedBy(Unit* summoner) override
        {
            using namespace UmbralHallsYrel;
            Player* player = summoner->ToPlayer();
            TempSummon* companion = me->ToTempSummon();
            if (!player || !companion || !IsCompanion(*companion, *player) || !NeedsEscort(*player))
            {
                me->DespawnOrUnsummon();
                return;
            }

            me->SetReactState(REACT_DEFENSIVE);
            me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
            _events.ScheduleEvent(FirstWarning, 2000);
            _events.ScheduleEvent(SecondWarning, 8000);
            _events.ScheduleEvent(CheckArrival, 9000);
        }

        void UpdateAI(uint32 diff) override
        {
            using namespace UmbralHallsYrel;
            if (_delivered)
                return;

            TempSummon* companion = me->ToTempSummon();
            Unit* summoner = companion ? companion->GetSummoner() : nullptr;
            Player* player = summoner ? summoner->ToPlayer() : nullptr;
            if (!player || !IsCompanion(*companion, *player) || !NeedsEscort(*player) || !player->HasAura(Controller))
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (!me->InSamePhase(player) || !me->IsWithinDistInMap(player, FollowRange))
            {
                _lostOwner += diff;
                if (_lostOwner >= 6000)
                    me->DespawnOrUnsummon();
                return;
            }
            _lostOwner = 0;

            if (!me->isInCombat() && player->isInCombat())
                if (Unit* attacker = player->getAttackerForHelper(); attacker && me->IsWithinDistInMap(attacker, 15.0f) &&
                    me->IsValidAttackTarget(attacker) && me->IsWithinLOSInMap(attacker))
                    AttackStart(attacker);

            if (me->isInCombat())
            {
                if (UpdateVictim())
                    DoMeleeAttackIfReady();
            }
            else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));

            _events.Update(diff);
            switch (_events.ExecuteEvent())
            {
                case FirstWarning:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, player->GetGUID());
                    break;
                case SecondWarning:
                    sCreatureTextMgr->SendChat(me, TEXT_GENERIC_1, player->GetGUID());
                    break;
                case CheckArrival:
                    if (!player->isInCombat() && !me->isInCombat() && !player->GetVehicle() && !player->IsFlying() &&
                        me->GetExactDist(Arrival) < 40.0f && player->GetExactDist(Arrival) < 40.0f &&
                        me->IsWithinDistInMap(player, 12.0f) && me->IsWithinLOSInMap(player))
                    {
                        player->KilledMonsterCredit(Credit, ObjectGuid::Empty);
                        if (player->GetQuestObjectiveData(QuestFor(*player), Credit))
                        {
                            _delivered = true;
                            me->GetMotionMaster()->MovePoint(1, Arrival);
                            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_2, player->GetGUID());
                            me->DespawnOrUnsummon(15000);
                            break;
                        }
                    }
                    _events.ScheduleEvent(CheckArrival, 1000);
                    break;
                default:
                    break;
            }
        }

    private:
        EventMap _events;
        uint32 _lostOwner = 0;
        bool _delivered = false;
    };
};

class player_umbral_halls_yrel : public PlayerScript
{
public:
    player_umbral_halls_yrel() : PlayerScript("player_umbral_halls_yrel") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace UmbralHallsYrel;
        if (!NeedsEscort(*player) || !player->HasAura(Controller))
            return;

        for (auto const& guid : *player->GetSummonList(Companion))
            if (Creature* actor = player->GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsCompanion(*actor->ToTempSummon(), *player))
            {
                // Pause catch-up movement before it can pull the companion across the cave.
                if ((!actor->InSamePhase(player) || !actor->IsWithinDistInMap(player, FollowRange)) &&
                    actor->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
                {
                    actor->GetMotionMaster()->Clear(false);
                    actor->StopMoving();
                }
                return;
            }

        if (!IsAtStart(*player))
            return;

        {
            std::lock_guard<std::mutex> guard(_mutex);
            uint32& elapsed = _elapsed[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }

        // A lost companion can be summoned again at the actual meeting point.
        player->CastSpell(player, Summon, true);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        std::lock_guard<std::mutex> guard(_mutex);
        _elapsed.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _elapsed;
};

//go - 233197 Q: 34741, 34436
class go_wod_gate_q34741_34436 : public GameObjectScript
{
public:
    go_wod_gate_q34741_34436() : GameObjectScript("go_wod_gate_q34741_34436") { }

    struct go_wod_gate_q34741_34436_AI : public GameObjectAI
    {
        go_wod_gate_q34741_34436_AI(GameObject* go) : GameObjectAI(go)
        {
            events.RescheduleEvent(1, 5000);
        }

        enum data
        {
            Q_H = 34741,
            Q_A = 34436,
        };

        void UpdateAI(uint32 diff)
        {
            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                events.RescheduleEvent(1, 1000);

                std::list<Player*> playerList;
                go->GetPlayerListInGrid(playerList, 10.0f);
                for (std::list<Player*>::iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                {
                    if ((*itr)->GetQuestStatus((*itr)->GetTeam() == ALLIANCE ? Q_A : Q_H) == QUEST_STATUS_NONE)
                        continue;
                    if (go->GetGoState() != GO_STATE_ACTIVE_ALTERNATIVE)
                        go->EnableOrDisableGo(true, true);
                    return;
                }
                if (go->GetGoState() == GO_STATE_ACTIVE_ALTERNATIVE)
                    go->EnableOrDisableGo(false, false);                
            }
        }

    private:
        EventMap events;
    };

    GameObjectAI* GetAI(GameObject* go) const
    {
        return new go_wod_gate_q34741_34436_AI(go);
    }
};

class mob_wod_q34741_34436 : public CreatureScript
{
public:
    mob_wod_q34741_34436() : CreatureScript("mob_wod_q34741_34436") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_q34741_34436_AI(creature);
    }

    struct mob_wod_q34741_34436_AI : public ScriptedAI
    {
        EventMap events;
        bool _event;
        mob_wod_q34741_34436_AI(Creature* creature) : ScriptedAI(creature)
        {
        }

        enum data
        {
            SPELL_VOID_SHELL = 165880, //Void Shell
            SPELL_VOID_BOLT_VOLLEY = 165875, //Void Bolt Volley
            SPELL_VOID_VACUUM = 165871, //Void Vacuum

            SPELL_VOID_COSMETIC_MISLE = 165316,

            EVENT_COMBAT_SPELL_1 = 1,
            EVENT_SHELL,
            EVENT_3,
            EVENT_4,
            EVENT_5,
            EVENT_6,

        };

        void Reset() override
        {
            
        }

        void JustDied(Unit* killer)
        {
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3, ObjectGuid::Empty);
        }

        void EnterEvadeMode() override
        {
            events.CancelEvent(EVENT_COMBAT_SPELL_1);
            events.CancelEvent(EVENT_SHELL);
            ScriptedAI::EnterEvadeMode();
        }

        void EnterCombat(Unit* /*victim*/) override
        {
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, ObjectGuid::Empty);
            events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
            events.RescheduleEvent(EVENT_SHELL, 8000);
        }

        void UpdateAI(uint32 diff)
        {
            UpdateVictim();

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_COMBAT_SPELL_1:
                    {
                        if (Unit* victim = me->getVictim())
                            me->CastSpell(victim, 166911, false);
                        events.RescheduleEvent(EVENT_COMBAT_SPELL_1, 5000);
                        break;
                    }
                    case EVENT_SHELL:
                        sCreatureTextMgr->SendChat(me, TEXT_GENERIC_2, ObjectGuid::Empty);
                        me->CastSpell(me, SPELL_VOID_VACUUM, false);
                        events.RescheduleEvent(EVENT_SHELL, 20000);
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

class sceneTrigger_q34741_34436 : public SceneTriggerScript
{
public:
    sceneTrigger_q34741_34436() : SceneTriggerScript("sceneTrigger_q34741_34436")
    {}

    bool OnTrigger(Player* player, SpellScene const* /*trigger*/, std::string type) override
    {
        if ((type == "Teleport" || type == "complete") && player->IsAlive() && player->GetMapId() == 1265 &&
            player->HasAura(163772) && !player->IsBeingTeleportedNear() && !player->IsBeingTeleportedFar() &&
            ((player->GetQuestStatus(34436) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(34436, 79702)) ||
             (player->GetQuestStatus(34741) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(34741, 79702))))
            player->TeleportTo(1265, 4519.2f, -2294.0f, 33.8118f, 1.343904f);

        return true;
    }
};

class sceneTrigger_q34439 : public SceneTriggerScript
{
public:
    sceneTrigger_q34439() : SceneTriggerScript("sceneTrigger_q34439")
    {}

    enum data
    {
        SPELL_BIG = 167891,
        SPELL_SMALL = 167890,
    };

    bool OnTrigger(Player* player, SpellScene const* trigger, std::string type) override
    {
        if (type == "Big")
        {
            player->CastSpell(player, SPELL_BIG, false);
        }
        else if (type == "Small")
        {
            player->CastSpell(player, SPELL_SMALL, false);
        }
        return true;
    }
};

class sceneTrigger_q34987 : public SceneTriggerScript
{
public:
    sceneTrigger_q34987() : SceneTriggerScript("sceneTrigger_q34987")
    {}

    enum data
    {
        NPC__ = 78569,
        SPELL_TALKA = 163678,
        SPELL_SMALL = 167890,
    };

    bool OnTrigger(Player* player, SpellScene const* trigger, std::string type) override
    {
        if (type == "TalkA")
        {
            if (Creature *c = player->FindNearestCreature(NPC__, 100.0f))
                sCreatureTextMgr->SendChat(c, TEXT_GENERIC_1, player->GetGUID());
        }
        else if (type == "TalkB")
        {
            if (Creature *c = player->FindNearestCreature(NPC__, 100.0f))
                sCreatureTextMgr->SendChat(c, TEXT_GENERIC_2, player->GetGUID());
            player->CastSpell(player, SPELL_SMALL, false);
        }
        else if (type == "TalkC")
        {
            if (Creature *c = player->FindNearestCreature(NPC__, 100.0f))
                sCreatureTextMgr->SendChat(c, TEXT_GENERIC_3, player->GetGUID());
        }
        else if (type == "TalkD")
        {
            if (Creature *c = player->FindNearestCreature(NPC__, 100.0f))
                sCreatureTextMgr->SendChat(c, TEXT_GENERIC_4, player->GetGUID());
        }
        return true;
    }
};

class mob_wod_thaelin_darkanvil : public CreatureScript
{
public:
    mob_wod_thaelin_darkanvil() : CreatureScript("mob_wod_thaelin_darkanvil") { }

    struct ContactAI : ScriptedAI
    {
        explicit ContactAI(Creature* creature) : ScriptedAI(creature) { }

        void sGossipSelect(Player* player, uint32 menu, uint32 option) override
        {
            using namespace TanaanTankEscort;
            auto const& choices = player->PlayerTalkClass->GetGossipMenu();
            if (menu != 16518 || option != 1 || choices.GetMenuId() != menu || !choices.GetItem(option) ||
                !player->IsAlive() || player->IsSpectator() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
                !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
                return;

            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
            if (!player->GetQuestObjectiveData(QuestId, TalkCredit))
                player->KilledMonsterCredit(TalkCredit);
            if (NeedsEscort(*player) && !player->HasAura(Controller))
                player->CastSpell(player, Controller, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return creature->GetMapId() == TanaanTankEscort::MapId && creature->GetDBTableGUIDLow() == TanaanTankEscort::ContactSpawn
            ? new ContactAI(creature) : nullptr;
    }
};

class mob_wod_q35747 : public CreatureScript
{
public:
    mob_wod_q35747() : CreatureScript("mob_wod_q35747") { }

    struct EscortAI : ScriptedAI
    {
        explicit EscortAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            using namespace TanaanTankEscort;
            auto player = summoner->ToPlayer();
            auto summon = me->ToTempSummon();
            if (!player || !summon || !IsEscort(*summon, *player) || !NeedsEscort(*player))
            {
                me->DespawnOrUnsummon();
                return;
            }

            // Use Thaelin's visible identity and keep TempSummon's owner index aligned.
            player->GetSummonList(NativeSummon)->remove(me->GetGUID());
            me->SetEntry(Thaelin);
            player->GetSummonList(Thaelin)->push_back(me->GetGUID());
            me->SetDisplayId(ThaelinDisplay);
            me->SetNativeDisplayId(ThaelinDisplay);
            me->setFaction(player->getFaction());
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
            me->SetReactState(REACT_DEFENSIVE);
            me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
            SayToOwner(*player, 0);
        }

        void UpdateAI(uint32 diff) override
        {
            using namespace TanaanTankEscort;
            auto summon = me->ToTempSummon();
            auto unit = summon ? summon->GetSummoner() : nullptr;
            auto player = unit ? unit->ToPlayer() : nullptr;
            if (!player || !IsEscort(*summon, *player) || !NeedsEscort(*player) || !player->HasAura(Controller))
            {
                me->DespawnOrUnsummon();
                return;
            }

            bool const stalledBelow = !me->isInCombat() && player->GetQuestObjectiveData(QuestId, Gogluk) &&
                player->GetExactDist(Controls) <= 12.0f && me->GetExactDist(Controls) > 20.0f;
            if (!me->InSamePhase(player) || !me->IsWithinDistInMap(player, FollowRange) || stalledBelow)
            {
                _separated += diff;
                if (_separated >= 6000)
                    me->DespawnOrUnsummon();
                return;
            }
            _separated = 0;

            if (!me->isInCombat() && player->isInCombat())
                if (Unit* attacker = player->getAttackerForHelper(); attacker && me->IsWithinDistInMap(attacker, 15.0f) &&
                    me->IsValidAttackTarget(attacker) && me->IsWithinLOSInMap(attacker))
                    AttackStart(attacker);
            if (me->isInCombat())
            {
                if (UpdateVictim())
                    DoMeleeAttackIfReady();
            }
            else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));

            if (!_announcedChains && me->GetExactDist(ChainFoot) <= 35.0f)
            {
                _announcedChains = true;
                SayToOwner(*player, 1);
            }

            if (player->HasPendingTeleport() || player->IsFlying() || player->GetVehicle() || !player->GetQuestObjectiveData(QuestId, Gogluk) ||
                me->GetExactDist(Controls) > 10.0f || player->GetExactDist(Controls) > 12.0f || !me->IsWithinLOSInMap(player))
                return;

            SayToOwner(*player, 2);
            player->KilledMonsterCredit(ClimbCredit);
        }

    private:
        void SayToOwner(Player const& player, uint8 group)
        {
            if (auto text = sCreatureTextMgr->GetTextGroup(TanaanTankEscort::NativeSummon, group); text && !text->empty())
                sCreatureTextMgr->SendText(me, &text->front(), player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        uint32 _separated = 0;
        bool _announcedChains = false;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new EscortAI(creature); }
};

class player_tanaan_tank_escort : public PlayerScript
{
public:
    player_tanaan_tank_escort() : PlayerScript("player_tanaan_tank_escort") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace TanaanTankEscort;
        if (!NeedsEscort(*player) || player->HasPendingTeleport() || player->IsFlying() || player->GetVehicle())
            return;

        for (auto const& guid : *player->GetSummonList(Thaelin))
            if (Creature* actor = player->GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsEscort(*actor->ToTempSummon(), *player))
                return;

        {
            std::lock_guard guard(_mutex);
            auto& elapsed = _elapsed[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }
        player->CastSpell(player, player->HasAura(Controller) ? Summon : Controller, true);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        std::lock_guard guard(_mutex);
        _elapsed.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _elapsed;
};

namespace
{
struct TurretImpact
{
    uint32 FiredAt;
    uint32 TravelTime;
    uint32 RemainingActors;
};

struct TurretFire
{
    std::weak_ptr<QuestCancellationReceipt const> Attempt;
    std::deque<TurretImpact> Impacts;
};

std::mutex WorldbreakerFireMutex;
std::unordered_map<ObjectGuid, TurretFire> WorldbreakerFire;

void ClearTurretFire(Player const& player)
{
    std::lock_guard guard(WorldbreakerFireMutex);
    WorldbreakerFire.erase(player.GetGUID());
}

void ClearExpiredImpacts(TurretFire& fire)
{
    std::erase_if(fire.Impacts, [](TurretImpact const& impact)
    {
        return !impact.RemainingActors || GetMSTimeDiffToNow(impact.FiredAt) > impact.TravelTime + 3500;
    });
}

bool ConsumeTurretImpact(Player& player)
{
    std::lock_guard guard(WorldbreakerFireMutex);
    auto fire = WorldbreakerFire.find(player.GetGUID());
    if (fire == WorldbreakerFire.end() || fire->second.Attempt.lock() != player.GetQuestCancellationReceipt(WorldbreakerTurret::QuestId))
        return false;

    ClearExpiredImpacts(fire->second);
    for (auto& impact : fire->second.Impacts)
        if (GetMSTimeDiffToNow(impact.FiredAt) + 250 >= impact.TravelTime)
        {
            --impact.RemainingActors;
            return true;
        }
    return false;
}

class spell_worldbreaker_shot : public SpellScriptLoader
{
public:
    spell_worldbreaker_shot() : SpellScriptLoader("spell_worldbreaker_shot") { }

    class TurretShot : public SpellScript
    {
        PrepareSpellScript(TurretShot);

        SpellCastResult CheckTurret()
        {
            auto player = GetCaster()->ToPlayer();
            auto destination = GetExplTargetDest();
            return player && WorldbreakerTurret::UsingTurret(*player) && destination && destination->IsPositionValid()
                ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        }

        void RecordShot()
        {
            using namespace WorldbreakerTurret;
            auto player = GetCaster()->ToPlayer();
            auto destination = GetExplTargetDest();
            if (!player || !destination || !UsingTurret(*player))
                return;

            auto const attempt = player->GetQuestCancellationReceipt(QuestId);
            if (!attempt)
                return;

            // The authored client gallery uses a 250ms windup, 70 yds/s and at most 120 local actors.
            uint32 const travelTime = 250 + uint32(player->GetExactDist(*destination) / 70.0f * 1000.0f);
            std::lock_guard guard(WorldbreakerFireMutex);
            auto& fire = WorldbreakerFire[player->GetGUID()];
            if (fire.Attempt.lock() != attempt)
            {
                fire.Attempt = attempt;
                fire.Impacts.clear();
            }
            ClearExpiredImpacts(fire);
            if (fire.Impacts.size() < 16)
                fire.Impacts.push_back({getMSTime(), travelTime, 120});
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(TurretShot::CheckTurret);
            AfterCast += SpellCastFn(TurretShot::RecordShot);
        }
    };

    SpellScript* GetSpellScript() const override { return new TurretShot(); }
};

class spell_worldbreaker_seat : public SpellScriptLoader
{
public:
    spell_worldbreaker_seat() : SpellScriptLoader("spell_worldbreaker_seat") { }

    class TurretSeat : public AuraScript
    {
        PrepareAuraScript(TurretSeat);

        void AdmitControls(AuraEffect const*, AuraEffectHandleModes)
        {
            auto player = GetTarget()->ToPlayer();
            if (!player || !WorldbreakerTurret::OnDeck(*player) || !player->HasAura(WorldbreakerTurret::Gallery))
                return;
            for (uint32 spell : {161198u, 161500u, 161529u})
                player->AddTemporarySpell(spell);
        }

        void RemoveControls(AuraEffect const*, AuraEffectHandleModes)
        {
            if (auto player = GetTarget()->ToPlayer())
            {
                for (uint32 spell : {161198u, 161500u, 161529u})
                    player->RemoveTemporarySpell(spell);
                ClearTurretFire(*player);
            }
        }

        void Register() override
        {
            OnEffectApply += AuraEffectApplyFn(TurretSeat::AdmitControls, EFFECT_1, SPELL_AURA_MOD_ROOT, AURA_EFFECT_HANDLE_REAL);
            OnEffectRemove += AuraEffectRemoveFn(TurretSeat::RemoveControls, EFFECT_1, SPELL_AURA_MOD_ROOT, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override { return new TurretSeat(); }
};
}

class sceneTrigger_q34445 : public SceneTriggerScript
{
public:
    sceneTrigger_q34445() : SceneTriggerScript("sceneTrigger_q34445") { }

    bool OnTrigger(Player* player, SpellScene const* /*scene*/, std::string type) override
    {
        using namespace WorldbreakerTurret;
        if (type == "CancelGame" || type == "complete")
        {
            if (player->GetMapId() == MapId && player->HasAura(Seated))
                player->CastSpell(player, Unseat, true);
            ClearTurretFire(*player);
            return true;
        }

        if (!OnDeck(*player) || !player->HasAura(Gallery))
            return true;

        if (type == "Instructions")
        {
            player->CastSpell(player, 176104, false);
            if (auto thaelin = player->FindNearestCreature(80521, 28.0f))
                if (auto text = sCreatureTextMgr->GetTextGroup(80521, 3); text && !text->empty())
                    sCreatureTextMgr->SendText(thaelin, &text->front(), player->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }
        else if (UsingTurret(*player))
        {
            if (type == "Credit" && player->GetQuestObjectiveData(QuestId, GalleryCredit) < RequiredHits && ConsumeTurretImpact(*player))
                player->KilledMonsterCredit(GalleryCredit);
            else if (type == "Bloodlust")
                player->CastSpell(player, 161527, false);
        }
        return true;
    }
};

class go_wod_worldbreaker_turret : public GameObjectScript
{
public:
    go_wod_worldbreaker_turret() : GameObjectScript("go_wod_worldbreaker_turret") { }

    struct TurretAI : GameObjectAI
    {
        explicit TurretAI(GameObject* object) : GameObjectAI(object) { }

        bool GossipHello(Player* player, bool /*isUse*/) override
        {
            if (player->CanContact())
                go->Use(player);
            return true;
        }

        bool GossipUse(Player* player) override
        {
            using namespace WorldbreakerTurret;
            if (!IsControl(*go, Turret, TurretSpawn))
                return false;
            if (CanUse(*go, *player) && player->HasAura(Gallery) && !player->HasAura(Seated))
            {
                ClearTurretFire(*player);
                player->CastSpell(player, Seated, true);
            }
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* object) const override { return new TurretAI(object); }
};

class go_wod_q34445 : public GameObjectScript
{
public:
    go_wod_q34445() : GameObjectScript("go_wod_q34445") { }

    struct CannonAI : GameObjectAI
    {
        explicit CannonAI(GameObject* object) : GameObjectAI(object) { }

        bool GossipHello(Player* player, bool /*isUse*/) override
        {
            if (player->CanContact())
                go->Use(player);
            return true;
        }

        bool GossipUse(Player* player) override
        {
            using namespace WorldbreakerTurret;
            if (!IsControl(*go, Cannon, CannonSpawn))
                return false;
            return !CanFireCannon(*go, *player) || player->CastSpell(player, 176159, true) != SPELL_CAST_OK;
        }
    };

    GameObjectAI* GetAI(GameObject* object) const override { return new CannonAI(object); }
};

class player_worldbreaker_turret : public PlayerScript
{
public:
    player_worldbreaker_turret() : PlayerScript("player_worldbreaker_turret") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace WorldbreakerTurret;
        if (player->HasAura(Seated) && !UsingTurret(*player))
        {
            player->RemoveAurasDueToSpell(Seated);
            ClearTurretFire(*player);
        }
    }

    void OnMapChanged(Player* player) override { ClearTurretFire(*player); }
    void OnLogout(Player* player) override { ClearTurretFire(*player); }
};

//! 167421 Khadgar's Watch
//! Q: 34446 35884
class spell_wod_khadgar_watch : public SpellScriptLoader
{
public:
    spell_wod_khadgar_watch() : SpellScriptLoader("spell_wod_khadgar_watch") { }

    class spell_wod_khadgar_watch_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_wod_khadgar_watch_AuraScript);

        enum data
        {
            SPELL_A = 163524,
            SPELL_B = 163525,
            SPELL_C = 163526,
            SPELL_D = 163527,
            SPELL_E = 163528,
            SPELL_F = 163529,
            SPELL_G = 163530,

            QUEST_A = 34446,
            QUEST_B = 35884,

            CREDIT_ = 81024,
        };

        void OnTick(AuraEffect const* aurEff)
        {
            if (!GetCaster())
                return;

            if (Player* player = GetCaster()->ToPlayer())
            {
                if (player->GetQuestStatus(QUEST_A) == QUEST_STATUS_INCOMPLETE ||
                    player->GetQuestStatus(QUEST_B) == QUEST_STATUS_INCOMPLETE)
                {
                    if (!player->IsInWorld())
                        return;

                    if (player->GetDistance(4021.0f, -2000.0f, 30.0f) < 20.0f && !player->HasAura(SPELL_A))
                        player->CastSpell(player, SPELL_A, true);

                    if (player->GetDistance(3970.787f, -2010.345f, 28.65494f) < 20.0f && !player->HasAura(SPELL_B))
                        player->CastSpell(player, SPELL_B, true);

                    if (player->GetDistance(3888.591f, -2025.13f, 19.50598f) < 20.0f && !player->HasAura(SPELL_C))
                        player->CastSpell(player, SPELL_C, true);

                    if (player->GetDistance(3888.591f, -2025.13f, 19.50598f) < 20.0f && !player->HasAura(SPELL_D))
                        player->CastSpell(player, SPELL_D, true);

                    if (player->GetDistance(3792.147f, -2065.47f, 14.06284f) < 20.0f && !player->HasAura(SPELL_E))
                        player->CastSpell(player, SPELL_E, true);

                    if (player->GetDistance(3792.147f, -2065.47f, 14.06284f) < 20.0f && !player->HasAura(SPELL_F))
                        player->CastSpell(player, SPELL_F, true);

                    if (player->GetDistance(3704.125f, -2049.134f, 9.72922f) < 20.0f && !player->HasAura(SPELL_G))
                        player->CastSpell(player, SPELL_G, true);

                    if (player->GetDistance(3554.205f, -2120.661f, 19.31005f) < 20.0f)
                        player->KilledMonsterCredit(CREDIT_, ObjectGuid::Empty);
                }
            }
        }

        void Register()
        {
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_wod_khadgar_watch_AuraScript::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_wod_khadgar_watch_AuraScript();
    }
};

namespace
{
using namespace BlazeOfGlory;

bool CanLightBlazeHuts(Player& player)
{
    return player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        (player.GetAreaId() == Area || player.GetAreaId() == WesternHutArea || player.GetZoneId() == Area) &&
        !player.IsFlying() && !player.GetVehicle() && !player.IsBeingTeleportedNear() && !player.IsBeingTeleportedFar() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasAura(TrailAura);
}

uint16 NearbyUnlitHuts(Player& player)
{
    uint16 const lit = player.GetBlazeOfGloryHuts();
    uint16 nearby = 0;
    for (uint8 hut = 0; hut < Huts.size(); ++hut)
    {
        uint16 const bit = uint16(1u << hut);
        if (!(lit & bit) && player.GetExactDist2d(Huts[hut]) < 20.0f)
            nearby |= bit;
    }
    return nearby;
}

struct BlazeCast
{
    std::weak_ptr<QuestCancellationReceipt const> Attempt;
    uint32 Time;
    uint16 PendingHuts;
};

std::mutex BlazeCastsMutex;
std::unordered_map<ObjectGuid, BlazeCast> BlazeCasts;

void ClearBlazeCast(Player& player)
{
    std::lock_guard guard(BlazeCastsMutex);
    BlazeCasts.erase(player.GetGUID());
}

void CreditBlazeImpact(Player& player)
{
    auto const attempt = player.GetQuestCancellationReceipt(QuestId);
    uint8 hut = 0;
    {
        std::lock_guard guard(BlazeCastsMutex);
        auto cast = BlazeCasts.find(player.GetGUID());
        if (cast == BlazeCasts.end())
            return;

        // The 26972 trail scene sends one unnamed receipt per lit hut after its 0.5–1s missile.
        uint32 const elapsed = GetMSTimeDiffToNow(cast->second.Time);
        if (!attempt || cast->second.Attempt.lock() != attempt || elapsed > 3000)
        {
            BlazeCasts.erase(cast);
            return;
        }
        if (elapsed < 500)
            return;

        uint16 pending = cast->second.PendingHuts & ~player.GetBlazeOfGloryHuts();
        if (!pending)
            return;
        while (!(pending & (1u << hut)))
            ++hut;
        cast->second.PendingHuts &= ~(1u << hut);
        if (!cast->second.PendingHuts)
            BlazeCasts.erase(cast);
    }
    player.CreditBlazeOfGloryHut(hut);
}
}

class spell_blaze_of_glory_inferno : public SpellScriptLoader
{
public:
    spell_blaze_of_glory_inferno() : SpellScriptLoader("spell_blaze_of_glory_inferno") { }

    class InfernoSpell : public SpellScript
    {
        PrepareSpellScript(InfernoSpell);

        SpellCastResult CheckCast()
        {
            using namespace BlazeOfGlory;
            auto player = GetCaster()->ToPlayer();
            return player && CanLightBlazeHuts(*player) && player->HasAura(TorchBar) && NearbyUnlitHuts(*player)
                ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        }

        void RecordCast()
        {
            using namespace BlazeOfGlory;
            auto player = GetCaster()->ToPlayer();
            if (!player || !CanLightBlazeHuts(*player) || !player->HasAura(Inferno))
                return;

            auto const attempt = player->GetQuestCancellationReceipt(QuestId);
            if (!attempt)
                return;
            uint16 const nearby = NearbyUnlitHuts(*player);
            std::lock_guard guard(BlazeCastsMutex);
            BlazeCasts.insert_or_assign(player->GetGUID(), BlazeCast{attempt, getMSTime(), nearby});
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(InfernoSpell::CheckCast);
            AfterCast += SpellCastFn(InfernoSpell::RecordCast);
        }
    };

    SpellScript* GetSpellScript() const override { return new InfernoSpell(); }
};

class scene_blaze_of_glory : public SceneTriggerScript
{
public:
    scene_blaze_of_glory() : SceneTriggerScript("scene_blaze_of_glory") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string type) override
    {
        using namespace BlazeOfGlory;
        if (scene->MiscValue == HoldoutScene)
        {
            if (type != "Push")
                return false;
            return !player->IsAlive() || player->GetMapId() != MapId || (player->GetAreaId() != Area && player->GetZoneId() != Area) ||
                player->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE ||
                !(ConditionMgr::IsPlayerMeetingCondition(player, 26775) || ConditionMgr::IsPlayerMeetingCondition(player, 26776));
        }

        if (scene->MiscValue != TrailScene)
            return false;
        if (type == "complete" || type == "cancel")
        {
            ClearBlazeCast(*player);
            player->RemoveAurasDueToSpell(TorchBar);
        }
        else if (type == "Clear")
            player->RemoveAurasDueToSpell(TorchBar);
        else if (CanLightBlazeHuts(*player))
        {
            if (type == "Visual" && NearbyUnlitHuts(*player) && !player->HasAura(TorchBar))
                player->CastSpell(player, TorchBar, true);
            else if (type == "Credit")
                CreditBlazeImpact(*player);
        }
        return true;
    }
};

class player_blaze_of_glory : public PlayerScript
{
public:
    player_blaze_of_glory() : PlayerScript("player_blaze_of_glory") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->HasAura(BlazeOfGlory::TorchBar) && !CanLightBlazeHuts(*player))
            player->RemoveAurasDueToSpell(BlazeOfGlory::TorchBar);
    }

    void OnMapChanged(Player* player) override { ClearBlazeCast(*player); }
    void OnLogout(Player* player) override { ClearBlazeCast(*player); }
};

void AddSC_wod_bleeding_hollow_cages()
{
    new go_wod_slaves_cage();
}

void AddSC_wod_dark_portal()
{
    new npc_tanaan_quarry_forgeworker();
    new player_blackrock_quarry_warning();
    new mob_wod_thrall();
    new npc_tanaan_quarry_maraad();
    new mob_wod_cordona_welsong();
    new mob_wod_archimage_khadgar();
    new mob_wod_olin_oberhind();
    new mob_wod_intro_enemy_at_portal();
    new mob_wod_intro_guldan();
    new mob_wod_frostwolf_slave();
    AddSC_wod_bleeding_hollow_cages();
    new mob_wod_ariok();
    new mob_wod_ariok_mover();
    new npc_wod_blood_ritual_orb();
    new scene_ariok_reveal();
    new player_ariok_escort();
    new spell_blaze_of_glory_inferno();
    new scene_blaze_of_glory();
    new player_blaze_of_glory();
    new spell_wod_destroying();
    new mob_khadgar_q34425();
    new sceneTrigger_q34425();
    new mob_arena_combatant_q34429();
    new scene_arena_entry();
    new spell_arena_escape_credit();
    new sceneTrigger_q34429();
    new mob_wod_irel();
    new mob_wod_q34434_q34740();
    new player_umbral_halls_yrel();
    new go_wod_gate_q34741_34436();
    new mob_wod_q34741_34436();
    new sceneTrigger_q34741_34436();
    new sceneTrigger_q34439();
    new sceneTrigger_q34987();
    new mob_wod_thaelin_darkanvil();
    new mob_wod_q35747();
    new player_tanaan_tank_escort();
    new sceneTrigger_q34445();
    new go_wod_worldbreaker_turret();
    new spell_worldbreaker_shot();
    new spell_worldbreaker_seat();
    new player_worldbreaker_turret();
    new go_wod_q34445();
    new spell_wod_khadgar_watch();
}
