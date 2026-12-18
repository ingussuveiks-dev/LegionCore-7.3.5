#include "BurlapGrind.h"
#include "DB2Stores.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using namespace BurlapGrind;

constexpr uint32 KafaFlask = 81183;
constexpr uint32 Snack = 117671;
constexpr uint32 SnackStun = 117672;
constexpr uint32 SnackBoard = 117674;
constexpr uint32 HeavyHanded = 117675;
constexpr uint32 OfferFlaskText = 60198;
constexpr uint32 GossipText = 60587;
constexpr uint32 RideOption = GOSSIP_ACTION_INFO_DEF + 1;
constexpr uint32 SpawnInterval = 1800;
constexpr uint32 SnackPending = 1;

Position const TrailStart{2757.11f, 2092.88f, 599.463f};
std::array<Position, 7> const TrailSites{{
    {2740.0f,2052.0f,595.138f}, {2725.0f,1978.0f,606.293f}, {2782.0f,1974.0f,607.993f},
    {2817.0f,1930.0f,623.364f}, {2890.0f,1950.0f,635.907f}, {2742.0f,1870.0f,631.683f},
    {2826.0f,1835.0f,640.0f}
}};

uint32 ActiveQuest(Player const& player)
{
    if (player.GetQuestStatus(FirstQuest) == QUEST_STATUS_INCOMPLETE)
        return FirstQuest;
    return player.GetQuestStatus(DailyQuest) == QUEST_STATUS_INCOMPLETE ? DailyQuest : 0;
}

Player* Summoner(Creature& actor)
{
    auto* summon = actor.ToTempSummon();
    return summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
}

Player* Rider(Unit* actor, bool requireIncomplete = true)
{
    auto* kota = actor ? actor->ToCreature() : nullptr;
    if (!IsRide(kota) || kota->IsDespawn() || kota->IsQuestObjectExpired() || !kota->GetVehicleKit())
        return nullptr;

    auto* player = Summoner(*kota);
    if (!player || !player->IsAlive() || player->GetVehicleBase() != kota ||
        kota->GetVehicleKit()->GetPassenger(0) != player || !player->HasAura(BeginRide))
        return nullptr;

    auto const status = player->GetQuestStatus(kota->GetCustomData());
    return status == QUEST_STATUS_INCOMPLETE || (!requireIncomplete && status == QUEST_STATUS_COMPLETE) ? player : nullptr;
}

bool IsRideTarget(Creature const* target, Unit* actor)
{
    return target && target->IsAlive() && IsPersonalTarget(*target) && !target->IsQuestObjectExpired() &&
        Rider(actor) && target->GetQuestObjectScope().lock() == actor->GetQuestObjectScope().lock();
}

Creature* CampAnimal(Player& player)
{
    return player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Kota, CampKota));
}

bool CanBoard(Player& player, Creature const& source)
{
    uint32 const quest = ActiveQuest(player);
    return source.GetEntry() == Kota && source.GetDBTableGUIDLow() == CampKota && source.GetMapId() == MapId &&
        player.IsAlive() && source.IsAlive() && !player.GetVehicle() && !player.GetVehicleKit() && !player.isInFlight() &&
        quest && (quest != FirstQuest || player.HasItemCount(KafaFlask)) &&
        player.IsWithinDistInMap(&source, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&source) && player.canSeeOrDetect(&source);
}

TempSummon* MakeParticipant(Player& player, uint32 quest, uint32 entry, Position const& position)
{
    uint32 const propertiesId = entry == KotaVehicle ? 1162 : 719;
    auto const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    auto phases = player.GetPhases();
    phases.insert(RidePhase);
    actor->SetPhaseId(phases, false);
    actor->SetHomePosition(position);
    actor->SetCustomData(quest);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, BeginRide);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->setActive(true);
    if (entry == KotaVehicle)
    {
        actor->SetCreatorGUID(player.GetGUID());
        actor->setFaction(player.getFaction());
    }
    actor->InitStats(180000);
    actor->SetTempSummonType(entry == KotaVehicle ? TEMPSUMMON_MANUAL_DESPAWN : TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* result = actor.release();
    result->InitSummon();
    return result;
}

class npc_burlap_camp_kota : public CreatureScript
{
public:
    npc_burlap_camp_kota() : CreatureScript("npc_burlap_camp_kota") { }

    bool OnGossipHello(Player* player, Creature* npc) override
    {
        if (!CanBoard(*player, *npc))
            return false;

        player->PrepareGossipMenu(npc, GossipText, false);
        auto const* feed = sBroadcastTextStore.LookupEntry(OfferFlaskText);
        std::string option = "Ride Kota Kon";
        if (ActiveQuest(*player) == FirstQuest && feed)
            option = DB2Manager::GetBroadcastTextValue(feed, player->GetSession()->GetSessionDbLocaleIndex(), player->getGender());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, option, GOSSIP_SENDER_MAIN, RideOption);
        player->PlayerTalkClass->SendGossipMenu(GossipText, npc->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* npc, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != RideOption)
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        if (CanBoard(*player, *npc))
            player->CastSpell(player, BeginRide, true);
        return true;
    }
};

struct TrailHozen
{
    ObjectGuid Guid;
    uint32 Rearm = 0;
};

class BurlapKotaAI : public ScriptedAI
{
public:
    explicit BurlapKotaAI(Creature* actor) : ScriptedAI(actor) { }

    void SetGUID(ObjectGuid const& target, int32) override
    {
        if (!_prey)
        {
            _prey = target;
            _preyTimeout = 1800;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        return type == SnackPending && _prey ? 1 : 0;
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (me->IsDespawn())
            return;

        auto* player = Rider(me, false);
        if (!player)
        {
            if (!_boarded && diff < _joinTimeout)
            {
                _joinTimeout -= diff;
                return;
            }
            EndRide();
            return;
        }

        if (!_boarded)
        {
            _boarded = true;
            me->CastSpell(me, HeavyHanded, true);
            if (auto* camp = CampAnimal(*player))
            {
                camp->AddToHideList(player->GetGUID());
                player->UpdateVisibilityOf(camp);
            }
        }

        if (!Rider(me))
            return;

        ProcessSnack(diff);
        if (diff < _spawnUpdate)
        {
            _spawnUpdate -= diff;
            return;
        }

        _spawnUpdate = SpawnInterval;
        if (me->GetExactDist2d(TrailStart) < 34.0f)
            return;
        for (size_t pack = 0; pack < TrailSites.size(); ++pack)
            if (me->GetExactDist2d(TrailSites[pack]) < 58.0f)
                SpawnPack(*player, pack);
    }

    void DoAction(int32 action) override
    {
        if (action == EndRideAction)
            EndRide();
    }

private:
    void ProcessSnack(uint32 diff)
    {
        if (!_prey)
            return;

        auto* target = me->GetMap()->GetCreature(_prey);
        if (IsRideTarget(target, me) && me->GetVehicleKit()->GetPassenger(1) == target)
        {
            me->CastSpell(target, SnackStun, true);
            _prey.Clear();
        }
        else if (diff >= _preyTimeout)
            _prey.Clear();
        else
            _preyTimeout -= diff;
    }

    void SpawnPack(Player& player, size_t pack)
    {
        Position const& center = TrailSites[pack];
        for (size_t slot = 0; slot < Hozen.size(); ++slot)
        {
            TrailHozen& target = _packs[pack][slot];
            if (auto* creature = me->GetMap()->GetCreature(target.Guid); creature && creature->IsAlive() && !creature->IsDespawn())
                continue;
            if (target.Rearm > SpawnInterval)
            {
                target.Rearm -= SpawnInterval;
                continue;
            }
            float const angle = float(slot) * 2.0f * float(M_PI) / float(Hozen.size());
            float const x = center.GetPositionX() + std::cos(angle) * 10.0f;
            float const y = center.GetPositionY() + std::sin(angle) * 10.0f;
            me->GetMap()->LoadGrid(x, y);
            float const height = me->GetMap()->GetHeight(x, y, center.GetPositionZ() + 14.0f, true, 28.0f);
            if (height == INVALID_HEIGHT)
                continue;
            if (auto* hozen = MakeParticipant(player, me->GetCustomData(), Hozen[slot], Position{x,y,height,angle}))
            {
                target.Guid = hozen->GetGUID();
                target.Rearm = 18000;
            }
        }
    }

    void EndRide()
    {
        if (_ended)
            return;
        _ended = true;
        if (auto* player = Summoner(*me))
        {
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            if (auto* camp = CampAnimal(*player))
            {
                camp->RemoveFromHideList(player->GetGUID());
                player->UpdateVisibilityOf(camp);
            }
            player->RemoveAurasDueToSpell(BeginRide);
        }
        for (auto const& pack : _packs)
            for (auto const& target : pack)
                if (auto* enemy = me->GetMap()->GetCreature(target.Guid))
                    enemy->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<std::array<TrailHozen, Hozen.size()>, TrailSites.size()> _packs{};
    ObjectGuid _prey;
    uint32 _preyTimeout = 0;
    uint32 _joinTimeout = 4000;
    uint32 _spawnUpdate = 1;
    bool _boarded = false;
    bool _ended = false;
};

class BurlapHozenAI : public ScriptedAI
{
public:
    explicit BurlapHozenAI(Creature* actor) : ScriptedAI(actor) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!IsRideTarget(me, attacker))
            damage = 0;
    }

    void MoveInLineOfSight(Unit* actor) override
    {
        if (!me->getVictim() && IsRideTarget(me, actor) && me->IsWithinDistInMap(actor, 15.0f) && me->IsWithinLOSInMap(actor))
            AttackStart(actor);
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = Summoner(*me);
        if (!player || !IsRideTarget(me, player->GetVehicleBase()))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (me->GetVehicle() || !UpdateVictim())
            return;

        if (_nextAttack <= diff)
        {
            if (me->GetEntry() == 60752)
                DoCastVictim(9532);
            else if (me->GetEntry() == 60745 || me->GetEntry() == 60746)
                DoCastVictim(114249);
            _nextAttack = 4200;
        }
        else
            _nextAttack -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _nextAttack = 1200;
};

class npc_burlap_kota_vehicle : public CreatureScript
{
public:
    npc_burlap_kota_vehicle() : CreatureScript("npc_burlap_kota_vehicle") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (IsRide(actor))
            return new BurlapKotaAI(actor);
        return new ScriptedAI(actor);
    }
};

class npc_burlap_hozen : public CreatureScript
{
public:
    npc_burlap_hozen() : CreatureScript("npc_burlap_hozen") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (IsPersonalTarget(*actor))
            return new BurlapHozenAI(actor);
        return new ScriptedAI(actor);
    }
};

class player_burlap_grind : public PlayerScript
{
public:
    player_burlap_grind() : PlayerScript("player_burlap_grind") { }

    void OnLogin(Player* player) override
    {
        if (!IsRide(player->GetVehicleCreatureBase()))
            player->RemoveAurasDueToSpell(BeginRide);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* kota = player->GetVehicleCreatureBase(); IsRide(kota) && kota->GetCreatorGUID() == player->GetGUID())
            if (auto* ai = kota->GetDisabledAI() ? kota->GetDisabledAI() : kota->AI())
                ai->DoAction(EndRideAction);
    }
};

class spell_burlap_begin_ride : public SpellScript
{
    PrepareSpellScript(spell_burlap_begin_ride);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || player->GetMapId() != MapId)
            return SPELL_FAILED_BAD_TARGETS;
        auto* camp = CampAnimal(*player);
        if (!camp || !CanBoard(*player, *camp))
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& guid : *player->GetSummonList(KotaVehicle))
            if (auto* actor = player->GetMap()->GetCreature(guid); IsRide(actor) && !actor->IsDespawn() && !actor->IsQuestObjectExpired())
                return SPELL_FAILED_ALREADY_HAVE_SUMMON;
        return SPELL_CAST_OK;
    }

    void Mount(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        if (Check() != SPELL_CAST_OK)
            return;
        if (auto* kota = MakeParticipant(*player, ActiveQuest(*player), KotaVehicle, player->GetPosition()))
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, kota, true);
        else
            player->RemoveAurasDueToSpell(BeginRide);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_burlap_begin_ride::Check);
        OnEffectHit += SpellEffectFn(spell_burlap_begin_ride::Mount, EFFECT_1, SPELL_EFFECT_SUMMON);
    }
};

void FilterBurlapTargets(Unit* caster, std::list<WorldObject*>& targets)
{
    if (!IsRide(caster->ToCreature()))
        return;
    targets.remove_if([caster](WorldObject const* target) { return !IsRideTarget(target->ToCreature(), caster); });
}

class spell_burlap_leap_impact : public SpellScript
{
    PrepareSpellScript(spell_burlap_leap_impact);

    void Filter(std::list<WorldObject*>& targets) { FilterBurlapTargets(GetCaster(), targets); }

    void ResetSnack()
    {
        if (auto* player = Rider(GetCaster()))
        {
            GetCaster()->ToCreature()->RemoveCreatureSpellCooldown(Snack);
            player->RemoveSpellCooldown(Snack, true);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_leap_impact::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_burlap_leap_impact::ResetSnack);
    }
};

class spell_burlap_headbutt : public SpellScript
{
    PrepareSpellScript(spell_burlap_headbutt);

    void Filter(std::list<WorldObject*>& targets) { FilterBurlapTargets(GetCaster(), targets); }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_headbutt::Filter, EFFECT_0, TARGET_UNIT_CONE_ENEMY_110);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_headbutt::Filter, EFFECT_1, TARGET_UNIT_CONE_ENEMY_110);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_headbutt::Filter, EFFECT_2, TARGET_UNIT_CONE_ENEMY_110);
    }
};

class spell_burlap_heavy_handed : public SpellScript
{
    PrepareSpellScript(spell_burlap_heavy_handed);

    void Filter(std::list<WorldObject*>& targets) { FilterBurlapTargets(GetCaster(), targets); }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_heavy_handed::Filter, EFFECT_0, TARGET_UNIT_CONE_ENEMY_110);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_burlap_heavy_handed::Filter, EFFECT_1, TARGET_UNIT_CONE_ENEMY_110);
    }
};

class spell_burlap_snack : public SpellScript
{
    PrepareSpellScript(spell_burlap_snack);

    Creature* FindPrey() const
    {
        auto* kota = GetCaster();
        auto* player = Rider(kota);
        if (!player || kota->GetVehicleKit()->GetPassenger(1))
            return nullptr;
        auto* vehicle = kota->ToCreature();
        auto* ai = vehicle->GetDisabledAI() ? vehicle->GetDisabledAI() : vehicle->AI();
        if (!ai || ai->GetData(SnackPending))
            return nullptr;
        Creature* closest = nullptr;
        float distance = 15.0f;
        for (uint32 entry : Hozen)
            for (auto const& guid : *player->GetSummonList(entry))
                if (auto* target = player->GetMap()->GetCreature(guid); IsRideTarget(target, kota) &&
                    target->GetExactDist(*kota) < distance && kota->IsWithinLOSInMap(target))
                {
                    distance = target->GetExactDist(*kota);
                    closest = target;
                }
        return closest;
    }

    SpellCastResult Check()
    {
        return !IsRide(GetCaster()->ToCreature()) || FindPrey() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Select(WorldObject*& target)
    {
        if (IsRide(GetCaster()->ToCreature()))
            target = FindPrey();
    }

    void Grab(SpellEffIndex effect)
    {
        auto* kota = GetCaster()->ToCreature();
        auto* target = GetHitCreature();
        if (!IsRideTarget(target, kota))
            return;
        PreventHitDefaultEffect(effect);
        if (auto* ai = kota->GetDisabledAI() ? kota->GetDisabledAI() : kota->AI())
        {
            ai->SetGUID(target->GetGUID(), 0);
            target->CastSpell(kota, SnackBoard, true);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_burlap_snack::Check);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_burlap_snack::Select, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_burlap_snack::Grab, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_burlap_snack_finish : public SpellScript
{
    PrepareSpellScript(spell_burlap_snack_finish);

    void Remember()
    {
        if (Rider(GetCaster()) && GetCaster()->HasAura(SnackStun))
            if (auto* target = GetCaster()->GetVehicleKit()->GetPassenger(1); target && IsRideTarget(target->ToCreature(), GetCaster()))
                _prey = target->GetGUID();
    }

    void Finish()
    {
        auto* kota = GetCaster();
        if (auto* target = kota->GetMap()->GetCreature(_prey); IsRideTarget(target, kota))
            kota->DealDamage(target, uint32(target->GetHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, GetSpellInfo(), false);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_burlap_snack_finish::Remember);
        AfterCast += SpellCastFn(spell_burlap_snack_finish::Finish);
    }

    ObjectGuid _prey;
};
}

void AddSC_the_burlap_grind()
{
    new npc_burlap_camp_kota();
    new npc_burlap_kota_vehicle();
    new npc_burlap_hozen();
    new player_burlap_grind();
    RegisterSpellScript(spell_burlap_begin_ride);
    RegisterSpellScript(spell_burlap_leap_impact);
    RegisterSpellScript(spell_burlap_headbutt);
    RegisterSpellScript(spell_burlap_heavy_handed);
    RegisterSpellScript(spell_burlap_snack);
    RegisterSpellScript(spell_burlap_snack_finish);
}
