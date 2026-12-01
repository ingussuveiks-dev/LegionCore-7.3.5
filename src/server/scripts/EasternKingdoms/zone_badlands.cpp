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

// The canyon placements follow the original quest POI and the extracted terrain.
Position const Trailhead{-7122.0f, -2718.0f, 249.0f, 5.06f};
Position const Storytellers{-7128.51f, -2705.3f, 250.22f, 4.07f};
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

bool ActiveStory(Player const& player)
{
    return player.IsAlive() && !player.IsSpectator() && player.GetMapId() == 0 && player.GetZoneId() == Badlands &&
        player.GetQuestStatus(TheldurinQuest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(TheldurinQuest) < MAX_QUEST_LOG_SIZE;
}

Player* StoryDriver(Unit* vehicle)
{
    auto shell = vehicle ? vehicle->ToTempSummon() : nullptr;
    auto kit = shell ? shell->GetVehicleKit() : nullptr;
    auto seat = kit ? kit->GetPassenger(0) : nullptr;
    auto rider = seat ? seat->ToPlayer() : nullptr;
    if (!rider || shell->GetEntry() != TheldurinVehicle || shell->GetSummonerGUID() != rider->GetGUID() ||
        !shell->HasQuestObjectScope() || shell->IsQuestObjectExpired() || rider->GetVehicleBase() != shell || !rider->HasAura(StoryAura))
        return nullptr;
    return rider;
}

bool SameStory(WorldObject const& caster, WorldObject const& object)
{
    auto scope = caster.GetQuestObjectScope().lock();
    return scope && scope == object.GetQuestObjectScope().lock() && object.CanTargetQuestObject(&caster);
}

void RestoreStorytellers(Player& player)
{
    if (Unit* vehicle = player.GetVehicleBase(); vehicle && vehicle->GetEntry() == TheldurinVehicle)
        player.ExitVehicle();
    player.RemoveAurasDueToSpell(StoryAura);
    if (player.GetMapId() == 0 && player.GetZoneId() == Badlands && !player.IsBeingTeleportedFar() && !player.GetVehicleBase())
        player.NearTeleportTo(Storytellers, true);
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

class player_badlands_theldurin_story : public PlayerScript
{
public:
    player_badlands_theldurin_story() : PlayerScript("player_badlands_theldurin_story") { }

    void OnLogin(Player* player) override
    {
        if (player->HasAura(StoryAura))
            RestoreStorytellers(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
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
    new player_badlands_theldurin_story();
}
