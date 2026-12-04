#include "ScriptMgr.h"
#include "Conversation.h"
#include "DreamgroveJourney.h"
#include "EventObject.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

// 242279 is the existing door in Sleeper's Barrow. 7.3.5 objective
// 280418 requires opening it in addition to killing Morphael.
class go_valsharah_bramble_wall : public GameObjectScript
{
public:
    go_valsharah_bramble_wall() : GameObjectScript("go_valsharah_bramble_wall") { }
    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (go->GetEntry() != 242279 || go->GetMapId() != 1220 || go->GetZoneId() != 7558)
            return false;
        if (player->GetQuestStatus(38147) != QUEST_STATUS_INCOMPLETE || !player->IsAlive() ||
            player->GetDistance(go) > 5.0f)
            return false;
        go->UseDoorOrButton(30, false, player);
        if (!player->GetQuestObjectiveData(38147, 99032))
            player->KilledMonsterCredit(99032);
        return true;
    }
};

namespace DreamgroveJourney
{
constexpr uint32 EnterDreamway = 73451, ReachDreamgrove = 101215, MeetArchdruid = 101246;
constexpr uint32 LeaveDreamway = 204983, MeetRensar = 199599;
constexpr uint32 ExitPortal = 43, Archdruid = 101195, RemulosAtCircle = 103832;
constexpr uint32 ArrivalPending = 1u, ExitPending = 2u, IntroFinished = 4u;
Position const EntryFromMoonglade{1508.42f, 1650.51f, 31.54f};
Position const EntryFromDreamwalk{1633.01f, 1582.1f, 5.76f};
Position const EscortEnd{1695.53f, 1540.60f, 2.32462f};
Position const DreamgroveArrival{4128.25f, 7309.03f, 22.1f};

struct EncounterSpawn
{
    uint32 Entry;
    Position Location;
    uint32 Defeated;
};

EncounterSpawn const Nightmare[] = {
    {Echo, {1696.52f, 1411.3f, 2.29713f}, 8u},
    {Growth, {1677.76f, 1373.92f, 3.10197f}, 16u},
    {Screecher, {1710.48f, 1353.0f, 2.0635f}, 32u},
    {NightmareBlight, {1745.15f, 1332.82f, 2.45128f}, 0u}
};
constexpr uint32 CorruptionDefeated = 8u | 16u | 32u;

bool Active(Player const& player)
{
    return player.getClass() == CLASS_DRUID && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool Has(Player const& player, uint32 entry)
{
    return player.GetQuestObjectiveData(QuestId, entry) != 0;
}

void Remember(Player& player, uint32 flags)
{
    auto& saved = player.getQuestStatus(QuestId)->SavedScriptData;
    if (saved != flags)
    {
        saved = flags;
        player.SetQuestStatus(QuestId, player.GetQuestStatus(QuestId));
    }
}

void Credit(Player& player, uint32 entry)
{
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    if (!quest || !Active(player) || Has(player, entry))
        return;
    for (auto const& objective : quest->GetObjectives())
        if (objective.ObjectID == int32(entry) && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.Amount == 1)
        {
            player.SetQuestObjectiveData(quest, &objective, 1);
            player.SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
            if (player.CanCompleteQuest(QuestId))
                player.CompleteQuest(QuestId);
            return;
        }
}

bool Near(Player const& player, Creature const* actor, float distance)
{
    return actor && actor->IsAlive() && !actor->IsDespawn() && player.InSamePhase(actor) &&
        player.IsWithinDistInMap(actor, distance) && player.IsWithinLOSInMap(actor);
}

Creature* PersonalActor(Player& player, uint32 entry, float radius, bool includeCorpse = false)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, radius);
    for (auto actor : actors)
        if ((actor->IsAlive() || (includeCorpse && actor->getDeathState() == CORPSE)) &&
            !actor->IsDespawn() && actor->HasQuestObjectScope() && actor->CanTargetQuestObject(&player))
            return actor;
    return nullptr;
}

void MaintainEncounter(Player& player, uint32 progress)
{
    for (auto const& spawn : Nightmare)
    {
        if (player.GetExactDist(&spawn.Location) > 40.f || (progress & spawn.Defeated) ||
            (!spawn.Defeated && (progress & CorruptionDefeated) != CorruptionDefeated) ||
            PersonalActor(player, spawn.Entry, 110.f, true))
            continue;

        player.SummonCreature(spawn.Entry, spawn.Location, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT,
            15 * MINUTE * IN_MILLISECONDS, 0, player.GetGUID());
    }
}

bool AtCircle(Player const& player)
{
    if (player.GetMapId() != 1220)
        return false;
    auto rensar = player.FindNearestCreature(Archdruid, 12.f);
    auto remulos = player.FindNearestCreature(RemulosAtCircle, 22.f);
    return Near(player, rensar, 12.f) && rensar->GetDBTableGUIDLow() == 340039 &&
        Near(player, remulos, 22.f) && remulos->GetDBTableGUIDLow() == 340035;
}
}

struct npc_dreamgrove_remulos : ScriptedAI
{
    npc_dreamgrove_remulos(Creature* actor) : ScriptedAI(actor) { me->SetReactState(REACT_PASSIVE); }

    void UpdateAI(uint32 diff) override
    {
        using namespace DreamgroveJourney;
        if (_wait > diff)
        {
            _wait -= diff;
            return;
        }
        _wait = 1000;
        auto source = me->ToTempSummon();
        auto player = source && source->GetSummoner() ? source->GetSummoner()->ToPlayer() : nullptr;
        if (!player || !Active(*player) || player->GetMapId() != Dreamway || me->IsQuestObjectExpired() || Has(*player, EscortGuide))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!Near(*player, me, 18.f))
        {
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE)
            {
                me->GetMotionMaster()->Clear();
                me->StopMoving();
            }
            return;
        }

        bool const introductory = !(player->getQuestStatus(QuestId)->SavedScriptData & IntroFinished);
        Position const& target = introductory ? EntryFromDreamwalk : EscortEnd;
        if (me->GetExactDist(&target) > 2.5f)
        {
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                me->GetMotionMaster()->MovePoint(1, target);
            return;
        }

        if (introductory)
        {
            if (player->GetExactDist(&target) <= 14.f)
                Remember(*player, player->getQuestStatus(QuestId)->SavedScriptData | IntroFinished);
            return;
        }

        if (player->GetExactDist(&target) <= 14.f && Has(*player, EnterDreamway))
            Credit(*player, EscortGuide);
    }

private:
    uint32 _wait = 0;
};

struct npc_dreamgrove_nightmare : ScriptedAI
{
    npc_dreamgrove_nightmare(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override { _breath = 7000; _thrash = 3000; }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!me->HasQuestObjectScope())
            return;
        auto player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !me->CanTargetQuestObject(player) || !DreamgroveJourney::Active(*player))
            damage = 0;
    }

    void JustDied(Unit* killer) override
    {
        using namespace DreamgroveJourney;
        auto player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !Active(*player) || !me->HasQuestObjectScope() || !me->CanTargetQuestObject(player))
            return;
        for (auto const& spawn : Nightmare)
            if (spawn.Entry == me->GetEntry() && spawn.Defeated)
                Remember(*player, player->getQuestStatus(QuestId)->SavedScriptData | spawn.Defeated);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (me->GetEntry() == DreamgroveJourney::NightmareBlight)
        {
            if (_breath <= diff)
            {
                DoCastSelf(208292);
                _breath = 13000;
                return;
            }
            _breath -= diff;
            if (_thrash <= diff)
            {
                DoCastSelf(3391);
                _thrash = 6000;
            }
            else
                _thrash -= diff;
        }
        DoMeleeAttackIfReady();
    }

private:
    uint32 _breath = 7000, _thrash = 3000;
};

class spell_dreamgrove_journey_transfer : public SpellScript
{
    PrepareSpellScript(spell_dreamgrove_journey_transfer);

    void RememberTransfer()
    {
        using namespace DreamgroveJourney;
        auto player = GetCaster()->ToPlayer();
        if (!player || !Active(*player) || !player->IsBeingTeleportedFar())
            return;

        auto& destination = player->GetTeleportDest();
        auto progress = player->getQuestStatus(QuestId)->SavedScriptData;
        if (destination.GetMapId() == Dreamway && !Has(*player, EnterDreamway) &&
            (destination.GetExactDist(&EntryFromMoonglade) < 2.f || destination.GetExactDist(&EntryFromDreamwalk) < 2.f))
            Remember(*player, progress | ArrivalPending);
        if (GetSpellInfo()->Id == LeaveDreamway && destination.GetMapId() == 1220 &&
            destination.GetExactDist(&DreamgroveArrival) < 2.f && Has(*player, NightmareBlight))
            Remember(*player, progress | ExitPending);
    }

    void Register() override { AfterCast += SpellCastFn(spell_dreamgrove_journey_transfer::RememberTransfer); }
};

class spell_dreamgrove_meet_rensar : public SpellScript
{
    PrepareSpellScript(spell_dreamgrove_meet_rensar);

    void Publish(SpellEffIndex effect)
    {
        using namespace DreamgroveJourney;
        auto player = GetCaster()->ToPlayer();
        if (!player || !Active(*player))
            return;
        PreventHitDefaultEffect(effect);
        if (!Has(*player, ReachDreamgrove) || Has(*player, MeetArchdruid) || !AtCircle(*player))
            return;
        auto conversation = new Conversation;
        if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
            937, player, GetSpellInfo(), player->GetPosition()))
        {
            delete conversation;
            return;
        }
        Credit(*player, MeetArchdruid);
    }

    void SuppressUnacknowledgedCredit(SpellEffIndex effect)
    {
        if (auto player = GetCaster()->ToPlayer(); player && player->GetQuestStatus(DreamgroveJourney::QuestId) == QUEST_STATUS_INCOMPLETE)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dreamgrove_meet_rensar::Publish, EFFECT_0, SPELL_EFFECT_SUMMON_CONVERSATION);
        OnEffectHitTarget += SpellEffectFn(spell_dreamgrove_meet_rensar::SuppressUnacknowledgedCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

class eventobject_dreamgrove_journey_exit : public EventObjectScript
{
public:
    eventobject_dreamgrove_journey_exit() : EventObjectScript("eventobject_dreamgrove_journey_exit") { }

    bool IsTriggerMeets(Player* player, EventObject* portal) override
    {
        using namespace DreamgroveJourney;
        if (!player || !portal || portal->GetEntry() != ExitPortal || portal->GetDBTableGUIDLow() != ExitPortal || portal->GetMapId() != Dreamway)
            return false;
        return !Active(*player) || (Has(*player, NightmareBlight) && !player->HasPendingTeleport());
    }
};

class player_dreamgrove_journey : public PlayerScript
{
public:
    player_dreamgrove_journey() : PlayerScript("player_dreamgrove_journey") { }

    void OnLogin(Player* player) override
    {
        using namespace DreamgroveJourney;
        if (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
            (!Has(*player, EnterDreamway) || !Has(*player, EscortGuide) || !Has(*player, NightmareBlight) ||
             !Has(*player, ReachDreamgrove) || !Has(*player, MeetArchdruid)))
            player->SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace DreamgroveJourney;
        if (!Active(*player) || !player->IsInWorld() || !player->IsAlive() || player->HasPendingTeleport())
            return;
        auto& progress = player->getQuestStatus(QuestId)->SavedScriptData;
        if (player->GetMapId() == Dreamway)
        {
            if ((progress & ArrivalPending) && (player->GetExactDist(&EntryFromMoonglade) < 15.f || player->GetExactDist(&EntryFromDreamwalk) < 15.f))
            {
                Credit(*player, EnterDreamway);
                if (Has(*player, EnterDreamway))
                    Remember(*player, progress & ~ArrivalPending);
            }
            if (Has(*player, EnterDreamway) && !Has(*player, EscortGuide))
            {
                bool const nearRoute = player->GetExactDist(&EntryFromMoonglade) < 45.f ||
                    player->GetExactDist(&EntryFromDreamwalk) < 80.f || player->GetExactDist(&EscortEnd) < 55.f;
                if (nearRoute && !PersonalActor(*player, EscortGuide, 180.f))
                    player->CastSpell(player, SummonEscortGuide, true);
                return;
            }
            if (Has(*player, EscortGuide) && !Has(*player, NightmareBlight))
                MaintainEncounter(*player, progress);
            return;
        }

        if (player->GetMapId() != 1220 || !Has(*player, NightmareBlight))
            return;
        if ((progress & ExitPending) && player->GetExactDist(&DreamgroveArrival) < 15.f)
        {
            Credit(*player, ReachDreamgrove);
            if (Has(*player, ReachDreamgrove))
                Remember(*player, progress & ~ExitPending);
        }
        if (!Has(*player, ReachDreamgrove) || Has(*player, MeetArchdruid))
            return;
        if (AtCircle(*player))
            player->CastSpell(player, MeetRensar, true);
    }
};

void AddSC_valsharah_quest_support()
{
    new go_valsharah_bramble_wall();
    RegisterCreatureAI(npc_dreamgrove_remulos);
    RegisterCreatureAI(npc_dreamgrove_nightmare);
    RegisterSpellScript(spell_dreamgrove_journey_transfer);
    RegisterSpellScript(spell_dreamgrove_meet_rensar);
    new eventobject_dreamgrove_journey_exit();
    new player_dreamgrove_journey();
}
