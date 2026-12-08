#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"

namespace
{
struct Placement
{
    uint64 Guid;
    uint32 Entry;
    uint32 RetiredDisplay;
    uint32 NativeDisplay;
};

constexpr Placement Placements[] = {
    {73373, 27241, 24446, 17166}, {73374, 27241, 24446, 17166},
    {73318, 27661, 24472, 27913}, {73319, 27661, 24472, 27913},
    {73320, 27661, 24472, 27913}, {73321, 27661, 24472, 27913},
    {58374, 24258, 26101, 33997}, {58381, 24258, 26101, 33997},
    {58382, 24258, 26101, 33997}, {58383, 24258, 26101, 33997},
};

void CheckDisplayOverrides()
{
    auto const migration = sConfigMgr->GetStringDefault("NorthrendDisplays.Migration", "");
    bool const baseline = migration.empty();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("creature", "map=571 AND id IN(27241,27661,24258)");
    if (!baseline)
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();

    constexpr uint32 Northrend = 571;
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Northrend, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Northrend, {}}});
    Map map(Northrend, 300, 0, DIFFICULTY_NONE);
    for (auto const& placement : Placements)
    {
        auto const* data = sObjectMgr->GetCreatureData(placement.Guid);
        Require(data && data->id == placement.Entry &&
            data->displayid == (baseline ? placement.RetiredDisplay : 0), "Incorrect Northrend spawn override");
        Require(!sCreatureDisplayInfoStore.LookupEntry(placement.RetiredDisplay) &&
            sCreatureDisplayInfoStore.LookupEntry(placement.NativeDisplay), "Installed 26972 display catalog differs");

        map.LoadGrid(data->posX, data->posY);
        auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Northrend, placement.Entry, placement.Guid));
        if (baseline)
            Require(!creature, "The removed display unexpectedly admitted its original spawn");
        else
            Require(creature && creature->GetNativeDisplayId() == placement.NativeDisplay && creature->IsInWorld(),
                "The original Northrend spawn did not load with its native template model");
    }
    std::cout << (baseline ? "BASELINE ten original spawns fail with their removed display overrides\n" :
        "PASS ten original Northrend spawns loaded with their Legion template displays\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDisplayOverrides, false); }
