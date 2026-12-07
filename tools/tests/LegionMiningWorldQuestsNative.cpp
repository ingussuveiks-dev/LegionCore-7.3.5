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
constexpr uint32 MapId = 1220, Zone = 7503, Unlock = 41694, MiningSpell = 195122;
struct DepositRoute
{
    uint32 Quest, Deposit, Ore, Area, Phase, PhaseEntry, Variable, FirstSpawn, LastSpawn;
    uint32 OtherArea;
    Position OtherFloor;
};
DepositRoute const HardDeposits{41204, 247352, 141222, 8019, 6332, 1704, 10878, 25310160, 25310169,
    8107, {2660.f, 3702.f, 1460.96f}};
DepositRoute const BrightDeposits{41203, 247904, 141231, 7845, 6336, 1708, 10877, 25310208, 25310217,
    8056, {4452.01f, 4089.98f, 924.308f}};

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
    Require(input.is_open(), "Cannot open the mining migration");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    Require(input.eof(), "Cannot read the mining migration");
}

void LoadMiningInputs(DepositRoute const& route, bool baseline, std::string const& migration)
{
    auto const quest = std::to_string(route.Quest);
    auto const deposit = std::to_string(route.Deposit);
    auto const phaseEntry = std::to_string(route.PhaseEntry);
    auto const first = std::to_string(route.FirstSpawn);
    auto const last = std::to_string(route.LastSpawn);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(" + quest + ",41694)");
    ShadowWorldTable("quest_objectives", "QuestID IN(" + quest + ",41694)");
    ShadowWorldTable("world_quest_update", "QuestID=" + quest);
    ShadowWorldTable("gameobject", "id=" + deposit + " OR guid BETWEEN " + first + " AND " + last);
    ShadowWorldTable("gameobject_template", "entry=" + deposit);
    ShadowWorldTable("gameobject_loot_template", "Entry=" + deposit);
    ShadowWorldTable("phase_definitions", "zoneId=7503 AND entry=" + phaseEntry);
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=7503 AND SourceEntry=" + phaseEntry +
        ") OR (SourceTypeOrReferenceId=4 AND SourceGroup=" + deposit + ")");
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
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, route.LastSpawn + 1);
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

void TakeOre(LootPlayer& player, GameObject& deposit, uint32 ore)
{
    Require(player.CastSpell(&deposit, MiningSpell, false) == SPELL_CAST_OK, "Legion Mining did not start");
    Tick(player, 5000);
    Require(player.GetLootGUID() == deposit.GetGUID(), "Legion Mining failed to open the deposit");
    Loot* loot = deposit.IsPersonal() ? player.GetPersonalLoot(deposit.GetGUID()) : &deposit.loot;
    Require(loot, "Mining did not publish loot state");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == ore &&
        response.Items.front().Quantity == 1, "A ready deposit must offer one quest ore");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = deposit.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckLeystoneDeposits()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionMining.Baseline", false);
    bool const bright = sConfigMgr->GetBoolDefault("LegionMining.BrightDeposits", false);
    auto const& route = bright ? BrightDeposits : HardDeposits;
    LoadMiningInputs(route, baseline, sConfigMgr->GetStringDefault("LegionMining.Migration", ""));
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
    auto const* condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    auto const* deposit = sObjectMgr->GetGameObjectTemplate(route.Deposit);
    auto const* spell = sSpellMgr->GetSpellInfo(MiningSpell);
    Require(quest && task && condition && condition->PrevQuestID[0] == Unlock &&
        task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75 && deposit && deposit->GetLockId() == 38 &&
        spell && spell->HasEffect(SPELL_EFFECT_OPEN_LOCK), "Leystone task, native lock, or Mining spell differs");
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
    Require(quest->GetObjectives().size() == 1, "Leystone deposits must have one collection objective");
    auto const& objective = quest->GetObjectives().front();
    auto spawns = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject WHERE id=%u AND map=1220", route.Deposit);
    Require(bool(spawns), "Cannot read the Leystone deposit count");
    if (baseline)
    {
        Require(!rotation && !spawns->Fetch()[0].GetUInt64() && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == 103565,
            "Original missing rotation, deposits and incorrect target were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: mining quest " << route.Quest << " has no schedule, nodes or ore objective\n";
        return;
    }
    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{route.Area} &&
        spawns->Fetch()[0].GetUInt64() == 10 && objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == int32(route.Ore) &&
        objective.Amount == 10 && LootTemplates_Gameobject.HaveQuestLootFor(route.Deposit), "Leystone collection data did not load");

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        auto const* origin = sObjectMgr->GetGOData(route.FirstSpawn);
        Require(origin, "The cave deposit did not load");
        Map map(MapId, route.Quest * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(origin->posX, origin->posY);
        LootPlayer player(KeepSession(map, "Leystone miner"), map, route.Quest * 10 + race,
            Position(origin->posX, origin->posY, origin->posZ, origin->orientation));
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_MINING, 1, 74, 800);
        player.RefreshWorldQuestAreaTasks();
        auto* first = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Deposit, route.FirstSpawn));
        Require(first && !player.InSamePhase(first), "The deposit was not hidden from a locked miner");
        if (race == RACE_HUMAN)
            Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Mining rotation did not start");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The mining quest admitted a locked miner");
        player.SetRewardedQuest(Unlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The mining quest ignored its skill threshold");
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        // Nearby geometry overlaps in X/Y and has its own area.
        Position const& upper = route.OtherFloor;
        map.LoadGrid(upper.GetPositionX(), upper.GetPositionY());
        map.PlayerRelocation(&player, upper.GetPositionX(), upper.GetPositionY(), upper.GetPositionZ(), 0.f);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        Require(zone == Zone && area == route.OtherArea, "The nearby counterexample must be a different native area");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE && !player.InSamePhase(first),
            "Nearby geometry activated the cave task or phase");
        map.PlayerRelocation(&player, origin->posX, origin->posY, origin->posZ, origin->orientation);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasPhaseId(route.Phase), "Eligible miner cannot enter the quest phase");

        for (uint32 guid = route.FirstSpawn; guid <= route.LastSpawn; ++guid)
        {
            auto const* position = sObjectMgr->GetGOData(guid);
            Require(position, "A cave deposit did not load");
            map.LoadGrid(position->posX, position->posY);
            map.GetZoneAndAreaId(zone, area, position->posX, position->posY, position->posZ);
            Require(zone == Zone && area == route.Area, "The deposit is outside the native cave");
            auto* node = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Deposit, guid));
            Require(node && player.InSamePhase(node), "The miner cannot see an active deposit");
            map.PlayerRelocation(&player, position->posX, position->posY, position->posZ, position->orientation);
            node->Update(10000);
            Require(node->getLootState() == GO_READY, "The deposit has not reached native readiness");
            TakeOre(player, *node, route.Ore);
            if (guid < route.LastSpawn)
                Require(player.GetItemCount(route.Ore) == guid - route.FirstSpawn + 1 && !player.WorldQuestCompleted(route.Quest),
                    "Quest ore counted incorrectly before the tenth deposit");
        }
        Advance(player, 400);
        Require(player.WorldQuestCompleted(route.Quest) && !player.CanRewardWorldQuest(quest) &&
            !player.HasPhaseId(route.Phase) && !player.HasItemCount(route.Ore),
            "Ten ore must award once, remove the quest ore and hide the nodes");
        std::cout << "PASS ten mining casts and native loot for quest " << route.Quest << " race=" << unsigned(race) << '\n';
    }
}
}

#ifndef LEGION_MINING_DEPOSITS_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLeystoneDeposits, false); }
#endif
