#include "Creature.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 MapId = 1116, Depths = 6885, Descent = 34338;
constexpr uint32 Investigated = 78294, Earthwarden = 78257, Heart = 78296, HeartItem = 110295, Escaped = 78295;
constexpr uint32 Guide = 78335, Crow = 78338, GuideSummon = 158095, CrowSummon = 158098;
constexpr uint64 HeartSpawn = 19616951;
constexpr uint32 ExaminePassage = 9928, ChamberExit = 9936, UpperPassage = 9937, ScenePassage = 9938, AirShaft = 9939;
constexpr uint32 SceneSpell = 158199, SceneId = 583, CameraShakes = 158279;
constexpr uint32 EscapeBlast = 157974, CombatBlast = 157971, SafeFall = 157972, VentFall = 160431;
constexpr uint32 CrowReturn = 4126;
constexpr uint32 SummonProperties = 3277, CrowDisplay = 21243;
constexpr uint32 PassengerVehicle = 3011, PassengerSeat = 0;
constexpr uint32 SeismicShockwave = 160412, GroundSlam = 160432;
constexpr uint32 Lifetime = 4 * MINUTE * IN_MILLISECONDS;

Position const Chamber{6659.56f, 770.46f, 168.36f, 0.f};
Position const ExitPassage{6655.25f, 777.41f, 166.31f, 0.f};
Position const UpperBend{6627.10f, 773.87f, 178.69f, 0.f};
Position const SceneStart{6608.57f, 764.122f, 178.239f, 4.8361f};
Position const SteamJet{6605.11f, 733.056f, 175.464f, 4.2873f};
Position const Landing{6533.81f, 637.851f, 240.896f, 0.f};
// The five original steam vent doodads on the lower floor of the Earthwarden's chamber.
Position const CombatVents[]{{6630.391f, 837.610f, 161.454f, 0.f}, {6629.846f, 793.514f, 159.770f, 0.f},
    {6610.445f, 825.875f, 160.522f, 0.f}, {6615.255f, 855.490f, 160.389f, 0.f}, {6664.061f, 849.269f, 160.945f, 0.f}};

enum GuideData : uint32
{
    Passage = 1,
    Bend,
    StartScene,
    LaunchFromJet,
    ReachedAirShaft
};

bool IsOnDescent(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.IsAlive() && !player.IsSpectator() &&
        player.GetQuestStatus(Descent) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(Descent) < MAX_QUEST_LOG_SIZE;
}

bool HasHeart(Player const& player)
{
    return player.GetQuestObjectiveData(Descent, Investigated) && player.GetQuestObjectiveData(Descent, Earthwarden) &&
        player.GetQuestObjectiveData(Descent, HeartItem) && player.HasItemCount(HeartItem, 1, false);
}

Player* OwnerOf(Creature& actor)
{
    auto* summon = actor.ToTempSummon();
    auto* owner = summon ? summon->GetSummoner() : nullptr;
    return owner ? owner->ToPlayer() : nullptr;
}

Creature* FindActor(Player& player, uint32 entry)
{
    for (auto guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

TempSummon* PlaceActor(Player& owner, uint32 entry, uint32 summonSpell, Position const& point)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
    if (!properties)
        return nullptr;
    auto* map = owner.GetMap();
    map->LoadGrid(point.GetPositionX(), point.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
            entry, entry == Crow ? PassengerVehicle : 0, owner.GetTeam(),
            point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation()))
        return nullptr;
    owner.BindQuestObject(Descent, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetCreatorGUID(owner.GetGUID());
    actor->SetHomePosition(point);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, summonSpell);
    actor->setActive(true);
    if (entry == Crow)
    {
        actor->SetDisplayId(CrowDisplay);
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
    }
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

bool CanMovePlayer(Player& player)
{
    return player.CanContact() && !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() &&
        !player.IsFlying() && !player.isInFlight();
}

void SaveCavePosition(Player& player)
{
    player.GetTeleportDest().WorldRelocate(MapId, SceneStart.GetPositionX(), SceneStart.GetPositionY(),
        SceneStart.GetPositionZ(), SceneStart.GetOrientation());
    player.SetSemaphoreTeleportFar(true);
    player.SetSemaphoreTeleportNear(false);
}

bool StartFlight(Creature& actor)
{
    if (CrowReturn >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[CrowReturn].size() < 2)
        return false;
    auto const& nodes = sTaxiPathNodesByPath[CrowReturn];
    Movement::MoveSplineInit movement(actor);
    movement.Path().emplace_back(actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ());
    for (auto const* node : nodes)
    {
        if (!node || node->ContinentID != MapId)
            return false;
        movement.Path().emplace_back(node->Loc.X, node->Loc.Y, node->Loc.Z);
    }
    movement.SetFly();
    movement.SetSmooth();
    movement.SetUncompressed();
    movement.SetVelocity(29.f);
    return movement.Launch() > 0;
}

struct npc_cragplume_earthwarden final : ScriptedAI
{
    explicit npc_cragplume_earthwarden(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override
    {
        events.Reset();
        _ventPoll = 0;
        me->RemoveAurasDueToSpell(SeismicShockwave);
    }

    void EnterCombat(Unit*) override
    {
        events.ScheduleEvent(SeismicShockwave, 5s);
        events.ScheduleEvent(GroundSlam, 9s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (_ventPoll > diff)
            _ventPoll -= diff;
        else
        {
            _ventPoll = 250;
            std::list<Player*> nearby;
            me->GetPlayerListInGrid(nearby, 65.f);
            for (auto* player : nearby)
                if (IsOnDescent(*player) && CanMovePlayer(*player) && !player->IsFalling() &&
                    !player->HasAura(CombatBlast) && player->GetQuestObjectiveData(Descent, Investigated) &&
                    std::any_of(std::begin(CombatVents), std::end(CombatVents),
                        [player](Position const& vent) { return player->GetExactDist(&vent) < 3.5f; }))
                    player->CastSpell(player, CombatBlast, true);
        }
        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        switch (events.ExecuteEvent())
        {
            case SeismicShockwave:
                if (me->CastSpell(me, SeismicShockwave) == SPELL_CAST_OK)
                    me->Talk(81546, CHAT_MSG_RAID_BOSS_EMOTE, 55.f, nullptr);
                events.Repeat(18s);
                break;
            case GroundSlam:
                DoCastVictim(GroundSlam);
                events.Repeat(12s);
                break;
        }
        DoMeleeAttackIfReady();
    }

    EventMap events;
    uint32 _ventPoll = 0;
};

class spell_cragplume_seismic_shockwave final : public SpellScript
{
    PrepareSpellScript(spell_cragplume_seismic_shockwave);

    void Filter(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->GetEntry() != Earthwarden || GetCaster()->GetMapId() != MapId)
            return;
        targets.remove_if([](WorldObject* target)
        {
            auto* player = target->ToPlayer();
            if (!player || !player->HasAura(VentFall) || !player->IsFalling())
                return false;
            auto const floor = player->GetMap()->GetHeight(player->GetPhases(), player->GetPositionX(),
                player->GetPositionY(), player->GetPositionZ(), true, 30.f, nullptr, player);
            return floor > INVALID_HEIGHT && player->GetPositionZ() > floor + 2.5f;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_cragplume_seismic_shockwave::Filter,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_cragplume_collect_heart final : public SpellScript
{
    PrepareSpellScript(spell_cragplume_collect_heart);

    SpellCastResult CheckHeart()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !IsOnDescent(*player) || !player->GetQuestObjectiveData(Descent, Investigated) ||
            !player->GetQuestObjectiveData(Descent, Earthwarden) || player->HasItemCount(HeartItem, 1, true))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        auto* heart = player->GetMap()->GetCreature(GetOriginalTargetGUID());
        if (!heart || heart->GetEntry() != Heart || heart->GetDBTableGUIDLow() != HeartSpawn ||
            !heart->IsAlive() || !player->IsWithinDistInMap(heart, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(heart))
            return SPELL_FAILED_BAD_TARGETS;
        ItemPosCountVec dest;
        if (auto error = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, HeartItem, 1); error != EQUIP_ERR_OK)
        {
            player->SendEquipError(error, nullptr, nullptr, HeartItem);
            return SPELL_FAILED_DONT_REPORT;
        }
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_cragplume_collect_heart::CheckHeart);
    }
};

struct npc_cragplume_escape_crow final : ScriptedAI
{
    explicit npc_cragplume_escape_crow(Creature* actor) : ScriptedAI(actor) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* player = OwnerOf(*me);
        if (seat != PassengerSeat || !player || passenger != player)
            return;
        _boarded = apply;
        if (apply || _finished || !_flying)
            return;
        auto const guid = me->GetGUID();
        player->AddDelayedEvent(200, [player, guid]
        {
            if (!player->IsInWorld() || player->GetMapId() != MapId || !player->IsAlive() ||
                player->GetTransport() || player->GetVehicle() || player->HasPendingTeleport())
                return;
            auto* nextCrow = FindActor(*player, Crow);
            if (!nextCrow || nextCrow->GetGUID() == guid)
                player->NearTeleportTo(SteamJet);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = OwnerOf(*me);
        if (!player || !IsOnDescent(*player) || !HasHeart(*player) || me->IsQuestObjectExpired())
        {
            Finish(player, false);
            return;
        }
        bool const aboard = _boarded && me->GetVehicleKit() && me->GetVehicleKit()->GetPassenger(PassengerSeat) == player;
        if (!aboard)
        {
            if (!_flying && _boardingTime > diff)
                _boardingTime -= diff;
            else
                Finish(player, false);
            return;
        }
        if (!_flying)
        {
            _flying = StartFlight(*me);
            if (!_flying)
                Finish(player, false);
            else
                me->Talk(80867, CHAT_MSG_MONSTER_SAY, 35.f, player);
            return;
        }
        if (!me->movespline->Finalized())
            return;
        if (me->GetExactDist(&Landing) < 4.f)
            Finish(player, true);
        else if (_landingTime > diff)
            _landingTime -= diff; // A cross-cell relocation can still be queued after the spline ends.
        else
        {
            TC_LOG_WARN("quest", "Cragplume escape crow ended its route %.2f yards from the landing",
                me->GetExactDist(&Landing));
            Finish(player, false);
        }
    }

    void Finish(Player* player, bool landed, bool logout = false)
    {
        if (_finished)
            return;
        _finished = true;
        if (player && player->GetVehicleCreatureBase() == me)
        {
            player->ExitVehicle();
            if (player->IsAlive() && !player->GetVehicle() && !player->HasPendingTeleport())
            {
                if (landed)
                {
                    player->NearTeleportTo(Landing);
                    player->RemoveAurasDueToSpell(EscapeBlast);
                    player->KilledMonsterCredit(Escaped);
                }
                else if (logout)
                    SaveCavePosition(*player);
                else
                    player->NearTeleportTo(SteamJet);
            }
        }
        me->DespawnOrUnsummon(200);
    }

private:
    uint32 _boardingTime = 3000;
    uint32 _landingTime = 1000;
    bool _boarded = false;
    bool _flying = false;
    bool _finished = false;
};

struct npc_cragplume_descent_guide final : ScriptedAI
{
    explicit npc_cragplume_descent_guide(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32 diff) override
    {
        auto* player = OwnerOf(*me);
        if (!player || !IsOnDescent(*player) || me->IsQuestObjectExpired())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!HasHeart(*player))
        {
            if (!_following)
            {
                _following = true;
                me->GetMotionMaster()->MoveFollow(player, 2.f, float(M_PI));
            }
            return;
        }

        BeginLead(*player);

        if (_blastRemaining)
            _blastRemaining -= std::min(_blastRemaining, diff);

        if (_sceneIssued && !_sceneEnded)
        {
            if (player->HasSceneStatus(SceneId, SCENE_COMPLETE))
            {
                _sceneEnded = true;
                me->GetMotionMaster()->MovePoint(LaunchFromJet, SteamJet);
                me->Talk(80864, CHAT_MSG_MONSTER_SAY, 50.f, player);
            }
            else if (_sceneWait > diff)
                _sceneWait -= diff;
            else
            {
                _sceneIssued = false;
                player->RemoveAurasDueToSpell(SceneSpell);
            }
        }

        if (_sceneEnded && !_blastRemaining && !player->HasAura(EscapeBlast) && !FindActor(*player, Crow) && CanMovePlayer(*player) &&
            !player->IsFalling() && player->GetExactDist(&SteamJet) < 4.f)
        {
            player->CastSpell(player, SafeFall, true);
            if (player->CastSpell(player, EscapeBlast, true) == SPELL_CAST_OK)
                _blastRemaining = 12 * IN_MILLISECONDS;
        }
    }

    void SetData(uint32 stage, uint32 /*value*/) override
    {
        auto* player = OwnerOf(*me);
        if (!player || !IsOnDescent(*player) || !CanMovePlayer(*player) || !HasHeart(*player))
            return;
        BeginLead(*player);
        switch (stage)
        {
            case Passage:
                if (!_atPassage && !_sceneIssued)
                {
                    _atPassage = true;
                    me->Talk(80863, CHAT_MSG_MONSTER_SAY, 45.f, player);
                    me->GetMotionMaster()->MovePoint(Bend, UpperBend);
                }
                break;
            case Bend:
                if (!_atBend && !_sceneIssued)
                {
                    _atBend = true;
                    me->Talk(143887, CHAT_MSG_MONSTER_SAY, 45.f, player);
                    me->GetMotionMaster()->MovePoint(StartScene, SceneStart);
                }
                break;
            case StartScene:
                if (!_sceneIssued && player->CastSpell(player, SceneSpell, true) == SPELL_CAST_OK &&
                    player->HasSceneStatus(SceneId, SCENE_LAUNCH))
                {
                    _sceneIssued = true;
                    _sceneWait = 75 * IN_MILLISECONDS;
                    player->RemoveAurasDueToSpell(CameraShakes);
                }
                break;
            case ReachedAirShaft:
                if (_sceneEnded && _blastRemaining && player->HasAura(EscapeBlast) &&
                    player->IsFalling() && !FindActor(*player, Crow))
                {
                    if (auto* crow = PlaceActor(*player, Crow, CrowSummon, player->GetPosition()))
                    {
                        _blastRemaining = 0;
                        player->EnterVehicle(crow, PassengerSeat);
                    }
                }
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        return type == LaunchFromJet ? _blastRemaining : 0;
    }

private:
    void BeginLead(Player& player)
    {
        if (_leading)
            return;
        _leading = true;
        me->Talk(80866, CHAT_MSG_MONSTER_SAY, 45.f, &player);
        player.CastSpell(&player, CameraShakes, true);
        me->GetMotionMaster()->MovePoint(Passage, ExitPassage);
    }

    uint32 _blastRemaining = 0;
    uint32 _sceneWait = 0;
    bool _following = false;
    bool _leading = false;
    bool _atPassage = false;
    bool _atBend = false;
    bool _sceneIssued = false;
    bool _sceneEnded = false;
};

Creature* GuideFor(Player& player)
{
    if (auto* guide = FindActor(player, Guide))
        return guide;
    return PlaceActor(player, Guide, GuideSummon, player.GetPosition());
}

class at_cragplume_descent final : public AreaTriggerScript
{
public:
    at_cragplume_descent() : AreaTriggerScript("at_cragplume_descent") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool enter) override
    {
        if (!enter || !IsOnDescent(*player) || !CanMovePlayer(*player) || !player->IsInAreaTriggerRadius(trigger))
            return false;
        if (trigger->ID == ExaminePassage)
        {
            if (player->GetExactDist(&Chamber) > 18.f || player->GetAreaId() != Depths)
                return false;
            if (auto* guide = GuideFor(*player); guide && !player->GetQuestObjectiveData(Descent, Investigated))
            {
                player->KilledMonsterCredit(Investigated);
                guide->Talk(80860, CHAT_MSG_MONSTER_SAY, 35.f, player);
            }
            return true;
        }
        if (!HasHeart(*player))
            return false;

        if (trigger->ID == AirShaft)
        {
            if (auto* guide = FindActor(*player, Guide))
                guide->AI()->SetData(ReachedAirShaft, 0);
            return true;
        }
        if (player->GetAreaId() != Depths)
            return false;
        if (auto* guide = GuideFor(*player))
        {
            switch (trigger->ID)
            {
                case ChamberExit:
                    guide->AI()->SetData(Passage, 0);
                    break;
                case UpperPassage:
                    guide->AI()->SetData(Bend, 0);
                    break;
                case ScenePassage:
                    guide->AI()->SetData(StartScene, 0);
                    break;
            }
            return true;
        }
        return false;
    }
};

class player_cragplume_descent final : public PlayerScript
{
public:
    player_cragplume_descent() : PlayerScript("player_cragplume_descent") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if ((!player->HasAura(SceneSpell) && !player->HasAura(CameraShakes)) ||
            (IsOnDescent(*player) && HasHeart(*player)))
            return;
        player->RemoveAurasDueToSpell(SceneSpell);
        player->RemoveAurasDueToSpell(CameraShakes);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->GetMapId() != MapId)
            return;
        if (auto* crow = player->GetVehicleCreatureBase(); crow && crow->GetEntry() == Crow && OwnerOf(*crow) == player)
        {
            if (auto* flight = dynamic_cast<npc_cragplume_escape_crow*>(crow->AI()))
                flight->Finish(player, false, true);
        }
        else if (IsOnDescent(*player) && player->IsFalling() && player->GetPositionZ() > 200.f)
        {
            if (auto* guide = FindActor(*player, Guide); guide && guide->AI()->GetData(LaunchFromJet))
                SaveCavePosition(*player);
        }
        player->RemoveAurasDueToSpell(SceneSpell);
        player->RemoveAurasDueToSpell(CameraShakes);
        player->RemoveAurasDueToSpell(EscapeBlast);
    }
};
}

void AddSC_cragplume_descent()
{
    RegisterCreatureAI(npc_cragplume_earthwarden);
    RegisterCreatureAI(npc_cragplume_descent_guide);
    RegisterCreatureAI(npc_cragplume_escape_crow);
    RegisterSpellScript(spell_cragplume_collect_heart);
    RegisterSpellScript(spell_cragplume_seismic_shockwave);
    new at_cragplume_descent();
    new player_cragplume_descent();
}
