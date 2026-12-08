#include <unordered_set>

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Conversation.h"
#include "DB2Stores.h"
#include "DreamgroveJourney.h"
#include "EventObject.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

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

namespace WispInTheWillows
{
constexpr uint32 MapId = 1220, Pools = 8387, Story = 39354, Alternate = 44825;
constexpr uint32 Wisp = 110572, SourceSpawn = 25310572, Tree = 111876;
constexpr uint32 Bond = 219856, Exit = 222680, GrouperTrigger = 222684, FishFood = 222682, SummonProperties = 3054;
constexpr int8 RiderSeat = 1;
constexpr uint32 ArrivalPoint = 1;
constexpr float GrowRadius = 7.f;
Position const Landing{2554.f, 6849.f, 145.5f, 0.9f};
Position const Syndrelle{2458.42f, 6609.5f, 136.41f, 1.25315f};
std::array<uint32, 9> const SeedSpawns{287129, 287130, 287153, 287154, 287156, 287160, 287162, 287163, 287165};
std::array<uint32, 11> const GrouperSpawns{287128, 287131, 287132, 287151, 287152, 287155,
    287157, 287158, 287159, 287161, 287164};

uint32 ActiveStory(Player const& player)
{
    for (uint32 quest : {Story, Alternate})
        if (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE)
            return quest;
    return 0;
}

bool OwnsRide(TempSummon const* ride, Player const& player)
{
    return ride && ride->GetEntry() == Wisp && ride->GetMapId() == MapId &&
        ride->GetSummonerGUID() == player.GetGUID() && ride->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Bond &&
        ride->HasQuestObjectScope() && !ride->IsDespawn();
}

bool IsRide(TempSummon const* ride, Player const& player)
{
    return OwnsRide(ride, player) && ride->CanTargetQuestObject(&player);
}

bool Credit(Player& player, uint32 questId, uint32 target)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    if (!quest || ActiveStory(player) != questId)
        return false;

    for (auto const& objective : quest->GetObjectives())
        if (objective.ObjectID == int32(target) && objective.Type == QUEST_OBJECTIVE_MONSTER)
        {
            int32 const count = player.GetQuestObjectiveData(questId, target);
            if (count >= objective.Amount)
                return false;
            player.SetQuestObjectiveData(quest, &objective, count + 1);
            player.SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
            if (player.CanCompleteQuest(questId))
                player.CompleteQuest(questId);
            return true;
        }
    return false;
}

TempSummon* RiddenWisp(Player& player, bool requireActiveScope = true)
{
    Unit* ride = player.GetVehicleBase();
    auto* summon = ride ? ride->ToTempSummon() : nullptr;
    return OwnsRide(summon, player) && (!requireActiveScope || summon->CanTargetQuestObject(&player)) ? summon : nullptr;
}

void ReturnToSyndrelle(Player& player, TempSummon& ride)
{
    player.ExitVehicle(&Syndrelle);
    player.RemoveAurasDueToSpell(Bond, player.GetGUID());
    player.CastSpell(&player, Exit, true);
    ride.DespawnOrUnsummon();
}

bool CanBond(Player& player, Creature const* source)
{
    if (!source || source->GetEntry() != Wisp || source->GetDBTableGUIDLow() != SourceSpawn || source->GetMapId() != MapId ||
        !source->IsAlive() || !player.IsAlive() || !player.CanContact() || player.IsSpectator() || player.HasPendingTeleport() ||
        player.isInFlight() || player.GetVehicle() || !ActiveStory(player) || !player.InSamePhase(source) ||
        !player.IsWithinDistInMap(source, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(source))
        return false;

    for (ObjectGuid const& guid : *player.GetSummonList(Wisp))
        if (Creature* existing = player.GetMap()->GetCreature(guid); existing && IsRide(existing->ToTempSummon(), player))
            return false;
    return true;
}

uint32 SeedBit(Creature const* tree)
{
    if (!tree || tree->GetEntry() != Tree || tree->GetMapId() != MapId || tree->GetAreaId() != Pools)
        return 0;
    auto const slot = std::find(SeedSpawns.begin(), SeedSpawns.end(), tree->GetDBTableGUIDLow());
    return slot != SeedSpawns.end() ? 1u << (slot - SeedSpawns.begin()) : 0;
}
}

class vehicle_valsharah_bonded_wisp : public VehicleScript
{
public:
    vehicle_valsharah_bonded_wisp() : VehicleScript("vehicle_valsharah_bonded_wisp") { }

    void OnAddPassenger(Vehicle* vehicle, Unit* passenger, int8 seat) override
    {
        using namespace WispInTheWillows;
        auto* player = passenger->ToPlayer();
        auto* ride = vehicle->GetBase()->ToTempSummon();
        if (seat != RiderSeat || !player || !IsRide(ride, *player))
            return;

        uint32 const quest = ActiveStory(*player);
        if (!quest)
            return;
        Credit(*player, quest, Wisp);
        ride->SetCanFly(true);
        G3D::Vector3 const path[] = {{2459.f, 6614.f, 155.f}, {2500.f, 6724.f, 198.f},
            {2554.f, 6849.f, 198.f}, {Landing.GetPositionX(), Landing.GetPositionY(), Landing.GetPositionZ()}};
        ride->GetMotionMaster()->MoveSmoothFlyPath(ArrivalPoint, path, std::size(path));
    }

    void OnRemovePassenger(Vehicle* vehicle, Unit* passenger) override
    {
        using namespace WispInTheWillows;
        auto* player = passenger->ToPlayer();
        auto* ride = vehicle->GetBase()->ToTempSummon();
        if (player && OwnsRide(ride, *player))
        {
            player->RemoveAurasDueToSpell(Bond, player->GetGUID());
            ride->DespawnOrUnsummon(100);
        }
    }
};

class spell_valsharah_wisp_bond : public SpellScript
{
    PrepareSpellScript(spell_valsharah_wisp_bond);

    SpellCastResult CheckSource()
    {
        Unit* target = GetOriginalTarget();
        auto* player = GetCaster()->ToPlayer();
        return player && WispInTheWillows::CanBond(*player, target ? target->ToCreature() : nullptr) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SummonRide(SpellEffIndex index)
    {
        using namespace WispInTheWillows;
        PreventHitDefaultEffect(index);
        Unit* target = GetOriginalTarget();
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanBond(*player, target ? target->ToCreature() : nullptr))
            return;

        auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties)
            return;

        // Publish the original Wisp model and vehicle only to its accepted rider.
        auto* ride = player->GetMap()->SummonCreature(Wisp, player->GetPosition(), properties, 600000, player,
            target->GetGUID(), Bond, 0, player->GetGUID());
        if (!ride)
            return;
        // The private rider casts Grow Tree on the existing shared seedlings.
        // The Grow Tree script checks their exact spawn identities and range.
        player->BindQuestObject(ActiveStory(*player), ride, false);
        player->EnterVehicle(ride, RiderSeat, true);
        ObjectGuid const riderGuid = player->GetGUID();
        ride->AddDelayedEvent(2000, [ride, riderGuid]
        {
            auto* rider = ObjectAccessor::GetPlayer(*ride, riderGuid);
            if (rider && rider->GetVehicleBase() == ride)
                return;
            if (rider && !rider->GetVehicle())
                rider->RemoveAurasDueToSpell(Bond, riderGuid);
            ride->DespawnOrUnsummon();
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_valsharah_wisp_bond::CheckSource);
        OnEffectHit += SpellEffectFn(spell_valsharah_wisp_bond::SummonRide, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_valsharah_wisp_grow_tree : public SpellScript
{
    PrepareSpellScript(spell_valsharah_wisp_grow_tree);

    Player* GetRider() const
    {
        using namespace WispInTheWillows;
        Player* rider = GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself();
        auto* ride = rider ? RiddenWisp(*rider) : nullptr;
        if (!ride || !rider->IsAlive() || !ActiveStory(*rider) || ride->GetAreaId() != Pools || !ride->HasUnitMovementFlag(MOVEMENTFLAG_HOVER) ||
            (GetCaster() != rider && GetCaster() != ride))
            return nullptr;
        return rider;
    }

    bool CanGrow(Player& rider, WorldObject* object) const
    {
        using namespace WispInTheWillows;
        Creature* tree = object ? object->ToCreature() : nullptr;
        uint32 const bit = SeedBit(tree);
        return bit && tree->IsAlive() && !(rider.getQuestStatus(ActiveStory(rider))->SavedScriptData & bit) &&
            GetCaster()->IsWithinDistInMap(tree, GrowRadius) && GetCaster()->IsWithinLOSInMap(tree);
    }

    void SelectSeed(std::list<WorldObject*>& targets)
    {
        Player* rider = GetRider();
        targets.remove_if([&](WorldObject* object) { return !rider || !CanGrow(*rider, object); });
        if (targets.size() > 1)
        {
            targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
            targets.resize(1);
        }
    }

    void GrowSeed(SpellEffIndex)
    {
        using namespace WispInTheWillows;
        Player* rider = GetRider();
        Creature* tree = GetHitCreature();
        if (!rider || !CanGrow(*rider, tree))
            return;

        uint32 const quest = ActiveStory(*rider);
        auto& saved = rider->getQuestStatus(quest)->SavedScriptData;
        saved |= SeedBit(tree);
        if (!Credit(*rider, quest, Tree))
            saved &= ~SeedBit(tree);
        if (rider->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            if (auto* ride = RiddenWisp(*rider))
                ReturnToSyndrelle(*rider, *ride);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valsharah_wisp_grow_tree::SelectSeed, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_valsharah_wisp_grow_tree::GrowSeed, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct at_valsharah_wisp_grouper : AreaTriggerAI
{
    explicit at_valsharah_wisp_grouper(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    bool CreateUnitList(std::list<Unit*>& units) override
    {
        using namespace WispInTheWillows;
        std::list<Creature*> wisps;
        at->GetCreatureListWithEntryInGrid(wisps, Wisp, at->GetRadius());
        units.assign(wisps.begin(), wisps.end());
        return true;
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment) override
    {
        using namespace WispInTheWillows;
        Creature const* bunny = caster ? caster->ToCreature() : nullptr;
        auto* ride = target ? target->ToTempSummon() : nullptr;
        Player* rider = ride ? ride->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return at->GetSpellId() == GrouperTrigger && bunny && bunny->GetMapId() == MapId && bunny->GetAreaId() == Pools &&
            std::find(GrouperSpawns.begin(), GrouperSpawns.end(), bunny->GetDBTableGUIDLow()) != GrouperSpawns.end() &&
            rider && rider->IsAlive() && ActiveStory(*rider) && RiddenWisp(*rider) == ride &&
            ride->HasUnitMovementFlag(MOVEMENTFLAG_HOVER);
    }

    void OnUnitEnter(Unit* target) override
    {
        using namespace WispInTheWillows;
        if (!IsValidTarget(at->GetCaster(), target, AT_ACTION_MOMENT_ENTER))
            return;
        target->AddAura(FishFood, target);
        target->NearTeleportTo(Landing.GetPositionX(), Landing.GetPositionY(), Landing.GetPositionZ(), Landing.GetOrientation());
    }
};

class player_valsharah_wisp_ride : public PlayerScript
{
public:
    player_valsharah_wisp_ride() : PlayerScript("player_valsharah_wisp_ride") { }

    void OnUpdate(Player* player, uint32) override
    {
        using namespace WispInTheWillows;
        auto* ride = RiddenWisp(*player, false);
        if (!ride)
            return;

        if (!ActiveStory(*player))
            ReturnToSyndrelle(*player, *ride);
        else if (!ride->HasUnitMovementFlag(MOVEMENTFLAG_HOVER) && ride->movespline->Finalized() && ride->GetExactDist(&Landing) < 3.f)
        {
            ride->SetCanFly(false);
            ride->SetHover(true);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        using namespace WispInTheWillows;
        if (auto* ride = RiddenWisp(*player, false))
        {
            player->ExitVehicle(&Syndrelle);
            player->UpdatePosition(Syndrelle, true);
            player->RemoveAurasDueToSpell(Bond, player->GetGUID());
            ride->DespawnOrUnsummon();
        }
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
    new vehicle_valsharah_bonded_wisp();
    RegisterSpellScript(spell_valsharah_wisp_bond);
    RegisterSpellScript(spell_valsharah_wisp_grow_tree);
    RegisterAreaTriggerAI(at_valsharah_wisp_grouper);
    new player_valsharah_wisp_ride();
}
