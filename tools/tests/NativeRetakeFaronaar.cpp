#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DB2LoadInfo.h"

struct FaronaarAreaTasks
{
    using Type = QuestAreaTaskMap QuestDataStoreMgr::*;
    friend Type Access(FaronaarAreaTasks);
};
template struct FixtureAccess<FaronaarAreaTasks, &QuestDataStoreMgr::_questAreaTaskStore>;

struct FaronaarKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(FaronaarKillQueue);
};
template struct FixtureAccess<FaronaarKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Legion = 1220;
constexpr uint32 Faronaar = 7349;
constexpr uint32 Retake = 36811;
constexpr uint32 AreaGroup = 4251;
constexpr uint32 Resources = 1220;

struct Credit
{
    uint32 Objective, Entry, OriginalAmount, NativeAmount;
    float OriginalWeight, NativeWeight;
};

constexpr Credit Restored[] = {
    {277308, 239676, 40, 20, 2.5f, 5.0f},
    {277309, 90662, 7, 4, 15.0f, 25.0f},
    {277310, 90663, 7, 4, 15.0f, 25.0f},
    {283837, 106629, 5, 4, 20.0f, 25.0f}
};

class FaronaarPet : public LootPet
{
public:
    FaronaarPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadFaronaar(std::string const& data, bool baseline)
{
    LoadBarrensQuests(
#include "NativeRetakeFaronaar.inc"
        , 3);
    auto quest = sQuestDataStore->GetQuestTemplate(Retake);
    auto task = sQuestV2CliTaskStore.LookupEntry(Retake);
    Require(quest && quest->Type == QUEST_TYPE_TASK && quest->AreaGroupID == AreaGroup && !quest->IsWorld() &&
        task && task->ConditionID == 39583 && task->FiltCompletedQuestLogic == 2 &&
        task->FiltCompletedQuest[0] == 36920 && task->FiltCompletedQuest[1] == 40815 &&
        task->FiltMinLevel == 98 && task->FiltMaxLevel == 109, "Missing original Faronaar admission");
    auto& areas = sQuestDataStore->*Access(FaronaarAreaTasks{});
    for (uint32 area : sDB2Manager.GetAreasForGroup(AreaGroup))
        areas[area].insert(quest);
    Require(areas.count(Faronaar), "Missing Faronaar area membership");

    DB2Storage<QuestObjectiveEntry> objectives("QuestObjective.db2", QuestObjectiveLoadInfo::Instance());
    Require(objectives.Load(data, 0), "Cannot load original QuestObjective.db2");
    for (auto const& credit : Restored)
    {
        auto native = objectives.LookupEntry(credit.Objective);
        Require(native && native->QuestID == Retake && native->ObjectID == int32(credit.Entry) &&
            native->Amount == int32(credit.NativeAmount), "The original client objective did not match");
        auto const& rows = quest->GetObjectives();
        auto row = std::find_if(rows.begin(), rows.end(), [&credit](auto const& objective)
        {
            return objective.ID == credit.Objective;
        });
        Require(row != rows.end() && row->Flags == 92 && row->Type == native->Type && row->ObjectID == native->ObjectID &&
            row->Amount == int32(baseline ? credit.OriginalAmount : credit.NativeAmount) &&
            row->TaskStep == (baseline ? credit.OriginalWeight : credit.NativeWeight), "Unexpected Faronaar progress row");
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=1220 AND phaseID='' AND id IN(90659,90660,90662,90663,103176,106629)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Missing game server strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    sObjectMgr->LoadCreatures();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry IN (SELECT DISTINCT id FROM creature))";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

Creature& PlacedEnemy(Map& map, uint64 spawn, uint32 entry)
{
    auto spot = sObjectMgr->GetCreatureData(spawn);
    Require(spot && spot->id == entry, "Missing Faronaar encounter placement");
    map.LoadGrid(spot->posX, spot->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, entry, spawn));
    Require(actor && actor->IsAlive(), "The Faronaar enemy did not publish");
    return *actor;
}

void CheckRoute(uint8 race, uint32 prerequisite, bool withPet, bool baseline)
{
    Map map(Legion, 899 + race, 0, DIFFICULTY_NONE);
    auto& first = PlacedEnemy(map, 269416, 106629);
    LootPlayer player(KeepSession(map, "Faronaar visitor"), map, 2777490 + race, first.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.UpdateAreaQuestTasks(Faronaar, 0);
    Require(!player.IsActiveQuest(Retake), "A visitor without either story branch started the bonus task");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(prerequisite);
    player.UpdateAreaQuestTasks(Faronaar, 0);
    Require(player.IsActiveQuest(Retake), "The genuine alternative story branch did not start the bonus task");

    auto spawns = WorldDatabase.Query("SELECT guid,id,areaId FROM creature ORDER BY "
        "FIELD(id,106629,90663,90662,103176,90659,90660),guid");
    Require(bool(spawns), "No original Faronaar enemies loaded");
    float repairedProgress = 0;
    float originalProgress = 0;
    unsigned kills = 0;
    auto const areas = sDB2Manager.GetAreasForGroup(AreaGroup);
    do
    {
        auto row = spawns->Fetch();
        uint32 const entry = row[1].GetUInt32();
        uint32 const area = row[2].GetUInt32();
        if (std::find(areas.begin(), areas.end(), area) == areas.end())
            continue;
        auto const& actorData = sQuestDataStore->GetQuestTemplate(Retake)->GetObjectives();
        auto found = std::find_if(actorData.begin(), actorData.end(), [entry](auto const& objective)
        {
            return uint32(objective.ObjectID) == entry;
        });
        Require(found != actorData.end(), "An original enemy has no progress objective");
        auto& actor = PlacedEnemy(map, row[0].GetUInt64(), entry);
        Move(player, actor.GetPosition());
        uint32 zone, nativeArea;
        player.GetZoneAndAreaId(zone, nativeArea);
        if (std::find(areas.begin(), areas.end(), nativeArea) == areas.end())
            continue;
        if (withPet)
        {
            FaronaarPet pet(player, map);
            pet.DealDamage(&actor, uint32(actor.GetHealth()));
        }
        else
            player.DealDamage(&actor, uint32(actor.GetHealth()));
        Require(!actor.IsAlive(), "A genuine lethal hit did not kill a Faronaar enemy");
        (player.*Access(FaronaarKillQueue{})).Update(100);
        ++kills;
        auto changed = std::find_if(std::begin(Restored), std::end(Restored), [entry](auto const& credit)
        {
            return credit.Entry == entry;
        });
        if (changed != std::end(Restored))
        {
            repairedProgress += changed->NativeWeight;
            originalProgress += changed->OriginalWeight;
        }
        else
        {
            repairedProgress += found->TaskStep;
            originalProgress += found->TaskStep;
        }
    } while (repairedProgress < 100.0f && spawns->NextRow());

    Require(repairedProgress >= 100.0f && originalProgress < 100.0f, "Original placed enemies could not distinguish the two sets of weights");
    if (baseline)
    {
        Require(player.IsActiveQuest(Retake) && !player.GetCurrency(Resources), "The native original data did not reproduce the missing reward");
        std::cout << "EXPECTED COUNTERFACTUAL: " << kills << " distinct Faronaar enemies gave " << originalProgress << " points" << std::endl;
    }
    else
    {
        Require(player.GetQuestRewardStatus(Retake) && player.GetCurrency(Resources) == 200,
            "The original enemies did not award the repaired bonus task");
        player.UpdateAreaQuestTasks(Faronaar, 0);
        Require(!player.IsActiveQuest(Retake) && player.GetCurrency(Resources) == 200, "Re-entry repeated the Faronaar reward");
        std::cout << "PASS " << kills << " distinct Faronaar enemies gave " << repairedProgress << " points and one reward" << std::endl;
    }
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, []
    {
        bool const baseline = std::getenv("FARONAAR_PROGRESS_BASELINE") != nullptr;
        LoadFaronaar(sConfigMgr->GetStringDefault("DataDir", ".") + "/dbc/enUS/", baseline);
        CheckRoute(RACE_HUMAN, 36920, false, baseline);
        CheckRoute(RACE_ORC, 40815, true, baseline);
    }, false);
}
