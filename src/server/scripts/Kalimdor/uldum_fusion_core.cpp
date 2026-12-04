#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 Uldum = 1, WibsonQuest = 27778, GnomeQuest = 27779, Axe = 62621;
constexpr uint32 Console = 46750, ConsoleSpawn = 118574, Orb = 46372, Gnome = 46384, GnomeCredit = 46394;
constexpr uint32 SummonOrb = 86418, OrbAura = 86420, OrbProperties = 3105;
constexpr uint32 GnomeBind = 86422;
constexpr uint32 LaunchPoint = 1, RideLifetime = 15 * MINUTE * IN_MILLISECONDS;
constexpr uint8 FieldGroup = 0;
constexpr int32 DriverLogout = 1;
constexpr float CaptureRange = 4.0f, PopulationRange = 75.0f;
Position const BoardingPosition{-10641.1f, -2343.21f, 144.759f, 1.09547f};
Position const LandingPosition{-10464.3f, -2400.97f, 50.4351f, 5.84673f};

Creature* GetConsole(WorldObject const& actor)
{
    return actor.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(Uldum, Console, ConsoleSpawn));
}

bool NeedsOrb(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == Uldum && player.GetQuestStatus(GnomeQuest) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(GnomeQuest) < MAX_QUEST_LOG_SIZE;
}

TempSummon* MakeActor(Player& player, uint32 entry, Position const& position, SummonPropertiesEntry const* properties = nullptr)
{
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(), entry, 0,
            player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(GnomeQuest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetReactState(REACT_PASSIVE);
    actor->InitStats(RideLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (entry == Orb)
    {
        actor->setFaction(player.getFaction());
        actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonOrb);
        actor->setActive(true);
    }

    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto published = actor.release();
    published->InitSummon();
    return published;
}

bool IsOwnedGnome(WorldObject const* target, Unit* vehicle)
{
    auto gnome = target ? target->ToCreature() : nullptr;
    if (!vehicle || vehicle->GetEntry() != Orb || !gnome || gnome->GetEntry() != Gnome || !gnome->IsAlive() ||
        gnome->IsQuestObjectExpired() || gnome->IsOnVehicle(vehicle) || !gnome->IsWithinDistInMap(vehicle, CaptureRange) ||
        !gnome->IsWithinLOSInMap(vehicle))
        return false;

    auto scope = vehicle->GetQuestObjectScope().lock();
    Vehicle* kit = vehicle->GetVehicleKit();
    auto driver = kit ? kit->GetPassenger(0) : nullptr;
    return scope && driver && driver->GetGUID() == scope->Owner && gnome->GetQuestObjectScope().lock() == scope;
}

struct npc_uldum_fusion_orb : ScriptedAI
{
    explicit npc_uldum_fusion_orb(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32 action) override
    {
        if (action == DriverLogout && !_finished)
            if (Player* player = GetDriver())
                Finish(player, true);
    }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        auto summon = me->ToTempSummon();
        if (!summon || !me->HasQuestObjectScope())
            return;

        if (seat == 0)
        {
            auto player = occupant ? occupant->ToPlayer() : nullptr;
            if (!player || player->GetGUID() != summon->GetSummonerGUID())
                return;
            if (!apply)
            {
                if (!_finished && _started)
                    Finish(player);
                return;
            }
            if (!NeedsOrb(*player))
                return;

            auto positions = sObjectMgr->GetSummonGroup(Orb, SUMMONER_TYPE_CREATURE, FieldGroup);
            if (!positions || positions->empty())
                return;
            _positions = positions;
            _field.resize(positions->size());
            _started = true;
            _launchPending = true;
            return;
        }

        if (!apply || !_landed || _finished || !occupant || occupant->GetEntry() != Gnome)
            return;
        Player* player = GetDriver();
        if (!player || !NeedsOrb(*player) || !occupant->IsAlive() || occupant->IsQuestObjectExpired() ||
            occupant->GetQuestObjectScope().lock() != me->GetQuestObjectScope().lock())
            return;

        for (auto& spawn : _field)
            if (spawn.Guid == occupant->GetGUID() && !spawn.Captured)
            {
                spawn.Captured = true;
                spawn.ReadyAt = _fieldTime + 30000;
                player->KilledMonsterCredit(GnomeCredit);
                occupant->ToCreature()->DespawnOrUnsummon(900ms);
                break;
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        Player* player = GetDriver();
        if (!_started)
        {
            if (_boardingWindow <= diff)
                Finish(player);
            else
                _boardingWindow -= diff;
            return;
        }

        if (!player || !NeedsOrb(*player) || me->IsQuestObjectExpired())
        {
            Finish(player);
            return;
        }

        if (_launchPending)
        {
            _launchPending = false;
            me->GetMotionMaster()->MoveJump(LandingPosition, 35.0f, 18.0f, LaunchPoint, true);
        }
        if (!_landed)
            _landed = me->movespline->Finalized() && me->GetExactDist(&LandingPosition) <= 6.0f;
        if (!_landed)
        {
            if (_launchWindow <= diff)
                Finish(player);
            else
                _launchWindow -= diff;
            return;
        }
        _fieldTime += diff;

        if (!me->HasAura(OrbAura) && me->CastSpell(me, OrbAura, true) != SPELL_CAST_OK)
        {
            Finish(player);
            return;
        }
        if (_populationDelay > diff)
        {
            _populationDelay -= diff;
            return;
        }
        _populationDelay = 750;
        Populate(*player);
    }

private:
    struct Spawn
    {
        ObjectGuid Guid;
        uint32 ReadyAt = 0;
        bool Captured = false;
    };

    Player* GetDriver() const
    {
        auto kit = me->GetVehicleKit();
        Unit* occupant = kit ? kit->GetPassenger(0) : nullptr;
        auto summon = me->ToTempSummon();
        return summon && occupant && occupant->GetGUID() == summon->GetSummonerGUID() ? occupant->ToPlayer() : nullptr;
    }

    void Populate(Player& player)
    {
        for (std::size_t index = 0; index < _field.size(); ++index)
        {
            Spawn& spawn = _field[index];
            Position const& position = _positions->at(index).pos;
            bool const close = me->GetExactDist(&position) <= PopulationRange;
            Creature* actor = me->GetMap()->GetCreature(spawn.Guid);
            if (actor && !actor->IsDespawn())
            {
                if (!close && !spawn.Captured)
                {
                    actor->DespawnOrUnsummon();
                    spawn.Guid.Clear();
                }
                continue;
            }
            if (!close || (spawn.Captured && _fieldTime < spawn.ReadyAt))
                continue;

            if (auto gnome = MakeActor(player, Gnome, position))
            {
                gnome->GetMotionMaster()->MoveRandom(5.0f);
                spawn.Guid = gnome->GetGUID();
                spawn.Captured = false;
            }
        }
    }

    void Finish(Player* player, bool beforeLogout = false)
    {
        _finished = true;
        me->RemoveAurasDueToSpell(OrbAura);
        for (auto const& spawn : _field)
            if (auto actor = me->GetMap()->GetCreature(spawn.Guid))
                actor->DespawnOrUnsummon();

        if (player)
        {
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            if (Creature* source = GetConsole(*me))
            {
                auto returnToConsole = [player, destination = source->GetPosition()]
                {
                    if (player->IsInWorld() && player->IsAlive() && player->GetMapId() == Uldum &&
                        !player->GetVehicle() && !player->HasPendingTeleport())
                        player->NearTeleportTo(destination);
                };
                if (beforeLogout)
                    returnToConsole();
                else
                    player->AddDelayedEvent(200, std::move(returnToConsole));
            }
        }
        me->DespawnOrUnsummon(300ms);
    }

    std::vector<TempSummonData> const* _positions = nullptr;
    std::vector<Spawn> _field;
    uint32 _boardingWindow = 3000, _launchWindow = 15000, _populationDelay = 0;
    uint32 _fieldTime = 0;
    bool _started = false, _launchPending = false, _landed = false, _finished = false;
};

class npc_uldum_fusion_console : public CreatureScript
{
public:
    npc_uldum_fusion_console() : CreatureScript("npc_uldum_fusion_console") { }

    bool OnQuestAccept(Player* player, Creature* source, Quest const* quest) override
    {
        if (quest->GetQuestId() == GnomeQuest && source == GetConsole(*source))
            player->CastSpell(source, SummonOrb, true);
        return false;
    }

    bool OnQuestReward(Player* player, Creature* source, Quest const* quest, uint32) override
    {
        if (quest->GetQuestId() == WibsonQuest && source == GetConsole(*source))
            player->DestroyItemCount(Axe, 1, true);
        return false;
    }
};

class uldum_fusion_logout : public PlayerScript
{
public:
    uldum_fusion_logout() : PlayerScript("uldum_fusion_logout") { }

    void OnBeforeLogout(Player* player) override
    {
        Unit* vehicle = player->GetVehicleBase();
        auto orb = vehicle ? vehicle->ToTempSummon() : nullptr;
        if (orb && orb->GetMapId() == Uldum && orb->GetEntry() == Orb && orb->HasQuestObjectScope() &&
            orb->GetSummonerGUID() == player->GetGUID() && orb->AI())
            orb->AI()->DoAction(DriverLogout);
    }
};

class spell_uldum_launch_fusion_orb : public SpellScript
{
    PrepareSpellScript(spell_uldum_launch_fusion_orb);

    SpellCastResult CheckLaunch()
    {
        auto player = GetCaster()->ToPlayer();
        Creature* source = player ? GetConsole(*player) : nullptr;
        if (!player || !source || !source->IsAlive() || !NeedsOrb(*player) || player->GetVehicle() ||
            !player->InSamePhase(source) || !player->IsWithinDistInMap(source, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(source))
            return SPELL_FAILED_BAD_TARGETS;

        std::list<Creature*> nearby;
        GetCreatureListWithEntryInGrid(nearby, player, Orb, 25.0f);
        for (auto actor : nearby)
            if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == player->GetGUID() && !actor->IsDespawn())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Launch(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (CheckLaunch() != SPELL_CAST_OK)
            return;
        auto player = GetCaster()->ToPlayer();
        auto properties = sSummonPropertiesStore.LookupEntry(OrbProperties);
        if (!properties)
            return;
        if (auto orb = MakeActor(*player, Orb, BoardingPosition, properties))
        {
            if (orb->IsVehicle())
                player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, orb, true);
            else
                orb->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_uldum_launch_fusion_orb::CheckLaunch);
        OnEffectHit += SpellEffectFn(spell_uldum_launch_fusion_orb::Launch, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_uldum_fusion_trample : public SpellScript
{
    PrepareSpellScript(spell_uldum_fusion_trample);

    void FilterArea(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject* target) { return !IsOwnedGnome(target, GetCaster()); });
    }

    void FilterContact(WorldObject*& target)
    {
        if (!IsOwnedGnome(target, GetCaster()))
            target = nullptr;
    }

    void BoardGnome(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Unit* orb = GetCaster();
        Unit* gnome = GetHitUnit();
        if (!IsOwnedGnome(gnome, orb))
            return;

        // The carried NPC slots cannot be entered by the automatic passenger search.
        Vehicle* kit = orb->GetVehicleKit();
        for (int8 seat = 1; seat <= 7; ++seat)
            if (kit->HasEmptySeat(seat))
            {
                gnome->CastCustomSpell(GnomeBind, SPELLVALUE_BASE_POINT0, seat + 1, orb, true);
                break;
            }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_uldum_fusion_trample::FilterArea, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_uldum_fusion_trample::FilterContact, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_uldum_fusion_trample::BoardGnome, EFFECT_1, SPELL_EFFECT_FORCE_CAST);
    }
};
}

void AddSC_uldum_fusion_core()
{
    new npc_uldum_fusion_console();
    new uldum_fusion_logout();
    RegisterCreatureAI(npc_uldum_fusion_orb);
    RegisterSpellScript(spell_uldum_launch_fusion_orb);
    RegisterSpellScript(spell_uldum_fusion_trample);
}
