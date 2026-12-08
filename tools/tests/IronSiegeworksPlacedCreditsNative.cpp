#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "LootMgr.h"

struct KillCreditQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(KillCreditQueueTag);
};
template struct FixtureAccess<KillCreditQueueTag, &Unit::m_Functions>;

struct LoadLootTableTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(LoadLootTableTag);
};
template struct FixtureAccess<LoadLootTableTag, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 Draenor = 1116, Siegeworks = 6983;
constexpr uint32 Elite = 87618, Rare = 87621, Kullah = 84384;
constexpr std::array<ObjectGuid::LowType, 12> Spawns{
    372260, 333157, 372262, 372261, 333061, 333064, 333093, 333128, 333134, 333167, 333215, 333216};

void CheckRoute(uint8 race, uint32 order, std::array<uint32, 2> quests)
{
    Map map(Draenor, 312, 0, DIFFICULTY_NONE);
    DungeonPlayer visitor(map, race);
    visitor.SetLevel(100);
    visitor.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(visitor.getLevel()));
    visitor.UpdateAreaQuestTasks(Siegeworks, 0);
    Require(visitor.GetQuestStatus(quests[0]) == QUEST_STATUS_NONE && visitor.GetQuestStatus(quests[1]) == QUEST_STATUS_INCOMPLETE,
        "The daily assault requires an order and the independent bonus task begins on arrival");
    auto const* quest = sQuestDataStore->GetQuestTemplate(order);
    Require(quest, "The faction's Siegeworks order is missing");
    visitor.AddQuest(quest, nullptr);
    visitor.UpdateAreaQuestTasks(Siegeworks, 0);
    for (auto quest : quests)
        Require(visitor.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The real faction task did not start in Iron Siegeworks");

    for (std::size_t index = 0; index < Spawns.size(); ++index)
    {
        CreatureData const* data = sObjectMgr->GetCreatureData(Spawns[index]);
        Require(data && data->mapid == Draenor && data->id != Kullah, "The native spawn or map changed");
        map.PlayerRelocation(&visitor, data->posX, data->posY, data->posZ, data->orientation);
        ObjectGuid guid = ObjectGuid::Create<HighGuid::Creature>(Draenor, data->id, Spawns[index]);
        auto* enemy = map.GetCreature(guid);
        if (!enemy)
        {
            auto owned = std::make_unique<Creature>();
            Require(owned->LoadCreatureFromDB(Spawns[index], &map), "Could not publish the real placed enemy");
            enemy = owned.release();
        }
        auto const& killCredit = enemy->GetCreatureTemplate()->KillCredit;
        Require(enemy->IsAlive() && (killCredit[0] == (index < 4 ? Rare : Elite)), "The placed enemy has unexpected credit");
        visitor.DealDamage(enemy, uint32(enemy->GetHealth()));
        Require(!enemy->IsAlive(), "The placed opponent survived the lethal player hit");
        (visitor.*Access(KillCreditQueueTag{})).Update(100);
        for (auto quest : quests)
        {
            bool const complete = index + 1 == Spawns.size();
            Require((visitor.FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE) == complete,
                "A faction task missed or prematurely reached 100 points from actual deaths");
            if (!complete)
                Require(visitor.GetQuestObjectiveData(quest, Rare) == int32(std::min<std::size_t>(index + 1, 4)) &&
                    visitor.GetQuestObjectiveData(quest, Elite) == int32(index > 3 ? index - 3 : 0) &&
                    !visitor.GetQuestObjectiveData(quest, Kullah), "Placed enemies granted the wrong counter or a Kullah credit");
        }
    }
    std::cout << "PASS Iron Siegeworks four real rares and eight real elites award both faction variants, race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        auto original = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE id=84384");
        Require(original && !original->Fetch()[0].GetUInt32(), "Review new Kullah placement before using the historical baseline");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
            "(372260,333157,372262,372261,333061,333064,333093,333128,333134,333167,333215,333216) AND map=1116 AND areaId=6983");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
        (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckRoute(RACE_HUMAN, 36674, {36822, 37585});
        CheckRoute(RACE_ORC, 36696, {36823, 37622});
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
