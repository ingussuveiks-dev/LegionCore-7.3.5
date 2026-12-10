#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "QuestPackets.h"

namespace
{
constexpr uint32 Talador = 1116, DefilingCrystal = 228051;

struct Route
{
    uint8 Race;
    uint32 Quest, Previous, Other;
    ObjectGuid::LowType Giver;
};

constexpr Route Alliance{RACE_HUMAN, 33969, 34452, 33972, 378822};
constexpr Route Horde{RACE_ORC, 33972, 34451, 33969, 330781};

void LoadPlacements()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(378822,330781)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND areaId=6918 AND id=228051");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=228051");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33969,33972)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33969,33972)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void CheckRoute(Route const& route, bool baseline)
{
    Map map(Talador, route.Quest, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2469000 + route.Quest);
    Prepare(player);
    player.SetLevel(94);
    auto& giver = FindEnemy(map, route.Giver);
    Approach(player, map, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(!player.IsActiveQuest(route.Quest), "Vile Defilers offered without Light's Rest");
    player.SetRewardedQuest(route.Previous);
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.IsActiveQuest(route.Other),
        "The original faction giver did not offer Vile Defilers");

    auto const spawns = WorldDatabase.Query("SELECT guid FROM gameobject ORDER BY guid");
    Require(bool(spawns), "Defiling Crystal placements are missing");
    uint32 count = 0;
    do
    {
        auto const guid = spawns->Fetch()[0].GetUInt64();
        auto const* placement = sObjectMgr->GetGOData(guid);
        Require(placement, "A Defiling Crystal placement failed to load");
        map.LoadGrid(placement->posX, placement->posY);
        auto* crystal = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Talador, DefilingCrystal, guid));
        Require(crystal && crystal->GetAreaId() == 6918 && crystal->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            crystal->GetGOInfo()->GetLockId() == 99, "A Defiling Crystal lost its original lock or area");
        crystal->Update(5000);
        Require(crystal->ActivateToQuest(&player), "The original crystal is not usable by the quest participant");
        if (!baseline && !count)
        {
            DungeonPlayer visitor(map, route.Race, 2472000 + route.Quest);
            Prepare(visitor);
            Approach(visitor, map, *crystal);
            Require(!crystal->ActivateToQuest(&visitor), "A crystal offered interaction without Vile Defilers");
            Use(visitor, *crystal);
            Require(crystal->getLootState() == GO_READY, "An inactive player consumed a Defiling Crystal");
        }
        Approach(player, map, *crystal, 30.f);
        Use(player, *crystal);
        if (baseline)
        {
            Require(player.GetQuestObjectiveData(route.Quest, DefilingCrystal) == 1, "The original out-of-range credit did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL the old Defiling Crystal credited an out-of-range request, race "
                << unsigned(route.Race) << '\n';
            return;
        }
        Require(crystal->getLootState() == GO_READY && player.GetQuestObjectiveData(route.Quest, DefilingCrystal) == count,
            "A distant crystal interaction was accepted");
        Approach(player, map, *crystal);
        Use(player, *crystal);
        Use(player, *crystal);
        Require(player.GetQuestObjectiveData(route.Quest, DefilingCrystal) == ++count, "A crystal failed to credit exactly once");
    } while (count < 5 && spawns->NextRow());
    Require(count == 5 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Vile Defilers did not complete after five crystals");

    Approach(player, map, giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.IsActiveQuest(route.Quest), "The original faction receiver did not grant the reward");
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(money == player.GetMoney(), "The repeated turn-in paid again");
    std::cout << "PASS Vile Defilers accepted, used five crystals and rewarded at the original giver, race "
        << unsigned(route.Race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto const schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        LoadPlacements();
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Talador, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Talador, {}}});
        bool const baseline = std::getenv("LEGION_DEFILING_CRYSTALS_BASELINE");
        CheckRoute(Alliance, baseline);
        CheckRoute(Horde, baseline);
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
