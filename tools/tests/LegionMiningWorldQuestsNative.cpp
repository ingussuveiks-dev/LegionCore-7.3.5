#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ModelIgnoreFlags.h"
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
constexpr uint32 MapId = 1220, Highmountain = 7503, Azsuna = 7334, Valsharah = 7558, Stormheim = 7541;
constexpr uint32 Unlock = 41694, StormheimUnlock = 45727, MiningSpell = 195122;
constexpr uint32 Carver = 110466, FirstCarver = 25310390, LastCarver = 25310394;
struct DepositRoute
{
    uint32 Quest, Deposit, Ore;
    std::vector<uint32> Areas;
    uint32 Phase, PhaseEntry, Variable, FirstSpawn, LastSpawn;
    uint32 OtherArea;
    Position OtherFloor;
    uint32 OriginalCredit = 103565;
    bool OriginalTemplate = true;
    uint32 Zone = Highmountain;
    uint32 UnlockQuest = Unlock;
    bool Underwater = false;
    std::optional<float> UnreachableFloor;
};
DepositRoute const HardDeposits{41204, 247352, 141222, {8019}, 6332, 1704, 10878, 25310160, 25310169,
    8107, {2660.f, 3702.f, 1460.96f}};
DepositRoute const BrightDeposits{41203, 247904, 141231, {7845}, 6336, 1708, 10877, 25310208, 25310217,
    8056, {4452.01f, 4089.98f, 924.308f}};
DepositRoute const CrudeSeams{41202, 247340, 141221, {8019}, 6339, 1711, 10876, 25310220, 25310225,
    8107, {2660.f, 3702.f, 1460.96f}, 0};
DepositRoute const WarmDeposits{41205, 247905, 141237, {7790, 7806, 8096}, 6340, 1712, 10879, 25310226, 25310235,
    7801, {3437.48f, 4303.09f, 1128.64f}, 0, false};
DepositRoute const FieryDeposits{41432, 247906, 141239, {7725}, 6341, 1713, 11106, 25310236, 25310245,
    7810, {5672.83f, 4211.37f, 700.823f}};
DepositRoute const MassiveDeposits{41433, 247907, 141232, {7833}, 6342, 1714, 11107, 25310246, 25310255,
    7987, {4802.58f, 5739.45f, 57.1107f}};
DepositRoute const Outcrops[] = {
    {41200, 247366, 141219, {7800}, 6337, 1709, 10874, 25310218, 25310218,
        8122, {3341.f, 4199.f, 1308.94f}, 103578},
    {41201, 247936, 141220, {8122}, 6338, 1710, 10875, 25310219, 25310219,
        7800, {3700.f, 3722.f, 950.35f}, 103578, false}
};
DepositRoute const AzsunaDeposits[] = {
    {41434, 247908, 141223, {7348}, 6347, 1715, 11108, 25310256, 25310265,
        7521, {-586.966f, 6646.41f, 129.146f}, 103565, true, Azsuna},
    {41435, 247909, 141224, {7352}, 6348, 1716, 11109, 25310266, 25310275,
        7358, {235.198f, 6291.72f, -51.5342f}, 103565, true, Azsuna, Unlock, true},
    {41437, 247910, 141225, {7341, 7360}, 6349, 1717, 11110, 25310276, 25310285,
        7348, {-632.f, 6623.f, -8.03514f}, 103565, false, Azsuna},
    {41438, 247911, 141238, {7344}, 6351, 1718, 11111, 25310286, 25310295,
        7348, {-632.f, 6623.f, -8.03514f}, 103565, true, Azsuna}
};
DepositRoute const ValsharahDeposits[] = {
    {41439, 247912, 141233, {7666}, 6357, 1719, 11112, 25310296, 25310305,
        7558, {3230.97f, 5842.63f, 286.539f}, 103565, true, Valsharah},
    {41440, 247913, 141234, {7642}, 6358, 1720, 11113, 25310306, 25310315,
        7558, {2584.53f, 7341.47f, 52.0297f}, 103565, true, Valsharah},
    {41441, 247914, 141236, {7780}, 6359, 1721, 11114, 25310316, 25310325,
        7642, {2948.15f, 7672.09f, 2.06075f}, 103565, true, Valsharah}
};
DepositRoute const StormheimDeposits[] = {
    {41442, 247915, 141235, {7542}, 6360, 1722, 11115, 25310326, 25310335,
        7603, {3826.89f, 3043.22f, 393.87f}, 103565, true, Stormheim, StormheimUnlock},
    {41443, 247916, 141243, {7608, 7610, 7611}, 6361, 1723, 11116, 25310336, 25310345,
        7603, {3826.89f, 3043.22f, 393.87f}, 103565, false, Stormheim, StormheimUnlock},
    {41444, 247917, 141244, {7603}, 6368, 1724, 11117, 25310346, 25310355,
        7542, {2929.34f, 3066.42f, 435.608f}, 103565, true, Stormheim, StormheimUnlock},
    {41445, 247918, 141240, {7694, 7700, 7701, 7736}, 6369, 1725, 11118, 25310356, 25310365,
        7603, {3826.89f, 3043.22f, 393.87f}, 103565, true, Stormheim, StormheimUnlock}
};
DepositRoute const RegionalOutcrops[] = {
    {41454, 247937, 141226, {7361}, 6371, 1726, 11124, 25310366, 25310366,
        7348, {-632.f, 6623.f, -8.03514f}, 0, true, Azsuna},
    {41455, 247938, 141229, {7345}, 6377, 1727, 11125, 25310367, 25310367,
        7348, {-632.f, 6623.f, -8.03514f}, 103578, true, Azsuna, Unlock, true},
    {41457, 247939, 141230, {8333}, 6378, 1728, 11126, 25310368, 25310368,
        7666, {3098.74f, 6018.97f, 275.982f}, 103578, true, Valsharah},
    {41458, 247940, 141227, {7659}, 6380, 1729, 11127, 25310369, 25310369,
        7780, {3003.25f, 7677.6f, 2.18808f}, 103578, true, Valsharah, Unlock, false, 47.5299f},
    {41459, 247941, 141242, {7563}, 6384, 1730, 11128, 25310370, 25310370,
        7603, {3826.89f, 3043.22f, 393.87f}, 103578, true, Stormheim, StormheimUnlock}
};
DepositRoute const PrimalOutcrop{41460, 247942, 141245, {7653}, 6388, 1734, 11129, 25310389, 25310389,
    7860, {3468.65f, 765.433f, 156.12f}, 103578, true, Stormheim, StormheimUnlock, false, 26.4075f};
DepositRoute const RegionalSeams[] = {
    {41495, 247987, 141228, {7339, 7361}, 6385, 1731, 11144, 25310371, 25310376,
        7348, {-632.f, 6623.f, -8.03514f}, 103552, true, Azsuna},
    {41496, 247988, 141218, {7910}, 6386, 1732, 11145, 25310377, 25310382,
        7689, {1684.67f, 6922.68f, 60.5243f}, 0, true, Valsharah},
    {41497, 247989, 141241, {8095, 8103, 8167}, 6387, 1733, 11146, 25310383, 25310388,
        7603, {3826.89f, 3043.22f, 393.87f}, 103552, true, Stormheim, StormheimUnlock}
};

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

void LoadMiningInputs(std::vector<DepositRoute const*> const& routes, bool baseline, std::string const& migration)
{
    auto const& first = *routes.front();
    bool const primal = first.Quest == PrimalOutcrop.Quest;
    std::string quest, deposit, phases;
    uint32 lastSpawn = 0, maxQuest = 0;
    std::set<uint32> requiredUnlocks{Unlock};
    for (auto const* route : routes)
    {
        Require(route->FirstSpawn > lastSpawn, "Mining fixture routes must be ordered by spawn");
        quest += std::to_string(route->Quest) + ',';
        deposit += std::to_string(route->Deposit) + ',';
        phases += '(' + std::to_string(route->Zone) + ',' + std::to_string(route->PhaseEntry) + "),";
        requiredUnlocks.insert(route->UnlockQuest);
        lastSpawn = route->LastSpawn;
        maxQuest = std::max(maxQuest, route->Quest);
    }
    auto activeQuests = quest;
    for (uint32 unlock : requiredUnlocks)
        activeQuests += std::to_string(unlock) + ',';
    activeQuests.pop_back();
    quest.pop_back();
    deposit.pop_back();
    phases.pop_back();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(" + activeQuests + ')');
    ShadowWorldTable("quest_objectives", "QuestID IN(" + activeQuests + ')');
    ShadowWorldTable("world_quest_update", "QuestID IN(" + quest + ")");
    ShadowWorldTable("gameobject", "id IN(" + deposit + ") OR guid BETWEEN " + std::to_string(first.FirstSpawn) + " AND " + std::to_string(lastSpawn));
    ShadowWorldTable("gameobject_template", "entry IN(" + deposit + ")");
    ShadowWorldTable("gameobject_loot_template", "Entry IN(" + deposit + ")");
    ShadowWorldTable("phase_definitions", "(zoneId,entry) IN(" + phases + ")");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND (SourceGroup,SourceEntry) IN(" + phases +
        ")) OR (SourceTypeOrReferenceId=4 AND SourceGroup IN(" + deposit + "))");
    if (primal)
    {
        ShadowWorldTable("creature_template", "entry IN(98411,110466)");
        ShadowWorldTable("creature_template_scaling", "Entry IN(98411,110466)");
        ShadowWorldTable("creature", "id=110466 OR guid BETWEEN 25310390 AND 25310394");
    }
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionMiningWorldQuests.inc"
        , routes.size() + requiredUnlocks.size(), std::max(maxQuest, *requiredUnlocks.rbegin()));

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_mining_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_mining_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    if (std::any_of(routes.begin(), routes.end(), [](auto const* route) { return route->Quest == 41438; }))
    {
        // Shipwreck Arena enables the native PvP aura and uses the spell proc catalogs.
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
    }
    if (!baseline)
    {
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, lastSpawn + 1);
        sObjectMgr->LoadGameobjects();
        Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))(), "The ore loot store did not load");
        if (primal)
        {
            sObjectMgr->LoadCreatureTemplates();
            sObjectMgr->LoadCreatureScalingData();
            ObjectAccessor::SetGuidSize(HighGuid::Creature, LastCarver + 1);
            sObjectMgr->LoadCreatures();
        }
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

void CheckDepositRoute(DepositRoute const& route, bool baseline)
{
    uint32 const amount = route.LastSpawn - route.FirstSpawn + 1;
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
    auto const* condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    auto const* deposit = sObjectMgr->GetGameObjectTemplate(route.Deposit);
    auto const* spell = sSpellMgr->GetSpellInfo(MiningSpell);
    Require(quest && task && condition && condition->PrevQuestID[0] == route.UnlockQuest &&
        task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75 &&
        (baseline && !route.OriginalTemplate ? !deposit : (deposit && deposit->GetLockId() == 38)) &&
        spell && spell->HasEffect(SPELL_EFFECT_OPEN_LOCK), "Leystone task, native lock, or Mining spell differs");
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
    Require(quest->GetObjectives().size() == 1, "Leystone deposits must have one collection objective");
    auto const& objective = quest->GetObjectives().front();
    auto spawns = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject WHERE id=%u AND map=1220", route.Deposit);
    Require(bool(spawns), "Cannot read the Leystone deposit count");
    if (baseline)
    {
        bool const hadOreObjective = route.OriginalCredit == 0;
        Require(!rotation && !spawns->Fetch()[0].GetUInt64() && objective.Amount == int32(amount) &&
            objective.Type == (hadOreObjective ? QUEST_OBJECTIVE_ITEM : QUEST_OBJECTIVE_MONSTER) &&
            objective.ObjectID == int32(hadOreObjective ? route.Ore : route.OriginalCredit),
            "Original missing rotation and deposits were not reproduced");
        if (route.Quest == PrimalOutcrop.Quest)
        {
            auto carvers = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM creature_template WHERE entry=110466), "
                "(SELECT COUNT(*) FROM creature WHERE id=110466 AND map=1220)");
            Require(carvers && !carvers->Fetch()[0].GetUInt64() && !carvers->Fetch()[1].GetUInt64(),
                "The original Carver world template and placements must be absent");
        }
        std::cout << "EXPECTED COUNTERFACTUAL: mining quest " << route.Quest << " has no schedule or nodes\n";
        return;
    }
    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == route.Areas &&
        spawns->Fetch()[0].GetUInt64() == amount && objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == int32(route.Ore) &&
        objective.Amount == int32(amount) && LootTemplates_Gameobject.HaveQuestLootFor(route.Deposit), "Leystone collection data did not load");
    if (quest->AreaGroupID)
    {
        auto areas = sDB2Manager.GetAreasForGroup(quest->AreaGroupID);
        std::sort(areas.begin(), areas.end());
        Require(areas == route.Areas, "The rotation lost its native area group");
    }

    auto const* origin = sObjectMgr->GetGOData(route.FirstSpawn);
    Require(origin, "The Leystone deposit did not load");
    Map map(MapId, route.Quest * 10, 0, DIFFICULTY_NONE);
    map.LoadGrid(origin->posX, origin->posY);
    auto* first = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Deposit, route.FirstSpawn));
    Require(first && first->IsPersonal(), "The shared placement must keep personal mining loot");
    std::vector<Creature*> carvers;
    if (route.Quest == PrimalOutcrop.Quest)
    {
        for (uint32 guid = FirstCarver; guid <= LastCarver; ++guid)
        {
            auto const* placement = sObjectMgr->GetCreatureData(guid);
            Require(placement, "A Primal ridge Carver did not load");
            map.LoadGrid(placement->posX, placement->posY);
            uint32 zone, area;
            map.GetZoneAndAreaId(zone, area, placement->posX, placement->posY, placement->posZ);
            auto* carver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Carver, guid));
            Require(zone == Stormheim && area == route.Areas.front() && carver && carver->GetDisplayId() == 69959 &&
                carver->GetCreatureTemplate()->lootid == Carver && carver->GetMaxHealth(),
                "A Carver did not load on the correct ridge with its own template");
            carvers.push_back(carver);
        }
    }
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Leystone miner"), map, route.Quest * 10 + race,
            Position(origin->posX, origin->posY, origin->posZ, origin->orientation));
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_MINING, 1, 74, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(!player.InSamePhase(first), "The deposit was not hidden from a locked miner");
        for (auto const* carver : carvers)
            Require(!player.InSamePhase(carver), "A Carver appeared before the player accepted the active quest");
        if (race == RACE_HUMAN)
            Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Mining rotation did not start");
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The mining quest admitted a locked miner");
        uint32 unlockQuest = route.UnlockQuest;
        uint32 const unlockBit = sDB2Manager.GetQuestUniqueBitFlag(unlockQuest);
        Require(unlockBit, "The mining unlock must have a native quest bit");
        if (route.UnlockQuest == StormheimUnlock && race == RACE_ORC)
        {
            // Both native unlock quest IDs award the same QuestV2 completion bit.
            Require(sDB2Manager.GetQuestUniqueBitFlag(Unlock) == unlockBit, "Stormheim and the earlier unlock must share the native bit");
            unlockQuest = Unlock;
        }
        player.SetSkill(SKILL_MINING, 1, 74, 800);
        player.SetRewardedQuest(unlockQuest);
        player.SetQuestCompletedBit(unlockBit, true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The mining quest ignored its skill threshold");
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        // A different area in the same zone must not expose the task's deposit.
        Position const& upper = route.OtherFloor;
        map.LoadGrid(upper.GetPositionX(), upper.GetPositionY());
        map.PlayerRelocation(&player, upper.GetPositionX(), upper.GetPositionY(), upper.GetPositionZ(), 0.f);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        Require(zone == route.Zone && area == route.OtherArea, "The nearby counterexample must be a different native area");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE && !player.InSamePhase(first),
            "Nearby geometry activated the cave task or phase");
        map.PlayerRelocation(&player, origin->posX, origin->posY, origin->posZ, origin->orientation);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasPhaseId(route.Phase), "Eligible miner cannot enter the quest phase");
        for (auto const* carver : carvers)
            Require(player.InSamePhase(carver) && carver->IsHostileTo(&player) && carver->GetLevelForTarget(&player) == 110,
                "The active quest must publish hostile scaled Carvers for both factions");
        if (route.UnreachableFloor)
        {
            map.PlayerRelocation(&player, origin->posX, origin->posY, *route.UnreachableFloor, origin->orientation);
            player.CastSpell(first, MiningSpell, false);
            Tick(player, 5000);
            Require(player.GetLootGUID() != first->GetGUID() && !player.HasItemCount(route.Ore),
                "The outcropping must be mined from its accessible floor");
        }

        for (uint32 guid = route.FirstSpawn; guid <= route.LastSpawn; ++guid)
        {
            auto const* position = sObjectMgr->GetGOData(guid);
            Require(position, "A cave deposit did not load");
            map.LoadGrid(position->posX, position->posY);
            map.GetZoneAndAreaId(zone, area, position->posX, position->posY, position->posZ);
            Require(zone == route.Zone && std::find(route.Areas.begin(), route.Areas.end(), area) != route.Areas.end(),
                "The deposit is outside the native collection area");
            if (route.Zone == Azsuna || route.Zone == Valsharah || route.Zone == Stormheim)
                Require(std::abs(map.GetHeight(position->posX, position->posY, position->posZ + 0.25f, true, 4.f) -
                    position->posZ) < 0.22f, "The deposit is off its native floor");
            auto* node = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Deposit, guid));
            Require(node && player.InSamePhase(node), "The miner cannot see an active deposit");
            float const playerZ = position->posZ + (route.Underwater ? 0.8f : 0.f);
            if (route.Underwater)
            {
                LiquidData liquid;
                Require(map.IsInWater(position->posX, position->posY, playerZ, &liquid) &&
                    !(liquid.type_flags & MAP_LIQUID_TYPE_DARK_WATER) && liquid.level > playerZ &&
                    map.isInLineOfSight(position->posX, position->posY, playerZ, position->posX, position->posY,
                        liquid.level + 0.7f, {}, VMAP::ModelIgnoreFlags::Nothing),
                    "The underwater deposit must have an unobstructed swimming route to the surface");
                player.SetInWater(true);
            }
            map.PlayerRelocation(&player, position->posX, position->posY, playerZ, position->orientation);
            player.RefreshWorldQuestAreaTasks();
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(node),
                "Moving to a deposit removed the active task or phase");
            node->Update(10000);
            Require(node->getLootState() == GO_READY || node->getLootState() == GO_ACTIVATED,
                "The personal deposit is not available for a native cast");
            TakeOre(player, *node, route.Ore);
            if (guid < route.LastSpawn)
                Require(player.GetItemCount(route.Ore) == guid - route.FirstSpawn + 1 && !player.WorldQuestCompleted(route.Quest),
                    "Quest ore counted incorrectly before the last deposit");
        }
        Advance(player, 400);
        Require(player.WorldQuestCompleted(route.Quest) && !player.CanRewardWorldQuest(quest) &&
            !player.HasPhaseId(route.Phase) && !player.HasItemCount(route.Ore),
            "Required ore must award once, remove the quest ore and hide the nodes");
        for (auto const* carver : carvers)
            Require(!player.InSamePhase(carver), "A Carver remained visible after completing the task");
        std::cout << "PASS " << amount << " mining casts and native loot for quest " << route.Quest << " race=" << unsigned(race) << '\n';
    }
}

void CheckLeystoneDeposits()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionMining.Baseline", false);
    bool const bright = sConfigMgr->GetBoolDefault("LegionMining.BrightDeposits", false);
    bool const crude = sConfigMgr->GetBoolDefault("LegionMining.CrudeSeams", false);
    bool const outcrops = sConfigMgr->GetBoolDefault("LegionMining.Outcrops", false);
    uint32 const depositQuest = sConfigMgr->GetIntDefault("LegionMining.DepositQuest", 0);
    DepositRoute const* route = &HardDeposits;
    if (outcrops)
        route = &Outcrops[0];
    else if (crude)
        route = &CrudeSeams;
    else if (bright)
        route = &BrightDeposits;
    else if (depositQuest == WarmDeposits.Quest)
        route = &WarmDeposits;
    else if (depositQuest == FieryDeposits.Quest)
        route = &FieryDeposits;
    else if (depositQuest == MassiveDeposits.Quest)
        route = &MassiveDeposits;
    else if (depositQuest == PrimalOutcrop.Quest)
        route = &PrimalOutcrop;
    else
        Require(!depositQuest, "Unknown Leystone deposit quest");
    std::vector<DepositRoute const*> routes{route};
    if (sConfigMgr->GetBoolDefault("LegionMining.AzsunaDeposits", false))
        routes = {&AzsunaDeposits[0], &AzsunaDeposits[1], &AzsunaDeposits[2], &AzsunaDeposits[3]};
    else if (sConfigMgr->GetBoolDefault("LegionMining.ValsharahDeposits", false))
        routes = {&ValsharahDeposits[0], &ValsharahDeposits[1], &ValsharahDeposits[2]};
    else if (sConfigMgr->GetBoolDefault("LegionMining.StormheimDeposits", false))
        routes = {&StormheimDeposits[0], &StormheimDeposits[1], &StormheimDeposits[2], &StormheimDeposits[3]};
    else if (sConfigMgr->GetBoolDefault("LegionMining.RegionalOutcrops", false))
        routes = {&RegionalOutcrops[0], &RegionalOutcrops[1], &RegionalOutcrops[2], &RegionalOutcrops[3], &RegionalOutcrops[4]};
    else if (sConfigMgr->GetBoolDefault("LegionMining.RegionalSeams", false))
        routes = {&RegionalSeams[0], &RegionalSeams[1], &RegionalSeams[2]};
    else if (outcrops)
        routes.push_back(&Outcrops[1]);
    LoadMiningInputs(routes, baseline, sConfigMgr->GetStringDefault("LegionMining.Migration", ""));
    for (auto const* deposit : routes)
        CheckDepositRoute(*deposit, baseline);
}
}

#ifndef LEGION_MINING_DEPOSITS_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLeystoneDeposits, false); }
#endif
