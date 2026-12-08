#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GameObjectModel.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

struct RiflemanAutoAttack
{
    using Type = bool SmartAI::*;
    friend Type Access(RiflemanAutoAttack);
};
template struct FixtureAccess<RiflemanAutoAttack, &SmartAI::mCanAutoAttack>;

struct SmartEventPhase
{
    using Type = uint32 SmartScript::*;
    friend Type Access(SmartEventPhase);
};
template struct FixtureAccess<SmartEventPhase, &SmartScript::mEventPhase>;

namespace
{
unsigned InvalidLinks(SmartAIEventList const& script)
{
    unsigned broken = 0;
    for (auto const& event : script)
    {
        if (!event.link)
            continue;
        auto const linked = std::find_if(script.begin(), script.end(), [&](auto const& candidate)
        {
            return candidate.event_id == event.link;
        });
        if (linked == script.end() || linked->GetEventType() != SMART_EVENT_LINK || !linked->GetActionType())
            ++broken;
    }
    return broken;
}

Creature& FindActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "The original Northrend actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && dynamic_cast<SmartAI*>(actor->AI()), "The original actor did not load with native SmartAI");
    return *actor;
}

void CheckNorthrendLinks()
{
    auto const migration = sConfigMgr->GetStringDefault("NorthrendSmartLinks.Migration", "");
    bool const baseline = migration.empty();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(27225,23689,24170)");
    ShadowWorldTable("creature", "map=571 AND guid IN(49159,52918)");
    ShadowWorldTable("gameobject_template", "entry=186598");
    if (!baseline)
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();

    auto const riflemanScript = sSmartScriptMgr->GetScript(27225, SMART_SCRIPT_TYPE_CREATURE);
    auto const drakeScript = sSmartScriptMgr->GetScript(23689, SMART_SCRIPT_TYPE_CREATURE);
    Require(!riflemanScript.empty() && !drakeScript.empty() &&
        InvalidLinks(riflemanScript) == (baseline ? 4u : 0u) && InvalidLinks(drakeScript) == (baseline ? 1u : 0u),
        "The actual loaded SmartScript graph does not match the target link repair");

    constexpr uint32 Northrend = 571;
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Northrend, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Northrend, {}}});
    Map map(Northrend, 300, 0, DIFFICULTY_NONE);
    auto& rifleman = FindActor(map, 27225, 49159);
    auto* riflemanAI = static_cast<SmartAI*>(rifleman.AI());
    Require(!riflemanAI->CanCombatMove() && (riflemanAI->*Access(RiflemanAutoAttack{})) == baseline,
        "The actual Rifleman respawn did not admit its linked stop-autoattack action");

    auto& drake = FindActor(map, 23689, 52918);
    auto* drakeAI = static_cast<SmartAI*>(drake.AI());
    Position lure = drake.GetPosition();
    lure.RelocateOffset({12.f, 0.f, 0.f, 0.f});
    auto* bunny = drake.SummonCreature(24170, lure, TEMPSUMMON_TIMED_DESPAWN, 60000);
    Require(bunny && !drakeAI->GetFollowGuid(), "The controlled gastritis lure could not be published");
    drakeAI->GetScript()->OnUpdate(10001);
    Require(drakeAI->GetFollowGuid() == bunny->GetGUID() && (drakeAI->GetScript()->*Access(SmartEventPhase{})) == 1,
        "The native drake did not follow its own gastritis lure and enter phase one");

    std::cout << (baseline ? "BASELINE original Rifleman and Proto-Drake callbacks reproduced their invalid links\n" :
        "PASS native Rifleman respawn, four repaired links, and Proto-Drake follow and phase without recursion\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNorthrendLinks, false); }
