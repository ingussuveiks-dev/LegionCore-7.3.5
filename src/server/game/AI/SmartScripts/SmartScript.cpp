/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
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

#include "Cell.h"
#include "CellImpl.h"
#include "ChatTextBuilder.h"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "CreatureTextMgrImpl.h"
#include "DatabaseEnv.h"
#include "Dozercism.h"
#include "DraenorShipwright.h"
#include "EventObject.h"
#include "GossipDef.h"
#include "GridDefines.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "HellfireAssault.h"
#include "InstanceScript.h"
#include "KezanFootbomb.h"
#include "Language.h"
#include "LFGMgr.h"
#include "MoshOggBounty.h"
#include "ObjectDefines.h"
#include "ObjectMgr.h"
#include "ObjectVisitors.hpp"
#include "QuestData.h"
#include "QuestItemObjectUse.h"
#include "RavenskarArrival.h"
#include "TanaanEyeOfKilrogg.h"
#include "ScenarioMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SmartScript.h"
#include "SpellMgr.h"
#include "Vehicle.h"
#include <set>

namespace
{
struct ShipwrightFlight
{
    uint32 Master, Menu, Spell, Quest;
};

constexpr ShipwrightFlight ShipwrightFlights[] = {
    {81103, 16597, 179777, DraenorShipwright::AllianceCouncil.ShipwrightQuest},
    {79407, 42010, 179346, DraenorShipwright::HordeCouncil.ShipwrightQuest}
};

void QueueShipwrightFlight(Player& player, Creature const& master, ShipwrightFlight const& flight, bool triggered)
{
    ObjectGuid const masterGuid = master.GetGUID();
    player.AddQuestDelayedEvent(flight.Quest, 200, [owner = &player, masterGuid, flight, triggered]()
    {
        if (!owner->IsAlive() || owner->HasPendingTeleport() || owner->IsSpectator() ||
            owner->GetQuestStatus(flight.Quest) != QUEST_STATUS_COMPLETE)
            return;

        auto* source = owner->GetNPCIfCanInteractWith(masterGuid, UNIT_NPC_FLAG_FLIGHTMASTER);
        if (source && source->GetEntry() == flight.Master && owner->IsWithinLOSInMap(source))
            owner->CastSpell(owner, flight.Spell, triggered);
    });
}

// Progress belongs to the player controlling a pet/guardian, while combat
// events and ordinary casts must retain the actual unit that caused them.
Player* GetScriptCreditPlayer(WorldObject* object)
{
    Unit* unit = object ? object->ToUnit() : nullptr;
    if (!unit)
        return nullptr;
    if (Player* player = unit->ToPlayer())
        return player;
    return unit->GetCharmerOrOwnerPlayerOrPlayerItself();
}

Unit* GetScriptCreditCaster(Unit* invoker, SpellInfo const* spell)
{
    if (spell && (spell->HasEffect(SPELL_EFFECT_KILL_CREDIT) || spell->HasEffect(SPELL_EFFECT_KILL_CREDIT2)))
    {
        // A mixed damage/aura/summon spell can depend on its real caster.
        // Only dedicated credit spells may change who performs the cast.
        for (SpellEffectInfo const* effect : spell->Effects)
            if (effect && effect->IsEffect() && effect->Effect != SPELL_EFFECT_KILL_CREDIT && effect->Effect != SPELL_EFFECT_KILL_CREDIT2)
                return invoker;
        if (Player* player = GetScriptCreditPlayer(invoker))
            return player;
    }
    return invoker;
}

constexpr uint32 RitualOfTidesQuest = 42114;
constexpr uint32 RitualOfTidesStarted = 106343;
constexpr uint32 RitualOfTidesConversation = 2048;

void PlayRitualOfTides(Player* player, Position const& totemPosition, uint8 attemptsLeft)
{
    if (!player->IsInWorld() || !player->CanContact() || !player->IsAlive() || player->IsBeingTeleported() ||
        player->GetMapId() != 1469 || player->GetAreaId() != 7753 || player->GetExactDist(&totemPosition) > 25.0f)
        return;

    QuestStatus const status = player->GetQuestStatus(RitualOfTidesQuest);
    if ((status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE) ||
        !player->GetQuestObjectiveData(RitualOfTidesQuest, RitualOfTidesStarted))
        return;

    if (player->GetPhases().count(5354))
    {
        auto conversation = std::make_unique<Conversation>();
        if (conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
                RitualOfTidesConversation, player, nullptr, player->GetPosition()))
        {
            conversation.release();
            return;
        }
    }

    if (attemptsLeft > 1)
        player->AddQuestDelayedEvent(RitualOfTidesQuest, 400, [player, totemPosition, attemptsLeft]
        {
            PlayRitualOfTides(player, totemPosition, attemptsLeft - 1);
        });
    else
        TC_LOG_WARN("scripts.ai", "The Ritual of Tides (42114): conversation 2048 could not start after the ritual phase update.");
}

bool CanHandleHogtiedRazormane(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->GetMapId() == 1 &&
        player->GetQuestStatus(13961) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(46722, 1, false);
}

Creature* FindHogtiedRazormane(Player* player)
{
    for (ObjectGuid const& guid : *player->GetSummonList(34514))
        if (Creature* captive = ObjectAccessor::GetCreature(*player, guid))
            if (!captive->IsDespawn() && captive->HasQuestObjectScope() && !captive->IsQuestObjectExpired())
                return captive;
    return nullptr;
}

void CaptureRazormane(Player* player, Creature* pillager)
{
    if (!CanHandleHogtiedRazormane(player) || FindHogtiedRazormane(player))
        return;

    ObjectGuid const targetGuid = pillager->GetGUID();
    player->AddQuestDelayedEvent(13961, 200, [player, targetGuid]
    {
        if (!CanHandleHogtiedRazormane(player) || FindHogtiedRazormane(player))
            return;

        Creature* target = ObjectAccessor::GetCreature(*player, targetGuid);
        SpellInfo const* net = sSpellMgr->GetSpellInfo(65580);
        if (!target || !target->IsAlive() || target->IsDespawn() || !net ||
            !player->InSamePhase(target) || !player->IsWithinLOSInMap(target) ||
            !player->IsWithinDistInMap(target, net->GetMaxRange(false, player)) ||
            net->CheckTarget(player, target) != SPELL_CAST_OK)
            return;

        if (player->CastSpell(player, 65595, false) == SPELL_CAST_OK && FindHogtiedRazormane(player))
            target->DespawnOrUnsummon();
    });
}

bool IsBoulderslideSubdualList(uint32 list, Creature const* creature)
{
    return creature && creature->GetMapId() == 1 && creature->GetZoneId() == 406 && creature->GetDBTableGUIDLow() &&
        ((creature->GetEntry() == 11915 && list == 1191501) ||
         (creature->GetEntry() == 11917 && list == 1191700) ||
         (creature->GetEntry() == 11918 && list == 1191801));
}

void SubdueBoulderslideKobold(Player* player, Creature* kobold, uint32 list, uint32 delay)
{
    if (!player || player->GetQuestStatus(26066) != QUEST_STATUS_INCOMPLETE)
        return;

    ObjectGuid const targetGuid = kobold->GetGUID();
    player->AddQuestDelayedEvent(26066, delay, [player, targetGuid, list]
    {
        Creature* target = ObjectAccessor::GetCreature(*player, targetGuid);
        SpellInfo const* whip = sSpellMgr->GetSpellInfo(78315);
        if (!player->IsInWorld() || !player->IsAlive() || player->GetQuestStatus(26066) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(56794, 1, false) || !target || !target->IsAlive() || target->IsDespawn() || !whip ||
            !player->InSamePhase(target) || !player->IsWithinLOSInMap(target) ||
            !player->IsWithinDistInMap(target, whip->GetMaxRange(false, player)) ||
            !sConditionMgr->IsObjectMeetingSmartEventConditions(list, 0, SMART_SCRIPT_TYPE_TIMED_ACTIONLIST, nullptr, target))
            return;

        GuidList const& companions = *player->GetSummonList(42024);
        GuidUnorderedSet const previous(companions.begin(), companions.end());
        if (player->CastSpell(player, 78327, false) != SPELL_CAST_OK)
            return;

        for (ObjectGuid const& guid : companions)
        {
            if (previous.count(guid))
                continue;

            Creature* companion = ObjectAccessor::GetCreature(*player, guid);
            TempSummon* summon = companion ? companion->ToTempSummon() : nullptr;
            if (summon && summon->GetSummonerGUID() == player->GetGUID() && summon->IsInWorld() && !summon->IsDespawn() &&
                summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 78327)
            {
                target->DespawnOrUnsummon();
                player->RewardPlayerAndGroupAtEvent(42024, player);
                return;
            }
        }
    });
}

bool DeliverHogtiedRazormane(Creature* captive)
{
    TempSummon* summon = captive->ToTempSummon();
    Player* player = summon ? ObjectAccessor::GetPlayer(*captive, summon->GetSummonerGUID()) : nullptr;
    if (!CanHandleHogtiedRazormane(player) || !captive->HasQuestObjectScope() ||
        captive->IsQuestObjectExpired() || captive->IsDespawn() || !captive->IsAlive() ||
        captive->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 65595 ||
        !captive->IsWithinDistInMap(player, 12.0f) || !captive->CanTargetQuestObject(player))
        return false;

    Creature* togrik = captive->FindNearestCreature(34513, 7.0f, true);
    if (!togrik || !togrik->IsWithinDistInMap(player, 12.0f) ||
        !togrik->IsWithinLOSInMap(captive) || !togrik->IsWithinLOSInMap(player))
        return false;

    Quest const* quest = sQuestDataStore->GetQuestTemplate(13961);
    if (!quest)
        return false;

    QuestObjective const* arrival = nullptr;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type == QUEST_OBJECTIVE_AREATRIGGER && objective.ObjectID == -1)
            arrival = &objective;
        else if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !player->HasQuestObjectiveComplete(quest, objective))
            return false;
    }

    if (!arrival || player->HasQuestObjectiveComplete(quest, *arrival))
        return false;

    player->SetQuestObjectiveData(quest, arrival, 1);
    player->CompleteQuest(13961);
    return true;
}

void CaptureVileFin(Player* player, Creature* source, uint32 forceSpell, uint32 captiveEntry)
{
    if (!player || !source->HasAura(73108, player->GetGUID()))
        return;

    auto const& summons = *player->GetSummonList(captiveEntry);
    auto previous = summons.size();
    source->CastSpell(player, forceSpell, true);
    if (summons.size() > previous)
        if (Creature* captive = ObjectAccessor::GetCreature(*player, summons.back()))
            if (captive->HasQuestObjectScope() && !captive->IsQuestObjectExpired())
            {
                // A creature GUID would replace the shared capture marker with
                // the Oracle's own template entry in the native credit handler.
                player->KilledMonsterCredit(38923);
                source->DespawnOrUnsummon();
                return;
            }

    source->RemoveAura(73108, player->GetGUID());
}

bool ReturnVileFin(Creature* captive)
{
    TempSummon* summon = captive->ToTempSummon();
    Player* player = summon ? ObjectAccessor::GetPlayer(*captive, summon->GetSummonerGUID()) : nullptr;
    uint32 summonSpell = captive->GetEntry() == 38923 ? 73109 : 73433;
    if (!player || !player->IsAlive() || !captive->IsAlive() || captive->IsDespawn() ||
        !captive->HasQuestObjectScope() || captive->IsQuestObjectExpired() ||
        captive->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != summonSpell ||
        player->GetQuestStatus(24974) != QUEST_STATUS_INCOMPLETE || !player->HasItemCount(52059, 1, false) ||
        !player->GetQuestObjectiveData(24974, 38923) || player->GetQuestObjectiveData(24974, 38887))
        return false;

    Creature* calston = captive->FindNearestCreature(38925, INTERACTION_DISTANCE, true);
    if (!calston || !calston->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
        !calston->IsWithinLOSInMap(captive) || !calston->IsWithinLOSInMap(player))
        return false;

    player->KilledMonsterCredit(38887);
    return true;
}

bool AbsorbVileSplash(Player* player, Creature* splash)
{
    if (!player || !player->HasQuestForItem(49172))
        return false;

    // The native create-item spell is the receipt. Leave the same splash
    // available for retry if the item cannot be put in the player's bags.
    ItemPosCountVec destinations;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 49172, 1) != EQUIP_ERR_OK)
        return false;

    auto previous = player->GetItemCount(49172);
    splash->CastSpell(player, 68412, true);
    if (player->GetItemCount(49172) != previous + 1)
        return false;

    splash->CastSpell(player, 68419, true);
    splash->DespawnOrUnsummon(2000);
    return true;
}

void CreditTongaSummit(GameObject* focus)
{
    if (focus->GetMapId() != 1 || focus->GetDBTableGUIDLow() != 32485)
        return;

    std::list<Creature*> eagles;
    focus->GetAliveCreatureListWithEntryInGrid(eagles, 34615, 10.0f);
    for (Creature* eagle : eagles)
    {
        TempSummon* summon = eagle->ToTempSummon();
        Player* owner = summon ? ObjectAccessor::GetPlayer(*eagle, summon->GetSummonerGUID()) : nullptr;
        if (!owner || !owner->IsAlive() || eagle->IsDespawn() || !eagle->HasQuestObjectScope() ||
            eagle->IsQuestObjectExpired() || eagle->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 65751 ||
            !eagle->CanTargetQuestObject(owner) || owner->GetQuestStatus(13988) != QUEST_STATUS_INCOMPLETE ||
            !owner->HasItemCount(46782, 1, false) || owner->GetQuestObjectiveData(13988, 34631) ||
            !focus->InSamePhase(owner) || !focus->IsWithinDistInMap(owner, 7.0f) || !focus->IsWithinLOSInMap(owner))
            continue;

        eagle->CastSpell(owner, 65773, true);
        if (owner->GetQuestObjectiveData(13988, 34631))
        {
            owner->CastSpell(owner, 65763, true);
            eagle->DespawnOrUnsummon();
        }
    }
}

// Each party recipient must reach their own quest stage before recording
// these two proximity objectives. Keep the native party distance and corpse
// rules and leave combat-triggered group credits on the ordinary path.
void RewardStagedAreaCredit(Player* player, EventObject* source, uint32 credit)
{
    Group* group = player->GetGroup();
    if (!group)
    {
        player->RewardPlayerAndGroupAtEvent(credit, player);
        return;
    }

    if (!player->IsInWorld() || player->TalkedToCreature(credit, ObjectGuid::Empty))
        return;

    for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
    {
        Player* member = reference->getSource();
        if (!member || !member->IsInWorld() || member->GetMap() != player->GetMap() ||
            !source->InSamePhase(member) || !member->IsAtGroupRewardDistance(player) ||
            (!member->IsAlive() && member->GetCorpse()))
            continue;

        if (sConditionMgr->IsObjectMeetingSmartEventConditions(source->GetEntry(), 0, SMART_SCRIPT_TYPE_EVENTOBJECT, member, source))
            member->KilledMonsterCredit(credit);
    }
}

void ScheduleStoneDeliveryButton(Player* player, EventObject* source, bool triggered)
{
    if (!player || !player->IsInWorld() || player->GetMap() != source->GetMap() ||
        !player->IsAlive() || player->GetQuestStatus(41397) != QUEST_STATUS_INCOMPLETE)
        return;

    ObjectGuid sourceGuid = source->GetGUID();
    player->AddQuestDelayedEvent(41397, 200, [player, sourceGuid, triggered]
    {
        if (!player->IsInWorld() || !player->IsAlive() || player->GetMapId() != 1220 ||
            player->GetQuestStatus(41397) != QUEST_STATUS_INCOMPLETE || player->HasAura(206158))
            return;

        EventObject* event = ObjectAccessor::GetEventObject(*player, sourceGuid);
        if (!event || !event->IsInWorld() || event->GetEntry() != 533 ||
            event->GetMap() != player->GetMap() || !event->InSamePhase(player) ||
            !event->ActivatedForPlayer(player) || event->GetDistance(player) > event->eventTemplate->radius ||
            !sConditionMgr->IsObjectMeetingSmartEventConditions(533, 0, SMART_SCRIPT_TYPE_EVENTOBJECT, player, event))
            return;

        player->CastSpell(player, 206158, triggered);
    });
}
}

SmartScript::SmartScript()
{
    go = nullptr;
    me = nullptr;
    trigger = nullptr;
    event = nullptr;
    mEventPhase = 0;
    mPathId = 0;
    mTargetStorage = new ObjectListMap();
    mStoredEvents.clear();
    mTextTimer = 0;
    mLastTextID = 0;
    mUseTextTimer = false;
    mTalkerEntry = 0;
    mTemplate = SMARTAI_TEMPLATE_BASIC;
    mScriptType = SMART_SCRIPT_TYPE_CREATURE;
    isProcessingTimedActionList = false;
}

SmartScript::~SmartScript()
{
    for (auto& itr : *mTargetStorage)
        delete itr.second;

    delete mTargetStorage;
}

void SmartScript::OnReset()
{
    ResetLinkedCastRetries();
    SetPhase(0);
    ResetBaseObject();
    for (auto& itr : mEvents)
    {
        if (!(itr.event.event_flags & SMART_EVENT_FLAG_DONT_RESET))
        {
            InitTimer(itr);
            itr.runOnce = false;
        }
    }
    ProcessEventsFor(SMART_EVENT_RESET);
    mLastInvoker = ObjectGuid::Empty;
}

void SmartScript::ResetBaseObject()
{
    if (!meOrigGUID.IsEmpty())
    {
        if (Creature* m = HashMapHolder<Creature>::Find(meOrigGUID))
        {
            me = m;
            go = nullptr;
        }
    }
    if (!goOrigGUID.IsEmpty())
    {
        if (GameObject* o = HashMapHolder<GameObject>::Find(goOrigGUID))
        {
            me = nullptr;
            go = o;
        }
    }
    goOrigGUID = ObjectGuid::Empty;
    meOrigGUID = ObjectGuid::Empty;
}

void SmartScript::ProcessEventsFor(SMART_EVENT e, Unit* unit, uint32 var0, uint32 var1, bool bvar, const SpellInfo* spell, GameObject* gob)
{
    if (GetBaseObject() && GetBaseObject()->IsQuestObjectExpired())
        return;
    for (auto& mEvent : mEvents)
    {
        auto eventType = SMART_EVENT(mEvent.GetEventType());
        if (eventType == SMART_EVENT_LINK)//special handling
            continue;

        if (eventType == e/* && (!(*i).event.event_phase_mask || IsInPhase((*i).event.event_phase_mask)) && !((*i).event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE && (*i).runOnce)*/)
            if (sConditionMgr->IsObjectMeetingSmartEventConditions(mEvent.entryOrGuid, mEvent.event_id, mEvent.source_type, unit, GetBaseObject()))
                ProcessEvent(mEvent, unit, var0, var1, bvar, spell, gob);
    }
}

void SmartScript::ProcessAction(SmartScriptHolder& e, Unit* unit, uint32 var0, uint32 var1, bool bvar, const SpellInfo* spell, GameObject* gob)
{
    if (GetBaseObject() && GetBaseObject()->IsQuestObjectExpired())
        return;
    //calc random
    if (e.GetEventType() != SMART_EVENT_LINK && e.event.event_chance < 100 && e.event.event_chance)
    {
        if (!roll_chance_i(e.event.event_chance))
            return;
    }
    e.runOnce = true;//used for repeat check

    if (unit)
        mLastInvoker = unit->GetGUID();

    if (Unit* tempInvoker = GetLastInvoker())
        TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: Invoker: %s (guidlow: %u)", tempInvoker->GetName(), tempInvoker->GetGUIDLow());

    switch (e.GetActionType())
    {
        case SMART_ACTION_TALK:
        {
            ObjectList* targets = GetTargets(e, unit);
            Creature* talker = me;
            Player* targetPlayer = nullptr;
            if (targets)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (IsCreature((*itr)))
                    {
                        talker = (*itr)->ToCreature();
                        break;
                    }
                    if (IsPlayer((*itr)))
                    {
                        targetPlayer = (*itr)->ToPlayer();
                        break;
                    }
                }

                delete targets;
            }

            if (!talker)
                break;

            mTalkerEntry = talker->GetEntry();
            mLastTextID = e.action.talk.textGroupID;
            mTextTimer = e.action.talk.duration;
            if (IsPlayer(GetLastInvoker())) // used for $vars in texts and whisper target
                mTextGUID = GetLastInvoker()->GetGUID();
            else if (targetPlayer)
                mTextGUID = targetPlayer->GetGUID();
            else
                mTextGUID = ObjectGuid::Empty;

            mUseTextTimer = true;
            if ((talker->GetEntry() == 105875 && talker->HasQuestObjectScope() &&
                 talker->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 209845) ||
                KezanFootbomb::IsGoalScene(talker))
            {
                if (auto scope = talker->GetQuestObjectScope().lock(); scope && !scope->Cancelled)
                    sCreatureTextMgr->SendChat(talker, uint8(e.action.talk.textGroupID), scope->Owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            }
            else if (talker->GetEntry() == Dozercism::Priest && Dozercism::IsEncounterActor(talker))
            {
                if (Player* owner = Dozercism::GetOwner(*talker))
                    sCreatureTextMgr->SendChat(talker, uint8(e.action.talk.textGroupID), owner->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            }
            else
                sCreatureTextMgr->SendChat(talker, uint8(e.action.talk.textGroupID), mTextGUID);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_TALK: talker: %s (GuidLow: %u), textGuid: %lu",
                talker->GetName(), talker->GetGUIDLow(), mTextGUID.GetCounter());
            break;
        }
        case SMART_ACTION_SIMPLE_TALK:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (IsCreature(*itr))
                        sCreatureTextMgr->SendChat((*itr)->ToCreature(), uint8(e.action.talk.textGroupID), IsPlayer(GetLastInvoker()) ? GetLastInvoker()->GetGUID() : ObjectGuid::Empty);
                    else if (IsPlayer(*itr) && me)
                    {
                        Unit* templastInvoker = GetLastInvoker();
                        sCreatureTextMgr->SendChat(me, uint8(e.action.talk.textGroupID), IsPlayer(templastInvoker) ? templastInvoker->GetGUID() : ObjectGuid::Empty, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_NORMAL, 0, TEAM_OTHER, false, (*itr)->ToPlayer());
                    }
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SIMPLE_TALK: talker: %s (GuidLow: %u), textGroupId: %u",
                        (*itr)->GetName(), (*itr)->GetGUIDLow(), uint8(e.action.talk.textGroupID));
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_PLAY_EMOTE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (IsUnit(*itr))
                    {
                        (*itr)->ToUnit()->HandleEmoteCommand(e.action.emote.emote);
                        TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_PLAY_EMOTE: target: %s (GuidLow: %u), emote: %u",
                            (*itr)->GetName(), (*itr)->GetGUIDLow(), e.action.emote.emote);
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_SOUND:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (IsUnit(*itr))
                    {
                        (*itr)->SendPlaySound(e.action.sound.sound, e.action.sound.range > 0);
                        TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SOUND: target: %s (GuidLow: %u), sound: %u, onlyself: %u",
                            (*itr)->GetName(), (*itr)->GetGUIDLow(), e.action.sound.sound, e.action.sound.range);
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_SET_FACTION:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (IsCreature(*itr))
                    {
                        if (e.action.faction.factionID)
                        {
                            (*itr)->ToCreature()->setFaction(e.action.faction.factionID);
                            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_FACTION: Creature entry %u, GuidLow %u set faction to %u",
                                (*itr)->GetEntry(), (*itr)->GetGUIDLow(), e.action.faction.factionID);
                        }
                        else
                        {
                            if (CreatureTemplate const* ci = sObjectMgr->GetCreatureTemplate((*itr)->ToCreature()->GetEntry()))
                            {
                                if ((*itr)->ToCreature()->getFaction() != ci->faction)
                                {
                                    (*itr)->ToCreature()->setFaction(ci->faction);
                                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_FACTION: Creature entry %u, GuidLow %u set faction to %u",
                                        (*itr)->GetEntry(), (*itr)->GetGUIDLow(), ci->faction);
                                }
                            }
                        }
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_MORPH_TO_ENTRY_OR_MODEL:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsCreature(*itr))
                    continue;

                if (e.action.morphOrMount.creature || e.action.morphOrMount.model)
                {
                    //set model based on entry from creature_template
                    if (e.action.morphOrMount.creature)
                    {
                        if (CreatureTemplate const* ci = sObjectMgr->GetCreatureTemplate(e.action.morphOrMount.creature))
                        {
                            Creature* crea = (*itr)->ToCreature();
                            ASSERT(crea);
                            crea->SetOutfit(sObjectMgr->ChooseDisplayId(0, ci));
                            if (crea->IsMirrorImage())
                            {
                                new MirrorImageUpdate(crea);
                            }
                            else
                            {
                                (*itr)->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_MIRROR_IMAGE);
                                
                                uint32 display_id = sObjectMgr->GetCreatureDisplay(crea->GetOutfit());
                                (*itr)->ToCreature()->SetDisplayId(display_id);
                                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_MORPH_TO_ENTRY_OR_MODEL: Creature entry %u, GuidLow %u set displayid to %u",
                                    (*itr)->GetEntry(), (*itr)->GetGUIDLow(), display_id);
                            }
                        }
                    }
                    //if no param1, then use value from param2 (modelId)
                    else
                    {
                        (*itr)->ToCreature()->SetDisplayId(e.action.morphOrMount.model);
                        TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_MORPH_TO_ENTRY_OR_MODEL: Creature entry %u, GuidLow %u set displayid to %u",
                            (*itr)->GetEntry(), (*itr)->GetGUIDLow(), e.action.morphOrMount.model);
                    }
                }
                else
                {
                    (*itr)->ToCreature()->DeMorph();
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_MORPH_TO_ENTRY_OR_MODEL: Creature entry %u, GuidLow %u demorphs.",
                        (*itr)->GetEntry(), (*itr)->GetGUIDLow());
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_FAIL_QUEST:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsPlayer(*itr))
                {
                    (*itr)->ToPlayer()->FailQuest(e.action.quest.quest);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_FAIL_QUEST: Player guidLow %u fails quest %u",
                        (*itr)->GetGUIDLow(), e.action.quest.quest);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_OFFER_QUEST:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (WorldObject* target : *targets)
            {
                if (Player* player = target->ToPlayer())
                {
                    if (Quest const* q = sQuestDataStore->GetQuestTemplate(e.action.questOffer.questID))
                    {
                        if (e.action.questOffer.directAdd == 0)
                        {
                            if (player->CanTakeQuest(q, false))
                            {
                                if (WorldSession* session = player->GetSession())
                                {
                                    if (me)
                                        player->SetPopupQuestId(0);
                                    else
                                        // allow accepting popup quest from self (e.g. area trigger)
                                        player->SetPopupQuestId(q->GetQuestId());

                                    PlayerMenu menu(session);
                                    menu.SendQuestGiverQuestDetails(q, me ? me->GetGUID() : player->GetGUID(), true, false);
                                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_OFFER_QUEST: Player %s - offering quest %u", player->GetGUID().ToString().c_str(), e.action.questOffer.questID);
                                }
                            }
                        }
                        else
                        {
                            player->AddQuestAndCheckCompletion(q, nullptr);
                            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_OFFER_QUEST: Player %s - quest %u added",
                                player->GetGUID().ToString().c_str(), e.action.questOffer.questID);
                        }
                    }
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_CLEAR_QUEST:
        {

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    for (auto const& questID : e.action.clearQuest.quest)
                        player->RemoveRewardedQuest(questID);

            delete targets;
            break;
        }
        case SMART_ACTION_COMPLETE_QUEST:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    for (auto const& questID : e.action.completeQuest.quest)
                        player->CompleteQuest(questID);

            delete targets;
            break;
        }
        case SMART_ACTION_UNLEARN_SPELL:
        {

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    for (auto const& entryID : e.action.unlearnSpell.spell)
                        player->removeSpell(entryID);

            delete targets;
            break;
        }
        case SMART_ACTION_LEARN_SPELL:
        {

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    for (auto const& entryID : e.action.learnSpell.spell)
                        player->learnSpell(entryID,false);

            delete targets;
            break;
        }
        case SMART_ACTION_MOD_CURRENCY:
        {

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    player->ModifyCurrency(e.action.modCurrency.currencyID, e.action.modCurrency.count, true, false);

            delete targets;
            break;
        }
        case SMART_ACTION_SET_REACT_STATE:
        {
            if (!me)
                break;

            ReactStates saveState = me->GetReactState();
            me->SetReactState(ReactStates(e.action.react.state));

            if (uint32 delay = e.action.react.returnStateTimer)
                me->AddDelayedEvent(delay, [actor = me, saveState]() -> void { if (actor) actor->SetReactState(saveState); });

            if (me->isInCombat() && e.action.react.stopAttack)
                me->AttackStop();

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_REACT_STATE: Creature guidLow %u set reactstate %u",
                me->GetGUIDLow(), e.action.react.state);
            break;
        }
        case SMART_ACTION_RANDOM_EMOTE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            uint32 emotes[SMART_ACTION_PARAM_COUNT];
            emotes[0] = e.action.randomEmote.emote1;
            emotes[1] = e.action.randomEmote.emote2;
            emotes[2] = e.action.randomEmote.emote3;
            emotes[3] = e.action.randomEmote.emote4;
            emotes[4] = e.action.randomEmote.emote5;
            emotes[5] = e.action.randomEmote.emote6;
            uint32 temp[SMART_ACTION_PARAM_COUNT];
            uint32 count = 0;
            for (auto emote : emotes)
            {
                if (emote)
                {
                    temp[count] = emote;
                    ++count;
                }
            }

            if (!count)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u has no nonzero emote entries. Please correct action parameters in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                delete targets;
                break;
            }

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    uint32 emote = temp[urand(0, count - 1)];
                    (*itr)->ToUnit()->HandleEmoteCommand(emote);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_RANDOM_EMOTE: Creature guidLow %u handle random emote %u",
                        (*itr)->GetGUIDLow(), emote);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_THREAT_ALL_PCT:
        {
            if (!me)
                break;

            std::list<HostileReference*> const& threatList = me->getThreatManager().getThreatList();
            for (auto i : threatList)
            {
                if (Unit* target = Unit::GetUnit(*me, i->getUnitGuid()))
                {
                    me->getThreatManager().modifyThreatPercent(target, e.action.threatPCT.threatINC ? static_cast<int32>(e.action.threatPCT.threatINC) : -static_cast<int32>(e.action.threatPCT.threatDEC));
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_THREAT_ALL_PCT: Creature guidLow %u modify threat for unit %u, value %i",
                        me->GetGUIDLow(), target->GetGUIDLow(), e.action.threatPCT.threatINC ? static_cast<int32>(e.action.threatPCT.threatINC) : -static_cast<int32>(e.action.threatPCT.threatDEC));
                }
            }
            break;
        }
        case SMART_ACTION_THREAT_SINGLE_PCT:
        {
            if (!me)
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    me->getThreatManager().modifyThreatPercent((*itr)->ToUnit(), e.action.threatPCT.threatINC ? static_cast<int32>(e.action.threatPCT.threatINC) : -static_cast<int32>(e.action.threatPCT.threatDEC));
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_THREAT_SINGLE_PCT: Creature guidLow %u modify threat for unit %u, value %i",
                        me->GetGUIDLow(), (*itr)->GetGUIDLow(), e.action.threatPCT.threatINC ? static_cast<int32>(e.action.threatPCT.threatINC) : -static_cast<int32>(e.action.threatPCT.threatDEC));
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS:
        {
            if (e.entryOrGuid == 4237200 && e.GetScriptType() == SMART_SCRIPT_TYPE_TIMED_ACTIONLIST &&
                e.event_id == 48 && e.action.quest.quest == 26322 && e.GetTargetType() == SMART_TARGET_PLAYER_DISTANCE)
            {
                Quest const* quest = sQuestDataStore->GetQuestTemplate(26322);
                if (!quest || !quest->GetObjectives().empty() || !me || me->GetEntry() != 42372 ||
                    !me->isSummon() || !me->IsAlive() || me->GetMapId() != 0 || me->GetZoneId() != 40)
                    break;

                // The original Vanessa finale is the event objective for every eligible eyewitness.
                std::unique_ptr<ObjectList> witnesses(GetTargets(e, unit));
                if (witnesses)
                    for (WorldObject* witness : *witnesses)
                        if (Player* player = witness->ToPlayer(); player && player->IsAlive() && me->InSamePhase(player) &&
                            player->FindQuestSlot(26322) < MAX_QUEST_LOG_SIZE && player->GetQuestStatus(26322) == QUEST_STATUS_INCOMPLETE)
                        {
                            player->CompleteQuest(26322);
                            if (player->GetQuestStatus(26322) == QUEST_STATUS_COMPLETE)
                                player->SendQuestComplete(quest);
                        }
                break;
            }

            if (me && me->GetEntry() == 34514 && e.GetEventType() == SMART_EVENT_DATA_SET &&
                e.GetTargetType() == SMART_TARGET_OWNER_OR_SUMMONER && e.action.quest.quest == 13961)
            {
                if (!DeliverHogtiedRazormane(me))
                    return;
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                // Special handling for vehicles
                if (IsUnit(*itr))
                    if (Vehicle* vehicle = (*itr)->ToUnit()->GetVehicleKit())
                        for (auto& Seat : vehicle->Seats)
                            if (Player* player = ObjectAccessor::FindPlayer(Seat.second.Passenger.Guid))
                                player->AreaExploredOrEventHappens(e.action.quest.quest);

                if (IsPlayer(*itr))
                {
                    (*itr)->ToPlayer()->AreaExploredOrEventHappens(e.action.quest.quest);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS: Player guidLow %u credited quest %u",
                        (*itr)->GetGUIDLow(), e.action.quest.quest);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_PLAY_SPELL_VISUAL_KIT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (auto target : *targets)
            {
                if (IsUnit(target))
                {
                    target->ToUnit()->SendPlaySpellVisualKit(e.action.spellVisualKit.spellVisualKitId, e.action.spellVisualKit.kitType,
                        e.action.spellVisualKit.duration);

                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_PLAY_SPELL_VISUAL_KIT: target: %s (%s), SpellVisualKit: %u",
                        target->GetName(), target->GetGUID().ToString().c_str(), e.action.spellVisualKit.spellVisualKitId);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_CAST:
        {
            if (e.GetTargetType() == SMART_TARGET_POSITION)
            {
                if (e.target.x == 0.0f && e.target.y == 0.0f && e.target.z != 0.0f)
                {
                    float x, y, z;
                    me->GetPosition(x, y, z);
                    z += e.target.z;
                    me->CastSpell(x, y, z, e.action.cast.spell, e.action.cast.flags & SMARTCAST_TRIGGERED ? true : false);
                }
                else if (e.target.x != 0.0f && e.target.y != 0.0f && e.target.z != 0.0f)
                {
                    me->CastSpell(e.target.x, e.target.y, e.target.z, e.action.cast.spell, (e.action.cast.flags & SMARTCAST_TRIGGERED) ? true : false);
                }
                return;
            }

            bool const retryThreshold = (e.action.cast.flags & SMARTCAST_RETRY_HEALTH_THRESHOLD) != 0;
            bool const retryLink = (e.action.cast.flags & SMARTCAST_RETRY_LINK) != 0;
            uint32 const linkedTicket = retryLink ? BeginLinkedCastAttempt(e) : 0;
            if (retryLink && !linkedTicket)
                return;

            if (me && me->GetEntry() == 35759 && e.GetEventType() == SMART_EVENT_LINK && e.action.cast.spell == 67962)
            {
                TempSummon* charge = unit ? unit->ToTempSummon() : nullptr;
                if (!spell || spell->Id != 67915 || !charge || charge->GetEntry() != 35762 ||
                    charge->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 67922 ||
                    !charge->HasQuestObjectScope() || charge->IsQuestObjectExpired())
                    return;

                // Keep Balboa as the origin of the five scattered pieces and
                // carry the triggering charge's accepted quest into each summon.
                me->CastSpell(me, 67962, true, nullptr, nullptr, charge->GetGUID());
                break;
            }

            if (me && spell && spell->Id == 73108 && e.GetEventType() == SMART_EVENT_SPELLHIT &&
                ((me->GetEntry() == 1543 && e.action.cast.spell == 73110) || (me->GetEntry() == 1544 && e.action.cast.spell == 73434)))
            {
                CaptureVileFin(unit ? unit->ToPlayer() : nullptr, me, e.action.cast.spell, me->GetEntry() == 1543 ? 38923 : 39078);
                break;
            }

            if (me && me->GetEntry() == 36131 && spell && spell->Id == 68411 &&
                e.GetEventType() == SMART_EVENT_SPELLHIT && e.action.cast.spell == 68419)
            {
                if (!AbsorbVileSplash(unit ? unit->ToPlayer() : nullptr, me))
                    e.runOnce = false;
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
            {
                if (retryLink) { FinishLinkedCastAttempt(linkedTicket, false); return; }
                if (retryThreshold) { e.runOnce = false; RecalcTimer(e, 500, 500); return; }
                break;
            }

            bool failedSpellCast = false, successfulSpellCast = false;

            // Finish the Stalker's first real hit/teleport before its child
            // cast, rather than overwrite a pending normal cast in this loop.
            if (me && me->GetEntry() == 99365 && me->GetMapId() == 1466 && e.action.cast.spell == 201517 &&
                e.action.cast.flags == 0 && e.GetEventType() == SMART_EVENT_UPDATE_IC && e.GetTargetType() == SMART_TARGET_PLAYER_RANGE &&
                e.target.playerRange.minDist == 8 && e.target.playerRange.maxDist == 40)
                if (SmartAI* smart = dynamic_cast<SmartAI*>(me->AI()))
                    if (smart->QueueDarkHunt(*targets))
                    {
                        delete targets;
                        break;
                    }

            for (auto target : *targets)
            {
                if (!IsUnit(target))
                    continue;

                if (e.action.cast.flags & SMARTCAST_AURA_NOT_PRESENT && (!target->IsUnit() || target->ToUnit()->HasAura(e.action.cast.spell)))
                {
                    TC_LOG_DEBUG("scripts.ai", "Spell %u not cast because it has flag SMARTCAST_AURA_NOT_PRESENT and the target (%s) already has the aura", e.action.cast.spell, target->GetGUID().ToString().c_str());
                    continue;
                }

                SpellCastResult result = SPELL_FAILED_BAD_TARGETS;
                if (me)
                {
                    if (e.action.cast.flags & SMARTCAST_INTERRUPT_PREVIOUS)
                        me->InterruptNonMeleeSpells(false);

                    if (e.action.cast.flags & CAST_FORCE_TARGET_SELF)
                        result = target->ToUnit()->CastSpell(target->ToUnit(), e.action.cast.spell, (e.action.cast.flags & SMARTCAST_TRIGGERED) != 0);
                    else
                        result = me->CastSpell(target->ToUnit(), e.action.cast.spell, (e.action.cast.flags & SMARTCAST_TRIGGERED) != 0);
                }
                else if (go)
                    result = go->CastSpell(unit, e.action.cast.spell);

                bool spellCastFailed = result != SPELL_CAST_OK && (retryThreshold || retryLink || result != SPELL_FAILED_SPELL_IN_PROGRESS);
                if (me && e.action.cast.flags & SMARTCAST_COMBAT_MOVE)
                {
                    ENSURE_AI(SmartAI, me->AI())->SetCombatMove(spellCastFailed);
                }

                if (spellCastFailed)
                    failedSpellCast = true;
                else
                    successfulSpellCast = true;

                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_CAST:: %s casts spell %u on target %s with castflags %u",
                    me ? me->GetGUID().ToString().c_str() : go->GetGUID().ToString().c_str(), e.action.cast.spell, target->GetGUID().ToString().c_str(), e.action.cast.flags);
            }

            delete targets;

            // If there is at least 1 failed cast and no successful casts at all, retry again on next loop
            if (!successfulSpellCast && (failedSpellCast || retryThreshold))
            {
                if (retryLink && FinishLinkedCastAttempt(linkedTicket, false))
                    QueueLinkedCastRetry(e, unit, var0, var1, bvar, spell, gob);
                if (retryThreshold) e.runOnce = false;
                RecalcTimer(e, 500, 500);
                return;
            }

            if (retryLink && !FinishLinkedCastAttempt(linkedTicket, true))
                return;

            break;
        }
        case SMART_ACTION_CAST_CUSTOM:
        {
            if (!me)
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    if (e.action.castCustom.flags & SMARTCAST_INTERRUPT_PREVIOUS)
                        me->InterruptNonMeleeSpells(false);

                    uint32 spellId = e.action.castCustom.spell;
                    float bp0 = e.action.castCustom.damageMin;
                    if (e.action.castCustom.damageMax)
                        bp0 = urand(e.action.castCustom.damageMin, e.action.castCustom.damageMax);
                    float bp1 = e.action.castCustom.bp1;
                    float bp2 = e.action.castCustom.bp2;

                    if (!(e.action.castCustom.flags & SMARTCAST_AURA_NOT_PRESENT) || !(*itr)->ToUnit()->HasAura(spellId))
                    {
                        if (e.action.castCustom.flags & CAST_FORCE_TARGET_SELF)
                            (*itr)->ToUnit()->CastCustomSpell((*itr)->ToUnit(), spellId, bp0 ? &bp0 : nullptr, bp1 ? &bp1 : nullptr, bp2 ? &bp2 : nullptr, e.action.castCustom.flags & SMARTCAST_TRIGGERED ? true : false);
                        else
                            me->CastCustomSpell((*itr)->ToUnit(), spellId, bp0 ? &bp0 : nullptr, bp1 ? &bp1 : nullptr, bp2 ? &bp2 : nullptr, e.action.castCustom.flags & SMARTCAST_TRIGGERED ? true : false);
                    }
                    else
                        TC_LOG_DEBUG("scripts.ai", "Spell %u not casted because it has flag SMARTCAST_AURA_NOT_PRESENT and the target (Guid: %s Entry: %u Type: %u) already has the aura", spellId, (*itr)->GetGUID().ToString().c_str(), (*itr)->GetEntry(), uint32((*itr)->GetTypeId()));
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_CAST_CUSTOM:: Creature %u casts spell %u on target %u with castflags %u",
                        me->GetGUIDLow(), spellId, (*itr)->GetGUIDLow(), e.action.castCustom.flags);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_INVOKER_CAST:
        {
            if (me && e.GetEventType() == SMART_EVENT_GOSSIP_SELECT && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER &&
                e.event.gossip.action == 5)
                for (auto const& flight : ShipwrightFlights)
                    if (me->GetEntry() == flight.Master && e.event.gossip.sender == flight.Menu && e.action.cast.spell == flight.Spell)
                    {
                        if (auto* player = unit ? unit->ToPlayer() : nullptr)
                            QueueShipwrightFlight(*player, *me, flight, (e.action.cast.flags & SMARTCAST_TRIGGERED) != 0);
                        return;
                    }

            if (me && me->GetMapId() == TanaanEyeOfKilrogg::MapId && me->GetEntry() == TanaanEyeOfKilrogg::Eye &&
                e.GetEventType() == SMART_EVENT_DEATH && e.action.cast.spell == TanaanEyeOfKilrogg::CallAriok)
            {
                using namespace TanaanEyeOfKilrogg;
                Player* owner = GetScriptCreditPlayer(unit);
                if (owner && me->HasQuestObjectScope() && me->CanTargetQuestObject(owner) && HasEye(*owner))
                    owner->AddQuestDelayedEvent(QuestId, 100, [owner]()
                    {
                        if (HasEye(*owner) && owner->GetQuestObjectiveData(QuestId, Eye))
                            owner->CastSpell(owner, CallAriok, true);
                    });
                break;
            }

            if (me && me->GetMapId() == RavenskarArrival::MapId && me->GetEntry() == RavenskarArrival::Sekara &&
                me->GetDBTableGUIDLow() == RavenskarArrival::SekaraSpawn && e.GetEventType() == SMART_EVENT_OOC_LOS &&
                e.event_id == 0 && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER && e.action.cast.spell == RavenskarArrival::ArrivalSpell)
            {
                Player* player = unit ? unit->ToPlayer() : nullptr;
                if (player && RavenskarArrival::CanStart(*player) &&
                    !RavenskarArrival::FindActor(*player, RavenskarArrival::Vakora, RavenskarArrival::ArrivalSpell) &&
                    !RavenskarArrival::FindActor(*player, RavenskarArrival::Krikka, RavenskarArrival::KrikkaSpell))
                    player->CastSpell(player, RavenskarArrival::ArrivalSpell, true);
                break;
            }

            if (me && me->GetEntry() == 34503 && spell && spell->Id == 65580 &&
                e.GetEventType() == SMART_EVENT_SPELLHIT && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER &&
                e.action.cast.spell == 65595)
            {
                // The authored link removes the shared target immediately.
                // Wait for the real owner-bound summon before removing it.
                CaptureRazormane(unit ? unit->ToPlayer() : nullptr, me);
                return;
            }

            if (event && event->GetMapId() == 1220 && event->GetEntry() == 533 &&
                e.event_id == 1 && e.action.cast.spell == 206158 && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER)
            {
                ScheduleStoneDeliveryButton(unit ? unit->ToPlayer() : nullptr, event,
                    (e.action.cast.flags & SMARTCAST_TRIGGERED) != 0);
                break;
            }

            Unit* tempLastInvoker = GetLastInvoker();
            if (!tempLastInvoker)
                break;

            Unit* originalInvoker = tempLastInvoker;
            ObjectGuid castSource{};
            uint32 playerCastDistance = 0;
            if (e.action.cast.flags & SMARTCAST_INVOKER_PLAYER)
            {
                if (e.GetTargetType() != SMART_TARGET_ACTION_INVOKER_PLAYER || !e.target.playerDistance.dist || !GetBaseObject())
                    break;
                tempLastInvoker = GetScriptCreditPlayer(tempLastInvoker);
                if (!tempLastInvoker)
                    break;
                castSource = GetBaseObject()->GetGUID();
                playerCastDistance = e.target.playerDistance.dist;
            }
            else
                tempLastInvoker = GetScriptCreditCaster(tempLastInvoker, sSpellMgr->GetSpellInfo(e.action.cast.spell));
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            std::set<Unit*> castTargets;
            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    Unit* castTarget = (*itr)->ToUnit();
                    if (tempLastInvoker != originalInvoker && castTarget == originalInvoker)
                        castTarget = tempLastInvoker;
                    if (tempLastInvoker != originalInvoker && !castTargets.insert(castTarget).second)
                        continue;

                    if (e.action.cast.flags & SMARTCAST_INTERRUPT_PREVIOUS)
                        tempLastInvoker->InterruptNonMeleeSpells(false);

                    ObjectGuid targetGUID = castTarget->GetGUID();
                    uint32 spellID = e.action.cast.spell;
                    bool isTrigger = (e.action.cast.flags & SMARTCAST_TRIGGERED) != 0;
                    Player* ambushPlayer = event && event->GetMapId() == 1511 && event->GetEntry() == 108 &&
                        ((e.event_id == 0 && spellID == 198883) || (e.event_id == 2 && spellID == 197615)) ?
                        tempLastInvoker->ToPlayer() : nullptr;
                    ObjectGuid ambushEvent = ambushPlayer ? event->GetGUID() : ObjectGuid::Empty;
                    auto ambushAttempt = ambushPlayer ? ambushPlayer->GetQuestCancellationReceipt(40385) : nullptr;
                    uint32 eventId = e.event_id;
                    if (!(e.action.cast.flags & SMARTCAST_AURA_NOT_PRESENT) || !castTarget->HasAura(e.action.cast.spell))
                    {
                        tempLastInvoker->AddDelayedEvent(200, [tempLastInvoker, targetGUID, spellID, isTrigger, castSource, playerCastDistance,
                            ambushPlayer, ambushEvent, ambushAttempt, eventId]()
                        {
                            if (!tempLastInvoker)
                                return;

                            Unit* target = ObjectAccessor::GetUnit(*tempLastInvoker, targetGUID);
                            if (!target)
                                return;

                            // The hunter can change stage or leave the event object in the 200 ms queue.
                            if (ambushPlayer)
                            {
                                EventObject* source = ObjectAccessor::GetEventObject(*ambushPlayer, ambushEvent);
                                if (target != ambushPlayer || !ambushAttempt || !ambushPlayer->CanContact() ||
                                    !ambushPlayer->IsAlive() || ambushPlayer->IsBeingTeleported() ||
                                    ambushPlayer->GetQuestCancellationReceipt(40385) != ambushAttempt ||
                                    !source || !source->IsInWorld() || source->GetMap() != ambushPlayer->GetMap() ||
                                    !source->eventTemplate || !ambushPlayer->InSamePhase(source) ||
                                    !ambushPlayer->IsWithinDistInMap(source, source->eventTemplate->radius) ||
                                    !sConditionMgr->IsObjectMeetingSmartEventConditions(108, eventId, SMART_SCRIPT_TYPE_EVENTOBJECT, ambushPlayer, source) ||
                                    ambushPlayer->HasAura(spellID))
                                    return;
                            }

                            if (playerCastDistance)
                            {
                                WorldObject* source = ObjectAccessor::GetWorldObject(*tempLastInvoker, castSource);
                                if (target != tempLastInvoker || !source || !tempLastInvoker->IsInWorld() || !source->IsInWorld() ||
                                    tempLastInvoker->GetMap() != source->GetMap() || !tempLastInvoker->InSamePhase(source) ||
                                    !tempLastInvoker->IsWithinDistInMap(source, float(playerCastDistance)) ||
                                    (source->HasQuestObjectScope() && !source->CanTargetQuestObject(tempLastInvoker)))
                                    return;
                            }

                            tempLastInvoker->CastSpell(target, spellID, isTrigger);
                        });
                    }
                    else
                        TC_LOG_DEBUG("scripts.ai", "Spell %u not casted because it has flag SMARTCAST_AURA_NOT_PRESENT and the target (Guid: %s Entry: %u Type: %u) already has the aura", e.action.cast.spell, (*itr)->GetGUID().ToString().c_str(), (*itr)->GetEntry(), uint32((*itr)->GetTypeId()));

                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_INVOKER_CAST: Invoker %u casts spell %u on target %u with castflags %u",
                        tempLastInvoker->GetGUIDLow(), e.action.cast.spell, (*itr)->GetGUIDLow(), e.action.cast.flags);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_ADD_AURA:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    (*itr)->ToUnit()->SetAuraStack(e.action.addAura.spell, (*itr)->ToUnit(), e.action.addAura.stack);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_ADD_AURA: Adding aura %u to unit %u",
                        e.action.addAura.spell, (*itr)->GetGUIDLow());
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_ACTIVATE_GOBJECT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsGameObject(*itr))
                {
                    // Activate
                    (*itr)->ToGameObject()->SetLootState(GO_READY);
                    (*itr)->ToGameObject()->UseDoorOrButton(0, false, unit);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_ACTIVATE_GOBJECT. Gameobject %u (entry: %u) activated",
                        (*itr)->GetGUIDLow(), (*itr)->GetEntry());
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_RESET_GOBJECT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsGameObject(*itr))
                {
                    (*itr)->ToGameObject()->ResetDoorOrButton();
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_RESET_GOBJECT. Gameobject %u (entry: %u) reset",
                        (*itr)->GetGUIDLow(), (*itr)->GetEntry());
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_EMOTE_STATE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    (*itr)->ToUnit()->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, e.action.emote.emote);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_EMOTE_STATE. Unit %u set emotestate to %u",
                        (*itr)->GetGUIDLow(), e.action.emote.emote);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_GO_FLAG:
        case SMART_ACTION_ADD_GO_FLAG:
        case SMART_ACTION_REMOVE_GO_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (WorldObject* target : *targets)
            {
                if (GameObject* object = target->ToGameObject())
                {
                    if (e.GetActionType() == SMART_ACTION_SET_GO_FLAG)
                        object->SetUInt32Value(GAMEOBJECT_FIELD_FLAGS, e.action.goFlag.flag);
                    else if (e.GetActionType() == SMART_ACTION_ADD_GO_FLAG)
                        object->SetFlag(GAMEOBJECT_FIELD_FLAGS, e.action.goFlag.flag);
                    else
                        object->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, e.action.goFlag.flag);

                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: gameobject flags action %u, entry %u, mask %u",
                        e.GetActionType(), object->GetEntry(), e.action.goFlag.flag);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_UNIT_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    (*itr)->ToUnit()->SetFlag(UNIT_FIELD_FLAGS, e.action.unitFlag.flag);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_UNIT_FLAG. Unit %u added flag %u to UNIT_FIELD_FLAGS",
                        (*itr)->GetGUIDLow(), e.action.unitFlag.flag);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_UNIT_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    (*itr)->ToUnit()->RemoveFlag(UNIT_FIELD_FLAGS, e.action.unitFlag.flag);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_REMOVE_UNIT_FLAG. Unit %u removed flag %u to UNIT_FIELD_FLAGS",
                        (*itr)->GetGUIDLow(), e.action.unitFlag.flag);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_AUTO_ATTACK:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetAutoAttack(e.action.autoAttack.attack != 0);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_AUTO_ATTACK: Creature: %u bool on = %u",
                me->GetGUIDLow(), e.action.autoAttack.attack);
            break;
        }
        case SMART_ACTION_ALLOW_COMBAT_MOVEMENT:
        {
            if (!IsSmart())
                break;

            bool move = e.action.combatMove.move != 0;
            CAST_AI(SmartAI, me->AI())->SetCombatMove(move);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_ALLOW_COMBAT_MOVEMENT: Creature %u bool on = %u",
                me->GetGUIDLow(), e.action.combatMove.move);
            break;
        }
        case SMART_ACTION_SET_EVENT_PHASE:
        {
            if (!GetBaseObject())
                break;

            SetPhase(e.action.setEventPhase.phase);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_EVENT_PHASE: Creature %u set event phase %u",
                GetBaseObject()->GetGUIDLow(), e.action.setEventPhase.phase);
            break;
        }
        case SMART_ACTION_INC_EVENT_PHASE:
        {
            if (!GetBaseObject())
                break;

            IncPhase(e.action.incEventPhase.inc);
            DecPhase(e.action.incEventPhase.dec);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_INC_EVENT_PHASE: Creature %u inc event phase by %u, "
                "decrease by %u", GetBaseObject()->GetGUIDLow(), e.action.incEventPhase.inc, e.action.incEventPhase.dec);
            break;
        }
        case SMART_ACTION_EVADE:
        {
            if (!me)
                break;

            me->AI()->EnterEvadeMode();
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_EVADE: Creature %u EnterEvadeMode", me->GetGUIDLow());
            return;
        }
        case SMART_ACTION_BOSS_ANOUNCE:
        {
            if (!me)
                break;

            if(e.action.announce.area && e.action.announce.area != me->GetAreaId())
                break;

            LocaleConstant locale;

            if(e.action.announce.local)
                locale = static_cast<LocaleConstant>(e.action.announce.local);
            else
                locale = sWorld->GetDefaultDbcLocale();

            std::string text = sObjectMgr->GetTrinityString(e.action.announce.tesxid, locale);

            sWorld->SendWorldText(e.action.announce.idsample, text.c_str());

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_BOSS_ANOUNCE: Creature %u Announce", me->GetGUIDLow());
            return;
        }
        case SMART_ACTION_BOSS_EVADE:
        {
            if (!me)
                break;

            ProcessEventsFor(SMART_EVENT_EVADE);

            me->DeleteThreatList();
            me->ClearSaveThreatTarget();
            me->CombatStop(true);
            me->LoadCreaturesAddon();
            me->SetLootRecipient(nullptr);
            me->ResetPlayerDamageReq();
            me->GetMotionMaster()->MoveTargetedHome();

            if (InstanceScript* instance = me->GetInstanceScript())
                if(uint32 _bossId = me->GetBossId())
                    instance->SetBossState(_bossId, NOT_STARTED);

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_BOSS_EVADE: Creature %u EnterEvadeMode", me->GetGUIDLow());
            return;
        }
        case SMART_ACTION_FLEE_FOR_ASSIST:
        {
            if (!me)
                break;

            me->DoFleeToGetAssistance();
            if (e.action.flee.withEmote)
            {
                Trinity::BroadcastTextBuilder builder(me, CHAT_MSG_MONSTER_EMOTE, BROADCAST_TEXT_FLEE_FOR_ASSIST);
                CreatureTextMgr::SendChatPacket(me, builder, CHAT_MSG_MONSTER_EMOTE);
            }

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_FLEE_FOR_ASSIST: Creature %u DoFleeToGetAssistance", me->GetGUIDLow());
            break;
        }
        case SMART_ACTION_CALL_GROUPEVENTHAPPENS:
        {
            if (!unit)
                break;
            if (IsPlayer(unit) && GetBaseObject())
            {
                unit->ToPlayer()->GroupEventHappens(e.action.quest.quest, GetBaseObject());
                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_CALL_GROUPEVENTHAPPENS: Player %u, group credit for quest %u",
                    unit->GetGUIDLow(), e.action.quest.quest);
            }
            // Special handling for vehicles
            if (Vehicle* vehicle = unit->GetVehicleKit())
                for (auto& Seat : vehicle->Seats)
                    if (Player* player = ObjectAccessor::FindPlayer(Seat.second.Passenger.Guid))
                        player->GroupEventHappens(e.action.quest.quest, GetBaseObject());
            break;
        }
        case SMART_ACTION_REMOVEAURASFROMSPELL:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsUnit((*itr)))
                    continue;

                if (e.action.removeAura.spell == 0)
                    (*itr)->ToUnit()->RemoveAllAuras();
                else if(e.action.removeAura.stack > 0 || e.action.removeAura.stack < 0)
                {
                    if(Aura* aura = (*itr)->ToUnit()->GetAura(e.action.removeAura.spell))
                        aura->ModStackAmount(e.action.removeAura.stack);
                }
                else
                    (*itr)->ToUnit()->RemoveAurasDueToSpell(e.action.removeAura.spell);

                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_REMOVEAURASFROMSPELL: Unit %u, spell %u",
                    (*itr)->GetGUIDLow(), e.action.removeAura.spell);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_FOLLOW:
        {
            if (!IsSmart())
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit((*itr)))
                {
                    CAST_AI(SmartAI, me->AI())->SetFollow((*itr)->ToUnit(), static_cast<float>(e.action.follow.dist), static_cast<float>(e.action.follow.angle), e.action.follow.credit, e.action.follow.entry, e.action.follow.creditType);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_FOLLOW: Creature %u following target %u",
                        me->GetGUIDLow(), (*itr)->GetGUIDLow());
                    break;
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_RANDOM_PHASE:
        {
            if (!GetBaseObject())
                break;

            uint32 phases[SMART_ACTION_PARAM_COUNT];
            phases[0] = e.action.randomPhase.phase1;
            phases[1] = e.action.randomPhase.phase2;
            phases[2] = e.action.randomPhase.phase3;
            phases[3] = e.action.randomPhase.phase4;
            phases[4] = e.action.randomPhase.phase5;
            phases[5] = e.action.randomPhase.phase6;
            uint32 temp[SMART_ACTION_PARAM_COUNT];
            uint32 count = 0;
            for (auto phase : phases)
            {
                if (phase > 0)
                {
                    temp[count] = phase;
                    ++count;
                }
            }

            if (!count)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u has no nonzero event phase entries. Please correct action parameters in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                break;
            }

            uint32 phase = temp[urand(0, count - 1)];
            SetPhase(phase);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_RANDOM_PHASE: Creature %u sets event phase to %u",
                GetBaseObject()->GetGUIDLow(), phase);
            break;
        }
        case SMART_ACTION_RANDOM_PHASE_RANGE:
        {
            if (!GetBaseObject())
                break;

            uint32 phase = urand(e.action.randomPhaseRange.phaseMin, e.action.randomPhaseRange.phaseMax);
            SetPhase(phase);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_RANDOM_PHASE_RANGE: Creature %u sets event phase to %u",
                GetBaseObject()->GetGUIDLow(), phase);
            break;
        }
        case SMART_ACTION_CALL_KILLEDMONSTER:
        {
            if (me && (me->GetEntry() == 38923 || me->GetEntry() == 39078) &&
                e.GetEventType() == SMART_EVENT_DATA_SET && e.action.killedMonster.creature == 38887)
            {
                if (!ReturnVileFin(me))
                    return;
                break;
            }

            if (go && go->GetEntry() == 195146 && e.event_id == 0 && e.action.killedMonster.creature == 34631)
            {
                CreditTongaSummit(go);
                break;
            }

            // These quest interactions belong to the actual item user.
            if (me && spell && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER &&
                ((spell->Id == 65188 && e.action.killedMonster.creature == 34373) ||
                 (spell->Id == 67917 && me->GetEntry() == 34699 && e.action.killedMonster.creature == 35760) ||
                 (spell->Id == 77526 && e.GetEventType() == SMART_EVENT_LINK && e.action.killedMonster.creature == 41351 &&
                  (me->GetEntry() == 11910 || me->GetEntry() == 11911 || me->GetEntry() == 11913)) ||
                 (spell->Id == PaintItBlack::BlindSentry && me->GetEntry() == PaintItBlack::Sentry &&
                  e.action.killedMonster.creature == PaintItBlack::BlindedCredit)))
            {
                if (Player* user = unit ? unit->ToPlayer() : nullptr)
                    user->RewardPlayerAndGroupAtEvent(e.action.killedMonster.creature, user);
                break;
            }

            if (event && event->GetMapId() == 1220 && e.event_id == 0 &&
                e.GetTargetType() == SMART_TARGET_ACTION_INVOKER &&
                ((event->GetEntry() == 197 && e.action.killedMonster.creature == 112623) ||
                 (event->GetEntry() == 501 && e.action.killedMonster.creature == 112488)))
            {
                if (Player* player = unit ? unit->ToPlayer() : nullptr)
                    RewardStagedAreaCredit(player, event, e.action.killedMonster.creature);
                break;
            }

            Player* player = nullptr;
            if (me)
                player = me->GetLootRecipient();

            if (me && player)
                player->RewardPlayerAndGroupAtEvent(e.action.killedMonster.creature, player);
            else if (GetBaseObject())
            {
                ObjectList* targets = GetTargets(e, unit);
                if (!targets)
                    break;

                std::set<Player*> creditedPlayers;
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    // Special handling for vehicles
                    if (IsUnit(*itr))
                        if (Vehicle* vehicle = (*itr)->ToUnit()->GetVehicleKit())
                            for (auto& Seat : vehicle->Seats)
                                if (Player* player2 = ObjectAccessor::FindPlayer(Seat.second.Passenger.Guid))
                                    if (creditedPlayers.insert(player2).second)
                                        player2->RewardPlayerAndGroupAtEvent(e.action.killedMonster.creature, player2);

                    Player* targetPlayer = GetScriptCreditPlayer(*itr);
                    if (!targetPlayer || !creditedPlayers.insert(targetPlayer).second)
                        continue;

                    targetPlayer->RewardPlayerAndGroupAtEvent(e.action.killedMonster.creature, targetPlayer);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_CALL_KILLEDMONSTER: Player %u, Killcredit: %u",
                        targetPlayer->GetGUIDLow(), e.action.killedMonster.creature);
                }

                delete targets;
            }
            else if (trigger)
            {
                if (Player* targetPlayer = GetScriptCreditPlayer(unit))
                {
                    targetPlayer->RewardPlayerAndGroupAtEvent(e.action.killedMonster.creature, unit);
                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_CALL_KILLEDMONSTER: (trigger == true) Player %u, Killcredit: %u",
                        targetPlayer->GetGUIDLow(), e.action.killedMonster.creature);
                }
            }
            break;
        }
        case SMART_ACTION_SET_INST_DATA:
        {
            WorldObject* obj = GetBaseObject();
            if (!obj)
                obj = unit;

            if (!obj)
                break;

            InstanceScript* instance = obj->GetInstanceScript();
            if (!instance)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Event %u attempt to set instance data without instance script. EntryOrGuid %ld", e.GetEventType(), e.entryOrGuid);
                break;
            }

            instance->SetData(e.action.setInstanceData.field, e.action.setInstanceData.data);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_SET_INST_DATA: Field: %u, data: %u",
                e.action.setInstanceData.field, e.action.setInstanceData.data);
            break;
        }
        case SMART_ACTION_SET_INST_DATA64:
        {
            WorldObject* obj = GetBaseObject();
            if (!obj)
                obj = unit;

            if (!obj)
                break;

            InstanceScript* instance = obj->GetInstanceScript();
            if (!instance)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Event %u attempt to set instance data without instance script. EntryOrGuid %ld", e.GetEventType(), e.entryOrGuid);
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            instance->SetGuidData(e.action.setInstanceData64.field, targets->front()->GetGUID());
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_SET_INST_DATA64: Field: %u, data: " UI64FMTD,
                e.action.setInstanceData64.field, targets->front()->GetGUID().GetCounter());

            delete targets;
            break;
        }
        case SMART_ACTION_UPDATE_TEMPLATE:
        {
            if (!me || me->GetEntry() == e.action.updateTemplate.creature)
                break;

            // A combat transformation can retain its existing fight while changing templates.
            bool const preserveCombat = e.action.updateTemplate.preserveCombat == 1 && me->isInCombat();
            if (me->UpdateEntry(e.action.updateTemplate.creature, e.action.updateTemplate.team ? HORDE : ALLIANCE) && preserveCombat)
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_UPDATE_TEMPLATE: Creature %u, Template: %u, Team: %u",
                me->GetGUIDLow(), me->GetEntry(), e.action.updateTemplate.team ? HORDE : ALLIANCE);
            break;
        }
        case SMART_ACTION_DIE:
        {
            if (me && !me->isDead())
            {
                me->Kill(me);
                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_DIE: Creature %u", me->GetGUIDLow());
            }
            break;
        }
        case SMART_ACTION_SET_IN_COMBAT_WITH_ZONE:
        {
            if (me)
            {
                me->SetInCombatWithZone();
                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_SET_IN_COMBAT_WITH_ZONE: Creature %u", me->GetGUIDLow());
            }
            break;
        }
        case SMART_ACTION_CALL_FOR_HELP:
        {
            if (me)
            {
                me->CallForHelp(static_cast<float>(e.action.callHelp.range));
                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_CALL_FOR_HELP: Creature %u", me->GetGUIDLow());
            }
            break;
        }
        case SMART_ACTION_SET_SHEATH:
        {
            if (me)
            {
                me->SetSheath(SheathState(e.action.setSheath.sheath));
                TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction: SMART_ACTION_SET_SHEATH: Creature %u, State: %u",
                    me->GetGUIDLow(), e.action.setSheath.sheath);
            }
            break;
        }
        case SMART_ACTION_FORCE_DESPAWN:
        {
            if (mScriptType == SMART_SCRIPT_TYPE_EVENTOBJECT)
                event->Remove();

            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetDespawnTime(e.action.forceDespawn.delay + 1);//next tick
            CAST_AI(SmartAI, me->AI())->StartDespawn();
            break;
        }
        case SMART_ACTION_SET_INGAME_PHASE_MASK:
        {
            if (GetBaseObject())
                GetBaseObject()->SetPhaseMask(e.action.ingamePhaseMask.mask, true);
            break;
        }
        case SMART_ACTION_MOUNT_TO_ENTRY_OR_MODEL:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsUnit(*itr))
                    continue;

                if (e.action.morphOrMount.creature || e.action.morphOrMount.model)
                {
                    if (e.action.morphOrMount.creature > 0)
                    {
                        if (CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(e.action.morphOrMount.creature))
                        {
                            uint32 display_id = sObjectMgr->GetCreatureDisplay(sObjectMgr->ChooseDisplayId(0, cInfo));
                            (*itr)->ToUnit()->Mount(display_id);
                        }
                    }
                    else
                        (*itr)->ToUnit()->Mount(e.action.morphOrMount.model);
                }
                else
                    (*itr)->ToUnit()->Dismount();
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_INVINCIBILITY_HP_LEVEL:
        {
            if (!me)
                break;

            SmartAI* ai = CAST_AI(SmartAI, me->AI());

            if (!ai)
                break;

            if (e.action.invincHP.percent)
                ai->SetInvincibilityHpLevel(me->CountPctFromMaxHealth(e.action.invincHP.percent));
            else
                ai->SetInvincibilityHpLevel(e.action.invincHP.minHP);
            break;
        }
        case SMART_ACTION_SET_DATA:
        {
            if (me && e.entryOrGuid == Dozercism::Priest && e.event_id == 6 &&
                e.action.setData.field == 1 && e.action.setData.data == 1)
            {
                if (!Dozercism::IsEncounterActor(me) || !Dozercism::CanContinue(*me))
                    break;
                Player* owner = Dozercism::GetOwner(*me);
                Creature* anchor = Dozercism::FindAnchor(*me, 50.0f);
                auto properties = sSummonPropertiesStore.LookupEntry(Dozercism::SummonProperties);
                if (owner && anchor && properties)
                {
                    if (auto dozer = me->GetMap()->SummonCreature(Dozercism::Dozer, anchor->GetHomePosition(), properties,
                        120000, owner, me->GetGUID(), Dozercism::Flare))
                    {
                        if (SmartAI* ai = dynamic_cast<SmartAI*>(dozer->AI()))
                        {
                            anchor->UpdateObjectVisibility();
                            ai->GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, owner, 1, 1);
                            break;
                        }
                        dozer->DespawnOrUnsummon();
                        TC_LOG_ERROR("scripts.ai", "Dozercism: a scoped dozer was published without its native SmartAI.");
                    }
                }
                me->DespawnOrUnsummon(); // allow another flare if the real anchor or publish failed
                break;
            }
            if (me && e.entryOrGuid == Dozercism::Dozer && e.event_id == 2 &&
                e.action.setData.field == 2 && e.action.setData.data == 2)
            {
                if (Dozercism::IsEncounterActor(me))
                    if (Player* owner = Dozercism::GetOwner(*me))
                        if (Creature* priest = Dozercism::FindActor(*owner, Dozercism::Priest); priest && priest->IsAlive() && priest->AI())
                            priest->AI()->SetData(2, 2);
                break;
            }

            if (me && me->GetEntry() == 42023 && e.entryOrGuid == 42023 &&
                e.GetEventType() == SMART_EVENT_REWARD_QUEST && e.event_id == 0 && e.event.quest.quest == 26066 &&
                e.GetTargetType() == SMART_TARGET_CREATURE_DISTANCE && e.target.unitDistance.creature == 42024 &&
                e.action.setData.field == 0 && e.action.setData.data == 1)
            {
                Player* player = unit ? unit->ToPlayer() : nullptr;
                if (!player)
                    break;

                for (ObjectGuid const& guid : *player->GetSummonList(42024))
                {
                    Creature* companion = ObjectAccessor::GetCreature(*player, guid);
                    TempSummon* summon = companion ? companion->ToTempSummon() : nullptr;
                    if (summon && summon->GetSummonerGUID() == player->GetGUID() && summon->AI() &&
                        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 78327 && me->InSamePhase(summon) &&
                        me->IsWithinDistInMap(summon, float(e.target.unitDistance.dist)))
                        summon->AI()->SetData(e.action.setData.field, e.action.setData.data);
                }
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsCreature(*itr))
                {
                    if (CreatureAI* ai = (*itr)->ToCreature()->AI())
                    {
                        ai->SetData(e.action.setData.field, e.action.setData.data);
                        continue;
                    }
                }
                else if (IsGameObject(*itr))
                {
                    if (GameObjectAI* ai = (*itr)->ToGameObject()->AI())
                    {
                        ai->SetData(e.action.setData.field, e.action.setData.data);
                        continue;
                    }
                }
                else
                    continue;

                // AI replacement can leave a live receiver without a current AI.
                // Do not dispatch to a suspended AI or replay data into a different one.
                TC_LOG_WARN("scripts.ai", "SmartScript::ProcessAction: Entry " SI64FMTD " SourceType %u Event %u SET_DATA %u/%u not delivered to receiver %u (%s): no current AI.",
                    e.entryOrGuid, e.GetScriptType(), e.event_id, e.action.setData.field, e.action.setData.data, (*itr)->GetEntry(), (*itr)->GetGUID().ToString().c_str());
            }

            delete targets;
            break;
        }
        case SMART_ACTION_MOVE_FORWARD:
        {
            if (!me)
                break;

            float x, y, z;
            me->GetClosePoint(x, y, z, me->GetObjectSize() / 3, static_cast<float>(e.action.moveRandom.distance));
            me->GetMotionMaster()->MovePoint(SMART_RANDOM_POINT, x, y, z);
            break;
        }
        case SMART_ACTION_SET_VISIBILITY:
        {
            if (me)
                me->SetVisible(e.action.visibility.state != 0);
            break;
        }
        case SMART_ACTION_SET_ACTIVE:
        {
            if (GetBaseObject())
                GetBaseObject()->setActive(true);
            break;
        }
        case SMART_ACTION_ATTACK_START:
        {
            if (!me)
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    me->AI()->AttackStart((*itr)->ToUnit());
                    break;
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SUMMON_CREATURE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                float x, y, z, o;
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    (*itr)->GetPosition(x, y, z, o);
                    x += e.target.x;
                    y += e.target.y;
                    z += e.target.z;
                    o += e.target.o;
                    if (Creature* summon = GetBaseObject()->SummonCreature(e.action.summonCreature.creature, x, y, z, o, static_cast<TempSummonType>(e.action.summonCreature.type), e.action.summonCreature.duration))
                    {
                        if (e.action.summonCreature.attackInvoker)
                            summon->AI()->AttackStart((*itr)->ToUnit());
                        if (e.action.summonCreature.phaseByTarget)
                        {
                            summon->SetPhaseMask((*itr)->GetPhaseMask(), true);
                            summon->SetPhaseId((*itr)->GetPhases(), false);
                        }
                    }
                }

                delete targets;
            }

            if (e.GetTargetType() == SMART_TARGET_RANDOM_POSITION)
            {
                float angle = float(rand_norm())*static_cast<float>(2*M_PI);
                float objSize = me->GetObjectSize();
                float dist = objSize + (e.target.randomPos.range - objSize) * static_cast<float>(rand_norm());
                Position pos;
                if (e.target.randomPos.distance)
                {
                    Position center;
                    me->GetNearPoint2D(center, e.target.randomPos.distance, e.target.randomPos.angle * M_PI / 180.0f);
                    center.SimplePosXYRelocationByAngle(pos, dist, angle);
                }
                else
                    pos = me->GetFirstCollisionPosition(dist, angle);
                GetBaseObject()->SummonCreature(e.action.summonCreature.creature, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), angle, static_cast<TempSummonType>(e.action.summonCreature.type), e.action.summonCreature.duration);
            }

            if (e.GetTargetType() == SMART_TARGET_POSITION)
            {
                float x = e.target.x;
                float y = e.target.y;
                float z = e.target.z;

                if (x == 0.0f && y == 0.0f && z != 0.0f)
                {
                    me->GetPosition(x, y);
                    z += me->GetPositionZ();
                }
                if (Creature* summon = GetBaseObject()->SummonCreature(e.action.summonCreature.creature, x, y, z, e.target.o, static_cast<TempSummonType>(e.action.summonCreature.type), e.action.summonCreature.duration))
                    if (unit && e.action.summonCreature.attackInvoker)
                        summon->AI()->AttackStart(unit);
            }
            break;
        }
        case SMART_ACTION_SUMMON_GO:
        {
            // The beach marker identifies the location, but it is the player
            // using the detector who owns this particular set of debris.
            if (me && me->GetEntry() == 34356 && spell && spell->Id == 65300 && e.action.summonGO.entry == 195055)
            {
                Player* digger = unit ? unit->ToPlayer() : nullptr;
                if (!digger || digger->GetQuestStatus(13918) != QUEST_STATUS_INCOMPLETE ||
                    !digger->HasItemCount(46388, 1, false) || digger->HasItemCount(46702, 5, false))
                    break;

                std::list<GameObject*> debris;
                digger->GetGameObjectListWithEntryInGrid(debris, 195055, 30.0f);
                if (std::any_of(debris.begin(), debris.end(), [&](GameObject const* object)
                    { return object->GetSummonerGUID() == digger->GetGUID() && object->isSpawned() &&
                        object->getLootState() != GO_JUST_DEACTIVATED && !object->IsPreDelete() && !object->IsQuestObjectExpired(); }))
                    break;

                auto place = me->GetPosition();
                digger->SummonGameObject(195055, place, place.GetOrientation(), 0, 0, 0, 0, e.action.summonGO.despawnTime,
                    digger->GetGUID(), nullptr, false);
                break;
            }

            if ((e.action.summonGO.flags & SMART_SUMMON_GAMEOBJECT_RETRY_ON_FAILURE) && e.GetTargetType() == SMART_TARGET_POSITION)
            {
                if (!GetBaseObject() || !GetBaseObject()->SummonGameObject(e.action.summonGO.entry, e.target.x, e.target.y, e.target.z, e.target.o, 0, 0, 0, 0, e.action.summonGO.despawnTime,
                    ObjectGuid::Empty, nullptr, !(e.action.summonGO.flags & SMART_SUMMON_GAMEOBJECT_NO_CREATOR)))
                {
                    e.runOnce = false;
                    return;
                }
                break;
            }

            if (!GetBaseObject())
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                float x, y, z, o;
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (!IsUnit(*itr))
                        continue;

                    (*itr)->GetPosition(x, y, z, o);
                    x += e.target.x;
                    y += e.target.y;
                    z += e.target.z;
                    o += e.target.o;
                    GetBaseObject()->SummonGameObject(e.action.summonGO.entry, x, y, z, o, 0, 0, 0, 0, e.action.summonGO.despawnTime,
                        ObjectGuid::Empty, nullptr, !(e.action.summonGO.flags & SMART_SUMMON_GAMEOBJECT_NO_CREATOR));
                }

                delete targets;
            }

            if (e.GetTargetType() == SMART_TARGET_RANDOM_POSITION)
            {
                float angle = float(rand_norm())*static_cast<float>(2*M_PI);
                float objSize = me->GetObjectSize();
                float dist = objSize + (e.target.randomPos.range - objSize) * static_cast<float>(rand_norm());
                Position pos;
                if (e.target.randomPos.distance)
                {
                    Position center;
                    me->GetNearPoint2D(center, e.target.randomPos.distance, e.target.randomPos.angle * M_PI / 180.0f);
                    center.SimplePosXYRelocationByAngle(pos, dist, angle);
                }
                else
                    pos = me->GetFirstCollisionPosition(dist, angle);
                GetBaseObject()->SummonGameObject(e.action.summonGO.entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), angle, 0, 0, 0, 0, e.action.summonGO.despawnTime,
                    ObjectGuid::Empty, nullptr, !(e.action.summonGO.flags & SMART_SUMMON_GAMEOBJECT_NO_CREATOR));
            }

            if (e.GetTargetType() == SMART_TARGET_POSITION)
                GetBaseObject()->SummonGameObject(e.action.summonGO.entry, e.target.x, e.target.y, e.target.z, e.target.o, 0, 0, 0, 0, e.action.summonGO.despawnTime,
                    ObjectGuid::Empty, nullptr, !(e.action.summonGO.flags & SMART_SUMMON_GAMEOBJECT_NO_CREATOR));
            break;
        }
        case SMART_ACTION_KILL_UNIT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsUnit(*itr))
                    continue;

                (*itr)->ToUnit()->Kill((*itr)->ToUnit());

                if (e.action.raw.param1)
                    if (Creature* npc = (*itr)->ToCreature())
                        npc->AddDelayedEvent(e.action.raw.param2 ? e.action.raw.param2 : 1000, [npc]() -> void { if (npc) npc->Respawn(); });

                if (e.action.raw.param3 && unit && !(*itr)->ToUnit()->ShouldHideFor(unit->GetGUID()))
                    if (Player* player = unit->ToPlayer())
                        if (!(*itr)->ToUnit()->ShouldHideFor(player->GetGUID()))
                            {
                                (*itr)->ToUnit()->AddToHideList(player->GetGUID());
                                (*itr)->ToUnit()->DestroyForPlayer(player);
                            }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_INSTALL_AI_TEMPLATE:
        {
            InstallTemplate(e);
            break;
        }
        case SMART_ACTION_ADD_ITEM:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsPlayer(*itr))
                    continue;

                (*itr)->ToPlayer()->AddItem(e.action.item.entry, e.action.item.count);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_ITEM:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsPlayer(*itr))
                    continue;

                (*itr)->ToPlayer()->DestroyItemCount(e.action.item.entry, e.action.item.count, true);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_STORE_VARIABLE_DECIMAL:
        {
            if (mStoredDecimals.find(e.action.storeVar.id) != mStoredDecimals.end())
                mStoredDecimals.erase(e.action.storeVar.id);
            mStoredDecimals[e.action.storeVar.id] = e.action.storeVar.number;
            break;
        }
        case SMART_ACTION_STORE_TARGET_LIST:
        {
            ObjectList* targets = GetTargets(e, unit);
            StoreTargetList(targets, e.action.storeTargets.id);
            break;
        }
        case SMART_ACTION_TELEPORT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsPlayer(*itr))
                    (*itr)->ToPlayer()->TeleportTo(e.action.teleport.mapID, e.target.x, e.target.y, e.target.z, e.target.o);
                else if (IsCreature(*itr))
                    (*itr)->ToCreature()->NearTeleportTo(e.target.x, e.target.y, e.target.z, e.target.o);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_FLY:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetFly(e.action.setFly.fly != 0);
            break;
        }
        case SMART_ACTION_SET_RUN:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetRun(e.action.setRun.run != 0);
            break;
        }
        case SMART_ACTION_SET_SWIM:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetSwim(e.action.setSwim.swim != 0);
            break;
        }
        case SMART_ACTION_WP_START:
        {
            if (!IsSmart())
                break;

            bool run = e.action.wpStart.run != 0;
            uint32 entry = e.action.wpStart.pathID;
            bool repeat = e.action.wpStart.repeat != 0;
            ObjectList* targets = GetTargets(e, unit);
            StoreTargetList(targets, SMART_ESCORT_TARGETS);
            me->SetReactState(static_cast<ReactStates>(e.action.wpStart.reactState));
            if (!CAST_AI(SmartAI, me->AI())->StartPath(run, entry, repeat, unit))
            {
                e.runOnce = false;
                return;
            }

            uint32 quest = e.action.wpStart.quest;
            uint32 DespawnTime = e.action.wpStart.despawnTime;
            CAST_AI(SmartAI, me->AI())->mEscortQuestID = quest;
            CAST_AI(SmartAI, me->AI())->SetDespawnTime(DespawnTime);
            break;
        }
        case SMART_ACTION_WP_PAUSE:
        {
            if (!IsSmart())
                break;

            uint32 delay = e.action.wpPause.delay;
            CAST_AI(SmartAI, me->AI())->PausePath(delay, e.GetEventType() == SMART_EVENT_WAYPOINT_REACHED ? false : true);
            break;
        }
        case SMART_ACTION_WP_STOP:
        {
            if (!IsSmart())
                break;

            uint32 DespawnTime = e.action.wpStop.despawnTime;
            uint32 quest = e.action.wpStop.quest;
            bool fail = e.action.wpStop.fail != 0;
            CAST_AI(SmartAI, me->AI())->StopPath(DespawnTime, quest, fail);
            break;
        }
        case SMART_ACTION_WP_RESUME:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->ResumePath();
            break;
        }
        case SMART_ACTION_SET_ORIENTATION:
        {
            if (!me)
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (e.GetTargetType() == SMART_TARGET_SELF)
                me->SetFacingTo(me->GetHomePosition().GetOrientation());
            else if (e.GetTargetType() == SMART_TARGET_POSITION)
                me->SetFacingTo(e.target.o);
            else if (targets && !targets->empty())
                me->SetFacingToObject(*targets->begin());

            delete targets;
            break;
        }
        case SMART_ACTION_PLAYMOVIE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (!IsPlayer(*itr))
                    continue;

                (*itr)->ToPlayer()->SendMovieStart(e.action.movie.entry);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_MOVE_TO_POS:
        {
            if (!IsSmart())
                break;

            WorldObject* target = nullptr;

            if (e.GetTargetType() == SMART_TARGET_CREATURE_RANGE || e.GetTargetType() == SMART_TARGET_CREATURE_GUID ||
                e.GetTargetType() == SMART_TARGET_CREATURE_DISTANCE || e.GetTargetType() == SMART_TARGET_GAMEOBJECT_RANGE ||
                e.GetTargetType() == SMART_TARGET_GAMEOBJECT_GUID || e.GetTargetType() == SMART_TARGET_GAMEOBJECT_DISTANCE ||
                e.GetTargetType() == SMART_TARGET_CLOSEST_CREATURE || e.GetTargetType() == SMART_TARGET_CLOSEST_GAMEOBJECT ||
                e.GetTargetType() == SMART_TARGET_OWNER_OR_SUMMONER || e.GetTargetType() == SMART_TARGET_ACTION_INVOKER ||
                e.GetTargetType() == SMART_TARGET_CLOSEST_ENEMY || e.GetTargetType() == SMART_TARGET_CLOSEST_FRIENDLY)
            {
                ObjectList* targets = GetTargets(e, unit);
                if (!targets)
                    break;

                target = targets->front();
                delete targets;
            }

            if (!target)
                me->GetMotionMaster()->MovePoint(e.action.MoveToPos.pointId, e.target.x, e.target.y, e.target.z);
            else
                me->GetMotionMaster()->MovePoint(e.action.MoveToPos.pointId, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            break;
        }
        case SMART_ACTION_RESPAWN_TARGET:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsCreature(*itr))
                    (*itr)->ToCreature()->Respawn();
                else if (IsGameObject(*itr))
                    (*itr)->ToGameObject()->SetRespawnTime(e.action.RespawnTarget.goRespawnTime);
            }

            delete targets;
            break;
        }
        case SMART_ACTION_CLOSE_GOSSIP:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsPlayer(*itr))
                    (*itr)->ToPlayer()->PlayerTalkClass->SendCloseGossip();

            delete targets;
            break;
        }
        case SMART_ACTION_EQUIP:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (Creature* npc = (*itr)->ToCreature())
                {
                    uint32 slot[3];
                    auto equipId = static_cast<int8>(e.action.equip.entry);
                    if (e.action.equip.entry)
                    {
                        EquipmentInfo const* einfo = sObjectMgr->GetEquipmentInfo(npc->GetEntry(), equipId);
                        if (!einfo)
                        {
                            TC_LOG_ERROR("sql.sql", "SmartScript: SMART_ACTION_EQUIP uses non-existent equipment info entry %u", e.action.equip.entry);
                            return;
                        }
                        npc->SetCurrentEquipmentId(e.action.equip.entry);
                        slot[0] = einfo->ItemEntry[0];
                        slot[1] = einfo->ItemEntry[1];
                        slot[2] = einfo->ItemEntry[2];
                    }
                    else
                    {
                        slot[0] = e.action.equip.slot1;
                        slot[1] = e.action.equip.slot2;
                        slot[2] = e.action.equip.slot3;
                    }
                    if (!e.action.equip.mask || e.action.equip.mask & 1)
                        npc->SetVirtualItem(0, slot[0]);
                    if (!e.action.equip.mask || e.action.equip.mask & 2)
                        npc->SetVirtualItem(1, slot[1]);
                    if (!e.action.equip.mask || e.action.equip.mask & 4)
                        npc->SetVirtualItem(2, slot[2]);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_CREATE_TIMED_EVENT:
        {
            SmartEvent ne;
            ne.event_phase_mask = 0;
            ne.type = static_cast<SMART_EVENT>(SMART_EVENT_UPDATE);
            ne.event_chance = e.action.timeEvent.chance;
            if (!ne.event_chance) ne.event_chance = 100;

            ne.minMaxRepeat.min = e.action.timeEvent.min;
            ne.minMaxRepeat.max = e.action.timeEvent.max;
            ne.minMaxRepeat.repeatMin = e.action.timeEvent.repeatMin;
            ne.minMaxRepeat.repeatMax = e.action.timeEvent.repeatMax;

            ne.event_flags = 0;
            if (!ne.minMaxRepeat.repeatMin && !ne.minMaxRepeat.repeatMax)
                ne.event_flags |= SMART_EVENT_FLAG_NOT_REPEATABLE;

            SmartAction ac;
            ac.type = static_cast<SMART_ACTION>(SMART_ACTION_TRIGGER_TIMED_EVENT);
            ac.timeEvent.id = e.action.timeEvent.id;

            SmartScriptHolder ev;
            ev.event = ne;
            ev.event_id = e.action.timeEvent.id;
            ev.target = e.target;
            ev.action = ac;
            InitTimer(ev);
            mStoredEvents.push_back(ev);
            break;
        }
        case SMART_ACTION_TRIGGER_TIMED_EVENT:
            ProcessEventsFor(static_cast<SMART_EVENT>(SMART_EVENT_TIMED_EVENT_TRIGGERED), nullptr, e.action.timeEvent.id);
            break;
        case SMART_ACTION_REMOVE_TIMED_EVENT:
            mRemIDs.push_back(e.action.timeEvent.id);
            break;
        case SMART_ACTION_OVERRIDE_SCRIPT_BASE_OBJECT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (auto& target : *targets)
            {
                if (IsCreature(target))
                {
                    if (meOrigGUID.IsEmpty())
                        meOrigGUID = me ? me->GetGUID() : ObjectGuid::Empty;
                    if (goOrigGUID.IsEmpty())
                        goOrigGUID = go ? go->GetGUID() : ObjectGuid::Empty;
                    go = nullptr;
                    me = target->ToCreature();
                    break;
                }
                if (IsGameObject(target))
                {
                    if (meOrigGUID.IsEmpty())
                        meOrigGUID = me ? me->GetGUID() : ObjectGuid::Empty;
                    if (goOrigGUID.IsEmpty())
                        goOrigGUID = go ? go->GetGUID() : ObjectGuid::Empty;
                    go = target->ToGameObject();
                    me = nullptr;
                    break;
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_RESET_SCRIPT_BASE_OBJECT:
            ResetBaseObject();
            break;
        case SMART_ACTION_CALL_SCRIPT_RESET:
            OnReset();
            break;
        case SMART_ACTION_SET_RANGED_MOVEMENT:
        {
            if (!IsSmart())
                break;

            auto attackDistance = float(e.action.setRangedMovement.distance);
            auto attackAngle = float(e.action.setRangedMovement.angle) / 180.0f * M_PI;

            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (auto& itr : *targets)
                    if (Creature* target = itr->ToCreature())
                        if (IsSmart(target) && target->getVictim())
                            if (CAST_AI(SmartAI, target->AI())->CanCombatMove())
                                target->GetMotionMaster()->MoveChase(target->getVictim(), attackDistance, attackAngle);

                delete targets;
            }
            break;
        }
        case SMART_ACTION_CALL_TIMED_ACTIONLIST:
        {
            if (e.GetTargetType() == SMART_TARGET_NONE)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u is using TARGET_NONE(0) for Script9 target. Please correct target_type in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                break;
            }

            if (ObjectList* targets = GetTargets(e, unit))
            {
                for (auto& itr : *targets)
                {
                    if (Creature* target = itr->ToCreature())
                    {
                        // A scripted SmartAI subclass can own this list even when its template has no AIName.
                        if (e.GetTargetType() == SMART_TARGET_SELF && target == me && target->IsAIEnabled)
                        {
                            if (auto* ai = dynamic_cast<SmartAI*>(target->AI()); ai && ai->GetScript() == this)
                            {
                                ai->SetScript9(e, e.action.timedActionList.id, GetLastInvoker());
                                continue;
                            }
                        }
                        if (IsSmart(target))
                            ENSURE_AI(SmartAI, target->AI())->SetScript9(e, e.action.timedActionList.id, GetLastInvoker());
                    }
                    else if (GameObject* goTarget = itr->ToGameObject())
                    {
                        if (IsSmartGO(goTarget))
                            ENSURE_AI(SmartGameObjectAI, goTarget->AI())->SetScript9(e, e.action.timedActionList.id, GetLastInvoker());
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_SET_NPC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_ADD_NPC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->SetFlag(UNIT_FIELD_NPC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_NPC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->RemoveFlag(UNIT_FIELD_NPC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_CROSS_CAST:
        {
            if (e.action.cast.spell == MoshOggBounty::OpenBounty && MoshOggBounty::IsMillActor(me, MoshOggBounty::Shredder) &&
                (e.GetEventType() == SMART_EVENT_UPDATE_IC || e.GetEventType() == SMART_EVENT_DEATH))
            {
                bool const defeated = e.GetEventType() == SMART_EVENT_DEATH;
                Player* player = GetScriptCreditPlayer(defeated ? unit : me->getVictim());
                if (player && (!defeated || me->isTappedBy(player)))
                    player->CastSpell(me, MoshOggBounty::OpenBounty,
                        TriggerCastFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS));
                break;
            }

            ObjectList* casters = GetTargets(CreateEvent(SMART_EVENT_UPDATE_IC, 0, 0, 0, 0, 0, 0, SMART_ACTION_NONE, 0, 0, 0, 0, 0, 0, static_cast<SMARTAI_TARGETS>(e.action.cast.targetType), e.action.cast.targetParam1, e.action.cast.targetParam2, e.action.cast.targetParam3, 0, 0), unit);
            if (!casters)
                break;

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
            {
                delete casters; // casters already validated, delete now
                break;
            }

            for (ObjectList::const_iterator itr = casters->begin(); itr != casters->end(); ++itr)
            {
                if (IsUnit(*itr))
                {
                    if (e.action.cast.flags & SMARTCAST_INTERRUPT_PREVIOUS)
                        (*itr)->ToUnit()->InterruptNonMeleeSpells(false);

                    for (ObjectList::const_iterator it = targets->begin(); it != targets->end(); ++it)
                    {
                        if (IsUnit(*it))
                        {
                            if (!(e.action.cast.flags & SMARTCAST_AURA_NOT_PRESENT) || !(*it)->ToUnit()->HasAura(e.action.cast.spell))
                                (*itr)->ToUnit()->CastSpell((*it)->ToUnit(), e.action.cast.spell, e.action.cast.flags & SMARTCAST_TRIGGERED ? true : false);
                            else
                                TC_LOG_DEBUG("scripts.ai", "Spell %u not casted because it has flag SMARTCAST_AURA_NOT_PRESENT and the target (Guid: %s Entry: %u Type: %u) already has the aura", e.action.cast.spell, (*it)->GetGUID().ToString().c_str(), (*it)->GetEntry(), uint32((*it)->GetTypeId()));
                        }
                    }
                }
            }

            delete targets;
            delete casters;
            break;
        }
        case SMART_ACTION_CALL_RANDOM_TIMED_ACTIONLIST:
        {
            uint32 actions[SMART_ACTION_PARAM_COUNT];
            actions[0] = e.action.randTimedActionList.entry1;
            actions[1] = e.action.randTimedActionList.entry2;
            actions[2] = e.action.randTimedActionList.entry3;
            actions[3] = e.action.randTimedActionList.entry4;
            actions[4] = e.action.randTimedActionList.entry5;
            actions[5] = e.action.randTimedActionList.entry6;
            uint32 temp[SMART_ACTION_PARAM_COUNT];
            uint32 count = 0;
            for (auto action : actions)
            {
                if (action > 0)
                {
                    temp[count] = action;
                    ++count;
                }
            }

            if (!count)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u has no nonzero timed action list entries. Please correct action parameters in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                break;
            }

            uint32 id = temp[urand(0, count - 1)];
            if (e.GetTargetType() == SMART_TARGET_NONE)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u is using TARGET_NONE(0) for Script9 target. Please correct target_type in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (auto& itr : *targets)
                {
                    if (Creature* target = itr->ToCreature())
                    {
                        if (IsSmart(target))
                            CAST_AI(SmartAI, target->AI())->SetScript9(e, id, GetLastInvoker());
                    }
                    else if (GameObject* goTarget = itr->ToGameObject())
                    {
                        if (IsSmartGO(goTarget))
                            CAST_AI(SmartGameObjectAI, goTarget->AI())->SetScript9(e, id, GetLastInvoker());
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_CALL_RANDOM_RANGE_TIMED_ACTIONLIST:
        {
            uint32 id = urand(e.action.randTimedActionList.entry1, e.action.randTimedActionList.entry2);
            if (spell && spell->Id == 78315 && e.GetEventType() == SMART_EVENT_SPELLHIT &&
                e.GetTargetType() == SMART_TARGET_SELF && IsBoulderslideSubdualList(id, me))
            {
                auto subdual = sSmartScriptMgr->GetScript(id, SMART_SCRIPT_TYPE_TIMED_ACTIONLIST);
                if (subdual.size() == 3 && subdual[0].GetActionType() == SMART_ACTION_INVOKER_CAST &&
                    subdual[0].action.cast.spell == 78327 && subdual[1].GetActionType() == SMART_ACTION_CALL_KILLEDMONSTER &&
                    subdual[1].action.killedMonster.creature == 42024 && subdual[2].GetActionType() == SMART_ACTION_FORCE_DESPAWN)
                {
                    // Bind the accepted attempt to the spell hitter before another AI event can change the invoker.
                    InitTimer(subdual[0]);
                    SubdueBoulderslideKobold(unit ? unit->ToPlayer() : nullptr, me, id, subdual[0].timer + 200);
                    break;
                }
            }
            if (e.GetTargetType() == SMART_TARGET_NONE)
            {
                TC_LOG_ERROR("sql.sql", "SmartScript: Entry %ld SourceType %u Event %u Action %u is using TARGET_NONE(0) for Script9 target. Please correct target_type in database.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
                break;
            }

            ObjectList* targets = GetTargets(e, unit);
            if (targets)
            {
                for (auto& itr : *targets)
                {
                    if (Creature* target = itr->ToCreature())
                    {
                        if (IsSmart(target))
                            CAST_AI(SmartAI, target->AI())->SetScript9(e, id, GetLastInvoker());
                    }
                    else if (GameObject* goTarget = itr->ToGameObject())
                    {
                        if (IsSmartGO(goTarget))
                            CAST_AI(SmartGameObjectAI, goTarget->AI())->SetScript9(e, id, GetLastInvoker());
                    }
                }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_ACTIVATE_TAXI:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsPlayer(*itr))
                    (*itr)->ToPlayer()->ActivateTaxiPathTo(e.action.taxi.id);

            delete targets;
            break;
        }
        case SMART_ACTION_RANDOM_MOVE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsCreature((*itr)))
                {
                    if (e.action.moveRandom.distance)
                        (*itr)->ToCreature()->GetMotionMaster()->MoveRandom(static_cast<float>(e.action.moveRandom.distance));
                    else
                        (*itr)->ToCreature()->GetMotionMaster()->MoveIdle();
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_UNIT_FIELD_BYTES_1:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;
            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->SetByteFlag(UNIT_FIELD_BYTES_1, e.action.setunitByte.type, e.action.setunitByte.byte1);

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_UNIT_FIELD_BYTES_1:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->RemoveByteFlag(UNIT_FIELD_BYTES_1, e.action.delunitByte.type, e.action.delunitByte.byte1);

            delete targets;
            break;
        }
        case SMART_ACTION_INTERRUPT_SPELL:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->InterruptNonMeleeSpells(e.action.interruptSpellCasting.withDelayed != 0, e.action.interruptSpellCasting.spell_id, e.action.interruptSpellCasting.withInstant != 0);

            delete targets;
            break;
        }
        case SMART_ACTION_SEND_GO_CUSTOM_ANIM:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsGameObject(*itr))
                    (*itr)->ToGameObject()->SendCustomAnim(e.action.sendGoCustomAnim.anim);

            delete targets;
            break;
        }
        case SMART_ACTION_SEND_GO_VISUAL_ID:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            if (gob)
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (IsPlayer(*itr))
                        gob->SendGOPlaySpellVisual(e.action.sendGoCustomAnim.anim, (*itr)->ToPlayer()->GetGUID());
            }
            else
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (IsGameObject(*itr))
                        (*itr)->ToGameObject()->SendGOPlaySpellVisual(e.action.sendGoCustomAnim.anim);

            delete targets;
            break;
        }
        case SMART_ACTION_SET_DYNAMIC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->SetUInt32Value(OBJECT_FIELD_DYNAMIC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_ADD_DYNAMIC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_DYNAMIC_FLAG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsUnit(*itr))
                    (*itr)->ToUnit()->RemoveFlag(OBJECT_FIELD_DYNAMIC_FLAGS, e.action.unitFlag.flag);

            delete targets;
            break;
        }
        case SMART_ACTION_JUMP_TO_POS:
        {
            if (!me)
                break;

            me->GetMotionMaster()->Clear();

            if (e.GetTargetType() == SMART_TARGET_ACTION_INVOKER)
                me->GetMotionMaster()->MoveJump(unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ(), static_cast<float>(e.action.jump.speedxy), static_cast<float>(e.action.jump.speedz));
            else
                me->GetMotionMaster()->MoveJump(e.target.x, e.target.y, e.target.z, static_cast<float>(e.action.jump.speedxy), static_cast<float>(e.action.jump.speedz));
            // TODO: Resume path when reached jump location
            break;
        }
        case SMART_ACTION_MOVE_Z:
        {
            if (!me)
                break;

            me->GetMotionMaster()->Clear();
            if(e.action.movetoz.flymode)
            {
                me->SetCanFly(false);
                me->SetDisableGravity(false);
            }
            else
            {
                me->SetCanFly(true);
                me->SetDisableGravity(true);
            }
            float x,y,z,o;
            me->GetPosition(x, y, z, o);
            x += float(e.action.movetoz.targetX);
            y += float(e.action.movetoz.targetY);
            z += float(e.action.movetoz.targetZ);
            me->GetMotionMaster()->MovePoint(0, x, y, z);
            // TODO: Resume path when reached jump location
            break;
        }
        case SMART_ACTION_SET_KD:
        {
            if (!me)
                break;

            auto map = me->GetMap();
            if (!map || !map->ToInstanceMap())
                break;

            map->ApplyOnEveryPlayer([&](Player* player)
            {
                map->ToInstanceMap()->PermBindAllPlayers(player);
            });

            break;
        }
        case SMART_ACTION_GO_SET_LOOT_STATE:
        {
            ObjectList* targets = GetTargets(e, unit);

            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsGameObject(*itr))
                    (*itr)->ToGameObject()->SetLootState(static_cast<LootState>(e.action.setGoLootState.state));

            delete targets;
            break;
        }
        case SMART_ACTION_SEND_TARGET_TO_TARGET:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            ObjectList* storedTargets = GetTargetList(e.action.sendTargetToTarget.id);
            if (!storedTargets)
            {
                delete targets;
                return;
            }

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsCreature(*itr))
                {
                    if (SmartAI* ai = CAST_AI(SmartAI, (*itr)->ToCreature()->AI()))
                        ai->GetScript()->StoreTargetList(new ObjectList(*storedTargets), e.action.sendTargetToTarget.id);   // store a copy of target list
                    else
                        TC_LOG_ERROR("sql.sql", "SmartScript: Action target for SMART_ACTION_SEND_TARGET_TO_TARGET is not using SmartAI, skipping");
                }
                else if (IsGameObject(*itr))
                {
                    if (SmartGameObjectAI* ai = CAST_AI(SmartGameObjectAI, (*itr)->ToGameObject()->AI()))
                        ai->GetScript()->StoreTargetList(new ObjectList(*storedTargets), e.action.sendTargetToTarget.id);   // store a copy of target list
                    else
                        TC_LOG_ERROR("sql.sql", "SmartScript: Action target for SMART_ACTION_SEND_TARGET_TO_TARGET is not using SmartGameObjectAI, skipping");
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_SEND_GOSSIP_MENU:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SEND_GOSSIP_MENU: gossipMenuId %d, gossipNpcTextId %d",
                e.action.sendGossipMenu.gossipMenuId, e.action.sendGossipMenu.gossipNpcTextId);

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                {
                    if (e.action.sendGossipMenu.gossipMenuId)
                        player->PrepareGossipMenu(GetBaseObject(), e.action.sendGossipMenu.gossipMenuId, true);
                    else
                        player->PlayerTalkClass->ClearMenus();

                    player->SEND_GOSSIP_MENU(e.action.sendGossipMenu.gossipNpcTextId, GetBaseObject()->GetGUID());
                }

            delete targets;
            break;
        }
        case SMART_ACTION_SET_HOME_POS:
            {
                if (!me)
                    break;

                if (e.GetTargetType() == SMART_TARGET_SELF)
                    me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                else if (e.GetTargetType() == SMART_TARGET_POSITION)
                    me->SetHomePosition(e.target.x, e.target.y, e.target.z, e.target.o);
                else
                    TC_LOG_ERROR("sql.sql", "SmartScript: Action target for SMART_ACTION_SET_HOME_POS is not using SMART_TARGET_SELF or SMART_TARGET_POSITION, skipping");

                break;
            }
        case SMART_ACTION_SET_HEALTH_REGEN:
        {
            if (!me || !me->IsCreature())
                break;
            me->setRegeneratingHealth(e.action.setHealthRegen.regenHealth != 0);
            break;
        }
        case SMART_ACTION_SET_ROOT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (IsCreature(*itr))
                    (*itr)->ToCreature()->SetControlled(e.action.setRoot.root != 0, UNIT_STATE_ROOT);

            delete targets;
            break;
        }
        case SMART_ACTION_SUMMON_CREATURE_GROUP:
        {
            if (!me)
                break;
            std::list<TempSummon*> summonList;
            me->SummonCreatureGroup(e.action.creatureGroup.group, &summonList);

            for (std::list<TempSummon*>::const_iterator itr = summonList.begin(); itr != summonList.end(); ++itr)
                if (unit && e.action.creatureGroup.attackInvoker)
                    (*itr)->AI()->AttackStart(unit);

            break;
        }
        case SMART_ACTION_SET_POWER:
        {
            ObjectList* targets = GetTargets(e, unit);

            if (targets)
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (IsUnit(*itr))
                    {
                        (*itr)->ToUnit()->SetPower(Powers(e.action.power.powerType), e.action.power.newPower);
                        if (e.action.power.max_power)
                            (*itr)->ToUnit()->SetMaxPower(Powers(e.action.power.powerType), e.action.power.newPower);
                    }

            delete targets;
            break;
        }
        case SMART_ACTION_ADD_POWER:
        {
            ObjectList* targets = GetTargets(e, unit);

            if (targets)
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (IsUnit(*itr))
                        (*itr)->ToUnit()->SetPower(Powers(e.action.power.powerType), (*itr)->ToUnit()->GetPower(Powers(e.action.power.powerType)) + e.action.power.newPower);

            delete targets;
            break;
        }
        case SMART_ACTION_REMOVE_POWER:
        {
            ObjectList* targets = GetTargets(e, unit);

            if (targets)
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (IsUnit(*itr))
                        (*itr)->ToUnit()->SetPower(Powers(e.action.power.powerType), (*itr)->ToUnit()->GetPower(Powers(e.action.power.powerType)) - e.action.power.newPower);

            delete targets;
            break;
        }
        case SMART_ACTION_SET_SCENATIO_ID:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SET_SCENATIO_ID: scenarioId %d", e.action.scenario.id);

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                    player->SetScenarioId(e.action.scenario.id);

            delete targets;
            break;
        }
        case SMART_ACTION_UPDATE_ACHIEVEMENT_CRITERIA:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_UPDATE_ACHIEVEMENT_CRITERIA: type %d misc1 %d misc2 %d misc3 %d",
                e.action.achievementCriteria.type, e.action.achievementCriteria.misc1, e.action.achievementCriteria.misc2, e.action.achievementCriteria.misc3);

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            std::set<Player*> creditedPlayers;
            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = GetScriptCreditPlayer(*itr))
                    if (creditedPlayers.insert(player).second)
                        player->UpdateAchievementCriteria(static_cast<CriteriaTypes>(e.action.achievementCriteria.type), e.action.achievementCriteria.misc1, e.action.achievementCriteria.misc2, e.action.achievementCriteria.misc3, unit, true);

            delete targets;
            break;
        }
        case SMART_ACTION_SUMMON_CONVERSATION:
        {
            if (!GetBaseObject())
                break;

            if (me && me->GetMapId() == 1469 && e.entryOrGuid == 106346 &&
                (me->GetDBTableGUIDLow() == 11377885 || me->GetDBTableGUIDLow() == 11377893) &&
                e.event_id == 3 && e.GetEventType() == SMART_EVENT_LINK &&
                e.action.conversation.id == RitualOfTidesConversation && e.GetTargetType() == SMART_TARGET_ACTION_INVOKER)
            {
                if (Player* player = unit ? unit->ToPlayer() : nullptr)
                {
                    // Ritual credit switches the invoker to the phase containing the real speakers on a later update.
                    Position const totemPosition = me->GetHomePosition();
                    player->AddQuestDelayedEvent(RitualOfTidesQuest, 400, [player, totemPosition]
                    {
                        PlayRitualOfTides(player, totemPosition, 4);
                    });
                }
                break;
            }

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SUMMON_CONVERSATION: Conversation %d", e.action.conversation.id);

            if (e.action.conversation.targetX || e.action.conversation.targetY || e.action.conversation.targetZ)
            {
                Position pos;
                pos.Relocate(float(e.action.conversation.targetX), float(e.action.conversation.targetY), float(e.action.conversation.targetZ), 0.0f);

                auto conversation = new Conversation;
                if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), e.action.conversation.id, GetBaseObject()->ToUnit(), nullptr, pos))
                    delete conversation;
            }
            else
            {
                ObjectList* targets = GetTargets(e, unit);
                if (!targets)
                    break;

                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (Player* player = (*itr)->ToPlayer())
                    {
                        Position pos = player->GetPosition();

                        auto conversation = new Conversation;
                        if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), e.action.conversation.id, player, nullptr, pos))
                            delete conversation;
                    }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_SUMMON_ADD_PLR_PERSONNAL_VISIBILE:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!me || !targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                {
                    if (!e.action.personalOrHideVisibility.visibility)
                        me->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                    else
                    {
                        if (!me->ShouldHideFor(player->GetGUID()))
                        {
                            me->AddToHideList(player->GetGUID());
                            me->DestroyForPlayer(player);
                        }
                    }
                }

            delete targets;
            break;
        }
        case SMART_ACTION_SUMMON_CREATURE_IN_PERS_VISIBILITY:
        {
            std::unique_ptr<ObjectList> targets(GetTargets(e, unit));
            if (!targets || (e.action.sumCreaturePV.summmonInNPCPosition && !me) ||
                (e.action.sumCreaturePV.getphases && !GetBaseObject()))
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                Position pos;
                pos = e.action.sumCreaturePV.summmonInNPCPosition ? me->GetPosition() : Position(e.target.x, e.target.y, e.target.z, e.target.o);
                if (Player* player = (*itr)->ToPlayer())
                {
                    if (Creature* summon = player->SummonCreature(e.action.sumCreaturePV.creature, pos, static_cast<TempSummonType>(e.action.sumCreaturePV.type), e.action.sumCreaturePV.duration))
                    {
                        summon->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                        summon->AddDelayedEvent(100, [summon] {
                            summon->SetVisible(true);
                        });
                        if (e.action.sumCreaturePV.attackinvoker)
                            summon->AI()->AttackStart((*itr)->ToUnit());
                        if (e.action.sumCreaturePV.getphases)
                        {
                            summon->SetPhaseMask(GetBaseObject()->GetPhaseMask(), true);
                            summon->SetPhaseId(GetBaseObject()->GetPhases(), false);
                        }
                    }
                }
            }
            break;
        }
        case SMART_ACTION_SET_HEALTH_IN_PERCENT:
        {
            if (!me)
                break;

            me->SetHealth(me->CountPctFromMaxHealth(e.action.setHpPerc.hpvalue));
            break;
        }
        case SMART_ACTION_SUMMON_ARIATRIGGER:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SUMMON_ARIATRIGGER: AreaTrigger %d", e.action.areatrigger.id);

            if (e.action.areatrigger.targetX || e.action.areatrigger.targetY || e.action.areatrigger.targetZ)
            {
                Position pos;
                pos.Relocate(float(e.action.areatrigger.targetX), float(e.action.areatrigger.targetY), float(e.action.areatrigger.targetZ), 0.0f);

                auto areaTrigger = new AreaTrigger;
                if (!areaTrigger->CreateAreaTrigger(sObjectMgr->GetGenerator<HighGuid::AreaTrigger>()->Generate(), 0, GetBaseObject()->ToUnit(), nullptr, pos, pos, nullptr, ObjectGuid::Empty, e.action.areatrigger.id))
                    delete areaTrigger;
                else if (e.action.areatrigger.duration)
                    areaTrigger->SetDuration(e.action.areatrigger.duration);
            }
            else
            {
                ObjectList* targets = GetTargets(e, unit);
                if (!targets)
                    break;

                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                    if (Player* player = (*itr)->ToPlayer())
                    {
                        Position pos = player->GetPosition();

                        auto areaTrigger = new AreaTrigger;
                        if (!areaTrigger->CreateAreaTrigger(sObjectMgr->GetGenerator<HighGuid::AreaTrigger>()->Generate(), 0, GetBaseObject()->ToUnit(), nullptr, pos, pos, nullptr, ObjectGuid::Empty, e.action.areatrigger.id))
                            delete areaTrigger;
                        else if (e.action.areatrigger.duration)
                            areaTrigger->SetDuration(e.action.areatrigger.duration);
                    }

                delete targets;
            }
            break;
        }
        case SMART_ACTION_SUMMON_SCENE:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_SUMMON_SCENE: scene %d duration %u", e.action.scene.id, e.action.scene.duration);

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                {
                    Position pos = player->GetPosition();
                    uint32 sceneId = e.action.scene.id;

                    player->SendSpellScene(sceneId, nullptr, true, &pos);
                    player->AddDelayedEvent(e.action.scene.duration ? e.action.scene.duration : 60000, [player, sceneId]() -> void
                    {
                        if (!player)
                            return;

                        player->SendSpellScene(sceneId, nullptr, false, nullptr);
                    });
                }

            delete targets;
            break;
        }
        case SMART_ACTION_JOIN_LFG:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                {
                    std::set<uint32> Slot;
                    Slot.insert(e.action.joinLfg.id);
                    sLFGMgr->JoinLfg(player, player->GetSpecializationRoleMaskForGroup(), Slot);
                }
            break;
        }
        case SMART_ACTION_DISABLE_EVADE:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetEvadeDisabled(e.action.disableEvade.disable != 0);
            break;
        }
        case SMART_ACTION_SET_CAN_FLY:
        {
            if (!IsSmart())
                break;

            CAST_AI(SmartAI, me->AI())->SetFlyMode(e.action.flyMode.fly != 0);
            break;
        }
        case SMART_ACTION_PLAY_ANIMKIT:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
            {
                if (IsCreature(*itr))
                {
                    if (e.action.animKit.type == 0)
                        (*itr)->ToCreature()->PlayOneShotAnimKit(e.action.animKit.animKit);
                    else if (e.action.animKit.type == 1)
                        (*itr)->ToCreature()->SetAnimKitId(e.action.animKit.animKit);
                    else if (e.action.animKit.type == 2)
                        (*itr)->ToCreature()->SetMeleeAnimKitId(e.action.animKit.animKit);
                    else if (e.action.animKit.type == 3)
                        (*itr)->ToCreature()->SetMovementAnimKitId(e.action.animKit.animKit);
                    else
                    {
                        TC_LOG_ERROR("sql.sql", "SmartScript: Invalid type for SMART_ACTION_PLAY_ANIMKIT, skipping");
                        break;
                    }

                    TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_PLAY_ANIMKIT: target: %s (%s), AnimKit: %u, Type: %u",
                        (*itr)->GetName(), (*itr)->GetGUID().ToString().c_str(), e.action.animKit.animKit, e.action.animKit.type);
                }
            }

            delete targets;
            break;
        }

        case SMART_ACTION_CIRCLE_PATH:
        {
            if (ObjectList* targets = GetTargets(e, unit))
            {
                for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                {
                    if (!IsUnit(*itr))
                        continue;

                    me->GetMotionMaster()->MoveCirclePath((*itr)->ToUnit()->GetPositionX(), (*itr)->ToUnit()->GetPositionY(), (*itr)->ToUnit()->GetPositionZ(), static_cast<float>(e.action.moveCirclePath.radius), e.action.moveCirclePath.clockWise, uint8(e.action.moveCirclePath.stepCount));
                }

                delete targets;
            }

            break;
        }
        case SMART_ACTION_SET_OVERRIDE_ZONE_LIGHT:
        {
            if (me)
                me->GetMap()->SetZoneOverrideLight(e.action.setOverrideZoneLight.zoneId, e.action.setOverrideZoneLight.lightId, e.action.setOverrideZoneLight.fadeTime);
            break;
        }

        case SMART_ACTION_SET_SPEED:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (WorldObject* target : *targets)
                if (Unit* unitTarget = target->ToUnit())
                    unitTarget->SetSpeed(UnitMoveType(e.action.setSpeed.type), e.action.setSpeed.speed);

            delete targets;
            break;
        }
        case SMART_ACTION_IGNORE_PATHFINDING:
        {
            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (WorldObject* target : *targets)
            {
                if (Unit* unitTarget = target->ToUnit())
                {
                    if (e.action.ignorePathfinding.ignore)
                        unitTarget->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
                    else
                        unitTarget->ClearUnitState(UNIT_STATE_IGNORE_PATHFINDING);
                }
            }

            delete targets;
            break;
        }
        case SMART_ACTION_START_TIMED_ACHIEVEMENT:
        {
            if (!GetBaseObject())
                break;

            TC_LOG_DEBUG("scripts.ai", "SmartScript::ProcessAction:: SMART_ACTION_START_TIMED_ACHIEVEMENT: type %d misc1 %d misc2 %d misc3 %d",
                e.action.achievementCriteria.type, e.action.achievementCriteria.misc1, e.action.achievementCriteria.misc2, e.action.achievementCriteria.misc3);

            ObjectList* targets = GetTargets(e, unit);
            if (!targets)
                break;

            for (ObjectList::const_iterator itr = targets->begin(); itr != targets->end(); ++itr)
                if (Player* player = (*itr)->ToPlayer())
                {
                    player->GetAchievementMgr()->StartTimedAchievement(static_cast<CriteriaTimedTypes>(e.action.achievementCriteria.type), e.action.achievementCriteria.misc1);
                    InstanceMap* inst = player->GetMap()->ToInstanceMap();
                    if (uint32 instanceId = inst ? inst->GetInstanceId() : 0)
                        if (Scenario* scenario = sScenarioMgr->GetScenario(instanceId))
                            scenario->GetAchievementMgr().StartTimedAchievement(static_cast<CriteriaTimedTypes>(e.action.achievementCriteria.type), e.action.achievementCriteria.misc1);
                }
            delete targets;
            break;
        }

        default:
            TC_LOG_ERROR("sql.sql", "SmartScript::ProcessAction: Entry %ld SourceType %u, Event %u, Unhandled Action type %u", e.entryOrGuid, e.GetScriptType(), e.event_id, e.GetActionType());
            break;
    }

    if (e.link && e.link != e.event_id)
    {
        SmartScriptHolder linked = FindLinkedEvent(e.link);
        if (linked.GetActionType() && linked.GetEventType() == SMART_EVENT_LINK)
            ProcessEvent(linked, unit, var0, var1, bvar, spell, gob);
        else
            TC_LOG_ERROR("sql.sql", "SmartScript::ProcessAction: Entry %ld SourceType %u, Event %u, Link Event %u not found or invalid, skipped.", e.entryOrGuid, e.GetScriptType(), e.event_id, e.link);
    }
}

void SmartScript::InstallTemplate(SmartScriptHolder const& e)
{
    if (!GetBaseObject())
        return;
    if (mTemplate)
    {
        TC_LOG_ERROR("sql.sql", "SmartScript::InstallTemplate: Entry %ld SourceType %u AI Template can not be set more then once, skipped.", e.entryOrGuid, e.GetScriptType());
        return;
    }
    mTemplate = static_cast<SMARTAI_TEMPLATE>(e.action.installTtemplate.id);
    switch (static_cast<SMARTAI_TEMPLATE>(e.action.installTtemplate.id))
    {
        case SMARTAI_TEMPLATE_CASTER:
            {
                AddEvent(SMART_EVENT_UPDATE_IC, 0, 0, 0, e.action.installTtemplate.param2, e.action.installTtemplate.param3, 0, SMART_ACTION_CAST, e.action.installTtemplate.param1, e.target.raw.param1, 0, 0, 0, 0, SMART_TARGET_VICTIM, 0, 0, 0, 0, 1);
                AddEvent(SMART_EVENT_RANGE, 0, e.action.installTtemplate.param4, 300, 0, 0, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 1, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0,  1);
                AddEvent(SMART_EVENT_RANGE, 0, 0, e.action.installTtemplate.param4>10?e.action.installTtemplate.param4-10:0, 0, 0, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 0, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);
                AddEvent(SMART_EVENT_CHECK_DIST_TO_HOME, 0, e.action.installTtemplate.param4, 300, 0, 0, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 1, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);
                AddEvent(SMART_EVENT_CHECK_DIST_TO_HOME, 0, 0, e.action.installTtemplate.param4>10?e.action.installTtemplate.param4-10:0, 0, 0, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 0, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);
                AddEvent(SMART_EVENT_MANA_PCT, 0, e.action.installTtemplate.param5-15>100?100:e.action.installTtemplate.param5+15, 100, 1000, 1000, 0, SMART_ACTION_SET_EVENT_PHASE, 1, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                AddEvent(SMART_EVENT_MANA_PCT, 0, 0, e.action.installTtemplate.param5, 1000, 1000, 0, SMART_ACTION_SET_EVENT_PHASE, 0, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                AddEvent(SMART_EVENT_MANA_PCT, 0, 0, e.action.installTtemplate.param5, 1000, 1000, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 1, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                break;
            }
        case SMARTAI_TEMPLATE_TURRET:
            {
                AddEvent(SMART_EVENT_UPDATE_IC, 0, 0, 0, e.action.installTtemplate.param2, e.action.installTtemplate.param3, 0, SMART_ACTION_CAST, e.action.installTtemplate.param1, e.target.raw.param1, 0, 0, 0, 0, SMART_TARGET_VICTIM, 0, 0, 0, 0, 0);
                AddEvent(SMART_EVENT_JUST_CREATED, 0, 0, 0, 0, 0, 0, SMART_ACTION_ALLOW_COMBAT_MOVEMENT, 0, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                break;
            }
        case SMARTAI_TEMPLATE_CAGED_NPC_PART:
            {
                if (!me)
                    return;
                //store cage as id1
                AddEvent(SMART_EVENT_DATA_SET, 0, 0, 0, 0, 0, 0, SMART_ACTION_STORE_TARGET_LIST, 1, 0, 0, 0, 0, 0, SMART_TARGET_CLOSEST_GAMEOBJECT, e.action.installTtemplate.param1, 10, 0, 0, 0);

                 //reset(close) cage on hostage(me) respawn
                AddEvent(SMART_EVENT_UPDATE, SMART_EVENT_FLAG_NOT_REPEATABLE, 0, 0, 0, 0, 0, SMART_ACTION_RESET_GOBJECT, 0, 0, 0, 0, 0, 0, SMART_TARGET_GAMEOBJECT_DISTANCE, e.action.installTtemplate.param1, 5, 0, 0, 0);

                AddEvent(SMART_EVENT_DATA_SET, 0, 0, 0, 0, 0, 0, SMART_ACTION_SET_RUN, e.action.installTtemplate.param3, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                AddEvent(SMART_EVENT_DATA_SET, 0, 0, 0, 0, 0, 0, SMART_ACTION_SET_EVENT_PHASE, 1, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);

                AddEvent(SMART_EVENT_UPDATE, SMART_EVENT_FLAG_NOT_REPEATABLE, 1000, 1000, 0, 0, 0, SMART_ACTION_MOVE_FORWARD, e.action.installTtemplate.param4, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);
                 //phase 1: give quest credit on movepoint reached
                AddEvent(SMART_EVENT_MOVEMENTINFORM, 0, POINT_MOTION_TYPE, SMART_RANDOM_POINT, 0, 0, 0, SMART_ACTION_SET_DATA, 0, 0, 0, 0, 0, 0, SMART_TARGET_STORED, 1, 0, 0, 0, 1);
                //phase 1: despawn after time on movepoint reached
                AddEvent(SMART_EVENT_MOVEMENTINFORM, 0, POINT_MOTION_TYPE, SMART_RANDOM_POINT, 0, 0, 0, SMART_ACTION_FORCE_DESPAWN, e.action.installTtemplate.param2, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);

                if (sCreatureTextMgr->TextExist(me->GetEntry(), static_cast<uint8>(e.action.installTtemplate.param5)))
                    AddEvent(SMART_EVENT_MOVEMENTINFORM, 0, POINT_MOTION_TYPE, SMART_RANDOM_POINT, 0, 0, 0, SMART_ACTION_TALK, e.action.installTtemplate.param5, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);

                AddEvent(SMART_EVENT_MOVEMENTINFORM, 0, POINT_MOTION_TYPE, SMART_RANDOM_POINT, 0, 0, 0, SMART_ACTION_BOSS_ANOUNCE, e.action.installTtemplate.param5, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 1);
                break;
            }
        case SMARTAI_TEMPLATE_CAGED_GO_PART:
            {
                if (!go)
                    return;
                //store hostage as id1
                AddEvent(SMART_EVENT_GO_STATE_CHANGED, 0, 2, 0, 0, 0, 0, SMART_ACTION_STORE_TARGET_LIST, 1, 0, 0, 0, 0, 0, SMART_TARGET_CLOSEST_CREATURE, e.action.installTtemplate.param1, 10, 0, 0, 0);
                //store invoker as id2
                AddEvent(SMART_EVENT_GO_STATE_CHANGED, 0, 2, 0, 0, 0, 0, SMART_ACTION_STORE_TARGET_LIST, 2, 0, 0, 0, 0, 0, SMART_TARGET_NONE, 0, 0, 0, 0, 0);
                //signal hostage
                AddEvent(SMART_EVENT_GO_STATE_CHANGED, 0, 2, 0, 0, 0, 0, SMART_ACTION_SET_DATA, 0, 0, 0, 0, 0, 0, SMART_TARGET_STORED, 1, 0, 0, 0, 0);
                //when hostage raeched end point, give credit to invoker
                if (e.action.installTtemplate.param2)
                    AddEvent(SMART_EVENT_DATA_SET, 0, 0, 0, 0, 0, 0, SMART_ACTION_CALL_KILLEDMONSTER, e.action.installTtemplate.param1, 0, 0, 0, 0, 0, SMART_TARGET_STORED, 2, 0, 0, 0, 0);
                else
                    AddEvent(SMART_EVENT_GO_STATE_CHANGED, 0, 2, 0, 0, 0, 0, SMART_ACTION_CALL_KILLEDMONSTER, e.action.installTtemplate.param1, 0, 0, 0, 0, 0, SMART_TARGET_STORED, 2, 0, 0, 0, 0);
                break;
            }
        case SMARTAI_TEMPLATE_BASIC:
        default:
            return;
    }
}

void SmartScript::AddEvent(SMART_EVENT e, uint32 event_flags, uint32 event_param1, uint32 event_param2, uint32 event_param3, uint32 event_param4, uint32 event_param5, SMART_ACTION action, uint32 action_param1, uint32 action_param2, uint32 action_param3, uint32 action_param4, uint32 action_param5, uint32 action_param6, SMARTAI_TARGETS t, uint32 target_param1, uint32 target_param2, uint32 target_param3, uint32 target_param4, uint32 phaseMask)
{
    mInstallEvents.push_back(CreateEvent(e, event_flags, event_param1, event_param2, event_param3, event_param4, event_param5, action, action_param1, action_param2, action_param3, action_param4, action_param5, action_param6, t, target_param1, target_param2, target_param3, target_param4, phaseMask));
}

void SmartScript::SetPathId(uint32 id)
{
    mPathId = id;
}

uint32 SmartScript::GetPathId() const
{
    return mPathId;
}

WorldObject* SmartScript::GetBaseObject()
{
    WorldObject* obj = nullptr;
    if (me)
        obj = me;
    else if (go)
        obj = go;
    else if (event)
        obj = event;
    return obj;
}

bool SmartScript::IsUnit(WorldObject* obj)
{
    return obj && (obj->IsCreature() || obj->IsPlayer());
}

bool SmartScript::IsPlayer(WorldObject* obj)
{
    return obj && obj->IsPlayer();
}

bool SmartScript::IsCreature(WorldObject* obj)
{
    return obj && obj->IsCreature();
}

bool SmartScript::IsGameObject(WorldObject* obj)
{
    return obj && obj->IsGameObject();
}

SmartScriptHolder SmartScript::CreateEvent(SMART_EVENT e, uint32 event_flags, uint32 event_param1, uint32 event_param2, uint32 event_param3, uint32 event_param4, uint32 event_param5, SMART_ACTION action, uint32 action_param1, uint32 action_param2, uint32 action_param3, uint32 action_param4, uint32 action_param5, uint32 action_param6, SMARTAI_TARGETS t, uint32 target_param1, uint32 target_param2, uint32 target_param3, uint32 target_param4, uint32 phaseMask)
{
    SmartScriptHolder script;
    script.event.type = e;
    script.event.raw.param1 = event_param1;
    script.event.raw.param2 = event_param2;
    script.event.raw.param3 = event_param3;
    script.event.raw.param4 = event_param4;
    script.event.raw.param4 = event_param5;
    script.event.event_phase_mask = phaseMask;
    script.event.event_flags = event_flags;

    script.action.type = action;
    script.action.raw.param1 = action_param1;
    script.action.raw.param2 = action_param2;
    script.action.raw.param3 = action_param3;
    script.action.raw.param4 = action_param4;
    script.action.raw.param5 = action_param5;
    script.action.raw.param6 = action_param6;

    script.target.type = t;
    script.target.raw.param1 = target_param1;
    script.target.raw.param2 = target_param2;
    script.target.raw.param3 = target_param3;
    script.target.raw.param4 = target_param4;

    script.source_type = SMART_SCRIPT_TYPE_CREATURE;
    InitTimer(script);
    return script;
}

namespace SmartInvokerPlayer
{
Player* Resolve(Unit* invoker, WorldObject* source, uint32 maxDistance)
{
    Player* player = GetScriptCreditPlayer(invoker);
    if (!player || !source || !maxDistance || !player->IsInWorld() || !source->IsInWorld() ||
        player->GetMap() != source->GetMap() || !player->InSamePhase(source) ||
        !player->IsWithinDistInMap(source, float(maxDistance)))
        return nullptr;
    return player;
}
}

ObjectList* SmartScript::GetTargets(SmartScriptHolder const& e, Unit* invoker /*= NULL*/)
{
    Unit* trigger = nullptr;
    if (invoker)
        trigger = invoker;
    else if (Unit* tempLastInvoker = GetLastInvoker())
        trigger = tempLastInvoker;

    auto l = new ObjectList();
    switch (e.GetTargetType())
    {
        case SMART_TARGET_SELF:
            if (GetBaseObject())
                l->push_back(GetBaseObject());
            break;
        case SMART_TARGET_VICTIM:
            if (me && me->getVictim())
                l->push_back(me->getVictim());
            break;
        case SMART_TARGET_HOSTILE_SECOND_AGGRO:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_TOPAGGRO, 1))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_LAST_AGGRO:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_BOTTOMAGGRO, 0))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_RANDOM:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_RANDOM, 1))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_RANDOM_PLAYER:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP_PLAYER:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_RANDOM, 1, 0.0f, true))
                    l->push_back(u);
            break;
        case SMART_TARGET_HOSTILE_RANDOM_AURA:
            if (me)
                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_RANDOM, e.target.spell.topornot, static_cast<float>(e.target.spell.dist), true, e.target.spell.entry))
                    l->push_back(u);
            break;
        case SMART_TARGET_FARTHEST:
            if (me)
            {
                auto selector = [this, &e](Unit* target)
                {
                    return target
                        && (!e.target.farthest.maxDist || me->IsWithinDistInMap(target, static_cast<float>(e.target.farthest.maxDist)))
                        && (!e.target.farthest.playerOnly || target->GetTypeId() == TYPEID_PLAYER)
                        && (!e.target.farthest.isInLos || me->IsWithinLOSInMap(target));
                };

                if (Unit* u = me->AI()->SelectTarget(SELECT_TARGET_FARTHEST, 0, selector))
                    l->push_back(u);
            }
            break;
        case SMART_TARGET_NONE:
        case SMART_TARGET_ACTION_INVOKER:
            if (trigger)
                l->push_back(trigger);
            break;
        case SMART_TARGET_ACTION_INVOKER_VEHICLE:
            if (trigger && trigger->GetVehicle() && trigger->GetVehicle()->GetBase())
                l->push_back(trigger->GetVehicle()->GetBase());
            break;
        case SMART_TARGET_INVOKER_PARTY:
            if (trigger)
            {
                if (Player* player = trigger->ToPlayer())
                {
                    if (Group* group = player->GetGroup())
                    {
                        for (GroupReference* groupRef = group->GetFirstMember(); groupRef != nullptr; groupRef = groupRef->next())
                            if (Player* member = groupRef->getSource())
                                l->push_back(member);
                    }
                    // We still add the player to the list if there is no group. If we do
                    // this even if there is a group (thus the else-check), it will add the
                    // same player to the list twice. We don't want that to happen.
                    else
                        l->push_back(trigger);
                }
            }
            break;
        case SMART_TARGET_CREATURE_RANGE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.unitRange.maxDist));
            for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
            {
                if (!IsCreature(*itr))
                    continue;

                if (me && me == *itr)
                    continue;

                if (((e.target.unitRange.creature && (*itr)->ToCreature()->GetEntry() == e.target.unitRange.creature) || !e.target.unitRange.creature) && GetBaseObject()->IsInRange(*itr, static_cast<float>(e.target.unitRange.minDist), static_cast<float>(e.target.unitRange.maxDist)))
                    l->push_back(*itr);
            }

            delete units;
            break;
        }
        case SMART_TARGET_CREATURE_DISTANCE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.unitDistance.dist));
            for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
            {
                if (!IsCreature(*itr))
                    continue;

                if (me && me == *itr)
                    continue;

                if ((e.target.unitDistance.creature && (*itr)->ToCreature()->GetEntry() == e.target.unitDistance.creature) || !e.target.unitDistance.creature)
                    l->push_back(*itr);
            }

            delete units;
            break;
        }
        case SMART_TARGET_GAMEOBJECT_DISTANCE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.goDistance.dist));
            for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
            {
                if (!IsGameObject(*itr))
                    continue;

                if (go && go == *itr)
                    continue;

                if ((e.target.goDistance.entry && (*itr)->ToGameObject()->GetEntry() == e.target.goDistance.entry) || !e.target.goDistance.entry)
                    l->push_back(*itr);
            }

            delete units;
            break;
        }
        case SMART_TARGET_GAMEOBJECT_RANGE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.goRange.maxDist));
            for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
            {
                if (!IsGameObject(*itr))
                    continue;

                if (go && go == *itr)
                    continue;

                if (((e.target.goRange.entry && IsGameObject(*itr) && (*itr)->ToGameObject()->GetEntry() == e.target.goRange.entry) || !e.target.goRange.entry) && GetBaseObject()->IsInRange((*itr), static_cast<float>(e.target.goRange.minDist), static_cast<float>(e.target.goRange.maxDist)))
                    l->push_back(*itr);
            }

            delete units;
            break;
        }
        case SMART_TARGET_CREATURE_GUID:
        {
            Creature* target = nullptr;

            if (!trigger && !GetBaseObject())
            {
                TC_LOG_ERROR("sql.sql", "SMART_TARGET_CREATURE_GUID can not be used without invoker and without entry");
                break;
            }

            target = FindCreatureNear(trigger ? trigger : GetBaseObject(), e.target.unitGUID.guid);

            if (target)
                l->push_back(target);
            break;
        }
        case SMART_TARGET_GAMEOBJECT_GUID:
        {
            GameObject* target = nullptr;

            if (!trigger && !GetBaseObject())
            {
                TC_LOG_ERROR("sql.sql", "SMART_TARGET_GAMEOBJECT_GUID can not be used without invoker and without entry");
                break;
            }

            target = FindGameObjectNear(trigger ? trigger : GetBaseObject(), e.target.goGUID.guid);

            if (target)
                l->push_back(target);
            break;
        }
        case SMART_TARGET_PLAYER_RANGE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.playerRange.maxDist));
            if (!units->empty() && GetBaseObject())
                for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
                    if (IsPlayer(*itr) && GetBaseObject()->IsInRange(*itr, static_cast<float>(e.target.playerRange.minDist), static_cast<float>(e.target.playerRange.maxDist)))
                        l->push_back(*itr);

            delete units;
            break;
        }
        case SMART_TARGET_PLAYER_DISTANCE:
        {
            // will always return a valid pointer, even if empty list
            ObjectList* units = GetWorldObjectsInDist(static_cast<float>(e.target.playerDistance.dist));
            for (ObjectList::const_iterator itr = units->begin(); itr != units->end(); ++itr)
                if (IsPlayer(*itr))
                {
                    if(e.target.playerDistance.spell && (*itr)->ToUnit()->HasAura(e.target.playerDistance.spell))
                        l->push_back(*itr);
                    else if(!e.target.playerDistance.spell)
                        l->push_back(*itr);
                }

            delete units;
            break;
        }
        case SMART_TARGET_STORED:
        {
            auto itr = mTargetStorage->find(e.target.stored.id);
            if (itr != mTargetStorage->end())
                l->assign(itr->second->begin(), itr->second->end());

            return l;
        }
        case SMART_TARGET_CLOSEST_CREATURE:
        {
            float range = static_cast<float>(e.target.closest.dist ? e.target.closest.dist : 100);
            if (me && me->GetMapId() == RavenskarArrival::MapId && me->GetEntry() == RavenskarArrival::Krikka &&
                me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == RavenskarArrival::KrikkaSpell &&
                e.entryOrGuid == RavenskarArrival::KrikkaDialogue && e.target.closest.entry == RavenskarArrival::Vakora)
            {
                if (TempSummon* krikka = me->ToTempSummon())
                    if (Player* owner = ObjectAccessor::GetPlayer(*krikka, krikka->GetSummonerGUID()))
                        if (TempSummon* vakora = RavenskarArrival::FindActor(*owner, RavenskarArrival::Vakora, RavenskarArrival::ArrivalSpell))
                            if (krikka->IsWithinDistInMap(vakora, range))
                                l->push_back(vakora);
                break;
            }

            Creature* target = nullptr;
            if (GetBaseObject() && GetBaseObject()->HasQuestObjectScope())
            {
                // Filter BEFORE choosing the nearest actor. Filtering only the
                // result can lose our actor behind a closer static/other copy.
                ObjectList* candidates = GetWorldObjectsInDist(range);
                for (WorldObject* candidate : *candidates)
                    if (Creature* creature = candidate->ToCreature())
                        if (creature->GetEntry() == e.target.closest.entry &&
                            creature->IsAlive() == !e.target.closest.dead &&
                            GetBaseObject()->CanTargetQuestObject(creature) &&
                            GetBaseObject()->IsWithinDistInMap(creature, range))
                        {
                            range = GetBaseObject()->GetDistance(creature);
                            target = creature;
                        }
                delete candidates;
            }
            else
                target = GetClosestCreatureWithEntry(GetBaseObject(), e.target.closest.entry, range, !e.target.closest.dead);
            if (target)
                l->push_back(target);
            break;
        }
        case SMART_TARGET_CLOSEST_GAMEOBJECT:
        {
            GameObject* target = GetClosestGameObjectWithEntry(GetBaseObject(), e.target.closest.entry, static_cast<float>(e.target.closest.dist ? e.target.closest.dist : 100));
            if (target)
                l->push_back(target);
            break;
        }
        case SMART_TARGET_CLOSEST_PLAYER:
        {
            if (me)
            {
                Player* target = me->SelectNearestPlayer(static_cast<float>(e.target.playerDistance.dist));
                if (target)
                    l->push_back(target);
            }
            break;
        }
        case SMART_TARGET_OWNER_OR_SUMMONER:
        {
            if (me && me->GetAnyOwner())
                if (Unit* owner = me->GetAnyOwner())
                    l->push_back(owner);
            break;
        }
        case SMART_TARGET_THREAT_LIST:
        {
            if (me)
            {
                std::list<HostileReference*> const& threatList = me->getThreatManager().getThreatList();
                for (auto i : threatList)
                    if (Unit* temp = Unit::GetUnit(*me, i->getUnitGuid()))
                        l->push_back(temp);
            }
            break;
        }
        case SMART_TARGET_CLOSEST_ENEMY:
        {
            if (me)
                if (Unit* target = me->SelectNearestTarget(e.target.closestAttackable.maxDist))
                    l->push_back(target);

            break;
        }
        case SMART_TARGET_CLOSEST_FRIENDLY:
        {
            if (me)
                if (Unit* target = DoFindClosestFriendlyInRange(e.target.closestFriendly.maxDist))
                    l->push_back(target);

            break;
        }
        case SMART_TARGET_TARGETUNIT:
        {
            if (me)
                if (Unit* target = me->GetTargetUnit())
                    l->push_back(target);
            
            break;
        }
        case SMART_TARGET_ACTION_INVOKER_PLAYER:
            if (Player* player = SmartInvokerPlayer::Resolve(trigger, GetBaseObject(), e.target.playerDistance.dist))
                l->push_back(player);
            break;
        case SMART_TARGET_POSITION:
        case SMART_TARGET_RANDOM_POSITION:
        default:
            break;
    }

    if (GetBaseObject() && GetBaseObject()->HasQuestObjectScope())
        l->remove_if([this](WorldObject* target) { return !GetBaseObject()->CanTargetQuestObject(target); });

    if (l->empty())
    {
        delete l;
        l = nullptr;
    }

    return l;
}

ObjectList* SmartScript::GetWorldObjectsInDist(float dist)
{
    auto targets = new ObjectList();
    WorldObject* obj = GetBaseObject();
    if (obj)
    {
        Trinity::AllWorldObjectsInRange u_check(obj, dist);
        Trinity::WorldObjectListSearcher<Trinity::AllWorldObjectsInRange> searcher(obj, *targets, u_check);
        Trinity::VisitNearbyObject(obj, dist, searcher);
    }
    return targets;
}

void SmartScript::ProcessEvent(SmartScriptHolder& e, Unit* unit, uint32 var0, uint32 var1, bool bvar, const SpellInfo* spell, GameObject* gob)
{
    if (!e.active && e.GetEventType() != SMART_EVENT_LINK)
        return;

    if (me && (me->isInCombat() && (e.event.event_flags & SMART_EVENT_FLAG_EVENT_NON_COMBAT)))
        return;

    if ((e.event.event_phase_mask && !IsInPhase(e.event.event_phase_mask)) || ((e.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE) && e.runOnce))
        return;

    ConditionList conds = sConditionMgr->GetConditionsForSmartEvent(e.entryOrGuid, e.event_id, e.source_type);
    ConditionSourceInfo info = ConditionSourceInfo(unit ? unit : GetBaseObject(), GetBaseObject());
    if(!sConditionMgr->IsObjectMeetToConditions(info, conds))
        return;

    switch (e.GetEventType())
    {
        case SMART_EVENT_LINK: //special handling
            ProcessAction(e, unit, var0, var1, bvar, spell, gob);
            break;
        //called from Update tick
        case SMART_EVENT_UPDATE:
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e);
            break;
        case SMART_EVENT_UPDATE_OOC:
            if (me && me->isInCombat())
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e);
            break;
        case SMART_EVENT_UPDATE_IC:
            if (!me || !me->isInCombat())
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e);
            break;
        case SMART_EVENT_HEALTH_PCT:
        {
            if (!me || (!me->isInCombat() && !(e.event.event_flags & SMART_EVENT_FLAG_ALLOW_EVENT_IN_COMBAT)) || !me->GetMaxHealth())
                return;
            auto perc = static_cast<uint32>(me->GetHealthPct());
            if (perc > e.event.minMaxRepeat.max || perc < e.event.minMaxRepeat.min)
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e);
            break;
        }
        case SMART_EVENT_TARGET_HEALTH_PCT:
        {
            if (!me || (!me->isInCombat() && !(e.event.event_flags & SMART_EVENT_FLAG_ALLOW_EVENT_IN_COMBAT)) || !me->getVictim() || !me->getVictim()->GetMaxHealth())
                return;
            auto perc = static_cast<uint32>(me->getVictim()->GetHealthPct());
            if (perc > e.event.minMaxRepeat.max || perc < e.event.minMaxRepeat.min)
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e, me->getVictim());
            break;
        }
        case SMART_EVENT_MANA_PCT:
        {
            if (!me || (!me->isInCombat() && !(e.event.event_flags & SMART_EVENT_FLAG_ALLOW_EVENT_IN_COMBAT)) || !me->GetMaxPower(me->GetPowerType()))
                return;
            auto perc = uint32(me->GetPowerPct(me->GetPowerType()));
            if (perc > e.event.minMaxRepeat.max || perc < e.event.minMaxRepeat.min)
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e);
            break;
        }
        case SMART_EVENT_TARGET_MANA_PCT:
        {
            if (!me || (!me->isInCombat() && !(e.event.event_flags & SMART_EVENT_FLAG_ALLOW_EVENT_IN_COMBAT)) || !me->getVictim() || !me->getVictim()->GetMaxPower(me->GetPowerType()))
                return;
            auto perc = uint32(me->getVictim()->GetPowerPct(me->getVictim()->GetPowerType()));
            if (perc > e.event.minMaxRepeat.max || perc < e.event.minMaxRepeat.min)
                return;
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            ProcessAction(e, me->getVictim());
            break;
        }
        case SMART_EVENT_RANGE:
        {
            if (!me || !me->isInCombat() || !me->getVictim())
                return;

            if (me->IsInRange(me->getVictim(), static_cast<float>(e.event.minMaxRepeat.min), static_cast<float>(e.event.minMaxRepeat.max)))
            {
                ProcessAction(e, me->getVictim());
                RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            }
            break;
        }
        case SMART_EVENT_VICTIM_CASTING:
        {
            if (!me || !me->isInCombat() || !me->getVictim() || !me->getVictim()->IsNonMeleeSpellCast(false, false, true))
                return;
            ProcessAction(e, me->getVictim());
            RecalcTimer(e, e.event.minMax.repeatMin, e.event.minMax.repeatMax);
        }
        case SMART_EVENT_FRIENDLY_HEALTH:
        {
            if (!me || !me->isInCombat())
                return;

            Unit* target = DoSelectLowestHpFriendly(static_cast<float>(e.event.friendlyHealth.radius), e.event.friendlyHealth.hpDeficit);
            if (!target || !target->isInCombat())
                return;
            ProcessAction(e, target);
            RecalcTimer(e, e.event.friendlyHealth.repeatMin, e.event.friendlyHealth.repeatMax);
            break;
        }
        case SMART_EVENT_FRIENDLY_IS_CC:
        {
            if (!me || !me->isInCombat())
                return;

            std::list<Creature*> pList;
            DoFindFriendlyCC(pList, static_cast<float>(e.event.friendlyCC.radius));
            if (pList.empty())
                return;
            ProcessAction(e, *(pList.begin()));
            RecalcTimer(e, e.event.friendlyCC.repeatMin, e.event.friendlyCC.repeatMax);
            break;
        }
        case SMART_EVENT_FRIENDLY_MISSING_BUFF:
        {
            std::list<Creature*> pList;
            DoFindFriendlyMissingBuff(pList, static_cast<float>(e.event.missingBuff.radius), e.event.missingBuff.spell);

            if (pList.empty())
                return;
            ProcessAction(e, *(pList.begin()));
            RecalcTimer(e, e.event.missingBuff.repeatMin, e.event.missingBuff.repeatMax);
            break;
        }
        case SMART_EVENT_HAS_AURA:
        {
            if (!me)
                return;
            uint32 count = me->GetAuraCount(e.event.aura.spell);
            if ((!e.event.aura.count && !count) || (e.event.aura.count && count >= e.event.aura.count))
            {
                ProcessAction(e);
                RecalcTimer(e, e.event.aura.repeatMin, e.event.aura.repeatMax);
            }
            break;
        }
        case SMART_EVENT_TARGET_BUFFED:
        {
            if (!me || !me->getVictim())
                return;
            uint32 count = me->getVictim()->GetAuraCount(e.event.aura.spell);
            if (count < e.event.aura.count)
                return;
            ProcessAction(e);
            RecalcTimer(e, e.event.aura.repeatMin, e.event.aura.repeatMax);
            break;
        }
        case SMART_EVENT_QUEST_ACCEPTED:
        case SMART_EVENT_QUEST_REWARDED:
        {
            if (!me || var0 != e.event.raw.param1)
                return;
            ProcessAction(e, unit, var0, var1, bvar, spell, gob);
            break;
        }
        //no params
        case SMART_EVENT_AGGRO:
        case SMART_EVENT_DEATH:
        case SMART_EVENT_EVADE:
        case SMART_EVENT_REACHED_HOME:
        case SMART_EVENT_CHARMED:
        case SMART_EVENT_CHARMED_TARGET:
        case SMART_EVENT_CORPSE_REMOVED:
        case SMART_EVENT_AI_INIT:
        case SMART_EVENT_TRANSPORT_ADDPLAYER:
        case SMART_EVENT_TRANSPORT_REMOVE_PLAYER:
        case SMART_EVENT_QUEST_OBJ_COMPLETION:
        case SMART_EVENT_QUEST_COMPLETION:
        case SMART_EVENT_QUEST_FAIL:
        case SMART_EVENT_JUST_SUMMONED:
        case SMART_EVENT_RESET:
        case SMART_EVENT_JUST_CREATED:
        case SMART_EVENT_GOSSIP_HELLO:
        case SMART_EVENT_FOLLOW_COMPLETED:
            ProcessAction(e, unit, var0, var1, bvar, spell, gob);
            break;
        case SMART_EVENT_IS_BEHIND_TARGET:
            {
                if (!me)
                    return;

                if (Unit* victim = me->getVictim())
                {
                    if (!victim->HasInArc(static_cast<float>(M_PI), me))
                    {
                        ProcessAction(e, victim);
                        RecalcTimer(e, e.event.behindTarget.cooldownMin, e.event.behindTarget.cooldownMax);
                    }
                }
                break;
            }
        case SMART_EVENT_ON_SPELLCLICK:
            ProcessAction(e, unit, var0, var1, bvar, spell, gob);
            RecalcTimer(e, e.event.spellclick.cooldownMin, e.event.spellclick.cooldownMax);
            break;
        case SMART_EVENT_RECEIVE_EMOTE:
            if (e.event.emote.emote == var0)
            {
                ProcessAction(e, unit);
                RecalcTimer(e, e.event.emote.cooldownMin, e.event.emote.cooldownMax);
            }
            break;
        case SMART_EVENT_KILL:
        {
            if (!me || !unit)
                return;
            if (e.event.kill.playerOnly && !unit->IsPlayer())
                return;
            if (e.event.kill.creature && unit->GetEntry() != e.event.kill.creature)
                return;
            ProcessAction(e, unit);
            RecalcTimer(e, e.event.kill.cooldownMin, e.event.kill.cooldownMax);
            break;
        }
        case SMART_EVENT_SPELLHIT_TARGET:
        case SMART_EVENT_SPELLHIT:
        {
            if (!spell)
                return;
            if ((!e.event.spellHit.spell || spell->Id == e.event.spellHit.spell) &&
                (!e.event.spellHit.school || (spell->GetMisc()->MiscData.SchoolMask & e.event.spellHit.school)))
                {
                    ProcessAction(e, unit, 0, 0, bvar, spell);
                    RecalcTimer(e, e.event.spellHit.cooldownMin, e.event.spellHit.cooldownMax);
                }
            break;
        }
        case SMART_EVENT_OOC_LOS:
        {
            if (!me || me->isInCombat())
                return;
            //can trigger if closer than fMaxAllowedRange
            auto range = static_cast<float>(e.event.los.maxDist);

            //if range is ok and we are actually in LOS
            if (me->IsWithinDistInMap(unit, range) && me->IsWithinLOSInMap(unit))
            {
                //if friendly event&&who is not hostile OR hostile event&&who is hostile
                if ((e.event.los.noHostile && !me->IsHostileTo(unit)) ||
                    (!e.event.los.noHostile && me->IsHostileTo(unit)))
                {
                    ProcessAction(e, unit);
                    RecalcTimer(e, e.event.los.cooldownMin, e.event.los.cooldownMax);
                }
            }
            break;
        }
        case SMART_EVENT_IC_LOS:
        {
            if (!me || !me->isInCombat())
                return;
            //can trigger if closer than fMaxAllowedRange
            auto range = static_cast<float>(e.event.los.maxDist);

            //if range is ok and we are actually in LOS
            if (me->IsWithinDistInMap(unit, range) && me->IsWithinLOSInMap(unit))
            {
                //if friendly event&&who is not hostile OR hostile event&&who is hostile
                if ((e.event.los.noHostile && !me->IsHostileTo(unit)) ||
                    (!e.event.los.noHostile && me->IsHostileTo(unit)))
                {
                    ProcessAction(e, unit);
                    RecalcTimer(e, e.event.los.cooldownMin, e.event.los.cooldownMax);
                }
            }
            break;
        }
        case SMART_EVENT_RESPAWN:
        {
            if (!GetBaseObject())
                return;
            if (e.event.respawn.type == SMART_SCRIPT_RESPAWN_CONDITION_MAP && GetBaseObject()->GetMapId() != e.event.respawn.map)
                return;
            if (e.event.respawn.type == SMART_SCRIPT_RESPAWN_CONDITION_AREA && GetBaseObject()->GetCurrentZoneID() != e.event.respawn.area)
                return;
            ProcessAction(e);
            break;
        }
        case SMART_EVENT_SUMMONED_UNIT:
        {
            if (!IsCreature(unit))
                return;
            if (e.event.summoned.creature && unit->GetEntry() != e.event.summoned.creature)
                return;
            ProcessAction(e, unit);
            RecalcTimer(e, e.event.summoned.cooldownMin, e.event.summoned.cooldownMax);
            break;
        }
        case SMART_EVENT_RECEIVE_HEAL:
        case SMART_EVENT_DAMAGED:
        case SMART_EVENT_DAMAGED_TARGET:
        {
            if (var0 > e.event.minMaxRepeat.max || var0 < e.event.minMaxRepeat.min)
                return;
            ProcessAction(e, unit);
            RecalcTimer(e, e.event.minMaxRepeat.repeatMin, e.event.minMaxRepeat.repeatMax);
            break;
        }
        case SMART_EVENT_MOVEMENTINFORM:
        {
            if ((e.event.movementInform.type && var0 != e.event.movementInform.type) || (e.event.movementInform.id && var1 != e.event.movementInform.id))
                return;
            ProcessAction(e, unit, var0, var1);
            break;
        }
        case SMART_EVENT_TRANSPORT_RELOCATE:
        case SMART_EVENT_WAYPOINT_START:
        {
            if (e.event.waypoint.pathID && var0 != e.event.waypoint.pathID)
                return;
            ProcessAction(e, unit, var0);
            break;
        }
        case SMART_EVENT_WAYPOINT_REACHED:
        case SMART_EVENT_WAYPOINT_RESUMED:
        case SMART_EVENT_WAYPOINT_PAUSED:
        case SMART_EVENT_WAYPOINT_STOPPED:
        case SMART_EVENT_WAYPOINT_ENDED:
        {
            if (!me || (e.event.waypoint.pointID && var0 != e.event.waypoint.pointID) || (e.event.waypoint.pathID && GetPathId() != e.event.waypoint.pathID))
                return;
            ProcessAction(e, unit);
            break;
        }
        case SMART_EVENT_SUMMON_DESPAWNED:
        case SMART_EVENT_INSTANCE_PLAYER_ENTER:
        {
            if (e.event.instancePlayerEnter.team && var0 != e.event.instancePlayerEnter.team)
                return;
            ProcessAction(e, unit, var0);
            RecalcTimer(e, e.event.instancePlayerEnter.cooldownMin, e.event.instancePlayerEnter.cooldownMax);
            break;
        }
        case SMART_EVENT_ACCEPTED_QUEST:
        case SMART_EVENT_REWARD_QUEST:
        {
            if (e.event.quest.quest && var0 != e.event.quest.quest)
                return;
            ProcessAction(e, unit, var0);
            RecalcTimer(e, e.event.quest.cooldownMin, e.event.quest.cooldownMax);
            break;
        }
        case SMART_EVENT_TRANSPORT_ADDCREATURE:
        {
            if (e.event.transportAddCreature.creature && var0 != e.event.transportAddCreature.creature)
                return;
            ProcessAction(e, unit, var0);
            break;
        }
        case SMART_EVENT_AREATRIGGER_ONTRIGGER:
        {
            if (e.event.areatrigger.id && var0 != e.event.areatrigger.id)
                return;
            ProcessAction(e, unit, var0);
            RecalcTimer(e, e.event.areatrigger.cooldownMin, e.event.areatrigger.cooldownMax);
            break;
        }
        case SMART_EVENT_TEXT_OVER:
        {
            if (var0 != e.event.textOver.textGroupID || (e.event.textOver.creatureEntry && e.event.textOver.creatureEntry != var1))
                return;
            ProcessAction(e, unit, var0);
            break;
        }
        case SMART_EVENT_DATA_SET:
        {
            if (e.event.dataSet.id != var0 || e.event.dataSet.value != var1)
                return;
            ProcessAction(e, unit, var0, var1);
            RecalcTimer(e, e.event.dataSet.cooldownMin, e.event.dataSet.cooldownMax);
            break;
        }
        case SMART_EVENT_PASSENGER_REMOVED:
        case SMART_EVENT_PASSENGER_BOARDED:
        {
            if (!unit)
                return;
            ProcessAction(e, unit);
            RecalcTimer(e, e.event.minMax.repeatMin, e.event.minMax.repeatMax);
            break;
        }
        case SMART_EVENT_TIMED_EVENT_TRIGGERED:
        {
            if (e.event.timedEvent.id == var0)
                ProcessAction(e, unit);
            break;
        }
        case SMART_EVENT_GOSSIP_SELECT:
        {
            TC_LOG_DEBUG("scripts.ai", "SmartScript: Gossip Select:  menu %u action %u", var0, var1);//little help for scripters
            if (e.event.gossip.sender != var0 || e.event.gossip.action != var1)
                return;
            ProcessAction(e, unit, var0, var1);
            RecalcTimer(e, e.event.gossip.cooldownMin, e.event.gossip.cooldownMax);
            break;
        }
        case SMART_EVENT_DUMMY_EFFECT:
        {
            if (e.event.dummy.spell != var0 || e.event.dummy.effIndex != var1)
                return;
            ProcessAction(e, unit, var0, var1);
            break;
        }
        case SMART_EVENT_GAME_EVENT_START:
        case SMART_EVENT_GAME_EVENT_END:
        {
            if (e.event.gameEvent.gameEventId != var0)
                return;
            ProcessAction(e, nullptr, var0);
            break;
        }
        case SMART_EVENT_GO_STATE_CHANGED:
        {
            if (e.event.goStateChanged.state != var0)
                return;
            ProcessAction(e, unit, var0, var1);
            break;
        }
        case SMART_EVENT_GO_EVENT_INFORM:
        {
            if (e.event.eventInform.eventId != var0)
                return;
            ProcessAction(e, nullptr, var0);
            break;
        }
        case SMART_EVENT_ACTION_DONE:
        {
            if (e.event.doAction.eventId != var0)
                return;
            ProcessAction(e, unit, var0);
            break;
        }
        case SMART_EVENT_FRIENDLY_HEALTH_PCT:
        {
            if (!me || !me->isInCombat())
                return;

            Unit* unitTarget = nullptr;
            switch (e.GetTargetType())
            {
                case SMART_TARGET_CREATURE_RANGE:
                case SMART_TARGET_CREATURE_GUID:
                case SMART_TARGET_CREATURE_DISTANCE:
                case SMART_TARGET_CLOSEST_CREATURE:
                case SMART_TARGET_CLOSEST_PLAYER:
                case SMART_TARGET_PLAYER_RANGE:
                case SMART_TARGET_PLAYER_DISTANCE:
                {
                    ObjectList* _targets = GetTargets(e, unit);
                    if (!_targets)
                        return;

                    for (auto target : *_targets)
                    {
                        if (IsUnit(target) && me->IsFriendlyTo(target->ToUnit()) && target->ToUnit()->IsAlive() && target->ToUnit()->isInCombat())
                        {
                            auto healthPct = uint32(target->ToUnit()->GetHealthPct());

                            if (healthPct > e.event.friendlyHealthPct.maxHpPct || healthPct < e.event.friendlyHealthPct.minHpPct)
                                continue;

                            unitTarget = target->ToUnit();
                            break;
                        }
                    }

                    delete _targets;
                    break;
                }
                case SMART_TARGET_ACTION_INVOKER:
                    unitTarget = DoSelectLowestHpPercentFriendly((float)e.event.friendlyHealthPct.radius, e.event.friendlyHealthPct.minHpPct, e.event.friendlyHealthPct.maxHpPct);
                default:
                    return;
            }

            if (!unitTarget)
                return;

            ProcessTimedAction(e, e.event.friendlyHealthPct.repeatMin, e.event.friendlyHealthPct.repeatMax, unitTarget);
            break;
        }
        case SMART_EVENT_CHECK_DIST_TO_HOME:
        {
            if (!me || !me->isInCombat() || !me->getVictim())
                return;

            Position const& _homePosition = me->GetHomePosition();
            if (me->GetDistance2d(_homePosition.GetPositionX(), _homePosition.GetPositionY()) > static_cast<float>(e.event.dist.maxDist))
            {
                ProcessAction(e, me->getVictim());
                RecalcTimer(e, e.event.dist.repeatMin, e.event.dist.repeatMax);
            }
            break;
        }
        case SMART_EVENT_EVENTOBJECT_ONTRIGGER:
        case SMART_EVENT_EVENTOBJECT_OFFTRIGGER:
        {
            if (e.event.areatrigger.id && var0 != e.event.areatrigger.id)
                return;
            ProcessAction(e, unit, var0);
            RecalcTimer(e, e.event.areatrigger.cooldownMin, e.event.areatrigger.cooldownMax);
            break;
        }
        case SMART_EVENT_ON_APPLY_OR_REMOVE_AURA:
        {
            if (e.event.applyorremoveaura.spellId && var0 == e.event.applyorremoveaura.spellId && e.event.applyorremoveaura.apply && bvar)
            {
                ProcessAction(e, unit, var0);
                RecalcTimer(e, e.event.applyorremoveaura.cooldown, e.event.applyorremoveaura.cooldown);
            }
            else if (e.event.applyorremoveaura.spellId && var0 == e.event.applyorremoveaura.spellId && !e.event.applyorremoveaura.apply && !bvar)
            {
                ProcessAction(e, unit, var0);
                RecalcTimer(e, e.event.applyorremoveaura.cooldown, e.event.applyorremoveaura.cooldown);
            }
            break;
        }
        case SMART_EVENT_ON_TAXIPATHTO:
        {
            if (e.event.taxipathto.id && var0 != e.event.taxipathto.id)
                return;
            ProcessAction(e, unit, var0);
            break;
        }
		case SMART_EVENT_DISTANCE_CREATURE:
		{
			if (!me)
				return;

			Creature* creature = nullptr;

			if (e.event.distance.guid != 0)
			{
				creature = FindCreatureNear(me, e.event.distance.guid);
				if (!creature)
					return;

				if (!me->IsInRange(creature, 0, static_cast<float>(e.event.distance.dist)))
					return;
			}
			else if (e.event.distance.entry != 0)
			{
				std::list<Creature*> list;
				me->GetCreatureListWithEntryInGrid(list, e.event.distance.entry, static_cast<float>(e.event.distance.dist));

				if (!list.empty())
					creature = list.front();
			}

			if (creature)
				ProcessAction(e);
                RecalcTimer(e, e.event.distance.repeat, e.event.distance.repeat);

			break;
		}
        default:
            TC_LOG_ERROR("sql.sql", "SmartScript::ProcessEvent: Unhandled Event type %u", e.GetEventType());
            break;
    }
}

void SmartScript::ProcessTimedAction(SmartScriptHolder& e, uint32 const& min, uint32 const& max, Unit* unit, uint32 var0, uint32 var1, bool bvar, const SpellInfo* spell, GameObject* gob, std::string const& varString)
{
	// We may want to execute action rarely and because of this if condition is not fulfilled the action will be rechecked in a long time
	if (sConditionMgr->IsObjectMeetingSmartEventConditions(e.entryOrGuid, e.event_id, e.source_type, unit, GetBaseObject()))
	{
		ProcessAction(e, unit, var0, var1, bvar, spell, gob);
		RecalcTimer(e, min, max);
	}
	else
		RecalcTimer(e, std::min<uint32>(min, 5000), std::min<uint32>(min, 5000));
}


void SmartScript::InitTimer(SmartScriptHolder& e)
{
    switch (e.GetEventType())
    {
        //set only events which have initial timers
        case SMART_EVENT_UPDATE:
        case SMART_EVENT_UPDATE_IC:
        case SMART_EVENT_UPDATE_OOC:
        case SMART_EVENT_OOC_LOS:
        case SMART_EVENT_IC_LOS:
            RecalcTimer(e, e.event.minMaxRepeat.min, e.event.minMaxRepeat.max);
            break;
		case SMART_EVENT_DISTANCE_CREATURE:
        default:
            e.active = true;
            break;
    }
}
void SmartScript::RecalcTimer(SmartScriptHolder& e, uint32 min, uint32 max)
{
    // min/max was checked at loading!
    if (uint32(min) > uint32(max))
        e.timer = urand(uint32(max), uint32(min));
    else
        e.timer = urand(uint32(min), uint32(max));
    e.active = e.timer ? false : true;
}

void SmartScript::UpdateTimer(SmartScriptHolder& e, uint32 const diff)
{
    if (e.GetEventType() == SMART_EVENT_LINK)
        return;

    if (e.event.event_phase_mask && !IsInPhase(e.event.event_phase_mask))
        return;

    if (e.GetEventType() == SMART_EVENT_UPDATE_IC && (!me || !me->isInCombat()))
        return;

    if (e.GetEventType() == SMART_EVENT_UPDATE_OOC && (me && me->isInCombat()))//can be used with me=NULL (go script)
        return;

    if (e.timer < diff)
    {
        // delay spell cast event if another spell is being casted
        if (e.GetActionType() == SMART_ACTION_CAST || e.GetActionType() == SMART_ACTION_CAST_CUSTOM)
        {
            if (!(e.action.cast.flags & SMARTCAST_INTERRUPT_PREVIOUS))
            {
                if (me && me->HasUnitState(UNIT_STATE_CASTING) && !(e.action.cast.flags & SMARTCAST_TRIGGERED))
                {
                    e.timer = 1;
                    return;
                }
            }
        }

        e.active = true;//activate events with cooldown
        switch (e.GetEventType())//process ONLY timed events
        {
            case SMART_EVENT_UPDATE:
            case SMART_EVENT_UPDATE_OOC:
            case SMART_EVENT_UPDATE_IC:
            case SMART_EVENT_HEALTH_PCT:
            case SMART_EVENT_TARGET_HEALTH_PCT:
            case SMART_EVENT_MANA_PCT:
            case SMART_EVENT_TARGET_MANA_PCT:
            case SMART_EVENT_RANGE:
            case SMART_EVENT_VICTIM_CASTING:
            case SMART_EVENT_FRIENDLY_HEALTH:
            case SMART_EVENT_FRIENDLY_IS_CC:
            case SMART_EVENT_FRIENDLY_MISSING_BUFF:
            case SMART_EVENT_HAS_AURA:
            case SMART_EVENT_TARGET_BUFFED:
            case SMART_EVENT_IS_BEHIND_TARGET:
            case SMART_EVENT_CHECK_DIST_TO_HOME:
            case SMART_EVENT_DISTANCE_CREATURE:
            case SMART_EVENT_FRIENDLY_HEALTH_PCT:
            {
                ProcessEvent(e);
                if (e.GetScriptType() == SMART_SCRIPT_TYPE_TIMED_ACTIONLIST)
                {
                    e.enableTimed = false; //disable event if it is in an ActionList and was processed once
                    for (auto& i : mTimedActionList)
                    {
                        //find the first event which is not the current one and enable it
                        if (e.entryOrGuid == i.entryOrGuid && i.event_id > e.event_id)
                        {
                            i.enableTimed = true;
                            break;
                        }
                    }
                }
                break;
            }
            default:
                break;
        }
    }
    else
        e.timer -= diff;
}

bool SmartScript::CheckTimer(SmartScriptHolder const& e) const
{
    return e.active;
}

void SmartScript::InstallEvents()
{
    if (!mInstallEvents.empty())
    {
        for (auto& mInstallEvent : mInstallEvents)
            mEvents.push_back(mInstallEvent);//must be before UpdateTimers

        mInstallEvents.clear();
    }
}

void SmartScript::RemoveStoredEvent(uint32 id)
{
    if (!mStoredEvents.empty())
    {
        for (auto i = mStoredEvents.begin(); i != mStoredEvents.end(); ++i)
        {
            if (i->event_id == id)
            {
                mStoredEvents.erase(i);
                return;
            }
        }
    }
}

SmartScriptHolder SmartScript::FindLinkedEvent(uint32 link)
{
    if (!mEvents.empty())
        for (auto& mEvent : mEvents)
            if (mEvent.event_id == link)
                return mEvent;

    SmartScriptHolder s;
    return s;
}

void SmartScript::OnUpdate(uint32 const diff)
{
    if ((mScriptType == SMART_SCRIPT_TYPE_CREATURE || mScriptType == SMART_SCRIPT_TYPE_GAMEOBJECT) && !GetBaseObject())
        return;

    InstallEvents();//before UpdateTimers

    UpdateLinkedCastRetries(diff);

    for (auto& mEvent : mEvents)
        UpdateTimer(mEvent, diff);

    if (!mStoredEvents.empty())
        for (auto& mStoredEvent : mStoredEvents)
            UpdateTimer(mStoredEvent, diff);

    bool needCleanup = true;
    if (!mTimedActionList.empty())
    {
        isProcessingTimedActionList = true;
        for (auto& i : mTimedActionList)
        {
            if (i.enableTimed)
            {
                UpdateTimer(i, diff);
                needCleanup = false;
            }
            if (mCancelTimedActionList)
            {
                needCleanup = true;
                break;
            }
        }

        isProcessingTimedActionList = false;
    }
    if (needCleanup)
    {
        mTimedActionList.clear();
        mCancelTimedActionList = false;
    }

    if (!mRemIDs.empty())
        for (auto& mRemID : mRemIDs)
             RemoveStoredEvent(mRemID);

    if (mUseTextTimer && me)
    {
        if (mTextTimer < diff)
        {
            uint32 textID = mLastTextID;
            mLastTextID = 0;
            uint32 entry = mTalkerEntry;
            mTalkerEntry = 0;
            mTextTimer = 0;
            mUseTextTimer = false;
            ProcessEventsFor(SMART_EVENT_TEXT_OVER, nullptr, textID, entry);
        } else mTextTimer -= diff;
    }
}

void SmartScript::FillScript(SmartAIEventList e, WorldObject* obj, AreaTriggerEntry const* at)
{
    if (e.empty())
    {
        if (obj)
            TC_LOG_DEBUG("scripts.ai", "SmartScript: EventMap for Entry %u is empty but is using SmartScript.", obj->GetEntry());
        if (at)
            TC_LOG_DEBUG("scripts.ai", "SmartScript: EventMap for AreaTrigger %u is empty but is using SmartScript.", at->ID);
        return;
    }
    for (SmartScriptHolder& scriptHolder : e)
    {
        #ifndef TRINITY_DEBUG
            if (scriptHolder.event.event_flags & SMART_EVENT_FLAG_DEBUG_ONLY)
                continue;
        #endif

        if (obj && !scriptHolder.Difficulties.empty())
        {
            bool foundValidDifficulty = false;
            for (Difficulty difficulty : scriptHolder.Difficulties)
            {
                if (difficulty == obj->GetMap()->GetDifficultyID())
                {
                    foundValidDifficulty = true;
                    break;
                }
            }

            if (!foundValidDifficulty)
                continue;
        }

        // mAllEventFlags |= scriptHolder.event.event_flags;
        mEvents.push_back(scriptHolder);
    }
    if (mEvents.empty() && obj)
        TC_LOG_ERROR("sql.sql", "SmartScript: Entry %u has events but no events added to list because of instance flags.", obj->GetEntry());
    if (mEvents.empty() && at)
        TC_LOG_ERROR("sql.sql", "SmartScript: AreaTrigger %u has events but no events added to list because of instance flags. NOTE: triggers can not handle any instance flags.", at->ID);
}

void SmartScript::GetScript()
{
    SmartAIEventList e;
    if (me)
    {
        if(me->GetDBTableGUIDLow())
            e = sSmartScriptMgr->GetScript(-static_cast<int32>(me->GetDBTableGUIDLow()), mScriptType);
        if (e.empty())
            e = sSmartScriptMgr->GetScript(static_cast<int32>(me->GetEntry()), mScriptType);
        FillScript(e, me, nullptr);
    }
    else if (go)
    {
        e = sSmartScriptMgr->GetScript(-static_cast<int32>(go->GetDBTableGUIDLow()), mScriptType);
        if (e.empty())
            e = sSmartScriptMgr->GetScript(static_cast<int32>(go->GetEntry()), mScriptType);
        FillScript(e, go, nullptr);
    }
    else if (event)
    {
        e = sSmartScriptMgr->GetScript(-static_cast<int32>(event->GetDBTableGUIDLow()), mScriptType);
        if (e.empty())
            e = sSmartScriptMgr->GetScript(static_cast<int32>(event->GetEntry()), mScriptType);
        FillScript(e, event, nullptr);
    }
    else if (trigger)
    {
        e = sSmartScriptMgr->GetScript(static_cast<int32>(trigger->ID), mScriptType);
        FillScript(e, nullptr, trigger);
    }
}

void SmartScript::OnInitialize(WorldObject* obj, AreaTriggerEntry const* at)
{
    ResetLinkedCastRetries();
    if (obj)//handle object based scripts
    {
        switch (obj->GetTypeId())
        {
            case TYPEID_UNIT:
                mScriptType = SMART_SCRIPT_TYPE_CREATURE;
                me = obj->ToCreature();
                TC_LOG_DEBUG("scripts.ai", "SmartScript::OnInitialize: source is Creature %u", me->GetEntry());
                break;
            case TYPEID_GAMEOBJECT:
                mScriptType = SMART_SCRIPT_TYPE_GAMEOBJECT;
                go = obj->ToGameObject();
                TC_LOG_DEBUG("scripts.ai", "SmartScript::OnInitialize: source is GameObject %u", go->GetEntry());
                break;
            case TYPEID_EVENTOBJECT:
                mScriptType = SMART_SCRIPT_TYPE_EVENTOBJECT;
                event = obj->ToEventObject();
                TC_LOG_DEBUG("scripts.ai", "SmartScript::OnInitialize: source is EventObject %u", event->GetEntry());
                break;
            default:
                TC_LOG_ERROR("misc", "SmartScript::OnInitialize: Unhandled TypeID !WARNING!");
                return;
        }
    } else if (at)
    {
        mScriptType = SMART_SCRIPT_TYPE_AREATRIGGER;
        trigger = at;
        TC_LOG_DEBUG("scripts.ai", "SmartScript::OnInitialize: source is AreaTrigger %u", trigger->ID);
    }
    else
    {
        TC_LOG_ERROR("misc", "SmartScript::OnInitialize: !WARNING! Initialized objects are NULL.");
        return;
    }

    GetScript();//load copy of script

    for (auto& mEvent : mEvents)
        InitTimer(mEvent);//calculate timers for first time use

    ProcessEventsFor(SMART_EVENT_AI_INIT);
    InstallEvents();
    ProcessEventsFor(SMART_EVENT_JUST_CREATED);
}

void SmartScript::OnMoveInLineOfSight(Unit* who)
{
    ProcessEventsFor(SMART_EVENT_OOC_LOS, who);

    if (!me)
        return;

    if (!me->getVictim())
        return;

    ProcessEventsFor(SMART_EVENT_IC_LOS, who);

}

/*
void SmartScript::UpdateAIWhileCharmed(const uint32 diff)
{
}

void SmartScript::DoAction(const int32 param)
{
}

uint32 SmartScript::GetData(uint32 id)
{
    return 0;
}

void SmartScript::SetData(uint32 id, uint32 value)
{
}

void SmartScript::SetGUID(uint64 guid, int32 id)
{
}

uint64 SmartScript::GetGUID(int32 id)
{
    return 0;
}

void SmartScript::MovepointStart(uint32 id)
{
}

void SmartScript::SetRun(bool run)
{
}

void SmartScript::SetMovePathEndAction(SMART_ACTION action)
{
}

uint32 SmartScript::DoChat(int8 id, uint64 whisperGuid)
{
    return 0;
}*/
// SmartScript end

Unit* SmartScript::DoSelectLowestHpFriendly(float range, uint32 MinHPDiff)
{
    if (!me)
        return nullptr;

    CellCoord p(Trinity::ComputeCellCoord(me->GetPositionX(), me->GetPositionY()));
    Cell cell(p);
    cell.SetNoCreate();

    Unit* unit = nullptr;

    Trinity::MostHPMissingInRange u_check(me, range, MinHPDiff);
    Trinity::UnitLastSearcher<Trinity::MostHPMissingInRange> searcher(me, unit, u_check);

    cell.Visit(p, Trinity::makeGridVisitor(searcher), *me->GetMap(), *me, range);
    return unit;
}

Unit* SmartScript::DoSelectLowestHpPercentFriendly(float range, uint32 minHpPct, uint32 maxHpPct) const
{
    if (!me)
        return nullptr;

    CellCoord p(Trinity::ComputeCellCoord(me->GetPositionX(), me->GetPositionY()));
    Cell cell(p);
    cell.SetNoCreate();

    Unit* unit = nullptr;
    Trinity::MostHPPercentMissingInRange u_check(me, range, minHpPct, maxHpPct);
    Trinity::UnitLastSearcher<Trinity::MostHPPercentMissingInRange> searcher(me, unit, u_check);
    cell.Visit(p, Trinity::makeGridVisitor(searcher), *me->GetMap(), *me, range);
    return unit;
}

void SmartScript::DoFindFriendlyCC(std::list<Creature*>& _list, float range)
{
    if (!me)
        return;

    CellCoord p(Trinity::ComputeCellCoord(me->GetPositionX(), me->GetPositionY()));
    Cell cell(p);
    cell.SetNoCreate();

    Trinity::FriendlyCCedInRange u_check(me, range);
    Trinity::CreatureListSearcher<Trinity::FriendlyCCedInRange> searcher(me, _list, u_check);

    cell.Visit(p, Trinity::makeGridVisitor(searcher), *me->GetMap(), *me, range);
}

void SmartScript::DoFindFriendlyMissingBuff(std::list<Creature*>& list, float range, uint32 spellid)
{
    if (!me)
        return;

    CellCoord p(Trinity::ComputeCellCoord(me->GetPositionX(), me->GetPositionY()));
    Cell cell(p);
    cell.SetNoCreate();

    Trinity::FriendlyMissingBuffInRange u_check(me, range, spellid);
    Trinity::CreatureListSearcher<Trinity::FriendlyMissingBuffInRange> searcher(me, list, u_check);

    cell.Visit(p, Trinity::makeGridVisitor(searcher), *me->GetMap(), *me, range);
}

Unit* SmartScript::DoFindClosestFriendlyInRange(float range)
{
    if (!me)
        return nullptr;

    Unit* unit = nullptr;
    Trinity::AnyFriendlyUnitInObjectRangeCheck u_check(me, me, range);
    Trinity::UnitLastSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> searcher(me, unit, u_check);
    Trinity::VisitNearbyObject(me, range, searcher);
    return unit;
}

void SmartScript::StoreTargetList(ObjectList* targets, uint32 id)
{
    if (!targets)
        return;
    if (mTargetStorage->find(id) != mTargetStorage->end())
    {
        // check if already stored
        if ((*mTargetStorage)[id] == targets)
            return;
        delete (*mTargetStorage)[id];
    }
    (*mTargetStorage)[id] = targets;
}

bool SmartScript::IsSmart(Creature* c)
{
    auto isSmart = [](Creature const* actor)
    {
        if (actor->GetAIName() == "SmartAI")
            return true;
        using namespace HellfireAssault;
        return actor->GetMapId() == MapId &&
            (IsCannon(actor->GetEntry(), actor->GetDBTableGUIDLow()) ||
                (actor->GetEntry() == Gate && actor->GetDBTableGUIDLow() == GateSpawn)) &&
            dynamic_cast<SmartAI const*>(actor->AI());
    };
    bool const smart = me && isSmart(me) && (!c || isSmart(c));
    if (!smart)
    TC_LOG_ERROR("sql.sql", "SmartScript: Action target Creature(entry: %u) is not using SmartAI, action skipped to prevent crash.", c ? c->GetEntry() : (me ? me->GetEntry() : 0));
    return smart;
}

bool SmartScript::IsSmartGO(GameObject* g)
{
    bool smart = true;
    if (g && g->GetAIName() != "SmartGameObjectAI")
        smart = false;
    if (!go || go->GetAIName() != "SmartGameObjectAI")
        smart = false;
    if (!smart)
    TC_LOG_ERROR("sql.sql", "SmartScript: Action target GameObject(entry: %u) is not using SmartGameObjectAI, action skipped to prevent crash.", g ? g->GetEntry() : (go ? go->GetEntry() : 0));
    return smart;
}

ObjectList* SmartScript::GetTargetList(uint32 id)
{
    auto itr = mTargetStorage->find(id);
    if (itr != mTargetStorage->end())
        return (*itr).second;
    return nullptr;
}

GameObject* SmartScript::FindGameObjectNear(WorldObject* searchObject, ObjectGuid::LowType guid) const
{
    GameObject* gameObject = nullptr;
    CellCoord p(Trinity::ComputeCellCoord(searchObject->GetPositionX(), searchObject->GetPositionY()));
    Cell cell(p);
    Trinity::GameObjectWithDbGUIDCheck goCheck(guid);
    Trinity::GameObjectSearcher<Trinity::GameObjectWithDbGUIDCheck> checker(searchObject, gameObject, goCheck);
    cell.Visit(p, Trinity::makeGridVisitor(checker), *searchObject->GetMap(), *searchObject, searchObject->GetGridActivationRange());
    return gameObject;
}

Creature* SmartScript::FindCreatureNear(WorldObject* searchObject, ObjectGuid::LowType guid) const
{
    Creature* creature = nullptr;
    CellCoord p(Trinity::ComputeCellCoord(searchObject->GetPositionX(), searchObject->GetPositionY()));
    Cell cell(p);
    Trinity::CreatureWithDbGUIDCheck target_check(guid);
    Trinity::CreatureSearcher<Trinity::CreatureWithDbGUIDCheck> checker(searchObject, creature, target_check);
    cell.Visit(p, Trinity::makeGridVisitor(checker), *searchObject->GetMap(), *searchObject, searchObject->GetGridActivationRange());
    return creature;
}

void SmartScript::SetScript9(SmartScriptHolder& e, uint32 entry)
{
    //do NOT clear mTimedActionList if it's being iterated because it will invalidate the iterator and delete
    // any SmartScriptHolder contained like the "e" parameter passed to this function
    if (isProcessingTimedActionList)
    {
        TC_LOG_ERROR("scripts.ai", "Entry " SI64FMTD " SourceType %u Event %u Action %u is trying to overwrite timed action list from a timed action, this is not allowed!.", e.entryOrGuid, e.GetScriptType(), e.GetEventType(), e.GetActionType());
        return;
    }

    mTimedActionList.clear();
    mTimedActionList = sSmartScriptMgr->GetScript(entry, SMART_SCRIPT_TYPE_TIMED_ACTIONLIST);
    if (mTimedActionList.empty())
        return;
    for (auto i = mTimedActionList.begin(); i != mTimedActionList.end(); ++i)
    {
        i->enableTimed = i == mTimedActionList.begin(); //enable processing only for the first action

        if (e.action.timedActionList.timerType == 0)
            i->event.type = SMART_EVENT_UPDATE_OOC;
        else if (e.action.timedActionList.timerType == 1)
            i->event.type = SMART_EVENT_UPDATE_IC;
        else if (e.action.timedActionList.timerType > 1)
            i->event.type = SMART_EVENT_UPDATE;

        InitTimer((*i));
    }
}

Unit* SmartScript::GetLastInvoker()
{
    return ObjectAccessor::FindUnit(mLastInvoker);
}

void SmartScript::OnCorpseUpdate(uint32 diff)
{
    // Only opted-in pending casts are serviced; spell attributes still decide
    // whether a dead caster is allowed. Never run ordinary dead-AI timers.
    UpdateLinkedCastRetries(diff);
}

void SmartScript::ResetLinkedCastRetries()
{
    mLinkedCastRetries.clear();
    mLinkedCastAttempts.clear();
    mCompletedLinkedCasts.clear();
    ++mLinkedCastRetryEpoch;
}

uint32 SmartScript::BeginLinkedCastAttempt(SmartScriptHolder const& e)
{
    if (!me || mCompletedLinkedCasts.count(std::make_tuple(me->GetGUID(), e.entryOrGuid, e.event_id)))
        return 0;
    for (auto const& attempt : mLinkedCastAttempts)
        if (attempt.epoch == mLinkedCastRetryEpoch && attempt.base == me->GetGUID() &&
            attempt.entry == e.entryOrGuid && attempt.event == e.event_id)
            return 0; // An ordinary cast can synchronously re-enter SmartAI.
    if (mLinkedCastAttempts.size() >= 16)
    {
        TC_LOG_ERROR("scripts.ai", "SmartScript: Entry %ld Event %u exceeded linked-cast attempt capacity.", e.entryOrGuid, e.event_id);
        return 0;
    }
    if (!++mNextLinkedCastTicket)
        ++mNextLinkedCastTicket;
    mLinkedCastAttempts.push_back({me->GetGUID(), e.entryOrGuid, e.event_id, mNextLinkedCastTicket, mLinkedCastRetryEpoch});
    return mNextLinkedCastTicket;
}

bool SmartScript::FinishLinkedCastAttempt(uint32 ticket, bool accepted)
{
    auto found = std::find_if(mLinkedCastAttempts.begin(), mLinkedCastAttempts.end(), [=](LinkedCastAttempt const& attempt) { return attempt.ticket == ticket; });
    if (found == mLinkedCastAttempts.end())
        return false; // Reset/initialization during the cast cancelled its tail.
    LinkedCastAttempt attempt = *found;
    mLinkedCastAttempts.erase(found);
    if (attempt.epoch != mLinkedCastRetryEpoch || !me || !me->IsInWorld() || me->IsQuestObjectExpired() || me->GetGUID() != attempt.base)
        return false;
    return !accepted || mCompletedLinkedCasts.insert(std::make_tuple(attempt.base, attempt.entry, attempt.event)).second;
}

void SmartScript::QueueLinkedCastRetry(SmartScriptHolder const& e, Unit* unit, uint32 var0, uint32 var1, bool bvar, SpellInfo const* spell, GameObject* gob)
{
    // Only explicitly opted-in LINK self casts may resume their own tail.
    // Never replay the parent event (which may already have awarded credit).
    if (!me || e.GetActionType() != SMART_ACTION_CAST || e.GetEventType() != SMART_EVENT_LINK ||
        e.GetScriptType() != SMART_SCRIPT_TYPE_CREATURE || e.GetTargetType() != SMART_TARGET_SELF ||
        !(e.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE) ||
        e.action.cast.flags != SMARTCAST_RETRY_LINK)
        return;
    if (mCompletedLinkedCasts.count(std::make_tuple(me->GetGUID(), e.entryOrGuid, e.event_id)))
        return;

    auto same = [&](LinkedCastRetry const& pending)
    {
        return pending.epoch == mLinkedCastRetryEpoch && pending.base == me->GetGUID() &&
            pending.action.entryOrGuid == e.entryOrGuid && pending.action.event_id == e.event_id;
    };
    if (mProcessingLinkedCastRetry && same(*mProcessingLinkedCastRetry))
    {
        mProcessingLinkedCastRetry->failed = true;
        return;
    }
    if (std::any_of(mLinkedCastRetries.begin(), mLinkedCastRetries.end(), same))
        return; // Repeated notifications do not extend the retry lifetime.
    if (mLinkedCastRetries.size() >= 16)
    {
        TC_LOG_ERROR("scripts.ai", "SmartScript: Entry %ld Event %u exceeded linked-cast retry capacity.", e.entryOrGuid, e.event_id);
        return;
    }

    LinkedCastRetry pending;
    pending.action = e;
    pending.base = me->GetGUID();
    pending.invoker = unit ? unit->GetGUID() : ObjectGuid::Empty;
    pending.gameObject = gob ? gob->GetGUID() : ObjectGuid::Empty;
    pending.var0 = var0;
    pending.var1 = var1;
    pending.bvar = bvar;
    pending.spell = spell ? spell->Id : 0;
    pending.epoch = mLinkedCastRetryEpoch;
    mLinkedCastRetries.push_back(std::move(pending));
}

void SmartScript::UpdateLinkedCastRetries(uint32 diff)
{
    // Casts may re-enter SmartAI, reset this script or queue a different action.
    // Iterate detached values so those operations cannot invalidate references.
    std::vector<LinkedCastRetry> active;
    active.swap(mLinkedCastRetries);
    for (auto& pending : active)
    {
        SpellInfo const* castInfo = sSpellMgr->GetSpellInfo(pending.action.action.cast.spell);
        if (pending.epoch != mLinkedCastRetryEpoch || !me || !me->IsInWorld() || !castInfo ||
            (!me->IsAlive() && !castInfo->HasAttribute(SPELL_ATTR0_CASTABLE_WHILE_DEAD)) ||
            me->IsQuestObjectExpired() || me->GetGUID() != pending.base)
            continue;
        if (diff >= pending.lifetime)
        {
            TC_LOG_WARN("scripts.ai", "SmartScript: Entry %ld Event %u linked cast %u expired without success.", pending.action.entryOrGuid, pending.action.event_id, pending.action.action.cast.spell);
            continue;
        }
        pending.lifetime -= diff;
        if (diff < pending.delay)
            pending.delay -= diff;
        else
        {
            pending.failed = false;
            pending.action.runOnce = false;
            pending.action.active = true;
            ++pending.attempts;
            mProcessingLinkedCastRetry = &pending;
            ProcessEvent(pending.action,
                pending.invoker.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, pending.invoker),
                pending.var0, pending.var1, pending.bvar,
                pending.spell ? sSpellMgr->GetSpellInfo(pending.spell) : nullptr,
                pending.gameObject.IsEmpty() ? nullptr : ObjectAccessor::GetGameObject(*me, pending.gameObject));
            mProcessingLinkedCastRetry = nullptr;
            if (!pending.failed || pending.epoch != mLinkedCastRetryEpoch)
                continue;
            if (pending.attempts >= 10)
            {
                TC_LOG_WARN("scripts.ai", "SmartScript: Entry %ld Event %u linked cast %u failed after ten retries.", pending.action.entryOrGuid, pending.action.event_id, pending.action.action.cast.spell);
                continue;
            }
            pending.delay = 500;
        }
        auto duplicate = std::find_if(mLinkedCastRetries.begin(), mLinkedCastRetries.end(), [&](LinkedCastRetry const& other)
        {
            return other.epoch == pending.epoch && other.base == pending.base &&
                other.action.entryOrGuid == pending.action.entryOrGuid && other.action.event_id == pending.action.event_id;
        });
        if (duplicate != mLinkedCastRetries.end())
            *duplicate = std::move(pending); // Keep the original deadline during re-entry.
        else if (mLinkedCastRetries.size() < 16)
            mLinkedCastRetries.push_back(std::move(pending));
        else
            TC_LOG_ERROR("scripts.ai", "SmartScript: Entry %ld Event %u exceeded linked-cast retry capacity during update.", pending.action.entryOrGuid, pending.action.event_id);
    }
}

void SmartScript::IncPhase(int32 p)
{
    if (p >= 0)
        mEventPhase += static_cast<uint32>(p);
    else
        DecPhase(abs(p));
}

void SmartScript::DecPhase(int32 p)
{
    mEventPhase -= (mEventPhase < static_cast<uint32>(p) ? static_cast<uint32>(p) - mEventPhase : static_cast<uint32>(p));
}

bool SmartScript::IsInPhase(uint32 p) const
{
    return mEventPhase > 0 && mEventPhase <= SMART_EVENT_PHASE_COUNT && ((1u << (mEventPhase - 1)) & p) != 0;
}

void SmartScript::SetPhase(uint32 p)
{
    mEventPhase = p;
}

void SmartScript::CancelPendingActions()
{
    // Explicit encounter teardown only. Ordinary OnReset keeps its historical
    // behavior. A reentrant request drains the list after the current action,
    // before another timed row, without invalidating its active iterator.
    ResetLinkedCastRetries();
    mCancelTimedActionList = isProcessingTimedActionList;
    if (!isProcessingTimedActionList)
        mTimedActionList.clear();
    mTextTimer = 0;
    mLastTextID = 0;
    mTextGUID = ObjectGuid::Empty;
    mTalkerEntry = 0;
    mUseTextTimer = false;
}

bool SmartScript::HasCompletedLinkedCast(int64 scriptEntry, uint32 eventId) const
{
    return me && mCompletedLinkedCasts.count(std::make_tuple(me->GetGUID(), scriptEntry, eventId));
}
