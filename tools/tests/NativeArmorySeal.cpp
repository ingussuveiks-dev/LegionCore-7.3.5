#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "MapInstanced.h"
#include "QueryCallback.h"
#include "SealingFate.h"
#include <cmath>
#include <thread>

struct ArmoryGarrisonTag
{
    using Type = Garrison* Player::*;
    friend Type Access(ArmoryGarrisonTag);
};
template struct FixtureAccess<ArmoryGarrisonTag, &Player::_garrison>;

struct ArmoryWeeklyTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(ArmoryWeeklyTag);
};
template struct FixtureAccess<ArmoryWeeklyTag, &Player::_LoadWeeklyQuestStatus>;

namespace
{
constexpr uint32 ArmoryId = SealingFate::ArmoryTracker;
constexpr uint32 Seal = SealingFate::Seal;
constexpr uint32 TemperedSeal = 994;
constexpr uint32 NoOption = std::numeric_limits<uint32>::max();
constexpr uint32 GoldQuest = 36054;
constexpr uint32 ApexisQuest = 36055;
constexpr uint32 ResourcesQuest = 36056;

struct Site
{
    uint32 Map, Quartermaster, Building, Race, OriginalQuest;
};

constexpr Site Sites[] = {
    {1159, 77377, 224550, RACE_HUMAN, 37092},
    {1153, 79815, 230409, RACE_ORC, 37043}
};

class Estate : public Garrison
{
public:
    Estate(Player& owner, uint32 map) : Garrison(&owner)
    {
        for (auto site : sGarrSiteLevelStore)
            if (site->MapID == map && site->GarrLevel == 3)
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
        Require(_siteLevel[GARRISON_TYPE_GARRISON], "The original tier-three garrison site is missing");
        InitializePlots(GARRISON_TYPE_GARRISON);
    }
};

void LoadArmory()
{
    auto quests = WorldDatabase.Query("SELECT COUNT(*) FROM quest_template WHERE ID IN(36054,36055,36056,36058,37043,37092,38175,38188) "
        "OR ID IN (SELECT QuestID FROM mission_quest_link)");
    Require(quests && quests->Fetch()[0].GetUInt64() >= 8, "Missing Armory and garrison mission quest templates");
    LoadBarrensQuests(
#include "NativeArmorySeal.inc"
        , quests->Fetch()[0].GetUInt64(), 55000);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_creature AS SELECT * FROM legion_world.garrison_building_creature "
        "WHERE id IN(77377,79815) AND BuildID IN(9,10)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(77377,79815)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(77377,79815)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Missing game server strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1153,{}},{1159,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadGameObjectModelList(sWorld->GetDataPath());
}

Creature* Publish(Map& map, Estate& estate, Site const& site, Plot& plot, uint32 buildingId)
{
    WorldPackets::Garrison::GarrisonBuildingInfo info;
    info.GarrPlotInstanceID = plot.PacketInfo.GarrPlotInstanceID;
    info.GarrBuildingID = buildingId;
    info.Active = true;
    plot.BuildingInfo.PacketInfo = info;
    auto building = plot.CreateGameObject(&map, estate.GetFaction(), &estate);
    Require(building && (buildingId != SealingFate::ArmoryBuilding || building->GetEntry() == site.Building) &&
        map.AddToMap(building), "The original garrison building did not publish");
    for (auto const& guid : plot.BuildingInfo.Spawns)
        if (guid.GetEntry() == site.Quartermaster)
            return map.GetCreature(guid);
    return nullptr;
}

uint32 OpenGossip(Player& player, Creature& quartermaster)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = quartermaster.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    for (auto const& option : player.PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (option.second.Action == ArmoryId)
        {
            Require(option.second.Message == "I'd like to requisition my seal for the week." && !option.second.BoxMoney,
                "The published Armory option is missing its original text or costs money");
            return option.first;
        }
    return NoOption;
}

void Select(Player& player, Creature const& quartermaster, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = quartermaster.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void ReloadReceipt(Player& player)
{
    auto const guid = player.GetGUIDLow();
    QueryResult saved;
    for (unsigned attempt = 0; attempt < 75 && !saved; ++attempt)
    {
        saved = CharacterDatabase.PQuery("SELECT w.quest FROM character_queststatus_weekly w JOIN character_currency c ON c.guid=w.guid "
            "WHERE w.guid=%u AND w.account=%u AND w.quest=36058 AND c.currency=1129 AND c.total_count=1", guid, guid);
        if (!saved)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    Require(bool(saved), "The hidden weekly receipt and currency were not persisted together");
    player.ResetWeeklyQuestStatus();
    auto select = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_WEEKLYQUESTSTATUS);
    select->setUInt32(0, guid);
    select->setUInt64(1, guid);
    auto load = CharacterDatabase.AsyncQuery(select).WithPreparedCallback([&player](PreparedQueryResult rows)
    {
        Require(bool(rows), "The native weekly login reader found no Armory receipt");
        (player.*Access(ArmoryWeeklyTag{}))(rows);
    });
    bool loaded = false;
    for (unsigned attempt = 0; attempt < 75 && !(loaded = load.InvokeIfReady()); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    Require(loaded && player.IsQuestWeekRewarded(ArmoryId), "Native login did not restore the weekly Armory lock");
}

void CheckPlot(Site const& site, uint32 plotId, bool baseline)
{
    uint32 const character = 2777350 + (site.Map == 1153 ? 10 : 0) + (plotId - 23);
    MapInstanced parent(site.Map, 610);
    InstanceMap map(site.Map, 610, character, DIFFICULTY_NORMAL, &parent);
    auto session = new WorldSession(character, "Armory native visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    auto anchor = sGarrisonMgr.GetPlotGameObject(site.Map, plotId);
    Require(anchor, "A native large plot is missing");
    LootPlayer player(session, map, character, Position(anchor->Position.X, anchor->Position.Y, anchor->Position.Z));
    PrepareVisitor(player, site.Race);
    player.SetLevel(100);
    Estate estate(player, site.Map);
    player.*Access(ArmoryGarrisonTag{}) = &estate;
    auto cleanup = [&player](void*) { player.*Access(ArmoryGarrisonTag{}) = nullptr; };
    std::unique_ptr<void, decltype(cleanup)> owner(&player, cleanup);
    auto plot = estate.GetPlot(plotId);
    Require(plot, "The original site does not contain this plot");

    auto junior = Publish(map, estate, site, *plot, 9);
    Require(junior && junior->hasQuest(site.OriginalQuest) && junior->hasInvolvedQuest(site.OriginalQuest),
        "The original level-two quartermaster quest relations disappeared");
    Move(player, junior->GetPosition());
    Require(OpenGossip(player, *junior) == NoOption, "Level-two quartermaster offered a free Seal");
    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();

    auto quartermaster = Publish(map, estate, site, *plot, 10);
    if (baseline)
    {
        Require(!quartermaster, "The original missing level-three quartermaster did not reproduce");
        plot->DeleteGameObject(&map);
        map.RemoveAllObjectsInRemoveList();
        return;
    }
    Require(quartermaster && quartermaster->hasQuest(site.OriginalQuest) && quartermaster->hasInvolvedQuest(site.OriginalQuest),
        "The level-three quartermaster failed to spawn with the original quest relations");
    float const x = quartermaster->GetPositionX(), y = quartermaster->GetPositionY(), z = quartermaster->GetPositionZ();
    float const floor = map.GetHeight(player.GetPhases(), x, y, z + 2.0f, true, 6.0f, nullptr, &player);
    bool reachable = false;
    for (auto const& [dx, dy] : std::array<std::pair<float, float>, 8>{{
        {1.5f, 0}, {-1.5f, 0}, {0, 1.5f}, {0, -1.5f}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}}})
    {
        float const approach = map.GetHeight(player.GetPhases(), x + dx, y + dy, z + 2.0f, true, 6.0f, nullptr, &player);
        if (std::abs(approach - z) >= 0.6f)
            continue;
        Move(player, Position(x + dx, y + dy, approach));
        if (player.IsWithinLOSInMap(quartermaster))
        {
            std::cout << "SITE approach " << x + dx << ' ' << y + dy << ' ' << approach << '\n';
            reachable = true;
            break;
        }
    }
    std::cout << "SITE " << site.Map << " plot " << plotId << " z=" << z << " floor=" << floor << '\n';
    Require(std::abs(floor - z) < 0.6f && reachable,
        "The reconstructed quartermaster or its near approach intersects the model or floats off the floor");

    auto const tracker = sQuestDataStore->GetQuestTemplate(ArmoryId);
    Require(tracker && tracker->IsWeekly() && tracker->HasFlag(QUEST_FLAGS_TRACKING) && tracker->GetObjectives().empty() &&
        tracker->RewardCurrencyId[0] == Seal && tracker->RewardCurrencyCount[0] == 1, "The hidden receipt is not a one-Seal weekly tracker");
    Reward(player, *quartermaster, ArmoryId);
    Require(!player.GetCurrency(Seal) && !player.IsQuestWeekRewarded(ArmoryId), "A quest packet forged an Armory receipt");
    Select(player, *quartermaster, 0);
    Require(!player.GetCurrency(Seal), "A selection without a current offer claimed a Seal");
    player.SetLevel(99);
    Require(OpenGossip(player, *quartermaster) == NoOption, "A level-99 character saw the offer");
    player.SetLevel(100);
    {
        auto guestSession = new WorldSession(character + 100, "Armory native guest", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        guestSession->SetMap(&map);
        LootPlayer guest(guestSession, map, character + 100, player.GetPosition());
        PrepareVisitor(guest, site.Race);
        guest.SetLevel(100);
        Require(OpenGossip(guest, *quartermaster) == NoOption, "A visitor saw the owner's Armory reward");
        Select(guest, *quartermaster, 0);
        Require(!guest.GetCurrency(Seal), "A visitor selected the owner's reward");
    }

    uint32 option = OpenGossip(player, *quartermaster);
    Require(option != NoOption, "The real quartermaster did not publish the Armory option");
    plot->BuildingInfo.PacketInfo->Active = false;
    Select(player, *quartermaster, option);
    Require(!player.GetCurrency(Seal), "An inactive building let the player claim a Seal");
    plot->BuildingInfo.PacketInfo->Active = true;

    option = OpenGossip(player, *quartermaster);
    Require(option != NoOption, "The active quartermaster did not reopen the offer");
    auto const savedGuid = quartermaster->GetGUID();
    plot->BuildingInfo.Spawns.erase(savedGuid);
    Select(player, *quartermaster, option);
    Require(!player.GetCurrency(Seal), "An actor no longer on the active plot claimed a Seal");
    plot->BuildingInfo.Spawns.insert(savedGuid);

    option = OpenGossip(player, *quartermaster);
    Require(option != NoOption, "The legitimized actor did not reopen the offer");
    player.SetCurrency(Seal, 20);
    Select(player, *quartermaster, option);
    Require(player.GetCurrency(Seal) == 20 && !player.IsQuestWeekRewarded(ArmoryId), "A full balance consumed the week's receipt");
    player.SetCurrency(Seal, 0);

    option = OpenGossip(player, *quartermaster);
    Require(option != NoOption, "Spending a Seal did not reopen the Armory option");
    auto const money = player.GetMoney();
    Select(player, *quartermaster, option);
    Select(player, *quartermaster, option);
    Require(player.GetCurrency(Seal) == 1 && !player.GetCurrency(TemperedSeal) && player.GetMoney() == money &&
        player.IsQuestWeekRewarded(ArmoryId) && player.FindQuestSlot(ArmoryId) == MAX_QUEST_LOG_SIZE,
        "The genuine Armory selection did not give exactly one free Seal with a hidden receipt");
    ReloadReceipt(player);
    Require(OpenGossip(player, *quartermaster) == NoOption, "An existing weekly receipt allowed a second Armory reward");
    player.SetWeeklyQuestStatus(GoldQuest);
    player.SetWeeklyQuestStatus(ApexisQuest);
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(ResourcesQuest), false), "The free Seal did not consume one of three purchases");

    player.ResetWeeklyQuestStatus();
    player.SetWeeklyQuestStatus(GoldQuest);
    player.SetWeeklyQuestStatus(ApexisQuest);
    player.SetWeeklyQuestStatus(ResourcesQuest);
    Require(OpenGossip(player, *quartermaster) == NoOption, "The Armory option exceeded the common three-Seal limit");
    player.ResetWeeklyQuestStatus();
    Require(OpenGossip(player, *quartermaster) != NoOption, "The weekly reset did not restore the Armory option");

    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS Armory map " << site.Map << " plot " << plotId << ": native placement, gossip, wallet and weekly login/reset\n";
}

void CheckArmory()
{
    LoadArmory();
    bool const baseline = std::getenv("ARMORY_BASELINE") != nullptr;
    for (auto const& site : Sites)
        for (uint32 id : {23, 24})
            CheckPlot(site, id, baseline);
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: all four native level-three plots published without a quartermaster\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckArmory, false); }
