#define TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY
#include "NativeTanaanObstacleCourse.cpp"
#undef TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY

#include "Garrison.h"
#include "GarrisonMap.h"
#include "GameTime.h"
#include "SpellMgr.h"
#include "SpellPackets.h"

void AddSC_garrison_general();

struct GarrisonCacheClockTag
{
    using Type = uint32 Garrison::*;
    friend Type Access(GarrisonCacheClockTag);
};
template struct FixtureAccess<GarrisonCacheClockTag, &Garrison::_lastResTaken>;

struct GarrisonCacheLoadRewardsTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(GarrisonCacheLoadRewardsTag);
};
template struct FixtureAccess<GarrisonCacheLoadRewardsTag, &Player::_LoadQuestStatusRewarded>;

namespace
{
struct CacheRoute
{
    uint32 MapId, Object, Spawn, AssaultQuest, OppositeQuest;
    Position Approach;
};

CacheRoute const AllianceCache{1159, 236916, 106902, 38445, 37935, {1946.55f, 292.625f, 88.9659f}};
CacheRoute const HordeCache{1153, 237191, 106735, 37935, 38445, {5593.19f, 4589.77f, 136.62f}};

constexpr uint32 TradeAgreement = 128294, TradeSpell = 189205, TradeTracker = 37485;
enum class Receipt { None, Complete, Opposite, Rewarded, Trade, LoadedAssault };

void LoadCacheData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(106902,106735)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(236916,237191)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=173847");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37485,37935,38445)");
    LoadBarrensQuests(sql.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360620);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 237200);
    sObjectMgr->LoadGameobjects();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {1153, {}}, {1159, {}}};
    std::unordered_map<uint32, uint32> const parents{{1153, DraenorMap}, {1159, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void UseTradeAgreement(LootPlayer& player)
{
    Require(player.AddItem(TradeAgreement, 1), "The test owner must receive the Trade Agreement");
    Item* agreement = player.GetItemByEntry(TradeAgreement);
    Require(agreement && agreement->IsInWorld(), "The real carried Trade Agreement is required");
    auto const* item = agreement->GetTemplate();
    Require(item && item->GetMinFactionID() == 1515 && item->GetMinReputation() == REP_REVERED,
        "The original Arakkoa Outcasts admission must be retained");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = agreement->GetGUID();
    use.bagIndex = agreement->GetBagSlot();
    use.slot = agreement->GetSlot();
    use.Cast.SpellID = TradeSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    Require(player.CanUseItem(agreement) == EQUIP_ERR_CANT_EQUIP_REPUTATION,
        "The original Trade Agreement must be refused below Revered");
    player.GetSession()->HandleUseItemOpcode(use);
    Require(player.HasItemCount(TradeAgreement) && !player.GetQuestRewardStatus(TradeTracker),
        "A refused Trade Agreement must retain its item and leave the tracker unset");
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(item->GetMinFactionID()), 21000);
    Require(player.CanUseItem(agreement) == EQUIP_ERR_OK, "Revered must satisfy the original Trade Agreement");
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 i = 0; i < 10; ++i)
        player.Update(100);
    Require(player.GetQuestRewardStatus(TradeTracker) && !player.HasItemCount(TradeAgreement),
        "Using the real trade item must consume it and record its native hidden reward");
}

void LoadAssaultReward(LootPlayer& player, CacheRoute const& route)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUSREW);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    PreparedQueryResult rewards;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { rewards = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the isolated Assault Base reward");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(bool(rewards), "Run the matching native Assault Base test in this fixture before the cache check");
    (player.*Access(GarrisonCacheLoadRewardsTag{}))(std::move(rewards));
    Require(player.GetQuestRewardStatus(route.AssaultQuest) && !player.GetQuestRewardStatus(route.OppositeQuest) &&
        !player.GetQuestRewardStatus(TradeTracker), "The cache check requires a saved reward from the same faction and no Trade Agreement");
}

void CheckCache(CacheRoute const& route, bool horde, Receipt receipt, uint32 expected, uint32 elapsed)
{
    // The loaded reward mode uses the character IDs from NativeTanaanAssaultBase.
    uint32 const character = receipt == Receipt::LoadedAssault ? 360600 + uint32(horde) : 360605 + uint32(horde) * 5 + uint32(receipt);
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, character, &parent, ObjectGuid::Create<HighGuid::Player>(character));
    LootPlayer player(KeepSession(home, "Garrison cache owner"), home, character, route.Approach);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    OwnSite(player, route.MapId);
    if (receipt == Receipt::LoadedAssault)
        LoadAssaultReward(player, route);
    else if (receipt == Receipt::Rewarded)
        player.SetRewardedQuest(route.AssaultQuest);
    else if (receipt == Receipt::Opposite)
        player.SetRewardedQuest(route.OppositeQuest);
    else if (receipt == Receipt::Complete)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.AssaultQuest);
        Require(quest, "The original Assault Base quest is required");
        player.AddQuestAndCheckCompletion(quest, nullptr);
        player.SetQuestStatus(route.AssaultQuest, QUEST_STATUS_COMPLETE);
    }

    home.LoadGrid(route.Approach.GetPositionX(), route.Approach.GetPositionY());
    auto* cache = player.FindNearestGameObject(route.Object, 5.0f);
    Require(cache && cache->GetDBTableGUIDLow() == route.Spawn &&
        cache->GetGoType() == GAMEOBJECT_TYPE_GOOBER && cache->GetGOInfo()->goober.spell == 178479,
        "The original garrison cache and its normal loot spell are required");
    player.Update(100);
    if (receipt == Receipt::Trade)
        UseTradeAgreement(player);
    Garrison* garrison = player.GetGarrison();
    Require(garrison && garrison->GetResNumber() == 50, "The existing first cache collection remains 50");
    garrison->*Access(GarrisonCacheClockTag{}) = uint32(GameTime::GetGameTime()) - elapsed * 10 * MINUTE;
    Require(garrison->GetResNumber() == expected, "The native stored resource count did not match the applicable cache limit");
    uint32 const initial = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
    UseDocument(player, *cache);
    player.Update(100);
    uint32 const earned = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) - initial;
    std::cout << "POINT " << route.MapId << " receipt " << unsigned(receipt) << " accrued " << elapsed << " received " << earned << std::endl;
    Require(earned == expected && !garrison->GetResNumber(), "The real cache must pay its eligible accrued resources and reset the collection clock");
    UseDocument(player, *cache);
    player.Update(100);
    Require(player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) - initial == earned,
        "Immediately reopening the real cache must not pay the same resources twice");
}

void CheckGarrisonCaches()
{
    LoadCacheData();
    bool const baseline = std::getenv("LEGION_GARRISON_CACHE_BASELINE") != nullptr;
    bool const savedReward = !baseline && std::getenv("LEGION_GARRISON_CACHE_RELOAD_ASSAULT_REWARD") != nullptr;
    for (auto const* route : {&AllianceCache, &HordeCache})
    {
        bool const horde = route == &HordeCache;
        if (!baseline)
            for (auto receipt : {Receipt::None, Receipt::Complete})
                CheckCache(*route, horde, receipt, 500, 900);
        CheckCache(*route, horde, Receipt::Rewarded, baseline ? 500 : 750, 900);
        CheckCache(*route, horde, Receipt::Trade, baseline ? 500 : 1000, 1100);
        if (!baseline)
        {
            CheckCache(*route, horde, Receipt::Opposite, 750, 900);
            CheckCache(*route, horde, Receipt::Rewarded, 645, 645);
        }
        if (savedReward)
        {
            for (uint32 accrued : {749u, 750u, 751u, 900u})
                CheckCache(*route, horde, Receipt::LoadedAssault, std::min(accrued, 750u), accrued);
            std::cout << "PASS reloaded Assault Base reward caps the original cache at 750 on map " << route->MapId << std::endl;
        }
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the native cache remains capped at 500 after Assault Base "
            : "PASS real garrison cache default, rewarded, partial, reset and duplicate-use paths ") << route->MapId << std::endl;
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGarrisonCaches, false); }
