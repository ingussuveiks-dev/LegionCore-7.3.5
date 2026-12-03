#define ROCKAWAY_NATIVE_SUPPORT_ONLY
#include "RockawayOffensiveNative.cpp"
#include "GameObject.h"

void AddSC_generic_spell_scripts();

namespace
{
constexpr uint32 Northrend = 571;
constexpr uint32 SpawnBloodPool = 63471;
constexpr uint32 PoolOfBlood = 194479;

void CheckBloodPool(bool baseline)
{
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Northrend, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Northrend, {}}});
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    GameTime::UpdateGameTimers();

    Map map(Northrend, 300, 9997002, DIFFICULTY_NONE);
    for (float x = 2780.0f; x >= 2220.0f; x -= 20.0f)
    {
        for (float y = 6630.0f; y <= 6950.0f; y += 20.0f)
        {
            LiquidData liquid;
            if (!map.getLiquidStatus(x, y, -5.0f, MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN, &liquid) ||
                liquid.level - liquid.depth_level < 6.0f)
                continue;

            Position underWater(x, y, liquid.level - 4.0f, 0.0f);
            map.LoadGrid(x, y);
            Actor caster(&map, 25482, 900100, underWater);
            Require(map.AddToMap(static_cast<Creature*>(&caster)), "Unable to place a native caster in Borean Tundra water");
            Require(caster.CastSpell(&caster, SpawnBloodPool, true) == SPELL_CAST_OK, "Native pool summon failed");
            GameObject* pool = caster.FindNearestGameObject(PoolOfBlood, 12.0f);
            Require(pool && pool->GetGoType() == GAMEOBJECT_TYPE_FISHINGHOLE && pool->GetGOInfo()->GetLootId() == 27003,
                "Native spell did not create an original Pool of Blood with its real loot key");
            float expectedZ = baseline ? underWater.GetPositionZ() : liquid.level;
            Require(std::abs(pool->GetPositionZ() - expectedZ) < 0.1f, "Pool height differs from the original underwater or repaired surface behavior");
            pool->Delete();
            map.RemoveAllObjectsInRemoveList();
            std::cout << (baseline ? "EXPECTED_BROKEN: pool appears four yards below the surface.\n" :
                "PASS: native 63471 creates the original fishing hole on the actual Borean water surface.\n");
            return;
        }
    }
    throw std::runtime_error("No deep water found within the Sand Turtle coastline sample");
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_generic_spell_scripts();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
        CheckBloodPool(sConfigMgr->GetBoolDefault("NativeBloodPool.Original", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
