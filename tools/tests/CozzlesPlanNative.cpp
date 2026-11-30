#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SpellPackets.h"

namespace
{
constexpr uint32 QuestId = 26352;
constexpr uint32 Kilkaril = 52980;
constexpr uint32 KilkarilSpawn = 5298000;
constexpr uint32 Foreman = 4723;
constexpr uint32 ForemanSpawn = 144757;
constexpr uint32 Footlocker = 20691;
constexpr uint32 FootlockerSpawn = 19430;
constexpr uint32 Key = 5851;
constexpr uint32 Blueprints = 5852;
constexpr uint32 Unlock = 6802;

Quest const* LoadCozzle(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeCozzlesPlan.inc"
    );
    Require(rows && rows->GetRowCount() == 1, "The genuine Cozzle quest is required");
    auto quest = new Quest(rows->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 2);
    quests[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = QuestId + 1;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26352");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[2].GetUInt8() == QUEST_OBJECTIVE_ITEM &&
        objective->Fetch()[4].GetUInt32() == Blueprints && objective->Fetch()[5].GetUInt32() == 1 && quest->ItemDrop[1] == Key,
        "The original blueprint and key metadata changed");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    Require(quest->ItemDrop[0] == (baseline ? 0 : Blueprints), "The blueprint abandon metadata did not match the selected data");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=5298000 AND id=52980");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=26352");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=26352");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    auto load = [](LootStore& store, std::string const& filter)
    {
        auto& table = store.*Access(LootTableNameTag{});
        auto original = table;
        table += filter;
        auto count = (store.*Access(LoadLootTableTag{}))();
        table = original;
        Require(count == 1, "The unique key or plan loot record did not load");
    };
    load(LootTemplates_Creature, " WHERE Entry=4723 AND Item=5851 AND QuestRequired=1");
    load(LootTemplates_Gameobject, " WHERE Entry=3309 AND Item=5852 AND QuestRequired=1");
    sQuestDataStore->LoadGameObjectForQuests();
    auto chances = WorldDatabase.Query("SELECT Chance FROM creature_loot_template WHERE Entry=4723 AND Item=5851 UNION ALL "
        "SELECT Chance FROM gameobject_loot_template WHERE Entry=3309 AND Item=5852");
    Require(chances && chances->GetRowCount() == 2, "The original loot rows are required");
    do
    {
        auto chance = chances->Fetch()[0].GetFloat();
        Require(baseline ? chance > 0.0f && chance < 100.0f : chance == 100.0f,
            "The unique quest source incorrectly permits a missing drop");
    } while (chances->NextRow());
    return quest;
}

void Check(Quest const* quest, Position const& foremanPosition, Placement const& lockerPlacement)
{
    auto data = sObjectMgr->GetCreatureData(KilkarilSpawn);
    Require(data && data->id == Kilkaril && data->mapid == 0, "Kil'karil's original placement is required");
    Map map(0, 300, 0, DIFFICULTY_NONE);
    Position camp{data->posX, data->posY, data->posZ, data->orientation};
    LootPlayer player(SupplySession(), map, 2635201, camp);
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(30);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Kilkaril, KilkarilSpawn));
    Require(giver && giver->hasQuest(QuestId) && giver->hasInvolvedQuest(QuestId), "Kil'karil does not have both quest relations");
    auto accept = [&]
    {
        SupplyMove(player, camp);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = QuestId;
        packet.QuestGiverGUID = giver->GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Key, 1), "The original offer did not require finding Cozzle's key");
    };
    auto defeat = [&](bool eligible, bool petKill)
    {
        SupplyMove(player, foremanPosition);
        Actor foreman(&map, Foreman, ForemanSpawn, foremanPosition);
        Require(map.AddToMap(static_cast<Creature*>(&foreman)), "The real Foreman Cozzle could not enter the map");
        foreman.LowerPlayerDamageReq(uint32(foreman.GetMaxHealth()));
        foreman.SetLootRecipient(&player);
        if (petKill)
        {
            LootPet pet(player, map);
            pet.Kill(&foreman, false);
        }
        else
            player.Kill(&foreman, false);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = foreman.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse loot;
        foreman.loot.BuildLootResponse(loot, &player, ALL_PERMISSION);
        for (auto const& item : loot.Items)
            if (item.Loot.ItemID == Key)
            {
                Require(eligible, "The Foreman exposed the temporary key without the quest");
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({foreman.loot.GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
            }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = foreman.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        player.RemoveLoot(foreman.GetGUID());
        Require(foreman.isDead(false) && player.HasItemCount(Key, 1) == eligible, "A single eligible Cozzle kill did not award precisely its key");
    };
    auto open = [&]
    {
        SupplyMove(player, lockerPlacement.position);
        Supply locker(map, lockerPlacement);
        Require(locker.GetGOInfo()->GetLootId() == 3309 && locker.GetGOInfo()->GetLockId() == 97, "The original keyed footlocker changed");
        Require(player.CastSpell(&locker, Unlock, false) != SPELL_CAST_OK && locker.getLootState() == GO_READY,
            "A bare key spell opened the footlocker");
        Item* key = player.GetItemListByEntry(Key).front();
        WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
        packet.bagIndex = key->GetBagSlot();
        packet.slot = key->GetSlot();
        packet.itemGUID = key->GetGUID();
        packet.Cast.SpellID = Unlock;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, Unlock, locker.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        packet.Cast.Target.Unit = locker.GetGUID();
        player.GetSession()->HandleUseItemOpcode(packet);
        Tick(player, 5500);
        Require(TakeSupply(player, locker, Blueprints), "The actual footlocker with the real key did not provide the plans");
        ReleaseSupply(player, locker);
    };
    auto pick = [&](bool eligible)
    {
        SupplyMove(player, lockerPlacement.position);
        Supply locker(map, lockerPlacement);
        Require(player.CastSpell(&locker, 1804, false) == SPELL_CAST_OK, "The native lock must permit an eligible Legion rogue");
        Tick(player, 5500);
        if (eligible)
        {
            Require(TakeSupply(player, locker, Blueprints), "The original lockpicking alternative did not provide the blueprints");
            ReleaseSupply(player, locker);
        }
        else
        {
            Require(!player.HasItemCount(Blueprints, 1) && locker.getLootState() == GO_READY && player.GetLootGUID() != locker.GetGUID(),
                "A nonparticipant received quest plans or activated the shared footlocker");
        }
    };
    defeat(false, false);
    accept();
    Require(!player.CanRewardQuest(quest, false), "The quest could be rewarded before retrieving the blueprint");
    defeat(true, true);
    open();
    AbandonSupply(player, QuestId);
    Require(!player.HasItemCount(Key, 1) && !player.HasItemCount(Blueprints, 1), "Abandonment retained Cozzle's temporary quest supplies");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player.SetLevel(35);
    pick(false);
    accept();
    pick(true);
    AbandonSupply(player, QuestId);
    Require(!player.HasItemCount(Blueprints, 1), "The original rogue path retained plans after abandoning");
    accept();
    defeat(true, false);
    open();
    SupplyMove(player, camp);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = giver->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Blueprints, 1), "Kil'karil could not reward the original plans");
    std::cout << "PASS original Cozzle corpse, pet eligibility, key cast, locker loot, abandonment retry and Kil'karil reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        auto foreman = WorldDatabase.Query("SELECT position_x,position_y,position_z,orientation FROM creature "
            "WHERE id=4723 AND guid=144757 AND map=0 AND zoneId=33 AND areaId=1760");
        auto locker = WorldDatabase.Query("SELECT spawntimesecs,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=20691 AND guid=19430 AND map=0 AND zoneId=33 AND areaId=1740");
        Require(foreman && locker && foreman->GetRowCount() == 1 && locker->GetRowCount() == 1, "The original Foreman and footlocker positions are missing");
        auto f = foreman->Fetch();
        auto g = locker->Fetch();
        Position pos{f[0].GetFloat(), f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat()};
        Placement stock{Footlocker, FootlockerSpawn, g[0].GetUInt32(), {g[1].GetFloat(), g[2].GetFloat(), g[3].GetFloat(), g[4].GetFloat()},
            {g[5].GetFloat(), g[6].GetFloat(), g[7].GetFloat(), g[8].GetFloat()}};
        bool baseline = sConfigMgr->GetBoolDefault("NativeCozzlesPlan.Baseline", false);
        auto quest = LoadCozzle(baseline);
        if (baseline)
            std::cout << "EXPECTED_BROKEN the key and instant-use plans could be absent, and cancellation kept the temporary plans\n";
        else
            Check(quest, pos, stock);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
