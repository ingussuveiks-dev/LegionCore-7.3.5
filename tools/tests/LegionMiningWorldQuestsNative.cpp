#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

struct MiningUpdateTag
{
    using Type = WorldQuestUpdate const* (QuestDataStoreMgr::*)(uint32, uint32, uint32);
    friend Type Access(MiningUpdateTag);
};
template struct FixtureAccess<MiningUpdateTag, &QuestDataStoreMgr::GetWorldQuestUpdate>;

struct MiningGenerateTag
{
    using Type = WorldQuest const* (QuestDataStoreMgr::*)(WorldQuestUpdate const*, WorldQuestTemplate const*);
    friend Type Access(MiningGenerateTag);
};
template struct FixtureAccess<MiningGenerateTag, &QuestDataStoreMgr::GenerateWorldQuest>;

namespace
{
constexpr uint32 MapId = 1220, Zone = 7503, Cave = 8019, Phase = 6332;
constexpr uint32 Deposits = 41204, Unlock = 41694, Deposit = 247352, Ore = 141222, MiningSpell = 195122;
constexpr uint32 FirstSpawn = 25310160, LastSpawn = 25310169;

void ShadowWorldTable(std::string const& table, std::string const& filter)
{
    std::string const staging = "native_mining_" + table;
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + staging + " LIKE legion_world." + table).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + staging + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + staging).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + staging).c_str());
}

void ApplyMigration(std::string const& path)
{
    std::ifstream input(path);
    Require(input.is_open(), "Cannot open the Hard Leystone migration");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    Require(input.eof(), "Cannot read the Hard Leystone migration");
}

void LoadMiningInputs(bool baseline, std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(41204,41694)");
    ShadowWorldTable("quest_objectives", "QuestID IN(41204,41694)");
    ShadowWorldTable("world_quest_update", "QuestID=41204");
    ShadowWorldTable("gameobject", "id=247352 OR guid BETWEEN 25310160 AND 25310169");
    ShadowWorldTable("gameobject_template", "entry=247352");
    ShadowWorldTable("gameobject_loot_template", "Entry=247352");
    ShadowWorldTable("phase_definitions", "zoneId=7503 AND entry=1704");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=7503 AND SourceEntry=1704) OR (SourceTypeOrReferenceId=4 AND SourceGroup=247352)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionMiningWorldQuests.inc"
        , 2);

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_mining_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_mining_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    if (!baseline)
    {
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, LastSpawn + 1);
        sObjectMgr->LoadGameobjects();
        Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))(), "The ore loot store did not load");
        sObjectMgr->LoadPhaseDefinitions();
        sConditionMgr->LoadConditions();
    }
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded a persisted rotation");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void TakeOre(LootPlayer& player, GameObject& deposit)
{
    Require(player.CastSpell(&deposit, MiningSpell, false) == SPELL_CAST_OK, "Legion Mining did not start");
    Tick(player, 5000);
    Require(player.GetLootGUID() == deposit.GetGUID(), "Legion Mining failed to open the deposit");
    Loot* loot = deposit.IsPersonal() ? player.GetPersonalLoot(deposit.GetGUID()) : &deposit.loot;
    Require(loot, "Mining did not publish loot state");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Ore &&
        response.Items.front().Quantity == 1, "A ready deposit must offer one quest ore");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = deposit.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckHardLeystone()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionMining.Baseline", false);
    LoadMiningInputs(baseline, sConfigMgr->GetStringDefault("LegionMining.Migration", ""));
    auto const* quest = sQuestDataStore->GetQuestTemplate(Deposits);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(Deposits);
    auto const* condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    auto const* deposit = sObjectMgr->GetGameObjectTemplate(Deposit);
    auto const* spell = sSpellMgr->GetSpellInfo(MiningSpell);
    Require(quest && task && condition && condition->PrevQuestID[0] == Unlock &&
        task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75 && deposit && deposit->GetLockId() == 38 &&
        spell && spell->HasEffect(SPELL_EFFECT_OPEN_LOCK), "Hard Leystone task, native lock, or Mining spell differs");
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(Deposits, quest->QuestInfoID, 10878);
    Require(quest->GetObjectives().size() == 1, "Hard Leystone must have one collection objective");
    auto const& objective = quest->GetObjectives().front();
    auto spawns = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id=247352 AND map=1220");
    Require(bool(spawns), "Cannot read the Hard Leystone spawn count");
    if (baseline)
    {
        Require(!rotation && !spawns->Fetch()[0].GetUInt64() && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == 103565,
            "Original missing rotation, deposits and incorrect target were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Hard Leystone has no schedule or nodes and uses an obsolete kill objective\n";
        return;
    }
    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{Cave} &&
        spawns->Fetch()[0].GetUInt64() == 10 && objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == Ore &&
        objective.Amount == 10 && LootTemplates_Gameobject.HaveQuestLootFor(Deposit), "Hard Leystone collection data did not load");

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        auto const* origin = sObjectMgr->GetGOData(FirstSpawn);
        Require(origin, "The cave deposit did not load");
        Map map(MapId, Deposits * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(origin->posX, origin->posY);
        LootPlayer player(KeepSession(map, "Hard Leystone miner"), map, Deposits * 10 + race,
            Position(origin->posX, origin->posY, origin->posZ, origin->orientation));
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_MINING, 1, 74, 800);
        player.RefreshWorldQuestAreaTasks();
        auto* first = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Deposit, FirstSpawn));
        Require(first && !player.InSamePhase(first), "The deposit was not hidden from a locked miner");
        if (race == RACE_HUMAN)
            Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Mining rotation did not start");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(Deposits) == MAX_QUEST_LOG_SIZE, "The mining quest admitted a locked miner");
        player.SetRewardedQuest(Unlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(Deposits) == MAX_QUEST_LOG_SIZE, "The mining quest ignored its skill threshold");
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        // The upper WMO overlaps the quest polygon in X/Y and has its own area.
        Position const upper{2660.f, 3702.f, 1460.96f};
        map.LoadGrid(upper.GetPositionX(), upper.GetPositionY());
        map.PlayerRelocation(&player, upper.GetPositionX(), upper.GetPositionY(), upper.GetPositionZ(), 0.f);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        Require(zone == Zone && area == 8107, "The upper-cave counterexample must be a different native area");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(Deposits) == MAX_QUEST_LOG_SIZE && !player.InSamePhase(first),
            "The upper cave activated the lower-cave task or phase");
        map.PlayerRelocation(&player, origin->posX, origin->posY, origin->posZ, origin->orientation);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(Deposits) == QUEST_STATUS_INCOMPLETE && player.HasPhaseId(Phase), "Eligible miner cannot enter the quest phase");

        for (uint32 guid = FirstSpawn; guid <= LastSpawn; ++guid)
        {
            auto const* position = sObjectMgr->GetGOData(guid);
            Require(position, "A cave deposit did not load");
            map.LoadGrid(position->posX, position->posY);
            map.GetZoneAndAreaId(zone, area, position->posX, position->posY, position->posZ);
            Require(zone == Zone && area == Cave, "The deposit is outside the native lower cave");
            auto* node = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Deposit, guid));
            Require(node && player.InSamePhase(node), "The miner cannot see an active deposit");
            map.PlayerRelocation(&player, position->posX, position->posY, position->posZ, position->orientation);
            node->Update(10000);
            Require(node->getLootState() == GO_READY, "The deposit has not reached native readiness");
            TakeOre(player, *node);
            if (guid < LastSpawn)
                Require(player.GetItemCount(Ore) == guid - FirstSpawn + 1 && !player.WorldQuestCompleted(Deposits),
                    "Hard Leystone Ore counted incorrectly before the tenth deposit");
        }
        Advance(player, 400);
        Require(player.WorldQuestCompleted(Deposits) && !player.CanRewardWorldQuest(quest) && !player.HasPhaseId(Phase) && !player.HasItemCount(Ore),
            "Ten ore must award once, remove the quest ore and hide the nodes");
        std::cout << "PASS ten actual mining casts and native loot packets, exact reward and cleanup for race " << unsigned(race) << '\n';
    }
}
}

#ifndef LEGION_MINING_DEPOSITS_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHardLeystone, false); }
#endif
