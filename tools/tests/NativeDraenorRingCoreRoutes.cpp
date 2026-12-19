#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "GameObjectPackets.h"
#include <fstream>

void AddSC_instance_grimrail_depot();

namespace
{
constexpr uint32 Task = 35989, ReturnOffer = 39019, Apexis = 36158;
constexpr uint32 Flame = 35990, Iron = 35991, Life = 35992, Teron = 35993, Eyes = 35994;
constexpr uint32 Talador = 1116, Depot = 1208, Khadgar = 83823, KhadgarSpawn = 14620011;
constexpr uint32 Engine = 233775, EngineSpawn = 25700051, Core = 114107, Opening = 3365;
constexpr std::array<uint32, 3> CoreQuests{Flame, Iron, Life};

void LoadRingCores(char const* update, bool includeCoreBosses = false)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35989,35990,35991,35992,35993,35994,36158,39019)");
    LoadBarrensQuests(sql.c_str(), 8);
    auto links = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN(35989,35990,35991,35992,35993,35994,36158,39019)");
    Require(links && links->GetRowCount() == 8, "Missing native chain links");
    do
    {
        Field* fields = links->Fetch();
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[1].GetUInt32())))
            next->prevQuests.push_back(fields[0].GetInt32());
    } while (links->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(includeCoreBosses ?
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,146788013,146789504,256536,261083)" :
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=14620011");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute(includeCoreBosses ?
        "CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map IN(1175,1208,1279)" :
        "CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1208");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35990,35991,35992,35993,35994,36158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35990,35991,35992,35993,35994,36158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25700051");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=233775");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(35990,35991,35992,35993,35994,36158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE personal_loot_template SELECT * FROM legion_world.personal_loot_template WHERE entry=233775");
    for (char const* table : {"gameobject", "gameobject_loot_template", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Ring core migration requires isolated temporary tables");
    }
    if (update)
    {
        std::ifstream input(update);
        Require(bool(input), "Missing staged Draenor ring core migration");
        std::string statement((std::istreambuf_iterator<char>(input)), {});
        for (auto part = statement.find(';'); part != std::string::npos; part = statement.find(';'))
        {
            WorldDatabase.DirectExecute(statement.substr(0, part).c_str());
            statement.erase(0, part + 1);
        }
    }
    auto receipt = WorldDatabase.Query("SELECT LootMode FROM gameobject_loot_template WHERE Entry=233775 AND Item=114107 AND QuestRequired=1 AND Chance=100");
    Require(receipt && receipt->GetRowCount() == 1 && receipt->Fetch()[0].GetUInt32() == (update ? 6u : 1u), "The native Engine Access loot row changed");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_grimrail_depot();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadPersonalLootTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (update)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto& lootName = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootName;
    lootName += " WHERE Entry=233775";
    size_t const lootRows = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootName = original;
    Require(lootRows == 1, "The production engine loot store did not load the item");
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360000);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 8);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, EngineSpawn + 8);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(359910000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Talador, {}}, {Depot, {}}};
    if (includeCoreBosses)
    {
        maps.try_emplace(1175);
        maps.try_emplace(1279);
    }
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Prepare(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
}

bool CanStart(LootPlayer& player, uint32 quest)
{
    auto const* info = sQuestDataStore->GetQuestTemplate(quest);
    Require(info, "Quest template missing during offer check");
    return player.CanTakeQuest(info, false);
}

void CheckOffers(Map& tower, Creature& khadgar, bool fixed)
{
    for (unsigned route = 0; route < 3; ++route)
    {
        LootPlayer player(KeepSession(tower, "Ring prologue gate"), tower, 359920 + route, khadgar.GetPosition());
        Prepare(player, route == 2 ? RACE_ORC : RACE_HUMAN);
        if (route)
            player.SetRewardedQuest(route == 1 ? Task : ReturnOffer);
        for (uint32 quest : {Flame, Iron, Life, Apexis})
        {
            Accept(player, khadgar, quest);
            Require(player.IsActiveQuest(quest) == (route || (!fixed && quest != Flame)), "Unexpected simultaneous ring preparation offer");
        }
    }

    for (unsigned cores = 0; cores < 8; ++cores)
    {
        LootPlayer player(KeepSession(tower, "Three core prerequisite gate"), tower, 359930 + cores, khadgar.GetPosition());
        Prepare(player, cores % 2 ? RACE_ORC : RACE_HUMAN);
        player.SetRewardedQuest(Task);
        for (unsigned bit = 0; bit < CoreQuests.size(); ++bit)
            if (cores & (1u << bit))
                player.SetRewardedQuest(CoreQuests[bit]);
        Accept(player, khadgar, Teron);
        Require(player.IsActiveQuest(Teron) == (fixed ? cores == 7 : cores != 0), "Tackling Teron'gor did not require the correct set of redeemed cores");
    }

    for (unsigned rec = 0; rec < 4; ++rec)
    {
        LootPlayer player(KeepSession(tower, "Apexis prerequisite gate"), tower, 359940 + rec, khadgar.GetPosition());
        Prepare(player, rec % 2 ? RACE_HUMAN : RACE_ORC);
        if (rec & 1)
            player.SetRewardedQuest(Teron);
        if (rec & 2)
            player.SetRewardedQuest(Apexis);
        Require(CanStart(player, Eyes) == (fixed ? rec == 3 : rec != 0), "Eyes of the Archmage did not require the correct rewarded quests");
    }
    std::cout << (fixed ? "PASS repaired" : "EXPECTED COUNTERFACTUAL original") << " four parallel offers, eight core sets and four scrying prerequisites\n";
}

bool OpenEngine(LootPlayer& player, GameObject& engine, bool fullBags = false)
{
    if (player.CastSpell(&engine, Opening, false) != SPELL_CAST_OK)
        return false;
    Tick(player, 4000);
    auto* loot = player.GetPersonalLoot(engine.GetGUID());
    if (!loot || player.GetLootGUID() != engine.GetGUID())
        return false;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Core; });
    if (slot == response.Items.end())
    {
        player.GetSession()->DoLootRelease(engine.GetGUID());
        return false;
    }
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    if (fullBags)
    {
        FillCoinBags(player);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(!player.HasItemCount(Core) && player.GetQuestStatus(Iron) == QUEST_STATUS_INCOMPLETE, "Full bags must leave a genuinely unreceived Core of Iron");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
    }
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(engine.GetGUID());
    Require(player.GetItemCount(Core) == 1 && player.GetQuestStatus(Iron) == QUEST_STATUS_COMPLETE, "The native Engine Access loot did not store one quest item");
    return true;
}

void CheckEngine(Map& tower, Creature& khadgar, Difficulty difficulty, bool fixed)
{
    auto const serial = 3599100 + unsigned(difficulty);
    MapInstanced host(Depot, 320);
    InstanceMap train(Depot, 320, serial, difficulty, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Depot, serial, difficulty, 0, {}, 0, true, true);
    Require(save, "Missing native train instance save");
    train.CreateInstanceData(save);
    auto const* data = sObjectMgr->GetGOData(EngineSpawn);
    Require(data && data->id == Engine, "The original engine placement is missing");
    Position const engineLocation{data->posX, data->posY, data->posZ, data->orientation};
    bool const eligibleMode = difficulty == DIFFICULTY_HEROIC || difficulty == DIFFICULTY_MYTHIC_DUNGEON;
    auto const travelGuid = 359950 + unsigned(difficulty);
    LootPlayer traveler(KeepSession(tower, "Grimrail ring traveler"), tower, travelGuid, khadgar.GetPosition());
    LootPlayer visitor(KeepSession(tower, "Grimrail visitor without the quest"), tower, travelGuid + 25, khadgar.GetPosition());
    struct Detach
    {
        LootPlayer& A;
        LootPlayer& B;
        Difficulty Mode;
        ~Detach()
        {
            for (auto* player : {&A, &B})
            {
                player->UnbindInstance(Depot, Mode);
                if (player->GetMapRef().isValid())
                    player->GetMapRef().unlink();
                player->GetSession()->SetPlayer(nullptr);
            }
        }
    } detach{traveler, visitor, difficulty};
    for (auto* player : {&traveler, &visitor})
    {
        Prepare(*player, difficulty == DIFFICULTY_HEROIC ? RACE_HUMAN : RACE_ORC);
        if (player == &traveler)
        {
            player->SetRewardedQuest(Task);
            Accept(*player, khadgar, Iron);
            Require(player->GetQuestStatus(Iron) == QUEST_STATUS_INCOMPLETE, "Khadgar did not start Core of Iron");
        }
        Visit(*player, train, engineLocation);
        player->SetMovedUnit(player);
    }
    auto* engine = traveler.FindNearestGameObject(Engine, 5.f);
    if (fixed && !eligibleMode)
    {
        Require(!engine, "Engine Access appeared in a difficulty excluded by the native route");
        std::cout << "PASS Engine Access excluded from difficulty=" << unsigned(difficulty) << '\n';
        return;
    }
    Require(engine && engine->GetDBTableGUIDLow() == EngineSpawn, "The actual Engine Access did not publish on the train");
    engine->Update(1);
    Require(engine->GetGOInfo()->GetLockId() == 1691 && engine->GetGOInfo()->GetLootId() == Engine && engine->IsPersonal(),
        "The original engine lock or personal chest identity changed");
    Require(!OpenEngine(visitor, *engine), "A visitor without Core of Iron obtained the engine loot");
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = engine->GetGUID();
    traveler.GetSession()->HandleGameobjectReportUse(report);
    Require(!traveler.HasItemCount(Core) && !traveler.GetPersonalLoot(engine->GetGUID()), "Report-use must leave the native Opening cast in charge");
    bool const stored = OpenEngine(traveler, *engine, fixed);
    Require(stored == (fixed ? eligibleMode : difficulty == DIFFICULTY_NORMAL), "The engine loot was generated for the wrong difficulty");
    if (stored)
    {
        Visit(traveler, tower, khadgar.GetPosition());
        Reward(traveler, khadgar, Iron);
        Require(traveler.GetQuestRewardStatus(Iron) && !traveler.HasItemCount(Core), "Khadgar did not consume the actual engine item at reward");
        Require(!CanStart(traveler, Teron) || !fixed, "One redeemed core was sufficient for Tackling Teron'gor");
    }
    std::cout << (fixed ? "PASS repaired" : "EXPECTED COUNTERFACTUAL original") << " native Engine Access difficulty=" << unsigned(difficulty) << " item=" << stored << '\n';
}

void Check()
{
    auto const* update = std::getenv("LEGION_RING_CORE_UPDATE");
    LoadRingCores(update);
    auto const* place = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(place, "Missing restored Zangarra questgiver");
    Map tower(Talador, 320, 0, DIFFICULTY_NONE);
    tower.LoadGrid(place->posX, place->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "Zangarra Khadgar did not publish");
    CheckOffers(tower, *khadgar, update);
    for (auto difficulty : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC_DUNGEON})
        CheckEngine(tower, *khadgar, difficulty, update);
    if (update)
        CheckEngine(tower, *khadgar, DIFFICULTY_MYTHIC_KEYSTONE, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }
