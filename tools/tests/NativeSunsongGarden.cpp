#define SCALLION_HARVEST_NATIVE_SUPPORT_ONLY
#include "NativeScallionHarvest.cpp"
#include "LoginQueryHolder.h"
#include "SunsongRanchGarden.h"
#include <fstream>

struct GardenSaveTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(GardenSaveTag); };
struct GardenLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(GardenLoadTag); };
template struct FixtureAccess<GardenSaveTag, &Player::_SaveSunsongGarden>;
template struct FixtureAccess<GardenLoadTag, &Player::_LoadSunsongGarden>;

namespace
{
constexpr uint32 FarmerYoon = 58646;
constexpr uint64 YoonSpawn = 207177;
std::string UpdateFile;

struct Route
{
    uint32 Quest;
    std::size_t Crop;
    uint32 Giver = FarmerYoon;
    uint64 Spawn = YoonSpawn;
    uint8 Required = 1;
    bool Harvest = false;
};

std::array<Route, 13> const Routes{{
    {31669,0}, {31670,1}, {31672,2}, {31673,3}, {31674,4}, {31675,5},
    {31941,7}, {31942,8}, {31943,6},
    {31946,1,57401,207676,2,true}, {31947,0,57298,240056,3,true},
    {31949,6,64597,207203,3,true}, {30527,8,FarmerYoon,YoonSpawn,4,true}
}};

void LoadGarden()
{
    std::string sql =
#include "NativeScallionHarvest.inc"
        ;
    std::string const quests = "30256,30257,30527,31669,31670,31671,31672,31673,31674,31675,31941,31942,31943,31945,31946,31947,31949";
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(" + quests + ')');
    LoadBarrensQuests(sql.c_str(), 17);
    for (auto const& route : Routes)
        if (!route.Harvest)
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(route.Quest))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(WhyNotScallions))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(207177,366228,366230,207676,240056,207203)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(" + quests + ')').c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(" + quests + ')').c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor SELECT * FROM legion_world.npc_vendor WHERE entry=58718 AND item IN(79102,80590,80591,80592,80593,80594,80595,89326,89328,89329,80809)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(58562,63165,58567,63154,63185,63229,63250,63265,66085,66113,66129)");
    WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag) VALUES (63165,123375,1,0,1)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(111003,111108,123375,123388,123389,111102,116356,123361,123362,123485,123486,123535,123537,123565,123566,123568,123567,129974,131093,129976,131094,129978,131095,111123,123353,123445,123524,123548,123570,129983,130025,130042)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry IN(123375,111123,123353,123445,123524,123548,123570,129983,130025,130042)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_loot_template ADD PRIMARY KEY(Entry,Item,Reference)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_loot_template (Entry,Item,Currency,Reference,Chance,QuestRequired,LootMode,GroupId,MinCount,MaxCount,Comment) VALUES (123375,74843,0,0,100,0,1,0,5,5,'Existing Scallion harvest')");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Sunsong migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The fixture did not consume the full staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valley_of_the_four_winds();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& table = LootTemplates_Spell.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry IN(123375,111123,123353,123445,123524,123548,123570,129983,130025,130042)";
    auto const loaded = (LootTemplates_Spell.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded == 10, "The nine ordinary vegetables and existing Scallion loot did not load");

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PlotActor(Player& player, uint32 entry, std::size_t plot)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = ObjectAccessor::GetCreature(player, guid); actor && !actor->IsDespawn() &&
            actor->GetExactDist(GardenPlots[plot]) < 0.1f && actor->GetCreatorGUID() == player.GetGUID())
            return actor;
    return nullptr;
}

void PrepareFarmer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetPhaseId({6800}, false);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Harvesting);
    player.AddItem(WateringCan, 1);
}

void ReloadGarden(LootPlayer& player, std::size_t expectedBeds)
{
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(GardenSaveTag{}))(save);
    CharacterDatabase.CommitTransaction(save);
    auto holder = std::make_shared<LoginQueryHolder>(player.GetSession()->GetAccountId(), player.GetGUID());
    Require(holder->Initialize(), "The native login query holder did not prepare the garden query");
    auto query = CharacterDatabase.DelayQueryHolder(holder);
    query.AfterComplete([&](SQLQueryHolderBase const& results)
    {
        auto gardens = results.GetPreparedResult(PLAYER_LOGIN_QUERY_LOAD_SUNSONG_GARDEN);
        Require((gardens ? gardens->GetRowCount() : 0) == expectedBeds, "Saved garden rows did not match occupied beds");
        if (!gardens)
            return;
        auto const first = player.GetSunsongGardenBed(0);
        player.SetSunsongGardenBed(0, {});
        (player.*Access(GardenLoadTag{}))(gardens);
        auto const restored = player.GetSunsongGardenBed(0);
        Require(restored.Seed == first.Seed && restored.ReadyAt == first.ReadyAt && restored.Tilled == first.Tilled,
            "The native login query lost the garden's state");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading garden with the native character queries");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void CheckRoute(Map& map, Route const& route, Creature& merchant, uint8 race)
{
    auto& giver = *FindActor(map, route.Giver, route.Spawn);
    LootPlayer farmer(KeepSession(map, "Sunsong grower"), map, 324000 + route.Quest, giver.GetPosition());
    PrepareFarmer(farmer, race);
    WalkTo(farmer, giver.GetPosition());
    Accept(farmer, giver, route.Quest);
    Require(farmer.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The real farmer did not offer the original quest");
    auto const& crop = Vegetables[route.Crop];
    for (std::size_t plot = 0; plot < route.Required; ++plot)
    {
        BuyFromGreenfield(farmer, merchant, crop.Seed);
        WalkTo(farmer, GardenPlots[plot]);
        Advance(farmer, 1500);
        auto* soil = PlotActor(farmer, ScallionCrops[ScallionSoil].Entry, plot);
        Require(soil, "The ordinary garden did not publish owned untilled soil");
        Click(farmer, *soil, TillScallionBed);
        auto* tilled = PlotActor(farmer, ScallionCrops[ScallionTilled].Entry, plot);
        Require(tilled, "The genuine soil click did not till the plot");
        farmer.RemoveSpellCooldown(crop.PlantSpell);
        farmer.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(crop.PlantSpell));
        Require(farmer.CastSpell(tilled, crop.PlantSpell, false, farmer.GetItemByEntry(crop.Seed)) == SPELL_CAST_OK,
            "The merchant's actual seed item rejected the owned plot");
        Advance(farmer, 2200);
        Require(PlotActor(farmer, crop.Plants[0].Entry, plot) && !farmer.GetItemCount(crop.Seed) &&
            farmer.GetQuestObjectiveData(route.Quest, crop.PlantCredit) == plot + 1,
            "The seed did not consume, publish the expected plant and credit the actual planting");
    }

    if (!route.Harvest)
    {
        WalkTo(farmer, giver.GetPosition());
        Reward(farmer, giver, route.Quest);
        Require(farmer.GetDailyQuestStatus(route.Quest) == QUEST_STATUS_REWARDED, "Farmer Yoon did not award the actual planting daily");
    }

    time_t const original = GameTime::GetGameTime();
    time_t const reset = original + 3600;
    sWorld->*Access(ScallionResetTag{}) = reset;
    for (std::size_t plot = 0; plot < route.Required; ++plot)
    {
        Position source = GardenPlots[plot];
        source.m_positionX -= 2.0f;
        source.SetOrientation(0.0f);
        WalkTo(farmer, source);
        farmer.RemoveSpellCooldown(SunsongRanch::Water);
        farmer.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SunsongRanch::Water));
        Require(farmer.CastSpell(&farmer, SunsongRanch::Water, false, farmer.GetItemByEntry(WateringCan)) == SPELL_CAST_OK,
            "The real watering can did not cast");
        Advance(farmer, 2000);
        Require(PlotActor(farmer, crop.Plants[1].Entry, plot) && !PlotActor(farmer, crop.Plants[2].Entry, plot),
            "Watering did not start native growth and wait for the next daily reset");
    }
    ReloadGarden(farmer, route.Required);
    GameTime::GameTime = reset - 1;
    Advance(farmer, 1500);
    Require(!PlotActor(farmer, crop.Plants[2].Entry, 0), "The saved produce became ripe before reset");
    GameTime::GameTime = reset;
    Advance(farmer, 1500);
    for (std::size_t plot = 0; plot < route.Required; ++plot)
    {
        auto* ripe = PlotActor(farmer, crop.Plants[2].Entry, plot);
        Require(ripe, "The native reset did not publish the saved ripe vegetable");
        WalkTo(farmer, ripe->GetPosition());
        Click(farmer, *ripe, crop.HarvestSpell);
        Require(farmer.GetItemCount(crop.Produce, false) == (plot + 1) * 5 && !PlotActor(farmer, crop.Plants[2].Entry, plot),
            "The genuine harvest did not store five vegetables and free the plot");
    }
    if (route.Harvest)
    {
        Require(farmer.GetQuestObjectiveData(route.Quest, crop.HarvestCredit) == route.Required, "The harvest objective was not updated");
        WalkTo(farmer, giver.GetPosition());
        Reward(farmer, giver, route.Quest);
        Require(farmer.GetQuestRewardStatus(route.Quest) && !farmer.GetItemCount(crop.Produce, false),
            "The original vote quest did not consume its actual produce and award the reward");
    }
    ReloadGarden(farmer, 0);
    GameTime::GameTime = original;
    std::cout << "PASS " << route.Quest << " merchant seed, real planting and harvest, persisted daily reset and quest reward\n";
}

void CheckPrivatePlots(Map& map, Creature& merchant)
{
    auto& yoon = *FindActor(map, FarmerYoon, YoonSpawn);
    auto& gina = *FindActor(map, Gina, GinaSpawn);
    LootPlayer planter(KeepSession(map, "Bulk seed grower"), map, 324201, GardenPlots[0]);
    LootPlayer neighbor(KeepSession(map, "Scallion neighbor"), map, 324202, GardenPlots[0]);
    PrepareFarmer(planter, RACE_HUMAN);
    PrepareFarmer(neighbor, RACE_ORC);
    const_cast<RewardedQuestSet&>(neighbor.getRewardedQuests()).insert(HalfhillMarket);
    WalkTo(neighbor, gina.GetPosition());
    Accept(neighbor, gina, GinasVote);
    WalkTo(neighbor, GardenPlots[0]);
    WalkTo(planter, yoon.GetPosition());
    Accept(planter, yoon, 31669);
    auto const& crop = Vegetables[0];
    BuyFromGreenfield(planter, merchant, crop.SeedBag);
    WalkTo(planter, GardenPlots[0]);
    Advance(planter, 1500);
    Advance(neighbor, 1500);
    auto* foreign = PlotActor(planter, ScallionCrops[ScallionSoil].Entry, 0);
    Require(foreign && !neighbor.canSeeOrDetect(foreign), "A second farmer could see someone else's plot");
    Click(neighbor, *foreign, TillScallionBed);
    Require(!neighbor.GetSunsongGardenBed(0).Tilled && PlotActor(planter, ScallionCrops[ScallionSoil].Entry, 0),
        "A foreign click affected the ranch's private soil");
    auto legacyActor = [&neighbor](ScallionStage stage) -> Creature*
    {
        for (auto const& guid : *neighbor.GetSummonList(ScallionCrops[stage].Entry))
            if (auto* actor = ObjectAccessor::GetCreature(neighbor, guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsDespawn() && actor->GetExactDist(GardenPlots[0]) < 0.1f)
                return actor;
        return nullptr;
    };
    auto* legacySoil = legacyActor(ScallionSoil);
    Require(legacySoil && legacySoil->HasQuestObjectScope() && !PlotActor(neighbor, ScallionCrops[ScallionSoil].Entry, 0),
        "The ordinary garden overlapped Gina's own quest soil");
    BuyFromGreenfield(neighbor, merchant, ScallionSeeds);
    WalkTo(neighbor, GardenPlots[0]);
    Click(neighbor, *legacySoil, TillScallionBed);
    auto* legacyTilled = legacyActor(ScallionTilled);
    Require(legacyTilled && neighbor.CastSpell(legacyTilled, PlantScallions, false, neighbor.GetItemByEntry(ScallionSeeds)) == SPELL_CAST_OK,
        "Gina's original soil could not be tilled and planted alongside the ordinary garden");
    Advance(neighbor, 2200);
    Require(legacyActor(ScallionParched) && neighbor.GetQuestObjectiveData(GinasVote, ScallionPlanted) == 1,
        "The existing Scallion path lost its native crop or objective credit");

    for (std::size_t plot = 0; plot < 2; ++plot)
    {
        WalkTo(planter, GardenPlots[plot]);
        auto* soil = PlotActor(planter, ScallionCrops[ScallionSoil].Entry, plot);
        Require(soil, "The bulk-seed owner lost their soil");
        Click(planter, *soil, TillScallionBed);
    }
    Position center = GardenPlots[0];
    center.m_positionX = (GardenPlots[0].GetPositionX() + GardenPlots[1].GetPositionX()) / 2.0f;
    center.m_positionY = (GardenPlots[0].GetPositionY() + GardenPlots[1].GetPositionY()) / 2.0f;
    WalkTo(planter, center);
    auto* bag = planter.GetItemByEntry(crop.SeedBag);
    auto const charges = bag->GetSpellCharges(0);
    Require(planter.CastSpell(center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), crop.BagSpell, false, bag) == SPELL_CAST_OK,
        "The authentic seed bag did not cast at its two tilled plots");
    Advance(planter, 2200);
    Require(bag->GetSpellCharges(0) == charges + 1 && PlotActor(planter, crop.Plants[0].Entry, 0) &&
        PlotActor(planter, crop.Plants[0].Entry, 1) && planter.GetQuestObjectiveData(31669, crop.PlantCredit) == 1,
        "One native seed-bag charge did not plant both selected plots and keep daily credit capped");

    Position source = GardenPlots[0];
    source.m_positionX -= 2.0f;
    source.SetOrientation(0.0f);
    WalkTo(planter, source);
    time_t const original = GameTime::GetGameTime();
    time_t const reset = original + 3600;
    sWorld->*Access(ScallionResetTag{}) = reset;
    Require(planter.CastSpell(&planter, SunsongRanch::Water, false, planter.GetItemByEntry(WateringCan)) == SPELL_CAST_OK,
        "The bulk-seeded bed could not be watered");
    Advance(planter, 2200);
    GameTime::GameTime = reset;
    Advance(planter, 1500);
    auto* ripe = PlotActor(planter, crop.Plants[2].Entry, 0);
    Require(ripe, "The harvested-space regression has no ripe crop");
    std::vector<uint16> fillers;
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec destinations;
        auto const storage = planter.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 25, 1);
        if (storage == EQUIP_ERR_INV_FULL)
            break;
        Require(storage == EQUIP_ERR_OK && !destinations.empty() && planter.StoreNewItem(destinations, 25, true),
            "Could not fill the farmer's actual backpack");
        fillers.push_back(destinations.front().pos);
    }
    WalkTo(planter, ripe->GetPosition());
    Click(planter, *ripe, crop.HarvestSpell);
    Require(PlotActor(planter, crop.Plants[2].Entry, 0) && !planter.GetItemCount(crop.Produce),
        "A full backpack consumed a crop or granted partial produce");
    Require(!fillers.empty(), "The full-bag check did not add any items");
    planter.DestroyItem(uint8(fillers.back() >> 8), uint8(fillers.back()), true);
    Click(planter, *ripe, crop.HarvestSpell);
    Require(!PlotActor(planter, crop.Plants[2].Entry, 0) && planter.GetItemCount(crop.Produce) == 5,
        "A freed slot did not allow the same crop to be harvested exactly once");
    GameTime::GameTime = original;
    std::cout << "PASS private parallel gardens, retained Gina plot, bulk seed charge and full-bag retry\n";
}

void CheckScallionDailyRetained(Map& map, Creature& merchant)
{
    auto& yoon = *FindActor(map, FarmerYoon, YoonSpawn);
    LootPlayer farmer(KeepSession(map, "Retained Scallion farmer"), map, 324203, yoon.GetPosition());
    PrepareFarmer(farmer, RACE_ORC);
    WalkTo(farmer, yoon.GetPosition());
    Accept(farmer, yoon, WhyNotScallions);
    BuyFromGreenfield(farmer, merchant, ScallionSeeds);
    WalkTo(farmer, GardenPlots[DailyScallionBed]);
    Advance(farmer, 1500);
    auto activeBed = [&](ScallionStage stage) -> Creature*
    {
        for (auto const& guid : *farmer.GetSummonList(ScallionCrops[stage].Entry))
            if (auto* actor = ObjectAccessor::GetCreature(farmer, guid); actor && actor->GetExactDist(GardenPlots[DailyScallionBed]) < 0.1f &&
                actor->GetCreatorGUID().IsEmpty() && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return actor;
        return nullptr;
    };
    auto* soil = activeBed(ScallionSoil);
    Require(soil && soil->HasQuestObjectScope(), "Farmer Yoon's pre-existing Scallion soil was lost");
    Click(farmer, *soil, TillScallionBed);
    auto* tilled = activeBed(ScallionTilled);
    Require(tilled && farmer.CastSpell(tilled, PlantScallions, false, farmer.GetItemByEntry(ScallionSeeds)) == SPELL_CAST_OK,
        "The original daily's commercial Scallion seed did not plant");
    Advance(farmer, 2200);
    Require(activeBed(ScallionParched) && farmer.GetQuestStatus(WhyNotScallions) == QUEST_STATUS_COMPLETE,
        "The legacy daily did not record its native planting");
    WalkTo(farmer, yoon.GetPosition());
    Reward(farmer, yoon, WhyNotScallions);
    WalkTo(farmer, GardenPlots[DailyScallionBed]);
    Advance(farmer, 2000);
    auto* rewardedCrop = activeBed(ScallionParched);
    Require(rewardedCrop && !rewardedCrop->HasQuestObjectScope() && farmer.GetDailyQuestStatus(WhyNotScallions) == QUEST_STATUS_REWARDED,
        "The existing daily lost its durable private Scallion crop after turn-in");
    std::cout << "PASS existing Why Not Scallions daily reward and private crop after turn-in\n";
}

void CheckGarden()
{
    LoadGarden();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& merchant = *FindActor(map, Merchant, MerchantSpawn);
    for (std::size_t index = 0; index < Routes.size(); ++index)
        CheckRoute(map, Routes[index], merchant, index % 2 ? RACE_ORC : RACE_HUMAN);
    CheckPrivatePlots(map, merchant);
    CheckScallionDailyRetained(map, merchant);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckGarden, false);
}
