#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include <cmath>
#include <memory>

namespace
{
constexpr uint32 Badlands = 3, TheldurinQuest = 27713, Theldurin = 2785, TheldurinSpawn = 123939;
constexpr uint32 TheldurinVehicle = 46466, Elemental = 46467, Deathwing = 46471, FlyingDeathwing = 46484, RockHeap = 206108;
constexpr uint32 StoryPhase = 293, StoryAura = 86557, TheldurinTransform = 86621, Fist = 86561;
constexpr uint32 Knockback = 86563, OpenRock = 86564, SummonDeathwing = 86628;
constexpr uint32 VehicleProperties = 161, ActorProperties = 64, FlybyProperties = 2993;
constexpr uint32 Lifetime = 8 * MINUTE * IN_MILLISECONDS, RestartStory = GOSSIP_ACTION_INFO_DEF + 1;
constexpr uint32 LucienQuest = 27714, Lucien = 2920, LucienSpawn = 123940;
constexpr uint32 LucienVehicle = 47080, LucienPhase = 295, LucienAura = 87737, Cloud = 47097, Coward = 47103, Sun = 206550;
constexpr uint32 SmallLucien = 87741, ShrinkWorld = 87743, GiantLucien = 87748, SearchCloud = 87777;
constexpr uint32 LucienWeather = 86723, SummonSun = 87790, CallCoward = 87814, SummonCoward = 87802, Falling = 87818;
constexpr uint8 GiantStacks = 5, CowardSeat = 7;

// The canyon placements follow the original quest POI and the extracted terrain.
Position const Trailhead{-7122.0f, -2718.0f, 249.0f, 5.06f};
Position const Storytellers{-7128.51f, -2705.3f, 250.22f, 4.07f};
Position const LucienReturn{-7132.4f, -2708.3f, 250.16f, 3.70f};
Position const Confrontation{-6747.0f, -3190.0f, 224.0f, 2.0f};
Position const Elementals[] = {
    {-7111.0f, -2752.0f, 235.0f, 1.7f},
    {-7101.0f, -2774.0f, 231.0f, 2.4f},
    {-7044.0f, -2750.0f, 226.0f, 3.5f},
    {-6968.78f, -2873.13f, 196.61f, 2.3f},
    {-6813.0f, -3038.0f, 226.0f, 2.4f},
    {-6786.0f, -3116.0f, 225.0f, 2.4f}
};
Position const RockHeaps[] = {
    {-7106.0f, -2759.0f, 233.0f, 0.6f},
    {-7102.0f, -2757.0f, 232.0f, 0.6f},
    {-7098.0f, -2755.0f, 231.0f, 0.6f},
    {-6802.0f, -3106.0f, 225.0f, 0.9f},
    {-6798.0f, -3104.0f, 224.0f, 0.9f},
    {-6794.0f, -3102.0f, 224.0f, 0.9f}
};

bool ActiveStory(Player const& player, uint32 quest = TheldurinQuest)
{
    return player.IsAlive() && !player.IsSpectator() && player.GetMapId() == 0 && player.GetZoneId() == Badlands &&
        player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
}

Player* StoryDriver(Unit* vehicle, uint32 actor = TheldurinVehicle, uint32 aura = StoryAura)
{
    auto shell = vehicle ? vehicle->ToTempSummon() : nullptr;
    auto kit = shell ? shell->GetVehicleKit() : nullptr;
    auto seat = kit ? kit->GetPassenger(0) : nullptr;
    auto rider = seat ? seat->ToPlayer() : nullptr;
    if (!rider || shell->GetEntry() != actor || shell->GetSummonerGUID() != rider->GetGUID() ||
        !shell->HasQuestObjectScope() || shell->IsQuestObjectExpired() || rider->GetVehicleBase() != shell || !rider->HasAura(aura))
        return nullptr;
    return rider;
}

bool SameStory(WorldObject const& caster, WorldObject const& object)
{
    auto scope = caster.GetQuestObjectScope().lock();
    return scope && scope == object.GetQuestObjectScope().lock() && object.CanTargetQuestObject(&caster);
}

void RestoreStorytellers(Player& player, uint32 actor = TheldurinVehicle, uint32 aura = StoryAura,
    Position const& position = Storytellers)
{
    if (Unit* vehicle = player.GetVehicleBase(); vehicle && vehicle->GetEntry() == actor)
        player.ExitVehicle();
    player.RemoveAurasDueToSpell(aura);
    if (player.GetMapId() == 0 && player.GetZoneId() == Badlands && !player.IsBeingTeleportedFar() && !player.GetVehicleBase())
        player.NearTeleportTo(position, true);
}

bool PlaceOnGround(Player const& owner, Position& position)
{
    float z = owner.GetMap()->GetHeight(owner.GetPhases(), position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ() + 25.0f, true, 65.0f, nullptr, &owner);
    if (z <= INVALID_HEIGHT || std::abs(z - position.GetPositionZ()) > 35.0f)
        return false;
    position.Relocate(position.GetPositionX(), position.GetPositionY(), z, position.GetOrientation());
    return true;
}

struct npc_badlands_theldurin_vehicle : PassiveAI
{
    explicit npc_badlands_theldurin_vehicle(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto shell = me->ToTempSummon();
        if (seat != 0 || !shell || passenger->GetGUID() != shell->GetSummonerGUID() || !passenger->ToPlayer())
            return;
        if (apply)
            _boarded = true;
        else if (!_finished && passenger->HasAura(StoryAura))
            passenger->RemoveAurasDueToSpell(StoryAura);
    }

    bool Publish(Player& player)
    {
        for (auto position : Elementals)
            if (!Summon(player, Elemental, position))
                return false;
        for (auto position : RockHeaps)
            if (!PublishRock(player, position))
                return false;
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        auto shell = me->ToTempSummon();
        auto rider = StoryDriver(me);
        if (!rider)
        {
            if (_boarded || _remaining <= diff)
                Finish(shell && shell->GetSummoner() ? shell->GetSummoner()->ToPlayer() : nullptr);
            else
                _remaining -= diff;
            return;
        }
        if (!ActiveStory(*rider))
            return Finish(rider);

        if (_line < 5)
        {
            if (_cueTime <= diff)
            {
                Talk(10 + _line, rider->GetGUID());
                if (_line == 1)
                    Flyby(*rider);
                _cueTime = _line++ == 0 ? 4200 : 3600;
            }
            else
                _cueTime -= diff;
        }

        if (!_finale && rider->GetQuestObjectiveData(TheldurinQuest, Elemental) >= 5 && me->GetExactDist(&Confrontation) <= 38.0f)
        {
            if (!Summon(*rider, Deathwing, Confrontation))
            {
                TC_LOG_WARN("scripts", "Theldurin's tale failed to publish Deathwing at the confrontation");
                return Finish(rider);
            }
            _finale = true;
            Talk(15, rider->GetGUID());
        }
    }

    void Finish(Player* player)
    {
        if (_finished)
            return;
        _finished = true;
        if (player)
            RestoreStorytellers(*player);
        for (auto guid : _creatures)
            if (auto actor = me->GetMap()->GetCreature(guid); actor && SameStory(*me, *actor))
                if (auto summon = actor->ToTempSummon())
                    summon->UnSummon();
        for (auto guid : _heaps)
            if (auto rock = me->GetMap()->GetGameObject(guid); rock && SameStory(*me, *rock))
                rock->Delete();
        if (auto summon = me->ToTempSummon())
            summon->UnSummon();
    }

private:
    TempSummon* Summon(Player& player, uint32 entry, Position position)
    {
        if (!PlaceOnGround(player, position))
            return nullptr;
        auto* actor = me->GetMap()->SummonCreature(entry, position, sSummonPropertiesStore.LookupEntry(ActorProperties),
            Lifetime, me, ObjectGuid::Empty, 0, 0, player.GetGUID());
        if (!actor)
            return nullptr;
        player.BindQuestObject(TheldurinQuest, actor);
        actor->SetPhaseId({StoryPhase}, true);
        actor->SetTempSummonType(TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN);
        actor->setActive(true);
        _creatures.push_back(actor->GetGUID());
        return actor;
    }

    bool PublishRock(Player& player, Position position)
    {
        if (!PlaceOnGround(player, position))
            return false;
        auto rock = std::make_unique<GameObject>();
        auto rotation = G3D::Quat(G3D::Matrix3::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f));
        if (!rock->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), RockHeap, me->GetMap(),
            player.GetPhaseMask(), position, rotation, 100, GO_STATE_READY))
            return false;
        rock->SetPhaseId({StoryPhase}, false);
        player.BindQuestObject(TheldurinQuest, rock.get());
        if (!rock->EnableQuestScopedCollision())
            return false;
        rock->SetRespawnTime(Lifetime / IN_MILLISECONDS);
        rock->SetSpawnedByDefault(false);
        rock->AddPlayerInPersonnalVisibilityList(player.GetGUID());
        if (!me->GetMap()->AddToMap(rock.get()))
            return false;
        _heaps.push_back(rock.release()->GetGUID());
        return true;
    }

    void Flyby(Player& player)
    {
        Position const approach{-7160.0f, -2670.0f, 297.0f, 5.68f};
        auto flyer = me->GetMap()->SummonCreature(FlyingDeathwing, approach, sSummonPropertiesStore.LookupEntry(FlybyProperties),
            12000, me, ObjectGuid::Empty, SummonDeathwing, 0, player.GetGUID());
        if (!flyer)
            return;
        player.BindQuestObject(TheldurinQuest, flyer);
        flyer->SetPhaseId({StoryPhase}, true);
        flyer->SetCanFly(true);
        flyer->SetDisableGravity(true);
        flyer->SetReactState(REACT_PASSIVE);
        flyer->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        flyer->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        flyer->GetMotionMaster()->MovePoint(1, {-6995.0f, -2815.0f, 281.0f, 5.68f}, false, 28.0f);
        _creatures.push_back(flyer->GetGUID());
    }

    GuidList _creatures;
    GuidList _heaps;
    uint32 _remaining = 5000;
    uint32 _cueTime = 500;
    uint8 _line = 0;
    bool _boarded = false;
    bool _finale = false;
    bool _finished = false;
};

struct npc_badlands_story_enemy : PassiveAI
{
    explicit npc_badlands_story_enemy(Creature* creature) : PassiveAI(creature) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto rider = StoryDriver(attacker);
        if (!rider || !ActiveStory(*rider) || !SameStory(*attacker, *me))
        {
            damage = 0;
            return;
        }
        if (!me->hasLootRecipient())
            me->SetLootRecipient(rider);
    }
};

bool IsStoryteller(Creature const& giver)
{
    return giver.GetEntry() == Theldurin && giver.GetDBTableGUIDLow() == TheldurinSpawn && giver.GetMapId() == 0;
}

void BeginTheldurin(Player& player, Creature const& giver)
{
    if (!IsStoryteller(giver) || !ActiveStory(player) || !giver.IsWithinDistInMap(&player, INTERACTION_DISTANCE) ||
        player.HasAura(StoryAura) || player.GetVehicleBase() || player.IsBeingTeleported())
        return;

    auto properties = sSummonPropertiesStore.LookupEntry(VehicleProperties);
    if (!properties || !sSummonPropertiesStore.LookupEntry(ActorProperties) || !sSummonPropertiesStore.LookupEntry(FlybyProperties))
        return;
    player.AddAura(StoryAura, &player);
    if (!player.HasAura(StoryAura))
        return;

    Position start = Trailhead;
    auto shell = PlaceOnGround(player, start) ? player.GetMap()->SummonCreature(TheldurinVehicle, start, properties,
        Lifetime, &player, ObjectGuid::Empty, StoryAura, 0, player.GetGUID()) : nullptr;
    auto scene = shell ? CAST_AI(npc_badlands_theldurin_vehicle, shell->AI()) : nullptr;
    if (!scene || !shell->GetVehicleKit())
    {
        TC_LOG_WARN("scripts", "Theldurin's tale failed to publish the controlled vehicle");
        if (shell)
            shell->UnSummon();
        RestoreStorytellers(player);
        return;
    }
    player.BindQuestObject(TheldurinQuest, shell, false);
    shell->SetPhaseId({StoryPhase}, true);
    shell->setActive(true);
    shell->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!scene->Publish(player))
    {
        TC_LOG_WARN("scripts", "Theldurin's tale failed to publish its private canyon actors and rock heaps");
        return scene->Finish(&player);
    }
    shell->CastSpell(shell, TheldurinTransform, true);
    player.EnterVehicle(shell, 0, true);
}

class npc_badlands_theldurin_storyteller : public CreatureScript
{
public:
    npc_badlands_theldurin_storyteller() : CreatureScript("npc_badlands_theldurin_storyteller") { }

    bool OnQuestAccept(Player* player, Creature* giver, Quest const* quest) override
    {
        if (quest->Id == TheldurinQuest)
            BeginTheldurin(*player, *giver);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* giver) override
    {
        if (!IsStoryteller(*giver) || !ActiveStory(*player))
            return false;

        auto line = sBroadcastTextStore.LookupEntry(46593);
        if (!line)
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(giver->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(line, player->GetSession()->GetSessionDbLocaleIndex()),
            GOSSIP_SENDER_MAIN, RestartStory);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(giver), giver->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* giver, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != RestartStory || !IsStoryteller(*giver))
            return false;
        player->CLOSE_GOSSIP_MENU();
        BeginTheldurin(*player, *giver);
        return true;
    }
};

class spell_badlands_theldurins_fist : public SpellScript
{
    PrepareSpellScript(spell_badlands_theldurins_fist);

    SpellCastResult CheckPunch()
    {
        auto driver = StoryDriver(GetCaster());
        return driver && ActiveStory(*driver) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void FilterEnemies(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* target)
        {
            return !target || (target->GetEntry() != Elemental && target->GetEntry() != Deathwing) || !SameStory(*GetCaster(), *target);
        });
    }

    void OpenHeap(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto object = GetHitGObj();
        if (object && object->GetEntry() == RockHeap && SameStory(*GetCaster(), *object))
            object->UseDoorOrButton(Lifetime / IN_MILLISECONDS, false, GetCaster());
    }

    void SelectClosedHeap(WorldObject*& target)
    {
        auto closed = [this](GameObject const* heap)
        {
            return heap && heap->GetEntry() == RockHeap && heap->getLootState() == GO_READY && SameStory(*GetCaster(), *heap);
        };
        if (target && closed(target->ToGameObject()))
            return;

        target = nullptr;
        std::list<GameObject*> nearby;
        GetCaster()->GetGameObjectListWithEntryInGrid(nearby, RockHeap, GetSpellInfo()->GetMaxRange(true));
        for (auto heap : nearby)
            if (closed(heap) && (!target || GetCaster()->GetDistance(heap) < GetCaster()->GetDistance(target)))
                target = heap;
    }

    void CheckDirectStrike(SpellEffIndex effect)
    {
        // The implicit fallback for effect 1 can be the vehicle itself when no enemy was selected.
        auto target = GetHitUnit();
        if (!target || (target->GetEntry() != Elemental && target->GetEntry() != Deathwing) || !SameStory(*GetCaster(), *target))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_badlands_theldurins_fist::CheckPunch);
        if (m_scriptSpellId == Knockback)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_badlands_theldurins_fist::FilterEnemies, EFFECT_0, TARGET_UNIT_CONE_ENEMY_104);
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_badlands_theldurins_fist::FilterEnemies, EFFECT_2, TARGET_UNIT_CONE_ENEMY_104);
            OnEffectHitTarget += SpellEffectFn(spell_badlands_theldurins_fist::CheckDirectStrike, EFFECT_1, SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT);
        }
        else if (m_scriptSpellId == OpenRock)
        {
            OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_badlands_theldurins_fist::SelectClosedHeap, EFFECT_0, TARGET_GAMEOBJECT_NEARBY_ENTRY);
            OnEffectHitTarget += SpellEffectFn(spell_badlands_theldurins_fist::OpenHeap, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        }
    }
};

struct npc_badlands_lucien_vehicle : PassiveAI
{
    explicit npc_badlands_lucien_vehicle(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (seat == 0 && apply && passenger->GetGUID() == me->ToTempSummon()->GetSummonerGUID())
            _boarded = true;
        if (seat != CowardSeat || !apply || passenger->GetGUID() != _pendingCoward || !SameStory(*me, *passenger))
            return;
        auto player = StoryDriver(me, LucienVehicle, LucienAura);
        if (!player || !ActiveStory(*player, LucienQuest))
            return;
        _coward = _pendingCoward;
        _pendingCoward.Clear();
        if (auto sun = me->GetMap()->GetGameObject(_sun); sun && SameStory(*me, *sun))
            sun->Delete();
        _sun.Clear();
        player->KilledMonsterCredit(Coward);
        Talk(11, player->GetGUID());
    }

    bool CanGrow(Player const& player) const
    {
        return !_grown && ActiveStory(player, LucienQuest);
    }

    bool CanSearch(Player const& player) const
    {
        return _grown && ActiveStory(player, LucienQuest) && player.GetQuestObjectiveData(LucienQuest, Cloud) < GiantStacks;
    }

    bool CanSearchCloud(WorldObject const* cloud) const
    {
        return cloud && cloud->ToCreature() && cloud->ToCreature()->IsAlive() &&
            std::find(_clouds.begin(), _clouds.end(), cloud->GetGUID()) != _clouds.end() && SameStory(*me, *cloud);
    }

    void Search(Player& player, Creature& cloud)
    {
        if (!CanSearch(player) || !CanSearchCloud(&cloud))
            return;
        _clouds.remove(cloud.GetGUID());
        cloud.ToTempSummon()->UnSummon();
        player.KilledMonsterCredit(Cloud);
        Talk(4 + player.GetQuestObjectiveData(LucienQuest, Cloud), player.GetGUID());
    }

    GameObject* PublishSun(Player& player)
    {
        if (!_grown || !_sun.IsEmpty() || player.GetQuestObjectiveData(LucienQuest, Cloud) != GiantStacks)
            return nullptr;
        Position position = me->GetPosition();
        position.m_positionZ += 13.0f;
        auto sun = std::make_unique<GameObject>();
        auto rotation = G3D::Quat(G3D::Matrix3::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f));
        if (!sun->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Sun, me->GetMap(),
            player.GetPhaseMask(), position, rotation, 100, GO_STATE_READY))
            return nullptr;
        sun->SetPhaseId({LucienPhase}, false);
        sun->SetSpawnedByDefault(false);
        sun->SetRespawnTime(Lifetime / IN_MILLISECONDS);
        player.BindQuestObject(LucienQuest, sun.get());
        if (!sun->EnableQuestScopedCollision())
            return nullptr;
        sun->AddPlayerInPersonnalVisibilityList(player.GetGUID());
        if (!me->GetMap()->AddToMap(sun.get()))
            return nullptr;
        _sun = sun->GetGUID();
        return sun.release();
    }

    void UseSun(Player& player, GameObject& sun)
    {
        if (!ActiveStory(player, LucienQuest) || !_grown || _summoning || !_pendingCoward.IsEmpty() || !_coward.IsEmpty() ||
            sun.GetGUID() != _sun || !SameStory(*me, sun) || !sun.isSpawned() ||
            !me->IsWithinDistInMap(&sun, 15.0f) || !me->IsWithinLOSInMap(&sun))
            return;

        _summoning = true;
        player.CastSpell(&player, CallCoward, true);
        _summoning = false;
    }

    bool CallingCoward() const { return _summoning && _pendingCoward.IsEmpty() && _coward.IsEmpty(); }
    bool HasCoward() const { return !_coward.IsEmpty(); }

    TempSummon* PublishCoward(Player& player, Position const& position)
    {
        if (!CallingCoward())
            return nullptr;
        auto coward = Summon(player, Coward, position, SummonCoward, ActorProperties);
        if (!coward)
            return nullptr;
        _pendingCoward = coward->GetGUID();
        _boardTime = 3000;
        coward->EnterVehicle(me, CowardSeat, true);
        return coward;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        auto player = StoryDriver(me, LucienVehicle, LucienAura);
        auto owner = me->ToTempSummon()->GetSummoner();
        if (!player)
        {
            if (_boarded || _remaining <= diff)
                Finish(owner ? owner->ToPlayer() : nullptr);
            else
                _remaining -= diff;
            return;
        }
        if (HasCoward() && player->GetQuestStatus(LucienQuest) == QUEST_STATUS_COMPLETE)
        {
            _farewell += diff;
            if (_farewell >= 2200 && !_thrown)
            {
                if (auto coward = me->GetMap()->GetCreature(_coward); coward && SameStory(*me, *coward))
                {
                    Talk(12, player->GetGUID());
                    coward->ExitVehicle();
                    coward->CastSpell(coward, Falling, true);
                    Position west = me->GetPosition();
                    west.m_positionY += 85.0f;
                    coward->GetMotionMaster()->MoveJump(west, 23.0f, 14.0f);
                }
                _thrown = true;
            }
            if (_farewell >= 7000)
                Finish(player);
            return;
        }
        if (!ActiveStory(*player, LucienQuest))
            return Finish(player);
        if (!_pendingCoward.IsEmpty())
        {
            if (_boardTime > diff)
                _boardTime -= diff;
            else
            {
                TC_LOG_WARN("scripts", "Lucien's Deathwing did not reach the original passenger slot; the Sun is available for retry");
                RemoveActor(_pendingCoward);
                _pendingCoward.Clear();
            }
        }
        if (!_introduced)
        {
            Talk(0, player->GetGUID());
            _introduced = true;
        }
        if (!_grown && me->GetAuraCount(ShrinkWorld) == GiantStacks)
        {
            if (!PublishClouds(*player))
            {
                TC_LOG_WARN("scripts", "Lucien's tale could not publish the clouds");
                return Finish(player);
            }
            me->RemoveAurasDueToSpell(SmallLucien);
            me->CastSpell(me, GiantLucien, true);
            _grown = true;
            player->KilledMonsterCredit(LucienVehicle);
            Talk(1, player->GetGUID());
        }
        if (_grown && _sun.IsEmpty() && !HasCoward() && player->GetQuestObjectiveData(LucienQuest, Cloud) >= GiantStacks)
        {
            player->CastSpell(player, SummonSun, true);
            if (_sun.IsEmpty())
            {
                TC_LOG_WARN("scripts", "Lucien's tale could not publish the Sun");
                return Finish(player);
            }
            player->RemoveAurasDueToSpell(LucienWeather);
            Talk(10, player->GetGUID());
        }
    }

    void Finish(Player* player)
    {
        if (_finished)
            return;
        _finished = true;
        if (player)
        {
            player->RemoveAurasDueToSpell(LucienWeather);
            player->RemoveAurasDueToSpell(SummonSun);
            RestoreStorytellers(*player, LucienVehicle, LucienAura, LucienReturn);
        }
        if (auto sun = me->GetMap()->GetGameObject(_sun); sun && SameStory(*me, *sun))
            sun->Delete();
        for (auto guid : _clouds)
            RemoveActor(guid);
        RemoveActor(_pendingCoward);
        RemoveActor(_coward);
        me->ToTempSummon()->UnSummon();
    }

private:
    void RemoveActor(ObjectGuid guid)
    {
        if (!guid.IsEmpty())
            if (auto actor = me->GetMap()->GetCreature(guid); actor && SameStory(*me, *actor))
                actor->ToTempSummon()->UnSummon();
    }

    TempSummon* Summon(Player& player, uint32 entry, Position const& position, uint32 spell, uint32 properties)
    {
        auto actor = me->GetMap()->SummonCreature(entry, position, sSummonPropertiesStore.LookupEntry(properties),
            Lifetime, me, ObjectGuid::Empty, spell, 0, player.GetGUID());
        if (!actor)
            return nullptr;
        player.BindQuestObject(LucienQuest, actor);
        actor->SetPhaseId({LucienPhase}, true);
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        return actor;
    }

    bool PublishClouds(Player& player)
    {
        uint32 const found = player.GetQuestObjectiveData(LucienQuest, Cloud);
        for (uint32 i = found; i < GiantStacks; ++i)
        {
            // The original clouds have no static spawns. Place them over the canyon trail.
            Position pos = Elementals[i];
            if (!PlaceOnGround(player, pos))
                return false;
            pos.m_positionZ += 7.0f;
            auto cloud = Summon(player, Cloud, pos, SearchCloud, ActorProperties);
            if (!cloud)
                return false;
            _clouds.push_back(cloud->GetGUID());
        }
        return true;
    }

    GuidList _clouds;
    ObjectGuid _sun, _pendingCoward, _coward;
    uint32 _remaining = 5000, _boardTime = 0, _farewell = 0;
    bool _boarded = false, _introduced = false, _grown = false, _summoning = false, _thrown = false, _finished = false;
};

npc_badlands_lucien_vehicle* LucienScene(Unit* actor)
{
    return actor && actor->GetEntry() == LucienVehicle && actor->ToCreature() ?
        CAST_AI(npc_badlands_lucien_vehicle, actor->ToCreature()->AI()) : nullptr;
}

class npc_badlands_lucien_storyteller : public CreatureScript
{
public:
    npc_badlands_lucien_storyteller() : CreatureScript("npc_badlands_lucien_storyteller") { }

    bool OnQuestAccept(Player* player, Creature* giver, Quest const* quest) override
    {
        if (quest->Id == LucienQuest)
            Begin(*player, *giver);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* giver) override
    {
        if (!IsLucien(*giver) || !ActiveStory(*player, LucienQuest))
            return false;
        auto line = sBroadcastTextStore.LookupEntry(47169);
        if (!line)
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(giver->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(line, player->GetSession()->GetSessionDbLocaleIndex()),
            GOSSIP_SENDER_MAIN, RestartStory);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(giver), giver->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* giver, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != RestartStory || !IsLucien(*giver))
            return false;
        player->CLOSE_GOSSIP_MENU();
        Begin(*player, *giver);
        return true;
    }

private:
    static bool IsLucien(Creature const& giver)
    {
        return giver.GetEntry() == Lucien && giver.GetDBTableGUIDLow() == LucienSpawn && giver.GetMapId() == 0;
    }

    static void Begin(Player& player, Creature const& giver)
    {
        if (!IsLucien(giver) || !ActiveStory(player, LucienQuest) || !giver.IsWithinDistInMap(&player, INTERACTION_DISTANCE) ||
            player.HasAura(LucienAura) || player.GetVehicleBase() || player.IsBeingTeleported())
            return;
        auto properties = sSummonPropertiesStore.LookupEntry(VehicleProperties);
        if (!properties || !sSummonPropertiesStore.LookupEntry(ActorProperties))
            return;
        player.AddAura(LucienAura, &player);
        if (!player.HasAura(LucienAura))
            return;
        player.CastSpell(&player, LucienWeather, true);

        Position start = Trailhead;
        auto shell = PlaceOnGround(player, start) ? player.GetMap()->SummonCreature(LucienVehicle, start, properties,
            Lifetime, &player, ObjectGuid::Empty, LucienAura, 0, player.GetGUID()) : nullptr;
        if (!LucienScene(shell) || !shell->GetVehicleKit())
        {
            TC_LOG_WARN("scripts", "Lucien's tale failed to publish the controlled vehicle");
            if (shell)
                shell->UnSummon();
            player.RemoveAurasDueToSpell(LucienWeather);
            RestoreStorytellers(player, LucienVehicle, LucienAura, LucienReturn);
            return;
        }
        player.BindQuestObject(LucienQuest, shell, false);
        shell->SetPhaseId({LucienPhase}, true);
        shell->setActive(true);
        shell->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        shell->CastSpell(shell, SmallLucien, true);
        player.EnterVehicle(shell, 0, true);
    }
};

class go_badlands_luciens_sun : public GameObjectScript
{
public:
    go_badlands_luciens_sun() : GameObjectScript("go_badlands_luciens_sun") { }

    bool OnGossipHello(Player* player, GameObject* sun) override
    {
        auto vehicle = player->GetVehicleBase();
        auto scene = LucienScene(vehicle);
        if (scene && StoryDriver(vehicle, LucienVehicle, LucienAura) == player)
            scene->UseSun(*player, *sun);
        return true;
    }
};

class spell_badlands_luciens_tale : public SpellScript
{
    PrepareSpellScript(spell_badlands_luciens_tale);

    SpellCastResult CheckVehicleAction()
    {
        auto scene = LucienScene(GetCaster());
        auto driver = StoryDriver(GetCaster(), LucienVehicle, LucienAura);
        if (!scene || !driver)
            return SPELL_FAILED_BAD_TARGETS;
        if (m_scriptSpellId == ShrinkWorld)
            return scene->CanGrow(*driver) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        return scene->CanSearch(*driver) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectCloud(WorldObject*& target)
    {
        auto scene = LucienScene(GetCaster());
        if (!scene || !scene->CanSearchCloud(target))
            target = nullptr;
    }

    void SearchActualCloud(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto scene = LucienScene(GetCaster());
        auto driver = StoryDriver(GetCaster(), LucienVehicle, LucienAura);
        if (auto cloud = GetHitCreature(); scene && driver && cloud)
            scene->Search(*driver, *cloud);
    }

    void PreventUngatedCredit(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
    }

    void CreateSun(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto player = GetCaster()->ToPlayer();
        auto vehicle = player ? player->GetVehicleBase() : nullptr;
        auto scene = LucienScene(vehicle);
        if (scene && StoryDriver(vehicle, LucienVehicle, LucienAura) == player && ActiveStory(*player, LucienQuest))
            if (auto sun = scene->PublishSun(*player))
                GetSpell()->ExecuteLogEffectSummonObject(effect, sun);
    }

    void CreateCoward(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto player = GetCaster()->ToPlayer();
        auto vehicle = player ? player->GetVehicleBase() : nullptr;
        auto scene = LucienScene(vehicle);
        if (scene && StoryDriver(vehicle, LucienVehicle, LucienAura) == player && ActiveStory(*player, LucienQuest) && GetHitDest())
            if (auto coward = scene->PublishCoward(*player, *GetHitDest()))
                GetSpell()->ExecuteLogEffectSummonObject(effect, coward);
    }

    void Register() override
    {
        switch (m_scriptSpellId)
        {
            case ShrinkWorld:
                OnCheckCast += SpellCheckCastFn(spell_badlands_luciens_tale::CheckVehicleAction);
                break;
            case SearchCloud:
                OnCheckCast += SpellCheckCastFn(spell_badlands_luciens_tale::CheckVehicleAction);
                OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_badlands_luciens_tale::SelectCloud, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
                OnEffectHitTarget += SpellEffectFn(spell_badlands_luciens_tale::SearchActualCloud, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
                OnEffectHitTarget += SpellEffectFn(spell_badlands_luciens_tale::PreventUngatedCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
                break;
            case SummonSun:
                OnEffectHit += SpellEffectFn(spell_badlands_luciens_tale::CreateSun, EFFECT_0, SPELL_EFFECT_OBJECT_WITH_PERSONAL_VISIBILITY);
                break;
            case SummonCoward:
                OnEffectHit += SpellEffectFn(spell_badlands_luciens_tale::CreateCoward, EFFECT_0, SPELL_EFFECT_SUMMON);
                OnEffectHitTarget += SpellEffectFn(spell_badlands_luciens_tale::PreventUngatedCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
                break;
        }
    }
};

class player_badlands_story_recovery : public PlayerScript
{
public:
    player_badlands_story_recovery() : PlayerScript("player_badlands_story_recovery") { }

    void OnLogin(Player* player) override
    {
        if (player->HasAura(StoryAura))
            RestoreStorytellers(*player);
        if (player->HasAura(LucienAura))
        {
            player->RemoveAurasDueToSpell(LucienWeather);
            player->RemoveAurasDueToSpell(SummonSun);
            RestoreStorytellers(*player, LucienVehicle, LucienAura, LucienReturn);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->HasAura(LucienAura))
        {
            if (auto scene = LucienScene(player->GetVehicleBase()))
                scene->Finish(player);
            else
                OnLogin(player);
        }
        if (!player->HasAura(StoryAura))
            return;
        auto shell = player->GetVehicleCreatureBase();
        auto scene = shell && shell->GetEntry() == TheldurinVehicle ? CAST_AI(npc_badlands_theldurin_vehicle, shell->AI()) : nullptr;
        if (scene)
            scene->Finish(player);
        else
            RestoreStorytellers(*player);
    }
};
}

void AddSC_badlands()
{
    new npc_badlands_theldurin_storyteller();
    RegisterCreatureAI(npc_badlands_theldurin_vehicle);
    RegisterCreatureAI(npc_badlands_story_enemy);
    RegisterSpellScript(spell_badlands_theldurins_fist);
    new npc_badlands_lucien_storyteller();
    RegisterCreatureAI(npc_badlands_lucien_vehicle);
    new go_badlands_luciens_sun();
    RegisterSpellScript(spell_badlands_luciens_tale);
    new player_badlands_story_recovery();
}
