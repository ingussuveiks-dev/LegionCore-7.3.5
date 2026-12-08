#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "WaypointManager.h"

namespace
{
constexpr uint32 QueenQuest = 41268, Queen = 104258, QueenSpawn = 371943, QueenPath = 1467043705;
constexpr uint32 River = 7621;

struct QueenfishPet : LootPet
{
    QueenfishPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void CheckQueenfish()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(41268,41694)");
    ShadowWorldTable("quest_objectives", "QuestID IN(41268,41694)");
    ShadowWorldTable("world_quest_update", "QuestID=41268");
    ShadowWorldTable("creature", "guid=371943 AND id=104258");
    ShadowWorldTable("creature_addon", "guid=371943");
    ShadowWorldTable("creature_loot_template", "Entry=104258");
    ShadowWorldTable("waypoint_data", "id=1467043705");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "QueenQueenfish.inc"
        , 2);
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_queenfish_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_queenfish_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, QueenSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))(), "The Queenfish loot store did not load");
    sWaypointMgr->Load();
    sQuestDataStore->LoadWorldQuestTemplates();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});

    auto const* placement = sObjectMgr->GetCreatureData(QueenSpawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(QueenQuest);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(QueenQuest);
    auto const* path = sWaypointMgr->GetPath(QueenPath);
    Require(placement && quest && task && path && path->size() == 13 && task->FiltMinSkillID == SKILL_FISHING &&
        task->FiltMinSkillValue == 75, "Queenfish spawn, quest or native patrol is incorrect");
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(QueenQuest, quest->QuestInfoID, 10934);
    Require(rotation && rotation->Timer == 43200, "Existing Queenfish rotation not found");
    Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Queenfish rotation could not start");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        auto const guid = QueenQuest * 10 + race;
        Map map(MapId, guid, 0, DIFFICULTY_NONE);
        map.LoadGrid(placement->posX, placement->posY);
        auto* fish = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Queen, QueenSpawn));
        Require(fish && fish->IsAlive() && fish->CanSwim() && !fish->CanFly() && fish->GetWaypointPath() == QueenPath,
            "Canonical Queenfish creature could not load its swimming patrol");
        if (race == RACE_HUMAN)
        {
            for (auto const& node : *path)
            {
                LiquidData liquid{};
                uint32 zone, area;
                map.GetZoneAndAreaId(zone, area, node.x, node.y, node.z);
                Require(zone == Azsuna && area == River && map.IsInWater(node.x, node.y, node.z, &liquid) &&
                    node.z > liquid.depth_level && node.z < liquid.level, "Queenfish patrol crosses dry ground or leaves the actual task area");
            }
        }
        LootPlayer player(KeepSession(map, "Queen Queenfish"), map, guid, fish->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QueenQuest) == MAX_QUEST_LOG_SIZE, "The Queenfish task bypassed Uniting the Isles");
        player.SetSkill(SKILL_FISHING, 1, 74, 800);
        player.SetRewardedQuest(Unlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QueenQuest) == MAX_QUEST_LOG_SIZE, "The Queenfish task ignored Fishing 75");
        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        sQuestDataStore->WorldLegionInvasionZoneID = Azsuna;
        player.RefreshWorldQuestAreaTasks();
        auto const invasionSlot = player.FindQuestSlot(QueenQuest);
        sQuestDataStore->WorldLegionInvasionZoneID = 0;
        Require(invasionSlot == MAX_QUEST_LOG_SIZE, "Queenfish task was offered during the Azsuna assault");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QueenQuest) < MAX_QUEST_LOG_SIZE && player.CanRewardWorldQuest(quest), "Cannot accept native Queenfish task at its spawn");
        QueenfishPet pet(player, map);
        Unit& killer = race == RACE_HUMAN ? static_cast<Unit&>(player) : pet;
        killer.DealDamage(fish, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Advance(player, 400);
        if (fish->IsAlive() || !player.WorldQuestCompleted(QueenQuest))
            std::cerr << "Queenfish alive=" << fish->IsAlive() << " tap=" << (fish->GetLootRecipient() == &player)
                      << " quest=" << player.GetQuestStatus(QueenQuest) << " objective=" << player.GetQuestObjectiveData(QueenQuest, Queen) << '\n';
        Require(!fish->IsAlive() && player.WorldQuestCompleted(QueenQuest), "Native Queenfish death did not complete the matching task");
        std::cout << "PASS Queenfish native spawn, rotation, skill and kill reward for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckQueenfish, false); }
