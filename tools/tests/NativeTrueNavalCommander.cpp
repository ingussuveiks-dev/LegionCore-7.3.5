#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "DraenorNavalEquipment.h"
#include "SpellPackets.h"

struct BlockadeCriterionTag
{
    using Type = CriteriaProgress* (AchievementMgr<Player>::*)(uint32, bool);
    friend Type Access(BlockadeCriterionTag);
};
template struct FixtureAccess<BlockadeCriterionTag, &AchievementMgr<Player>::GetCriteriaProgress>;

namespace
{
using namespace DraenorNavalEquipment;
constexpr uint32 FelsmokeLauncher = 272, DestroyerTrait = 263;

void ApplyBlastFurnace(LootPlayer& player, uint32 follower, uint32 ability)
{
    auto* item = player.GetItemByEntry(BlastFurnaceItem);
    Require(item, "The native quest must provide the original prototype item");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = BlastFurnaceSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(player.GetMapId(), BlastFurnaceSpell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    use.Cast.Misc[0] = follower;
    use.Cast.Misc[1] = ability;
    player.GetSession()->HandleUseItemOpcode(use);
    for (unsigned tick = 0; tick < 10; ++tick)
        player.Update(100);
}

bool CheckCommander(bool horde, bool fixed, bool exerciseLoss, bool verifyElapsed, unsigned lossAttempt = 0)
{
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& fleet = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    auto const& route = horde ? Horde : Alliance;
    auto const& opposite = horde ? Alliance : Horde;
    auto const& replacement = horde ? HordeReplacementDestroyer : AllianceReplacementDestroyer;
    Position const tablePosition = horde ? Position{5382.31f, 4935.07f, 35.4765f} : Position{2137.82f, 379.35f, 16.3735f};
    Position const foremanPosition = horde ? Position{5379.05f, 4933.24f, 35.411f} : Position{2135.82f, 381.35f, 16.3503f};
    Position const specialistPosition = horde ? Position{5331.f, 4955.f, 3.24671f} : Position{2168.f, 329.f, 1.85487f};

    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    ZoneMap dock(site.DockMap, 348, 0, nullptr, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "Commander requires isolated map slots");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 Dock;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(Dock) = nullptr; }
    } detach{maps, site.DockMap};

    uint32 const character = exerciseLoss ? 360740 + uint32(horde) * 10 + lossAttempt : 360738 + uint32(horde);
    LootPlayer player(KeepSession(mainland, "Naval blockade commander"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(fleet.Quest);
    player.SetRewardedQuest(replacement.Quest);
    auto& garrison = *player.GetGarrison();
    garrison.AddFollower(HungryRiverbeast);
    garrison.AddFollower(replacement.Follower);
    auto* transport = garrison.GetFollowerByID(HungryRiverbeast);
    auto* destroyer = garrison.GetFollowerByID(replacement.Follower);
    Require(transport && destroyer && destroyer->PacketInfo.Quality == FOLLOWER_QUALITY_RARE, "The original fleet is required");
    transport->PacketInfo.Quality = FOLLOWER_QUALITY_UNCOMMON;
    auto const transportId = transport->PacketInfo.DbID;
    auto const destroyerId = destroyer->PacketInfo.DbID;
    auto const originalAbilities = destroyer->PacketInfo.AbilityID;
    Require(std::count(originalAbilities.begin(), originalAbilities.end(), FelsmokeLauncher) == 1 &&
        std::count(originalAbilities.begin(), originalAbilities.end(), DestroyerTrait) == 1, "The original rare ship needs its crew trait and launcher");

    auto loadActor = [&dock](uint32 entry, uint32 spawn, Position const& position)
    {
        dock.LoadGrid(position.GetPositionX(), position.GetPositionY());
        return dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), entry, spawn));
    };
    auto* specialist = loadActor(route.Specialist, route.SpecialistSpawn, specialistPosition);
    auto* table = loadActor(fleet.Table, fleet.TableSpawn, tablePosition);
    auto* foreman = loadActor(fleet.Foreman, fleet.ForemanSpawn, foremanPosition);
    Require(specialist && table && foreman, "Missing original specialist, fleet table or foreman");
    PortToDock(player, dock, specialistPosition);
    player.Update(100);
    player.PrepareQuestMenu(specialist->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(route.CommanderQuest), "The specialist menu must wait for the blueprint quest reward");
    Accept(player, *specialist, route.CommanderQuest);
    Require(!player.IsActiveQuest(route.CommanderQuest), "The preceding blueprint quest must be rewarded");
    player.SetRewardedQuest(route.Quest);
    if (fixed)
    {
        player.PrepareQuestMenu(specialist->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.CommanderQuest) &&
            !player.PlayerTalkClass->GetQuestMenu().HasItem(opposite.CommanderQuest),
            "The specialist menu must offer only the matching blockade quest after the blueprint reward");
    }
    Accept(player, *specialist, route.CommanderQuest);
    if (!fixed)
    {
        Require(!specialist->hasQuest(route.CommanderQuest) && !player.IsActiveQuest(route.CommanderQuest),
            "The previous release omitted the original specialist's blockade offer");
        std::cout << "EXPECTED COUNTERFACTUAL missing commander quest offer " << route.CommanderQuest << std::endl;
        return true;
    }

    auto const* quest = sQuestDataStore->GetQuestTemplate(route.CommanderQuest);
    Require(quest && player.GetQuestStatus(route.CommanderQuest) == QUEST_STATUS_INCOMPLETE &&
        player.GetItemCount(BlastFurnaceItem, false) == 1 && !garrison.GetMissionByRecID(route.BlockadeMission),
        "Original acceptance must provide one prototype with both objectives outstanding");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(opposite.CommanderQuest), false), "The opposite faction offer is invalid");

    ApplyBlastFurnace(player, uint32(transportId), FelsmokeLauncher);
    ApplyBlastFurnace(player, uint32(destroyerId), DestroyerTrait);
    ApplyBlastFurnace(player, 0x7FFFFFFFu, FelsmokeLauncher);
    destroyer->PacketInfo.CurrentMissionID = fleet.Mission;
    ApplyBlastFurnace(player, uint32(destroyerId), FelsmokeLauncher);
    destroyer->PacketInfo.CurrentMissionID = 0;
    Require(player.GetItemCount(BlastFurnaceItem, false) == 1 && destroyer->PacketInfo.AbilityID == originalAbilities &&
        !player.GetQuestObjectiveData(route.CommanderQuest, InstallCredit), "Invalid equipment requests must neither charge nor credit");
    ApplyBlastFurnace(player, uint32(destroyerId), FelsmokeLauncher);
    auto fitted = originalAbilities;
    *std::find(fitted.begin(), fitted.end(), FelsmokeLauncher) = BlastFurnaceAbility;
    Require(!player.HasItemCount(BlastFurnaceItem) && destroyer->PacketInfo.AbilityID == fitted &&
        player.GetQuestObjectiveData(route.CommanderQuest, InstallCredit) == 1 && !player.CanRewardQuest(quest, false),
        "Only a genuine installation must replace the selected equipment and consume the prototype");
    std::cout << "POINT " << route.CommanderQuest << " prototype fitted to " << destroyer->PacketInfo.GarrFollowerID << std::endl;

    MoveVisitor(dock, player, tablePosition);
    player.Update(100);
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table->GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    auto* mission = garrison.GetMissionByRecID(route.BlockadeMission);
    Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE && !garrison.GetMissionByRecID(opposite.BlockadeMission),
        "The fleet table must offer the original faction blockade");
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table->GetGUID();
    start.MissionRecID = route.BlockadeMission;
    start.FollowerDBIDs = {transportId, destroyerId};
    player.ModifyCurrency(1101, 49);
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 49 &&
        !destroyer->PacketInfo.CurrentMissionID && !transport->PacketInfo.CurrentMissionID,
        "A fitted fleet with insufficient Oil must remain available without a charge");
    player.ModifyCurrency(1101, 101);
    start.FollowerDBIDs = {transportId};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 150, "A fleet without the fitted ship cannot pay or depart");

    start.FollowerDBIDs = {transportId, destroyerId};
    if (exerciseLoss)
    {
        transport->PacketInfo.FollowerLevel = 90;
        destroyer->PacketInfo.FollowerLevel = 90;
    }
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.Duration == 1800 &&
        player.GetCurrency(1101) == 100 && !player.GetQuestObjectiveData(route.CommanderQuest, route.BlockadeTree),
        "The genuine departure must cost 50 Oil and retain the original 30 minute mission");
    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table->GetGUID();
    complete.MissionRecID = route.BlockadeMission;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && !garrison.HasWonNavalBlockade(),
        "The real mission cannot conclude before its native deadline");
    auto const chance = mission->PacketInfo.SuccesChance;
    std::cout << "POINT " << route.CommanderQuest << " mission " << route.BlockadeMission << " chance " << chance << std::endl;
    if (verifyElapsed)
    {
        auto const deadline = mission->PacketInfo.StartTime + mission->PacketInfo.Duration;
        while (GameTime::GetGameTime() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            GameTime::UpdateGameTimers();
        }
    }
    else
    {
        // Test the last second and exact deadline through the native completion handler.
        auto const elapsed = GameTime::GetGameTime();
        mission->PacketInfo.StartTime = elapsed - (mission->PacketInfo.Duration - 1);
        player.GetSession()->HandleGarrisonCompleteMission(complete);
        Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && !garrison.HasWonNavalBlockade(),
            "The blockade must still be in progress one second before its deadline");
        mission->PacketInfo.StartTime = elapsed - mission->PacketInfo.Duration;
    }

    if (exerciseLoss)
    {
        Require(chance < 100, "The deliberately underleveled loadout must risk a natural loss");
        player.GetSession()->HandleGarrisonCompleteMission(complete);
        if (garrison.HasWonNavalBlockade())
            return false;
        Require(!garrison.HasWonNavalBlockade() && !garrison.GetMissionByRecID(route.BlockadeMission) &&
            player.GetCurrency(1101) == 100 && !destroyer->PacketInfo.CurrentMissionID && !transport->PacketInfo.CurrentMissionID &&
            !player.GetQuestObjectiveData(route.CommanderQuest, route.BlockadeTree) && !player.CanRewardQuest(quest, false),
            "A failed blockade must release both ships without a refund or quest credit");
        player.GetSession()->HandleGarrisonOpenMissionNpc(open);
        Require(garrison.GetMissionByRecID(route.BlockadeMission) && garrison.GetMissionByRecID(route.BlockadeMission)->PacketInfo.State == MISSION_STATE_AVAILABLE,
            "The same commander must have an available retry after losing the battle");
        std::cout << "PASS native blockade failure at " << chance << "% and reopened fleet attempt " << route.CommanderQuest << std::endl;
        return true;
    }

    Require(chance >= 95, "The fitted equipment must give the original tutorial fleet a high chance of victory");
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    for (unsigned tick = 0; tick < 15; ++tick)
        player.Update(100);
    auto const nativeCount = [&]()
    {
        auto criteria = player.GetAchievementMgr().operator->();
        auto const* progress = (criteria.operator->()->*Access(BlockadeCriterionTag{}))(route.BlockadeTree + 1, false);
        return progress ? progress->Counter : 0;
    }();
    Require(garrison.HasWonNavalBlockade() && destroyer->PacketInfo.AbilityID == fitted &&
        nativeCount == 1 && player.GetQuestStatus(route.CommanderQuest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(route.CommanderQuest, route.BlockadeTree) == 1,
        "Successful naval criteria must record the exact blockade once and keep the fitted ability");

    WorldPackets::Garrison::GarrisonMissionBonusRoll bonus{WorldPacket(CMSG_GARRISON_MISSION_BONUS_ROLL)};
    bonus.NpcGUID = table->GetGUID();
    bonus.MissionRecID = route.BlockadeMission;
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    Require(garrison.HasWonNavalBlockade() && !destroyer->PacketInfo.CurrentMissionID && !transport->PacketInfo.CurrentMissionID,
        "The claim must unlock the ships and retain the legitimate victory until turn-in");

    MoveVisitor(dock, player, specialistPosition);
    AbandonShipShape(player, route.CommanderQuest);
    Accept(player, *specialist, route.CommanderQuest);
    MoveVisitor(dock, player, tablePosition);
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    for (unsigned tick = 0; tick < 15; ++tick)
        player.Update(100);
    Require(player.GetQuestStatus(route.CommanderQuest) == QUEST_STATUS_COMPLETE && garrison.HasWonNavalBlockade() &&
        player.GetQuestObjectiveData(route.CommanderQuest, InstallCredit) == 1 && player.GetQuestObjectiveData(route.CommanderQuest, route.BlockadeTree) == 1,
        "Reacceptance must recover exactly one credit from each earned objective");
    MoveVisitor(dock, player, specialistPosition);
    TurnInCouncil(player, *specialist, route.CommanderQuest);
    Require(!player.GetQuestRewardStatus(route.CommanderQuest), "The equipment specialist cannot reward the blockade");
    MoveVisitor(dock, player, foremanPosition);
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.CommanderQuest), "The upper foreman menu must show the finished blockade quest");
    auto const oil = player.GetCurrency(1101);
    TurnInCouncil(player, *foreman, route.CommanderQuest);
    TurnInCouncil(player, *foreman, route.CommanderQuest);
    Require(player.GetQuestRewardStatus(route.CommanderQuest) && player.GetCurrency(1101) == oil + 1000 &&
        player.GetItemCount(128373, false) == 5 && destroyer->PacketInfo.AbilityID == fitted,
        "The exact foreman must pay the original reward once and preserve the fitted ship");
    std::cout << "PASS genuine fitting, native blockade victory, recovery and original reward " << route.CommanderQuest << std::endl;
    return true;
}

void CheckTrueNavalCommander()
{
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    auto const* replacement = std::getenv("LEGION_REPLACEMENT_DESTROYER_UPDATE");
    auto const* equipment = std::getenv("LEGION_EQUIPPING_FLEET_UPDATE");
    auto const* commander = std::getenv("LEGION_TRUE_NAVAL_COMMANDER_UPDATE");
    Require(shape && naval && destroyer && replacement && equipment, "The released naval prerequisites are required");
    LoadShipShape(shape, ShipyardProbeStage::Commander, naval, destroyer, replacement, equipment, commander);
    bool const horde = std::getenv("LEGION_TRUE_NAVAL_HORDE");
    if (!std::getenv("LEGION_TRUE_NAVAL_FAILURE"))
    {
        CheckCommander(horde, commander != nullptr, false, std::getenv("LEGION_TRUE_NAVAL_ELAPSED"));
        return;
    }

    Require(commander, "A genuine blockade failure requires the released route");
    for (unsigned attempt = 0; attempt < 10; ++attempt)
        if (CheckCommander(horde, true, true, false, attempt))
            return;
    throw std::runtime_error("Every independent level-deficient fleet won its battle");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTrueNavalCommander, false); }
