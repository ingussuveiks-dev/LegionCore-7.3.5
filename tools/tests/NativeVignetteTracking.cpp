#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Legion = 1220;
struct TrackingSource
{
    uint32 Quest;
    uint32 CreatureEntry;
    uint64 Spawn;
    float X;
    float Y;
    Team FightingTeam;
};
constexpr TrackingSource Sources[] = {
    {38625, 92591, 290768, 2944.51f, 2597.82f, ALLIANCE},
    {38627, 92609, 289841, 4292.10f, 2456.29f, HORDE},
    {38630, 92633, 289835, 4292.95f, 2456.80f, ALLIANCE},
    {38712, 92951, 290818, 2965.77f, 2296.81f, HORDE},
    {38774, 93166, 290606, 3249.91f, 2333.95f, TEAM_OTHER},
    {42221, 106990, 270792, -694.205f, 5504.99f, TEAM_OTHER},
};

struct TrackingPet : LootPet
{
    TrackingPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadVignetteInputs()
{
    LoadBarrensQuests(
#include "NativeVignetteTracking.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(290768,289841,289835,290818,290606,270792)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(92591,92609,92633,92951,93166,106990,-290768,-289841,-289835,-290818,-290606,-270792)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(92591,92609,92633,92951,93166,106990)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(92591,92609,92633,92951,93166,106990)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    Require(LootTemplates_Creature.LoadAndCollectLootIds(loaded) > 0, "The original rare creature loot did not load");
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

void CheckVignettes()
{
    LoadVignetteInputs();
    for (TrackingSource const& source : Sources)
        for (uint8 race : {RACE_HUMAN, RACE_TAUREN})
        {
            Map map(Legion, 10 * source.Quest + race, 0, DIFFICULTY_NONE);
            map.LoadGrid(source.X, source.Y);
            auto* target = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, source.CreatureEntry, source.Spawn));
            Require(target && target->GetTrackingQuestID() == source.Quest, "Placed rare did not load the expected vignette quest");
            LootPlayer player(KeepSession(map, "Vignette quest visitor"), map, 10 * source.Quest + race, target->GetPosition());
            PrepareVisitor(player, race);
            player.SetLevel(100);
            auto quest = sQuestDataStore->GetQuestTemplate(source.Quest);
            Require(quest && quest->HasFlag(QUEST_FLAGS_TRACKING) && player.CanTakeQuest(quest, false) &&
                !player.GetQuestRewardStatus(source.Quest) && player.GetQuestStatus(source.Quest) == QUEST_STATUS_NONE,
                "Native player was not eligible for the hidden receipt");
            bool const canFight = source.FightingTeam == TEAM_OTHER || player.GetTeam() == source.FightingTeam;
            Require(player.IsValidAttackTarget(target) == canFight, "Native faction reaction differed from the placed rare's team");
            if (!canFight)
                continue;
            if (race == RACE_TAUREN)
            {
                TrackingPet pet(player, map);
                pet.DealDamage(target, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            }
            else
                player.DealDamage(target, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Advance(player, 200);
            Require(!target->IsAlive() && player.GetQuestRewardStatus(source.Quest) && player.FindQuestSlot(source.Quest) == MAX_QUEST_LOG_SIZE,
                "Native kill did not reward the hidden quest without a log slot");
            std::cout << "PASS vignette quest " << source.Quest << " credited by the real rare death, race " << unsigned(race) << '\n';
        }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVignettes, false); }