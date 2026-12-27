#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "GarrisonMgr.h"
#include "FoundryElementalRunes.h"
#include "HighmaulRingLoot.h"
#include "Memory.h"
#include "SpellPackets.h"
#include <span>

namespace
{
constexpr uint32 Legacy = 35998, Stone = HighmaulRingLoot::AbrogatorStone;
constexpr uint32 Might = 36013, Rune = FoundryElementalRunes::Rune, Tablet = 115509, AssembleRune = 170470;
constexpr std::array<std::pair<uint32, uint32>, 9> StoneRewards{{
    {403, 3}, {404, 3}, {405, 3}, {406, 3}, {407, 3},
    {549, 10}, {550, 8}, {551, 15}, {552, 12}
}};
constexpr std::array<std::pair<uint32, uint32>, 10> RuneRewards{{
    {408, 18}, {409, 18}, {410, 18}, {411, 18}, {412, 18}, {413, 18},
    {545, 20}, {546, 23}, {547, 35}, {548, 32}
}};

LONG WINAPI AbrogatorCrashTrace(EXCEPTION_POINTERS* exception)
{
    std::cerr << "Exception RVA=0x" << std::hex
        << exception->ContextRecord->Rip - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) << std::dec << '\n';
    return CrashTrace(exception);
}

void OfferOnly(Garrison& estate, GarrMissionEntry const& candidate)
{
    auto& pool = sDB2Manager._garrMissionsMap[GARRISON_TYPE_GARRISON];
    auto saved = std::move(pool);
    pool = {&candidate};
    estate.GenerateRandomMission(100);
    pool = std::move(saved);
}

void WinMaterialMission(Player& player, Mission& mission, GarrMissionEntry const& native, std::vector<uint64> const& team)
{
    auto const currency = player.GetCurrency(native.MissionCostCurrencyTypesID);
    mission.Start(&player, team);
    Require(mission.PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission.PacketInfo.Duration == native.MissionDuration &&
        player.GetCurrency(native.MissionCostCurrencyTypesID) == currency - native.MissionCost,
        "The native mission must start with its original cost and duration");
    mission.PacketInfo.StartTime = GameTime::GetGameTime() - native.MissionDuration;
    mission.PacketInfo.SuccesChance = 100;
    mission.Complete(&player);
    Require(mission.PacketInfo.State == MISSION_STATE_WAITING_BONUS, "A successful mission must await the usual reward claim");
}

void AssembleMissionRunes(LootPlayer& player)
{
    for (uint32 remaining = 900; remaining; remaining -= 300)
    {
        auto* stack = player.GetItemByEntry(Rune);
        Require(stack && player.GetItemCount(Rune) == remaining && player.GetQuestStatus(Might) == QUEST_STATUS_INCOMPLETE,
            "The rune quantity is not the tablet objective");
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = stack->GetGUID();
        use.bagIndex = stack->GetBagSlot();
        use.slot = stack->GetSlot();
        use.Cast.SpellID = AssembleRune;
        player.SetMovedUnit(&player);
        player.GetSession()->HandleUseItemOpcode(use);
        Tick(player, 4000);
        Require(player.GetItemCount(Rune) == remaining - 300 && player.GetItemCount(Tablet) == (1200 - remaining) / 300,
            "Each real assembly must exchange 300 runes for one tablet");
    }
}

void CheckRoster(bool horde, bool baseline, bool elemental)
{
    uint32 const questId = elemental ? Might : Legacy;
    uint32 const itemId = elemental ? Rune : Stone;
    uint32 const total = elemental ? 900 : 125;
    std::span<std::pair<uint32, uint32> const> rewards = elemental ? std::span<std::pair<uint32, uint32> const>{RuneRewards}
        : std::span<std::pair<uint32, uint32> const>{StoneRewards};
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& tutorial = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    Map camp(DraenorMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap), "The fixture needs an isolated Draenor map slot");
    maps.at(DraenorMap) = &camp;
    auto detach = Trinity::make_unique_ptr_with_deleter(&camp, [&maps](Map*) { maps.at(DraenorMap) = nullptr; });
    LootPlayer player(KeepSession(camp, "Ring material mission owner"), camp, 361050 + 2 * uint32(elemental) + uint32(horde), TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    auto& estate = *player.GetGarrison();
    std::vector<uint64> land, fleet;
    for (uint32 id : {34u, 153u, 157u, 529u, 491u})
    {
        estate.AddFollower(id);
        auto* follower = estate.GetFollowerByID(id);
        Require(follower, "Missing real Draenor follower or ship");
        follower->PacketInfo.FollowerLevel = 100;
        bool const naval = follower->TypeID == GarrisonConst::FollowerType::Shipyard;
        if (elemental)
            follower->PacketInfo.ItemLevelWeapon = follower->PacketInfo.ItemLevelArmor = naval ? 650 : 644;
        (naval ? fleet : land).push_back(follower->PacketInfo.DbID);
    }
    Require(land.size() == 3 && fleet.size() == 2, "The native roster must have three followers and two ships");
    auto const& ship = *sGarrMissionStore.AssertEntry(elemental ? 545 : 549);
    auto const& first = *sGarrMissionStore.AssertEntry(rewards.front().first);
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(quest, "The original ring material quest must be loaded");
    player.ModifyCurrency(824, 2000, false, true);
    player.ModifyCurrency(1101, 2000, false, true);

    OfferOnly(estate, first);
    Require(bool(estate.GetMissionByRecID(first.ID)) == baseline, "Land mission offer must require the active quest");
    if (!baseline)
    {
        player.AddQuest(quest, nullptr);
        OfferOnly(estate, ship);
        Require(!estate.GetMissionByRecID(ship.ID), "Naval offers must wait for the real naval tutorial reward");
    }
    player.SetRewardedQuest(tutorial.Quest);
    if (baseline)
    {
        player.AddQuest(quest, nullptr);
        auto* mission = estate.GetMissionByRecID(first.ID);
        WinMaterialMission(player, *mission, first, land);
        FillCoinBags(player);
        mission->BonusRoll(&player);
        Require(!estate.GetMissionByRecID(first.ID) && !player.GetItemCount(itemId),
            "The old claim closes without the material when the backpack is full");
        std::cout << "EXPECTED COUNTERFACTUAL inactive offer and lost full-bag reward\n";
        return;
    }

    if (elemental)
    {
        OfferOnly(estate, first);
        Require(!estate.GetMissionByRecID(first.ID), "Better-geared ships cannot satisfy the land rune mission prerequisite");
        auto* follower = estate.GetFollower(land.front());
        follower->PacketInfo.ItemLevelWeapon = 646; // (646 + 644) / 2 == 645.
        follower->PacketInfo.FollowerStatus |= GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE;
        OfferOnly(estate, first);
        Require(!estate.GetMissionByRecID(first.ID), "An inactive 645 follower cannot qualify a rune mission");
        follower->PacketInfo.FollowerStatus &= ~GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE;
    }

    auto* retiredShip = estate.GetFollower(fleet.back());
    retiredShip->PacketInfo.FollowerStatus |= GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE;
    OfferOnly(estate, ship);
    Require(!estate.GetMissionByRecID(ship.ID), "Land followers and inactive ships cannot satisfy the naval roster");
    retiredShip->PacketInfo.FollowerStatus &= ~GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE;

    for (auto const& [record, amount] : rewards)
    {
        auto const& native = *sGarrMissionStore.AssertEntry(record);
        if (!horde && native.UiTextureKitID == 101)
            continue; // Preserve the existing faction texture gate.

        OfferOnly(estate, native);
        auto* mission = estate.GetMissionByRecID(record);
        Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE, "The original eligible mission must be offered");
        auto const& team = native.GarrFollowerTypeID == GarrisonConst::FollowerType::Shipyard ? fleet : land;
        if (record == first.ID || record == ship.ID)
        {
            AbandonShipShape(player, questId);
            auto const balance = player.GetCurrency(native.MissionCostCurrencyTypesID);
            mission->Start(&player, team);
            Require(mission->PacketInfo.State == MISSION_STATE_AVAILABLE &&
                player.GetCurrency(native.MissionCostCurrencyTypesID) == balance, "A stale offer cannot start after abandoning the quest");
            player.AddQuest(quest, nullptr);
        }

        WinMaterialMission(player, *mission, native, team);
        if (record == first.ID || record == ship.ID)
        {
            FillCoinBags(player);
            mission->BonusRoll(&player);
            Require(estate.GetMissionByRecID(record) == mission && mission->PacketInfo.State == MISSION_STATE_WAITING_BONUS &&
                !player.GetItemCount(itemId), "Full bags must leave the victorious mission retryable");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }

        mission->BonusRoll(&player);
        Require(!estate.GetMissionByRecID(record) && player.GetItemCount(itemId) == amount,
            "The successful mission must award its original quantity exactly once");
        player.DestroyItemCount(itemId, amount, true);
    }

    OfferOnly(estate, first);
    auto* finalMission = estate.GetMissionByRecID(first.ID);
    Require(finalMission, "Expected one further mission for abandonment");
    WinMaterialMission(player, *finalMission, first, land);
    OfferOnly(estate, ship);
    Require(estate.GetMissionByRecID(ship.ID), "The test needs a second outstanding offer");
    AbandonShipShape(player, questId);
    finalMission->BonusRoll(&player);
    Require(!estate.GetMissionByRecID(first.ID) && !player.GetItemCount(itemId), "A finished run pays no quest item after abandonment");
    OfferOnly(estate, ship);
    Require(!estate.GetMissionByRecID(ship.ID), "An obsolete unstarted offer must release its table slot");

    player.AddQuest(quest, nullptr);
    ItemPosCountVec destinations;
    uint32 const carried = total - rewards.front().second;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, itemId, carried) == EQUIP_ERR_OK &&
        player.StoreNewItem(destinations, itemId, true), "The fixture needs the carried materials before the last mission");
    OfferOnly(estate, first);
    auto* completion = estate.GetMissionByRecID(first.ID);
    Require(completion, "The quest remains eligible before its last material claim");
    WinMaterialMission(player, *completion, first, land);
    completion->BonusRoll(&player);
    Require(!estate.GetMissionByRecID(first.ID) && player.GetItemCount(itemId) == total,
        "The final mission reward must fill the remaining material quantity");
    if (elemental)
        AssembleMissionRunes(player);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The original objective must complete through native item storage or assembly");
    OfferOnly(estate, first);
    Require(!estate.GetMissionByRecID(first.ID), "The completed quest must not offer further material missions");
    std::cout << "PASS " << (horde ? "Horde" : "Alliance") << (elemental ? " Elemental Rune" : " Abrogator Stone")
        << " land and naval offers, costs, native claims and full-bag retry\n";
}

void CheckAbrogatorMissions()
{
    SetUnhandledExceptionFilter(AbrogatorCrashTrace);
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35998,36013,38259,38574,39056,39243)");
    LoadBarrensQuests(sql.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link SELECT * FROM legion_world.mission_quest_link "
        "WHERE QuestID IN(35998,36013,38259,38574,39056,39243)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sGarrisonMgr.Initialize();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 361100);
    auto checkRewards = [](auto const& rewards, uint32 itemId)
    {
        for (auto const& [record, amount] : rewards)
        {
            auto const* reward = sGarrisonMgr.GetMissionRewardByRecID(record);
            Require(reward && reward->RewardItemID == itemId && reward->ItemAmount == amount,
                "The local mission reward must match the original data");
        }
    };
    checkRewards(StoneRewards, Stone);
    checkRewards(RuneRewards, Rune);

    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{DraenorMap, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DraenorMap, {}}});
    bool const baseline = std::getenv("LEGION_ABROGATOR_MISSIONS_BASELINE") != nullptr;
    bool const elemental = std::getenv("LEGION_ELEMENTAL_RUNE_MISSIONS") != nullptr;
    CheckRoster(false, baseline, elemental);
    if (!baseline)
        CheckRoster(true, false, elemental);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAbrogatorMissions, false); }
