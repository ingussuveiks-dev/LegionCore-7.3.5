#define TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY
#include "NativeTanaanObstacleCourse.cpp"
#undef TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

void AddTanaanFelDefenseCannonScripts();

namespace
{
constexpr uint32 AmmunitionPile = 240914, PileSpawn = 25150763, Cannon = 91884;
constexpr uint32 Reached = 90260, Destroyed = 91872;
Position const CannonPosition{4111.49f, -1688.28f, 67.4701f};
Position const PilePosition{4127.13f, -1674.31f, 66.2667f};

struct CannonRoute
{
    Course const& Previous;
    uint32 ReceiverSpawn;
    Position ReceiverPosition;
};

CannonRoute const AllianceCannon{AllianceCourse, 11317739, {4035.35f, -1570.16f, 65.5443f}};
CannonRoute const HordeCannon{HordeCourse, 11317733, {4152.42f, -1576.77f, 54.0358f}};

void LoadCannon(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11317731,11317733,11317738,11317739)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25150763");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=240914");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37934,37935,38444,38445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37934,38444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(90238,91923,91884)) OR (source_type=9 AND entryorguid IN(9023800,9192300,9188400))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=6723 AND SourceEntry IN(5,6,7,10,11)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry IN(90238,91923) AND SourceId=0)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
        "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6723 AND entry IN(5,6,7,10,11)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(180051,182222,182368)");
    if (update)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        for (char const* table : {"creature_template", "smart_scripts", "conditions", "gameobject_template"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The cannon migration requires isolated world tables");
        }
        ApplyMigration(update);
        ApplyMigration(update);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37890,37934,37935,38436,38444,38445)");
    LoadBarrensQuests(sql.c_str(), 6);
    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddTanaanFelDefenseCannonScripts();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360600);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11317800);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25150800);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(11317800);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sSmartScriptMgr->LoadSmartAIFromDB();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {JungleMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{JungleMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

Creature* FindNativeCannon(Player& player)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(Cannon))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
        {
            Require(!result, "The original acceptance published duplicate cannons");
            result = creature;
        }
    return result;
}

void TickScout(LootPlayer& runner, Creature& receiver)
{
    runner.Update(100);
    receiver.AI()->MoveInLineOfSight_Safe(&runner);
    for (uint32 i = 0; i < 10; ++i)
    {
        receiver.AI()->UpdateAI(100);
        runner.Update(100);
    }
}

void AbandonCannon(LootPlayer& player, uint32 quest)
{
    uint16 const slot = player.FindQuestSlot(quest);
    Require(slot < MAX_QUEST_LOG_SIZE, "The cannon quest must have a native quest log slot");
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = uint8(slot);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(!player.IsActiveQuest(quest), "Native abandonment must close the original cannon attempt");
}

void TraceCannon(CannonRoute const& route, bool horde, bool baseline)
{
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map jungle(JungleMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(JungleMap), "The cannon probe needs its own maps");
    maps.at(DraenorMap) = &mainland;
    maps.at(JungleMap) = &jungle;
    struct Detach
    {
        std::vector<Map*>& Maps;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(JungleMap) = nullptr; }
    } detach{maps};

    for (auto const& position : {route.Previous.ScoutPosition, CannonPosition, PilePosition, route.ReceiverPosition})
        jungle.LoadGrid(position.GetPositionX(), position.GetPositionY());
    uint32 const scoutEntry = route.Previous.Scout, quest = route.Previous.FollowUp;
    uint32 const assaultBase = horde ? 37935 : 38445;
    auto* giver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, scoutEntry, route.Previous.ScoutSpawn));
    auto* receiver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, scoutEntry, route.ReceiverSpawn));
    auto* pile = jungle.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(JungleMap, AmmunitionPile, PileSpawn));
    auto const* questTemplate = sQuestDataStore->GetQuestTemplate(quest);
    auto const* nextQuest = sQuestDataStore->GetQuestTemplate(assaultBase);
    Require(giver && receiver && pile && questTemplate && nextQuest && giver->hasQuest(quest) && receiver->hasInvolvedQuest(quest),
        "The original scouts and ammunition pile must be present");

    auto prepare = [&](LootPlayer& player)
    {
        PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
        player.SetLevel(100);
        player.GetSession()->SetServerControlledPlayer();
        PortToDock(player, jungle, route.Previous.ScoutPosition);
        player.Update(100);
        Require(!player.CanTakeQuest(questTemplate, false), "The cannon quest opened before the Obstacle Course reward");
        player.SetRewardedQuest(route.Previous.Quest);
        player.Update(100);
    };
    LootPlayer runner(KeepSession(mainland, "Tanaan cannon scout"), mainland, 360596 + uint32(horde), TrailCamp);
    prepare(runner);
    if (!baseline)
    {
        MoveVisitor(jungle, runner, PilePosition);
        UseDocument(runner, *pile);
        Require(!FindNativeCannon(runner) && !runner.GetQuestObjectiveData(quest, Destroyed),
            "The original pile must reject a visitor before quest acceptance");
        MoveVisitor(jungle, runner, route.Previous.ScoutPosition);
        runner.Update(100);
    }
    auto accept = [&](LootPlayer& player)
    {
        Accept(player, *giver, quest);
        for (uint32 i = 0; i < 10; ++i)
            player.Update(100);
    };
    accept(runner);
    Creature* cannon = FindNativeCannon(runner);
    Require(runner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The native scout did not start the cannon quest");
    std::cout << "POINT " << quest << " acceptance cannon " << bool(cannon) << " at gate "
        << (cannon && cannon->GetExactDist(&CannonPosition) < 1.f) << std::endl;
    Require(cannon && cannon->GetExactDist(&CannonPosition) < 1.f, "The original summon and authored cannon position are required");
    if (!baseline)
    {
        Require(cannon->HasQuestObjectScope() && !cannon->IsQuestObjectExpired() &&
            cannon->IsInPersonnalVisibilityList(runner.GetGUID()), "The original cannon must belong to this quest attempt and its owner");
        UseDocument(runner, *pile);
        Require(!runner.GetQuestObjectiveData(quest, Reached) && !runner.GetQuestObjectiveData(quest, Destroyed),
            "A use packet sent outside interaction range must not reach or destroy the cannon");
        ObjectGuid const abandoned = cannon->GetGUID();
        AbandonCannon(runner, quest);
        Require(cannon->IsQuestObjectExpired(), "The abandoned cannon must lose the accepted quest scope immediately");
        runner.Update(100);
        accept(runner);
        cannon = FindNativeCannon(runner);
        Require(cannon && cannon->GetGUID() != abandoned && !cannon->IsQuestObjectExpired(),
            "Re-acceptance must create one cannon for the fresh attempt");
    }

    std::unique_ptr<LootPlayer> companion;
    std::unique_ptr<TestParty> party;
    if (!baseline)
    {
        companion = std::make_unique<LootPlayer>(KeepSession(mainland, "Tanaan cannon companion"), mainland, horde ? 360598 : 360599, TrailCamp);
        prepare(*companion);
        accept(*companion);
        Creature* personalCannon = FindNativeCannon(*companion);
        Require(personalCannon && personalCannon != cannon && !runner.canSeeOrDetect(personalCannon) &&
            !companion->canSeeOrDetect(cannon), "Two quests must publish separate private cannons");
        MoveVisitor(jungle, *companion, PilePosition);
        companion->Update(100);
        cannon->AI()->MoveInLineOfSight_Safe(companion.get());
        Require(!runner.GetQuestObjectiveData(quest, Reached), "A different player's approach must not credit the original cannon owner");
        personalCannon->ToTempSummon()->UnSummon();
        jungle.RemoveAllObjectsInRemoveList();
        Require(!FindNativeCannon(*companion), "The recovery exercise requires the prior companion cannon to be gone");
        party = std::make_unique<TestParty>(runner, *companion, 27529);
    }

    MoveVisitor(jungle, runner, route.ReceiverPosition);
    TickScout(runner, *receiver);
    std::cout << "POINT " << quest << " early scout " << runner.GetQuestObjectiveData(quest, scoutEntry) << std::endl;
    if (!baseline)
        Require(!runner.GetQuestObjectiveData(quest, scoutEntry), "Approaching the late scout cannot replace the cannon objectives");

    MoveVisitor(jungle, runner, CannonPosition);
    if (cannon && cannon->AI())
    {
        cannon->AI()->MoveInLineOfSight_Safe(&runner);
        cannon->AI()->UpdateAI(100);
        cannon->AI()->UpdateAI(100);
    }
    runner.Update(100);
    std::cout << "POINT " << quest << " reached " << runner.GetQuestObjectiveData(quest, Reached) << std::endl;
    if (!baseline)
        Require(runner.GetQuestObjectiveData(quest, Reached) == 1 && !runner.GetQuestObjectiveData(quest, Destroyed),
            "The actual owner must reach the native cannon without destroying it automatically");
    MoveVisitor(jungle, runner, PilePosition);
    UseDocument(runner, *pile, !baseline && !horde);
    if (!baseline)
        UseDocument(runner, *pile);
    for (uint32 i = 0; i < 10; ++i)
        runner.Update(100);
    std::cout << "POINT " << quest << " destroyed " << runner.GetQuestObjectiveData(quest, Destroyed) << std::endl;
    if (baseline)
    {
        Require(!runner.GetQuestObjectiveData(quest, Reached) && runner.GetQuestObjectiveData(quest, Destroyed) == 1 &&
            runner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The stock route must reproduce the missing required gate objective");
        std::cout << "EXPECTED COUNTERFACTUAL native acceptance and gate interaction leave cannon quest incomplete " << quest << std::endl;
        return;
    }

    Require(runner.GetQuestObjectiveData(quest, Reached) == 1 && runner.GetQuestObjectiveData(quest, Destroyed) == 1 &&
        !runner.GetQuestObjectiveData(quest, scoutEntry) && runner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
        "The original pile must destroy the cannon once and leave the scout meeting outstanding");
    if (companion)
    {
        companion->Update(100);
        Require(companion->GetQuestObjectiveData(quest, Destroyed) == 1 && !companion->GetQuestObjectiveData(quest, Reached),
            "The original ammunition spell must retain group explosion credit without copying the personal approach");
        UseDocument(*companion, *pile);
        Creature* recovery = FindNativeCannon(*companion);
        Require(recovery && recovery->CanTargetQuestObject(companion.get()) && !recovery->CanTargetQuestObject(&runner) &&
            companion->GetQuestObjectiveData(quest, Reached) == 1 && companion->GetQuestObjectiveData(quest, Destroyed) == 1,
            "A fresh owned cannon must recover a missing personal approach after legitimate shared destruction");
        party.reset();
    }
    for (uint32 i = 0; i < 4; ++i)
        cannon->AI()->UpdateAI(100);
    Require(cannon->GetAIAnimKitId() == 1034, "The confirmed blast must start the original cannon presentation");
    for (uint32 i = 0; i < 62; ++i)
        cannon->AI()->UpdateAI(100);
    Require(cannon->IsDespawn(), "The original cannon presentation must clean up its owned actor");
    Require(!companion->GetQuestObjectiveData(quest, scoutEntry), "The shared blast gave the second player an unrelated scout meeting");
    for (auto* player : {&runner, companion.get()})
    {
        MoveVisitor(jungle, *player, route.ReceiverPosition);
        // The shared original scout has a 20-second SmartAI repeat interval.
        for (uint32 scans = 0; scans < 22 && player->GetQuestStatus(quest) != QUEST_STATUS_COMPLETE; ++scans)
            TickScout(*player, *receiver);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(quest, scoutEntry) == 1,
            "The actual phased scout must recognize each player's completed cannon sequence");
        Require(!player->CanTakeQuest(nextQuest, false), "The Assault Base opened before the cannon quest turn-in");
        TurnInCouncil(*player, *receiver, quest);
        Require(player->GetQuestRewardStatus(quest) && receiver->hasQuest(assaultBase) && player->CanTakeQuest(nextQuest, false),
            "The original late scout did not reward the cannon quest and open The Assault Base");
    }
    std::cout << "PASS Tanaan cannon group destruction, personal approach recovery, both scout rewards and Assault Base offer " << quest << std::endl;
}

void CheckCannons()
{
    char const* update = std::getenv("LEGION_TANAAN_CANNON_UPDATE");
    LoadCannon(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    TraceCannon(AllianceCannon, false, !update);
    TraceCannon(HordeCannon, true, !update);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCannons, false); }
