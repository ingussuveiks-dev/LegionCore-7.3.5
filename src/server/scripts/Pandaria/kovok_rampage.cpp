#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "KovokRampage.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "World.h"
#include "XarilBombingRun.h"

namespace
{
using namespace KovokRampage;
constexpr uint64 MountSpawn = 372219;
constexpr uint32 RideProperties = 3311, VehicleRecord = 206, Lifetime = 720000;
constexpr uint32 Klaxxi = 1337, Revered = 21000;
constexpr uint32 SpawnInterval = 18000, UpdateInterval = 1000;
constexpr float ScarRadius = 195.0f;
constexpr size_t PackSize = 12;
Position const RideStart{-62.04f,3418.06f,104.078f,1.57f};
Position const KlaxxiVess{139.707f,3235.76f,212.406f,1.04366f};

// The original daily covers the hollow west of Klaxxi'vess. The
// formations follow the walkable portion of the Scar around the mount.
std::array<Position, 7> const Packs{{
    {-60,3440,107}, {-83,3452,111}, {-73,3473,113}, {-88,3495,113},
    {-72,3515,115}, {-91,3536,113}, {-77,3555,119}
}};

bool CanRide(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.isInFlight();
}

TempSummon* Publish(Player& player, uint32 entry, Position const& position, Creature* ride = nullptr)
{
    bool const isMount = !ride;
    auto const* properties = isMount ? sSummonPropertiesStore.LookupEntry(RideProperties) : nullptr;
    if (isMount && !properties)
        return nullptr;
    auto* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, isMount ? &player : nullptr, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, isMount ? VehicleRecord : 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    player.BindQuestObject(QuestId, actor.get(), !isMount);
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    if (isMount)
    {
        actor->setFaction(player.getFaction());
        actor->SetReactState(REACT_PASSIVE);
        actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, Summon);
        actor->setActive(true);
    }
    else
    {
        actor->setFaction(14);
        actor->SetReactState(REACT_AGGRESSIVE);
        actor->SetCreatorGUID(ride->GetGUID());
    }
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto* published = actor.release();
    published->InitSummon();
    return published;
}

class condition_klaxxi_vehicle_daily : public ConditionScript
{
public:
    condition_klaxxi_vehicle_daily() : ConditionScript("condition_klaxxi_vehicle_daily") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* object = source.mConditionTargets[0];
        auto* player = object ? object->ToPlayer() : nullptr;
        if (!player)
            return false;
        uint32 const quest = condition->SourceEntry;
        uint32 const other = quest == QuestId ? XarilBombingRun::Daily : QuestId;
        if (player->IsActiveQuest(quest))
            return true;
        if (player->IsActiveQuest(other) || player->IsQuestDailyRewarded(other))
            return false;
        time_t const reset = sWorld->GetNextDailyQuestsResetTime();
        uint32 const day = uint32((reset ? reset : GameTime::GetGameTime()) / DAY);
        bool const darkSkiesAvailable = player->GetQuestRewardStatus(XarilBombingRun::Story) &&
            player->GetReputationMgr().GetReputation(Klaxxi) >= Revered;
        return quest == OfferedDaily(day, darkSkiesAvailable);
    }
};

class npc_kovok_rampage : public ScriptedAI
{
public:
    explicit npc_kovok_rampage(Creature* actor) : ScriptedAI(actor) { }

    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        return summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    void DoAction(int32 action) override
    {
        if (IsRide(me) && action == RecoverRider)
            Dismount(Owner(), false);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_ended || !IsRide(me))
            return;
        auto* owner = Owner();
        bool const seated = owner && owner->GetVehicleBase() == me;
        _elapsed += diff;
        if (!_boarded)
        {
            if (seated)
            {
                _boarded = true;
                me->SetPhaseId(owner->GetPhases(), false);
                owner->TalkedToCreature(Kovok, ObjectGuid::Create<HighGuid::Creature>(MapId,Kovok,MountSpawn));
                Replenish(*owner, 0);
            }
            else if (_elapsed >= 4000)
                Dismount(owner, false);
            return;
        }
        if (!seated || !CanRide(*owner) || me->IsQuestObjectExpired() || _elapsed >= Lifetime - 2000 ||
            me->GetZoneId() != ZoneId || me->GetExactDist2d(&RideStart) > ScarRadius)
        {
            Dismount(owner, false);
            return;
        }
        if (owner->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && owner->GetQuestObjectiveData(QuestId, Mantid) >= Required)
        {
            Dismount(owner, true);
            return;
        }
        if (_spawnUpdate <= diff)
        {
            _spawnUpdate = UpdateInterval;
            Replenish(*owner, UpdateInterval);
        }
        else
            _spawnUpdate -= diff;
    }

    void JustDied(Unit*) override
    {
        if (IsRide(me))
            Dismount(Owner(), false);
    }

private:
    struct Target
    {
        ObjectGuid Guid;
        uint32 Respawn = 0;
    };

    void Replenish(Player& player, uint32 diff)
    {
        if (player.GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return;
        auto* map = me->GetMap();
        for (size_t pack = 0; pack < Packs.size(); ++pack)
            for (size_t slot = 0; slot < PackSize; ++slot)
            {
                Target& target = _targets[pack][slot];
                auto* enemy = target.Guid ? map->GetCreature(target.Guid) : nullptr;
                if (enemy && enemy->IsAlive())
                    continue;
                if (target.Guid)
                {
                    if (enemy)
                        enemy->DespawnOrUnsummon();
                    target.Guid.Clear();
                    target.Respawn = SpawnInterval;
                }
                if (target.Respawn > diff)
                {
                    target.Respawn -= diff;
                    continue;
                }
                auto const& site = Packs[pack];
                float const x = site.GetPositionX() + 4.0f * int32(slot % 4) - 6.0f;
                float const y = site.GetPositionY() + 4.0f * int32(slot / 4) - 4.0f;
                map->LoadGrid(x, y);
                float const floor = map->GetHeight(x, y, site.GetPositionZ() + 8.0f, true, 30.0f);
                if (floor != INVALID_HEIGHT && std::abs(floor - site.GetPositionZ()) < 9.0f)
                    if (auto* actor = Publish(player, Enemies[(slot + pack) % Enemies.size()], Position{x,y,floor}, me))
                        target.Guid = actor->GetGUID();
                target.Respawn = SpawnInterval;
            }
    }

    void Dismount(Player* player, bool complete)
    {
        if (_ended)
            return;
        _ended = true;
        if (player)
        {
            Position const& destination = complete ? KlaxxiVess : RideStart;
            if (player->GetVehicleBase() == me)
                player->ExitVehicle(&destination);
            player->RemoveAurasDueToSpell(Summon);
            if (CanRide(*player) && player->GetExactDist(destination) > 2.0f)
                player->NearTeleportTo(destination);
        }
        for (auto const& pack : _targets)
            for (auto const& target : pack)
                if (auto* enemy = me->GetMap()->GetCreature(target.Guid))
                    enemy->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<std::array<Target, PackSize>, Packs.size()> _targets;
    uint32 _elapsed = 0;
    uint32 _spawnUpdate = UpdateInterval;
    bool _boarded = false;
    bool _ended = false;
};

class spell_kovok_rampage_mount : public SpellScript
{
    PrepareSpellScript(spell_kovok_rampage_mount);

    void Launch(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanRide(*player) || player->GetVehicle() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return;
        auto* source = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId,Kovok,MountSpawn));
        if (!source || !source->IsAlive() || !player->InSamePhase(source) || !player->canSeeOrDetect(source) ||
            !player->IsWithinDistInMap(source, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(source))
            return;
        for (auto const& guid : *player->GetSummonList(Destroyer))
            if (auto* existing = player->GetMap()->GetCreature(guid); IsRide(existing) &&
                !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return;
        if (auto* ride = Publish(*player, Destroyer, RideStart))
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, ride, true);
    }

    void Register() override { OnEffectHit += SpellEffectFn(spell_kovok_rampage_mount::Launch, EFFECT_0, SPELL_EFFECT_SUMMON); }
};

Creature* ControlledKovok(Unit& caster)
{
    auto* player = caster.ToPlayer();
    auto* ride = player ? player->GetVehicleCreatureBase() : caster.ToCreature();
    return IsRide(ride) ? ride : nullptr;
}

void FilterPack(Unit& caster, std::list<WorldObject*>& targets)
{
    auto* ride = ControlledKovok(caster);
    if (!ride)
        return;
    auto const scope = ride->GetQuestObjectScope().lock();
    targets.remove_if([ride, &scope](WorldObject* target) {
        auto* enemy = target->ToCreature();
        return !enemy || !enemy->IsAlive() || enemy->IsQuestObjectExpired() || !IsPrivateTarget(*enemy) ||
            enemy->GetCreatorGUID() != ride->GetGUID() || enemy->GetQuestObjectScope().lock() != scope;
    });
}

class spell_kovok_poison : public SpellScript
{
    PrepareSpellScript(spell_kovok_poison);
    void Filter(std::list<WorldObject*>& targets) { FilterPack(*GetCaster(), targets); }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_poison::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_poison::Filter, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_kovok_slam : public SpellScript
{
    PrepareSpellScript(spell_kovok_slam);
    void Filter(std::list<WorldObject*>& targets) { FilterPack(*GetCaster(), targets); }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_slam::Filter, EFFECT_0, TARGET_UNIT_CONE_ENEMY_110);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_slam::Filter, EFFECT_1, TARGET_UNIT_CONE_ENEMY_110);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_slam::Filter, EFFECT_2, TARGET_UNIT_CONE_ENEMY_110);
    }
};

class spell_kovok_slice : public SpellScript
{
    PrepareSpellScript(spell_kovok_slice);
    void Filter(std::list<WorldObject*>& targets) { FilterPack(*GetCaster(), targets); }

    void ScaleDamage()
    {
        auto* ride = ControlledKovok(*GetCaster());
        auto* target = GetHitCreature();
        if (!ride || !target || target->GetCreatorGUID() != ride->GetGUID() || !IsPrivateTarget(*target))
            return;

        // The native weapon effect uses ordinary level-90 vehicle damage. The
        // quest's Slice cleaves infantry in one or two strikes even with
        // Legion-scaled target health. Preserve the native damage roll and cone.
        SetHitDamage(int32(std::min<int64>(int64(GetHitDamage()) * 10, std::numeric_limits<int32>::max())));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_slice::Filter, EFFECT_0, TARGET_UNIT_CONE_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kovok_slice::Filter, EFFECT_1, TARGET_UNIT_CONE_ENEMY_24);
        OnHit += SpellHitFn(spell_kovok_slice::ScaleDamage);
    }
};

class player_kovok_rampage : public PlayerScript
{
public:
    player_kovok_rampage() : PlayerScript("player_kovok_rampage") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* ride = player->GetVehicleCreatureBase(); IsRide(ride))
            if (auto* pilot = ride->GetDisabledAI() ? ride->GetDisabledAI() : ride->AI())
                pilot->DoAction(RecoverRider);
    }
};
}

void AddSC_kovok_rampage()
{
    new condition_klaxxi_vehicle_daily();
    RegisterCreatureAI(npc_kovok_rampage);
    RegisterSpellScript(spell_kovok_rampage_mount);
    RegisterSpellScript(spell_kovok_poison);
    RegisterSpellScript(spell_kovok_slam);
    RegisterSpellScript(spell_kovok_slice);
    new player_kovok_rampage();
}
