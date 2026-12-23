#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <map>
#include <memory>

using uint8 = std::uint8_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;
using int32 = std::int32_t;

#include "SharasdalLoot.h"

constexpr uint32 CLASS_SHAMAN = 7, QUEST_STATUS_COMPLETE = 1, QUEST_STATUS_INCOMPLETE = 3;
constexpr uint32 GAMEOBJECT_FIELD_FLAGS = 17, GO_FLAG_NOT_SELECTABLE = 16, OBJECT_FIELD_DYNAMIC_FLAGS = 7;
constexpr uint32 GO_READY = 1, GO_JUST_DEACTIVATED = 3;
constexpr int SPELL_CAST_OK = 0;
unsigned warnings = 0;
#define TC_LOG_WARN(...) (++warnings)

struct ObjectGuid
{
    uint64 Id = 0;
    void Clear() { Id = 0; }
    bool operator==(ObjectGuid other) const { return Id == other.Id; }
};

struct GameObject;
struct Player;
struct Unit
{
    virtual ~Unit() = default;
    virtual Player* ToPlayer() { return nullptr; }
};
struct Map {} here, elsewhere;
struct Item { ObjectGuid GetGUID() { return {14}; } };
struct QuestStatus { std::shared_ptr<uint8> ScriptLifetime = std::make_shared<uint8>(); };
struct CriteriaProgress { uint32 Counter; };
struct Scenario
{
    uint32 Id = 1066, Step = 5;
    std::map<uint32, CriteriaProgress> Progress{{47380, {1}}, {47133, {1}}};
    uint32 GetScenarioId() const { return Id; }
    uint32 GetCurrentStep() const { return Step; }
    Scenario const& GetAchievementMgr() const { return *this; }
    auto const* GetCriteriaProgressMap() const { return &Progress; }
};
struct ScenarioManager
{
    Scenario State;
    Scenario* GetScenario(uint32 instance) { return instance == 12 ? &State : nullptr; }
} scenarioManager;
auto* sScenarioMgr = &scenarioManager;

struct Player : Unit
{
    Map* Location = &here;
    bool Alive = true, InPhase = true, InSight = true, Rewarded = false, Carried = false, Banked = false;
    bool InScene = false, FailCast = false;
    uint32 Class = CLASS_SHAMAN, Quest = QUEST_STATUS_INCOMPLETE, LastSpell = 0, Casts = 0;
    float ObjectDistance = 1.0f, LandingDistance = 1.0f;
    Item Weapon;
    QuestStatus Attempt;

    Player* ToPlayer() override { return this; }
    bool IsInWorld() const { return true; }
    bool CanContact() const { return true; }
    bool IsAlive() const { return Alive; }
    bool isGameMaster() const { return false; }
    bool IsBeingTeleported() const { return false; }
    uint32 getClass() const { return Class; }
    Map* GetMap() const { return Location; }
    uint32 GetMapId() const { return Location == &here ? SharasdalLoot::Map : 1; }
    uint32 GetInstanceId() const { return Location == &here ? 12 : 13; }
    bool InSamePhase(GameObject const*) const { return InPhase; }
    bool canSeeOrDetect(GameObject const*) const { return InSight; }
    bool IsWithinLOSInMap(GameObject const*) const { return InSight; }
    bool IsWithinDistInMap(GameObject const*, float range) const { return ObjectDistance <= range; }
    float GetExactDist(GameObject const*) const { return ObjectDistance; }
    float GetExactDist(float x, float y, float z) const
    {
        assert(x == 50.5781f && y == 802.392f && z == 805.731f);
        return LandingDistance;
    }
    bool GetQuestRewardStatus(uint32 id) const { assert(id == 40341); return Rewarded; }
    uint32 GetQuestStatus(uint32 id) const { assert(id == 40341); return Quest; }
    QuestStatus* getQuestStatus(uint32 id) { assert(id == 40341); return Quest ? &Attempt : nullptr; }
    bool HasAura(uint32 id) const { assert(id == 209684); return InScene; }
    void RemoveAurasDueToSpell(uint32 id) { assert(id == 209684); InScene = false; }
    bool HasItemCount(uint32 id, uint32 count, bool bank) const { assert(id == 128911 && count == 1); return Carried || (bank && Banked); }
    Item* GetItemByEntry(uint32 id) { assert(id == 128911); return Carried ? &Weapon : nullptr; }
    ObjectGuid GetGUID() const { return {5}; }
    void AddQuestDelayedEvent(uint32 id, uint32 delay, std::function<void()>)
    {
        assert(id == 40341 && !delay);
        Attempt.ScriptLifetime = std::make_shared<uint8>();
    }
    int CastSpell(Player* target, uint32 spell, bool triggered)
    {
        assert(target == this && triggered);
        LastSpell = spell;
        ++Casts;
        return FailCast ? 1 : SPELL_CAST_OK;
    }
};

struct GameObjectAI
{
    virtual ~GameObjectAI() = default;
    virtual uint32 GetData(uint32) { return 0; }
};
struct GameObject
{
    uint32 Entry = SharasdalLoot::Chest, State = GO_READY, Updates = 0;
    uint64 Spawn = SharasdalLoot::Spawn;
    bool Locked = false;
    GameObjectAI* Controller = nullptr;

    bool IsInWorld() const { return true; }
    bool isSpawned() const { return true; }
    uint32 GetEntry() const { return Entry; }
    uint64 GetDBTableGUIDLow() const { return Spawn; }
    uint32 GetMapId() const { return SharasdalLoot::Map; }
    Map* GetMap() const { return &here; }
    uint32 GetInstanceId() const { return 12; }
    float GetInteractionDistance() const { return 5.0f; }
    bool HasFlag(uint32 field, uint32 flag) const { assert(field == GAMEOBJECT_FIELD_FLAGS && flag == GO_FLAG_NOT_SELECTABLE); return Locked; }
    GameObjectAI* AI() const { return Controller; }
    uint32 getLootState() const { return State; }
    void SetLootState(uint32 state) { State = state; }
    void ForceValuesUpdateAtIndex(uint32 index) { assert(index == OBJECT_FIELD_DYNAMIC_FLAGS); ++Updates; }
    bool ActivateToQuest(Player* target) const;
};

struct SpellTargetPosition
{
    uint32 target_mapId = 1600;
    float target_X = 50.5781f, target_Y = 802.392f, target_Z = 805.731f;
};
struct SpellManager
{
    SpellTargetPosition Position;
    SpellTargetPosition const* GetSpellTargetPosition(uint32 spell) const { assert(spell == 209683); return &Position; }
} spellManager;
auto* sSpellMgr = &spellManager;

namespace SharasdalAcquisition
{
#include "AcquisitionAdmission.inc"
}

struct Pickup : GameObjectAI
{
    explicit Pickup(GameObject& object) : go(&object) { go->Controller = this; }
    GameObject* go;
    ObjectGuid claimant, item, stored;
    std::weak_ptr<uint8> attempt;
    uint32 stage = 0, elapsed = 0, retry = 0, tries = 0;
    bool busy = false, sceneOwned = false;

#include "PickupController.inc"
};
struct GameObjectScript
{
    virtual ~GameObjectScript() = default;
    virtual bool OnGossipHello(Player*, GameObject*) = 0;
    virtual void OnLootStateChanged(GameObject*, uint32, Unit*) = 0;
};
struct PickupEvents : GameObjectScript
{
    using AI = Pickup;
#include "PickupEvents.inc"
};
#include "PickupHint.inc"

int main()
{
    GameObject weapon;
    Pickup controller(weapon);
    PickupEvents events;
    Player player;
    Unit pet;
    auto& scenario = scenarioManager.State;

    assert(weapon.ActivateToQuest(&player));
    weapon.Locked = true;
    assert(!weapon.ActivateToQuest(&player) && events.OnGossipHello(&player, &weapon));
    weapon.Locked = false;
    player.InPhase = false;
    assert(!weapon.ActivateToQuest(&player) && events.OnGossipHello(&player, &weapon));
    player.InPhase = true;
    player.Location = &elsewhere;
    assert(!weapon.ActivateToQuest(&player));
    player.Location = &here;
    player.Quest = 0;
    assert(!weapon.ActivateToQuest(&player));
    player.Quest = QUEST_STATUS_COMPLETE;
    assert(weapon.ActivateToQuest(&player));
    player.Rewarded = true;
    assert(!weapon.ActivateToQuest(&player));
    player.Rewarded = false;
    weapon.Controller = nullptr;
    assert(!weapon.ActivateToQuest(&player));
    weapon.Controller = &controller;
    ++weapon.Spawn;
    assert(!weapon.ActivateToQuest(&player));
    --weapon.Spawn;
    scenario.Step = 6;
    assert(!weapon.ActivateToQuest(&player));
    scenario.Step = 5;
    scenario.Progress[47133].Counter = 0;
    assert(events.OnGossipHello(&player, &weapon) && !player.Casts);
    scenario.Progress[47133].Counter = 1;
    assert(!events.OnGossipHello(&player, &weapon) && !player.Casts);

    weapon.State = GO_JUST_DEACTIVATED;
    events.OnLootStateChanged(&weapon, GO_JUST_DEACTIVATED, &player);
    assert(!player.Casts);
    player.Banked = true;
    assert(events.OnGossipHello(&player, &weapon) && !player.Casts);
    player.Carried = true;
    player.ObjectDistance = 0;
    player.LandingDistance = 0.9f;
    events.OnLootStateChanged(&weapon, GO_JUST_DEACTIVATED, &pet);
    assert(!player.Casts);
    events.OnLootStateChanged(&weapon, GO_JUST_DEACTIVATED, &player);
    assert(player.Casts == 1 && player.LastSpell == 209683 && weapon.State == GO_READY);
    assert(weapon.Updates == 1 && !weapon.ActivateToQuest(&player));
    assert(events.OnGossipHello(&player, &weapon) && player.Casts == 1);
    controller.Cancel(&player);
    assert(weapon.Updates == 2 && weapon.ActivateToQuest(&player));

    player.ObjectDistance = 0.9f;
    player.LandingDistance = 0;
    player.FailCast = true;
    player.Attempt.ScriptLifetime.reset();
    assert(events.OnGossipHello(&player, &weapon));
    assert(player.LastSpell == 209684 && player.Casts == 2 && warnings == 1);
    assert(weapon.Updates == 4 && weapon.ActivateToQuest(&player) && player.Attempt.ScriptLifetime);
    player.FailCast = false;
    assert(events.OnGossipHello(&player, &weapon));
    assert(player.Casts == 3 && player.LastSpell == 209684 && !weapon.ActivateToQuest(&player));
    std::cout << "PASS Sharas'dal pickup hint, real loot receipt boundary, bank-only/pet denial, original landing, failed cast and retry\n";
}
