#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"

namespace
{
constexpr uint32 BonesQuest = 35928, Bone = 113578, Meatgut = 82727;
constexpr uint64 MeatgutSpawn = 318239;

void CheckMeatgut()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=35928");
    LoadBarrensQuests(query.c_str(), 1);
    auto addon = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=35928");
    Require(bool(addon), "The Meatgut quest addon did not load");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(BonesQuest));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=318239");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=35928");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=35928");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    Map field(1116, 0, 0, DIFFICULTY_NONE);
    uint64 guid = 359280;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(field, "Meatgut"), field, ++guid, SpawnPoint(MeatgutSpawn));
        PrepareVisitor(player, race);
        player.SetLevel(110);
        auto& meatgut = FindActor(player, Meatgut, MeatgutSpawn);
        Require(quest && quest->IsAutoComplete() && meatgut.hasQuest(BonesQuest) && meatgut.hasInvolvedQuest(BonesQuest),
            "The original Meatgut turn-in did not load");
        player.SetMoney(0);
        player.StoreNewItemInBestSlots(Bone, 39);
        Require(player.GetItemCount(Bone, false) == 39, "The test bag did not receive enough bones");
        auto const money = quest->GetRewMoneyMaxLevel();
        Require(money, "The original max-level reward is missing");
        Reward(player, meatgut, BonesQuest);
        Require(player.GetItemCount(Bone, false) == 19 && player.GetMoney() == money, "The first paid turn-in did not consume twenty bones");
        Reward(player, meatgut, BonesQuest);
        Require(player.GetItemCount(Bone, false) == 19 && player.GetMoney() == money, "The same packet rewarded with fewer than twenty bones");
        player.StoreNewItemInBestSlots(Bone, 1);
        Reward(player, meatgut, BonesQuest);
        if (std::getenv("QIANA_RECRUITMENT_BASELINE"))
        {
            Require(player.GetItemCount(Bone, false) == 20 && player.GetMoney() == money && player.GetQuestRewardStatus(BonesQuest),
                "Original data did not reproduce the blocked second turn-in");
            std::cout << "EXPECTED COUNTERFACTUAL original Meatgut blocks the second turn-in despite twenty carried bones\n";
        }
        else
        {
            Require(quest->IsRepeatable() && !quest->IsDailyOrWeekly() && player.GetItemCount(Bone, false) == 0 && player.GetMoney() == 2 * money,
                "Meatgut did not consume the second stack and grant one more reward");
            Reward(player, meatgut, BonesQuest);
            Require(player.GetMoney() == 2 * money, "An empty bag rewarded a third turn-in");
            std::cout << "PASS Meatgut consumes each stack of twenty and rewards twice for " << (race == RACE_HUMAN ? "Alliance" : "Horde") << '\n';
        }
        player.GetSession()->SetPlayer(nullptr);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMeatgut, false); }
