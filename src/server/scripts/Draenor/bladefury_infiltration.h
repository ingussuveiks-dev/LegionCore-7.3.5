#ifndef SCRIPT_BLADEFURY_INFILTRATION_H
#define SCRIPT_BLADEFURY_INFILTRATION_H

#include "BladefuryInfiltration.h"
#include "CombatAI.h"
#include <mutex>

namespace BladefuryInfiltration
{
namespace
{
constexpr uint32 GuideProperties = 968;
constexpr uint32 Stealth = 32615, Assassinate = 179792, Shadowstep = 179794, Assassination = 179796;
constexpr uint32 HighAlert = 182672, Alarm = 179822, Extraction = 179868, WatchGuldan = 180013;
constexpr uint32 IntelSpawn = 25394104, HidingSpotSpawn = 25394105;
constexpr ObjectGuid::LowType FirstGuardSpawn = 326566, LastGuardSpawn = 326638;
constexpr float CoverRange = 15.0f, GuardLoadRange = 75.0f;
constexpr float FollowAngle = static_cast<float>(PET_FOLLOW_ANGLE);
Position const EntryPoint{4210.0f, 1734.0f, 133.365f};

bool IsAttempt(Player const& player)
{
    return player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.GetQuestRewardStatus(TravelQuest);
}

bool IsGrounded(Player const& player)
{
    return !player.IsFlying() && !player.isInFlight() && !player.GetVehicleBase();
}

bool IsCampGuide(Creature const& creature)
{
    return creature.GetMapId() == MapId && creature.GetDBTableGUIDLow() == KhadgarSpawn;
}

bool IsCampGuard(Creature const& creature)
{
    auto const* spawn = creature.GetCreatureData();
    return spawn && spawn->mapid == MapId && spawn->areaId == Compound &&
        spawn->guid >= FirstGuardSpawn && spawn->guid <= LastGuardSpawn;
}

bool HasObjective(Player& player, uint32 objective)
{
    return player.GetQuestObjectiveData(Quest, objective) > 0;
}

bool AtEntry(Player const& player)
{
    return player.GetExactDist2d(&EntryPoint) <= 16.0f && std::abs(player.GetPositionZ() - EntryPoint.GetPositionZ()) <= 7.0f;
}

bool CanStartCover(Player& player)
{
    if (!IsAttempt(player) || !IsGrounded(player) || player.HasPendingTeleport())
        return false;
    if (player.GetAreaId() == Compound && (AtEntry(player) || HasObjective(player, Infiltrated)))
        return true;
    auto* khadgar = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    return khadgar && khadgar->IsAlive() && player.IsWithinDistInMap(khadgar, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(khadgar);
}

bool AtObject(Player const& player, GameObject const& object, uint32 entry, uint32 spawn)
{
    return object.GetEntry() == entry && object.GetDBTableGUIDLow() == spawn && object.GetAreaId() == Compound &&
        object.IsInWorld() && object.isSpawned() && player.GetAreaId() == Compound && player.InSamePhase(&object) &&
        object.IsWithinDistInMap(&player, object.GetInteractionDistance()) && player.IsWithinLOSInMap(&object);
}

Player* ScopedOwner(Creature const& actor)
{
    auto const scope = actor.GetQuestObjectScope().lock();
    if (!scope || actor.IsQuestObjectExpired())
        return nullptr;
    auto* player = ObjectAccessor::FindPlayer(scope->Owner);
    if (!player || !player->IsInWorld() || player->GetMap() != actor.GetMap() ||
        scope->CancellationReceipt() != player->GetQuestCancellationReceipt(Quest))
        return nullptr;
    return player;
}

TempSummon* SummonActor(Player& player, uint32 entry, Position const& position, SummonPropertiesEntry const* properties,
    CreatureData const* spawn = nullptr)
{
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    auto const guid = sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate();
    Map* map = player.GetMap();
    if (!actor->Create(guid, map, player.GetPhaseMask(), entry, 0, player.GetTeam(),
        position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetCreatedBySpell(Cover);
    actor->SetHomePosition(position);
    player.BindQuestObject(Quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->InitStats(0);
    actor->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
    {
        if (properties)
            player.GetSummonList(entry)->remove(actor->GetGUID());
        return nullptr;
    }

    auto* published = actor.release();
    published->InitSummon();
    if (spawn && spawn->movementType == WAYPOINT_MOTION_TYPE)
        if (auto const* addon = sObjectMgr->GetCreatureAddon(spawn->guid); addon && addon->path_id)
            published->GetMotionMaster()->MovePath(addon->path_id, true);
    return published;
}

class BladefuryGuardAI;

class BladefuryGuideAI : public ScriptedAI
{
public:
    explicit BladefuryGuideAI(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || player != ScopedOwner(*me))
        {
            me->DespawnOrUnsummon();
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(player, 1.5f, FollowAngle);
        me->CastSpell(me, Stealth, true);
    }

    bool ProvidesCover(Player const& player) const
    {
        return IsAttempt(player) && IsGrounded(player) && player.HasAura(Cover) &&
            player.HasAura(Stealth, me->GetGUID()) && me->GetExactDist(&player) <= CoverRange;
    }

    bool HasGuard(ObjectGuid::LowType spawn) const
    {
        return _guards.find(spawn) != _guards.end();
    }

    bool CanUse(Player& player, GameObject const& object, uint32 entry, uint32 spawn) const
    {
        return ProvidesCover(player) && !player.HasPendingTeleport() && AtObject(player, object, entry, spawn) &&
            HasObjective(player, Infiltrated);
    }

    bool Watch(Player& player, GameObject const& object)
    {
        if (_movieSource || player.isWatchingMovie() || !HasObjective(player, Intel) ||
            HasObjective(player, HidingSpot) || !CanUse(player, object, HidingSpot, HidingSpotSpawn))
            return false;

        _movieSource = object.GetGUID();
        if (player.CastSpell(&player, WatchGuldan, true) != SPELL_CAST_OK || !player.isWatchingMovie())
        {
            _movieSource.Clear();
            return false;
        }
        return true;
    }

    void DoAction(int32 action) override
    {
        if (action != MovieComplete && action != MovieCanceled)
            return;
        ObjectGuid const source = _movieSource;
        _movieSource.Clear();
        if (action != MovieComplete || !source)
            return;

        auto* player = ScopedOwner(*me);
        auto* object = me->GetMap()->GetGameObject(source);
        if (!player || !object || !CanUse(*player, *object, HidingSpot, HidingSpotSpawn) ||
            !HasObjective(*player, Intel) || HasObjective(*player, HidingSpot))
            return;

        player->KillCreditGO(HidingSpot, source);
        Extract(*player);
    }

    void Extract(Player& player)
    {
        if (_extracting)
            return;
        _extracting = true;
        _movieSource.Clear();
        if (player.CastSpell(&player, Extraction, true) != SPELL_CAST_OK)
            TC_LOG_ERROR("scripts", "Bladefury infiltration: extraction cast failed for %s", player.GetGUID().ToString().c_str());
        Cleanup(&player);
    }

    void Cleanup(Player* player)
    {
        _movieSource.Clear();
        if (player)
        {
            player->RemoveAurasDueToSpell(Stealth, me->GetGUID());
            player->RemoveAurasDueToSpell(Cover, player->GetGUID());
        }
        for (auto const& [spawn, guid] : _guards)
            if (auto* guard = me->GetMap()->GetCreature(guid))
                guard->DespawnOrUnsummon();
        _guards.clear();
        me->DespawnOrUnsummon();
    }

    void WitnessDeath(Creature const& victim, Unit* killer);

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;

        auto* player = ScopedOwner(*me);
        if (!player || !IsAttempt(*player) || !player->HasAura(Cover) ||
            (!player->IsWithinDistInMap(me, 65.0f) && player->GetAreaId() != Compound))
        {
            Cleanup(player);
            return;
        }
        if (!IsGrounded(*player) && player->GetAreaId() == Compound)
        {
            Extract(*player);
            return;
        }

        bool const inCover = IsGrounded(*player) && me->GetExactDist(player) <= CoverRange && me->IsWithinLOSInMap(player);
        if (inCover)
        {
            if (auto* aura = player->GetAura(Stealth, me->GetGUID()))
                aura->SetDuration(2000);
            else
                me->AddAura(Stealth, player, nullptr, 0, 2000, 2000);
        }
        else
            player->RemoveAurasDueToSpell(Stealth, me->GetGUID());

        if (player->GetAreaId() != Compound)
            return;
        if (inCover && AtEntry(*player) && !HasObjective(*player, Infiltrated))
            player->KilledMonsterCredit(Infiltrated);
        if (!HasObjective(*player, Infiltrated))
            return;

        LoadNearbyGuards(*player);
    }

private:
    void LoadNearbyGuards(Player& player)
    {
        auto const previousCount = _guards.size();
        for (auto id = FirstGuardSpawn; id <= LastGuardSpawn; ++id)
        {
            auto const* spawn = sObjectMgr->GetCreatureData(id);
            if (!spawn || spawn->mapid != MapId || spawn->areaId != Compound || !IsGuard(spawn->id) || HasGuard(id))
                continue;
            Position const position{spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
            if (player.GetExactDist(&position) <= GuardLoadRange)
                if (auto const* guard = SummonActor(player, spawn->id, position, nullptr, spawn))
                    _guards.emplace(id, guard->GetGUID());
        }
        if (_guards.size() != previousCount)
            player.UpdateObjectVisibility(false);
    }

    uint32 _timer = 0;
    bool _extracting = false;
    ObjectGuid _movieSource;
    std::unordered_map<ObjectGuid::LowType, ObjectGuid> _guards;
};

BladefuryGuideAI* FindGuideAI(Player& player)
{
    auto* actor = FindGuide(player);
    return actor ? dynamic_cast<BladefuryGuideAI*>(actor->AI()) : nullptr;
}

class BladefurySharedGuardAI : public AggressorAI
{
public:
    explicit BladefurySharedGuardAI(Creature* creature) : AggressorAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto* unit = seer ? seer->ToUnit() : nullptr;
        auto* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        auto const* guide = player ? FindGuideAI(*player) : nullptr;
        return !guide || !guide->HasGuard(me->GetDBTableGUIDLow());
    }

    bool CanAIAttack(Unit const* target) const override { return CanBeVisibleFor(target); }
};

class BladefuryGuardAI : public AggressorAI
{
public:
    explicit BladefuryGuardAI(Creature* creature) : AggressorAI(creature) { }

    void Reset() override
    {
        AggressorAI::Reset();
        _alarmed = false;
    }

    void MoveInLineOfSight(Unit*) override { }

    void UpdateAI(uint32 diff) override
    {
        if (_scanTimer <= diff)
        {
            _scanTimer = 250;
            auto* player = ScopedOwner(*me);
            if (!_alarmed && player && IsAttempt(*player) && IsGrounded(*player) && !player->isWatchingMovie() &&
                me->IsWithinDistInMap(player, 13.0f) && me->isInFront(player) && me->IsWithinLOSInMap(player))
                RaiseAlarm(*player);
        }
        else
            _scanTimer -= diff;
        AggressorAI::UpdateAI(diff);
    }

    void RaiseAlarm(Player& player)
    {
        if (_alarmed || me->HasUnitState(UNIT_STATE_CONTROLLED) || !me->IsAlive())
            return;
        AttackStart(&player);
        me->StopMoving();
        me->SetFacingToObject(&player);
        me->CastSpell(me, HighAlert, true);
        _alarmed = me->CastSpell(me, Alarm, false) == SPELL_CAST_OK;
    }

    void JustDied(Unit* killer) override
    {
        AggressorAI::JustDied(killer);
        if (auto* player = ScopedOwner(*me))
            if (auto* guide = FindGuideAI(*player))
                guide->WitnessDeath(*me, killer);
    }

private:
    bool _alarmed = false;
    uint32 _scanTimer = 0;
};

void BladefuryGuideAI::WitnessDeath(Creature const& victim, Unit* killer)
{
    auto* player = ScopedOwner(*me);
    if (!player || !killer || (killer != me && killer->GetCharmerOrOwnerPlayerOrPlayerItself() != player))
        return;
    for (auto const& [spawn, guid] : _guards)
        if (auto* guard = me->GetMap()->GetCreature(guid); guard && guard != &victim &&
            guard->IsWithinDistInMap(&victim, 16.0f) && guard->isInFront(&victim) && guard->IsWithinLOSInMap(&victim))
            if (auto* ai = dynamic_cast<BladefuryGuardAI*>(guard->AI()))
                ai->RaiseAlarm(*player);
}

class npc_bladefury_guard : public CreatureScript
{
public:
    npc_bladefury_guard() : CreatureScript("npc_bladefury_guard") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (IsPrivateGuard(*creature))
            return new BladefuryGuardAI(creature);
        if (IsCampGuard(*creature))
            return new BladefurySharedGuardAI(creature);
        return nullptr;
    }
};

class npc_bladefury_khadgar : public CreatureScript
{
public:
    npc_bladefury_khadgar() : CreatureScript("npc_bladefury_khadgar") { }

    bool OnQuestAccept(Player* player, Creature* creature, ::Quest const* quest) override
    {
        if (quest->GetQuestId() == Quest && IsCampGuide(*creature))
            Start(*player);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (IsCampGuide(*creature))
            Start(*player);
        return false;
    }

private:
    static void Start(Player& player)
    {
        if (IsAttempt(player) && IsGrounded(player) && !FindGuide(player))
            player.CastSpell(&player, Cover, true);
    }
};

struct npc_bladefury_recruit_garona : ScriptedAI
{
    explicit npc_bladefury_recruit_garona(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (!IsRecruiter(me->GetMapId(), me->GetEntry(), me->GetDBTableGUIDLow()))
            return true;
        auto* player = seer ? seer->ToPlayer() : nullptr;
        return player && player->GetQuestRewardStatus(Quest) && !player->GetQuestRewardStatus(GaronaRecruitQuest);
    }
};

class player_bladefury_infiltration : public PlayerScript
{
public:
    player_bladefury_infiltration() : PlayerScript("player_bladefury_infiltration") { }

    void OnLogin(Player* player) override { RestoreGaronaRecruitment(*player); }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != MapId)
        {
            player->RemoveAurasDueToSpell(Cover, player->GetGUID());
            ClearRecovery(*player);
        }
    }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->HasAura(Cover, player->GetGUID()))
        {
            if (!FindGuide(*player))
                player->RemoveAurasDueToSpell(Cover, player->GetGUID());
            else if (player->GetCurrentAreaID() == Compound)
                return;
        }

        if (!IsAttempt(*player))
            return;

        // Moving between areas in Talador does not always dispatch OnUpdateZone.
        // Wait for the cached area used by the native spell to agree with the position.
        if (player->GetCurrentAreaID() != Compound || player->GetAreaId() != Compound)
        {
            ClearRecovery(*player);
            return;
        }
        if (!IsGrounded(*player) || !player->CanContact() || player->HasPendingTeleport() || player->isWatchingMovie() ||
            (!AtEntry(*player) && !HasObjective(*player, Infiltrated)) || FindGuide(*player))
            return;

        auto const attempt = player->GetQuestCancellationReceipt(Quest);
        if (!attempt)
            return;
        {
            std::lock_guard lock(_recoveryLock);
            auto& previous = _recoveredAtVisit[player->GetGUID()];
            if (previous.lock() == attempt)
                return;
            previous = attempt;
        }

        if (SpellCastResult const cast = player->CastSpell(player, Cover, true); cast != SPELL_CAST_OK)
            TC_LOG_WARN("quest", "Bladefury infiltration: cover recovery cast failed for %s with result %u",
                player->GetGUID().ToString().c_str(), unsigned(cast));
    }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* guide = FindGuideAI(*player))
            guide->Cleanup(player);
        ClearRecovery(*player);
    }

private:
    void ClearRecovery(Player const& player)
    {
        std::lock_guard lock(_recoveryLock);
        _recoveredAtVisit.erase(player.GetGUID());
    }

    std::mutex _recoveryLock;
    std::unordered_map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> _recoveredAtVisit;
};

class spell_bladefury_cover : public SpellScript
{
    PrepareSpellScript(spell_bladefury_cover);

    void Publish(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanStartCover(*player) || FindGuide(*player))
            return;

        auto const* properties = sSummonPropertiesStore.LookupEntry(GuideProperties);
        if (!properties || !SummonActor(*player, Garona, player->GetPosition(), properties))
            TC_LOG_ERROR("scripts", "Bladefury infiltration: Garona publication failed for %s", player->GetGUID().ToString().c_str());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_bladefury_cover::Publish, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_bladefury_assassinate : public SpellScript
{
    PrepareSpellScript(spell_bladefury_assassinate);

    static BladefuryGuideAI* CanAssassinate(Player* player, Creature* target)
    {
        if (!player || !target || !target->IsAlive() || !IsPrivateGuard(*target) || ScopedOwner(*target) != player ||
            player->GetAreaId() != Compound || player->isWatchingMovie() || player->GetExactDist(target) > 30.0f ||
            !player->IsWithinLOSInMap(target))
            return nullptr;
        auto* guide = FindGuideAI(*player);
        return guide && guide->ProvidesCover(*player) ? guide : nullptr;
    }

    SpellCastResult CheckTarget()
    {
        auto* unit = GetExplTargetUnit();
        return CanAssassinate(GetCaster()->ToPlayer(), unit ? unit->ToCreature() : nullptr) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Strike(SpellEffIndex)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* unit = GetHitUnit();
        auto* guard = unit ? unit->ToCreature() : nullptr;
        if (!CanAssassinate(player, guard))
            return;

        if (auto* garona = FindGuide(*player))
        {
            garona->CastSpell(guard, Shadowstep, true);
            garona->CastSpell(guard, Assassination, true);
            garona->GetMotionMaster()->MoveFollow(player, 1.5f, FollowAngle);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_bladefury_assassinate::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_bladefury_assassinate::Strike, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_bladefury_alarm : public SpellScript
{
    PrepareSpellScript(spell_bladefury_alarm);

    void SelectGuard(std::list<WorldObject*>& targets)
    {
        auto* guard = GetCaster()->ToCreature();
        if (!guard || !IsPrivateGuard(*guard))
            return;
        targets.clear();
        targets.push_back(guard);
    }

    void Finish()
    {
        auto* guard = GetCaster()->ToCreature();
        if (!guard || !IsPrivateGuard(*guard) || !guard->IsAlive())
            return;

        auto* player = ScopedOwner(*guard);
        if (player && IsAttempt(*player) && player->GetAreaId() == Compound && !player->isWatchingMovie())
            if (auto* guide = FindGuideAI(*player))
                guide->Extract(*player);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bladefury_alarm::SelectGuard, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_bladefury_alarm::Finish);
    }
};

struct go_bladefury_infiltration : GameObjectAI
{
    explicit go_bladefury_infiltration(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        auto* guide = FindGuideAI(*player);
        if (!guide || player->isWatchingMovie())
            return true;
        if (go->GetEntry() == Intel)
            return !guide->CanUse(*player, *go, Intel, IntelSpawn);
        guide->Watch(*player, *go);
        return true;
    }

    bool GossipHello(Player* player, bool) override
    {
        if (player->GetUnitBeingMoved() == player && player->CanContact() && !player->IsSpectator())
            go->Use(player);
        return true;
    }
};
}

void AddSC_bladefury_infiltration()
{
    new npc_bladefury_khadgar();
    new npc_bladefury_guard();
    RegisterCreatureAI(BladefuryGuideAI);
    RegisterGameObjectAI(go_bladefury_infiltration);
    RegisterSpellScript(spell_bladefury_cover);
    RegisterSpellScript(spell_bladefury_assassinate);
    RegisterSpellScript(spell_bladefury_alarm);
    new player_bladefury_infiltration();
}

void AddSC_bladefury_garona_recruitment()
{
    RegisterCreatureAI(npc_bladefury_recruit_garona);
}
}

#endif
