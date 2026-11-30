#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

namespace
{
constexpr uint32 CleanQuest = 2945;
constexpr uint32 DirtyRing = 9326;
constexpr uint32 CleanRing = 9362;
constexpr uint32 Sparklematic = 142487;
constexpr uint32 MachineSpawn = 14115;

struct GoldRoute
{
    uint32 Return;
    uint32 Upgrade;
    uint32 Jeweler;
    uint32 JewelerSpawn;
    uint32 MapId;
    uint32 Reward;
    Races Race;
};

constexpr GoldRoute GoldRoutes[] = {
    {2947, 2948, 6826, 82247, 0, 9538, RACE_HUMAN},
    {2949, 2950, 3412, 264681, 1, 9588, RACE_ORC}
};

class PlacedMachine : public GameObject
{
public:
    PlacedMachine(Map& map, Position const& position, G3D::Quat const& quaternion, uint32 entry = Sparklematic, uint32 spawn = MachineSpawn)
    {
        m_DBTableGuid = spawn;
        Require(Create(spawn, entry, &map, 1, position, quaternion, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)) && GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER,
            "The real Sparklematic could not be published as a questgiver");
        Update(10000);
    }

    ~PlacedMachine() override
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void LoadGoldRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeGnomereganRings.inc"
    );
    Require(rows && rows->GetRowCount() == 14, "The original ring and machine quests are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(4608);
    sQuestDataStore->*Access(QuestMaxTag{}) = 4607;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon "
        "WHERE ID IN(2945,2947,2948,2949,2950,2951,2952,2953,4601,4602,4603,4604,4605,4606)");
    Require(addons && addons->GetRowCount() == 14, "The original prerequisites and ring provision are missing");
    do
    {
        auto row = addons->Fetch();
        auto quest = quests[row[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(row);
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(2945,2947,2948,2949,2950,2951,2952,2953,4601,4602,4603,4604,4605,4606) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 24, "The original rings, materials and payment objectives are missing");
    do
    {
        auto row = objectives->Fetch();
        auto quest = quests[row[1].GetUInt32()];
        quest->LoadQuestObjective(row);
        if (row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (objectives->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gnomeregan_ring_spawns AS SELECT * FROM creature WHERE id=6212 AND map=90 AND (spawnMask & 2) AND phaseMask=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(82247,264681)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE id IN(142487,175084,175085)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE id IN(142487,175084,175085)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(2947,2948,2949,2950)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(2947,2948,2949,2950)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Normal", 1));
    sWorld->setRate(RATE_DROP_ITEM_POOR, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Poor", 1));
    auto& table = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto original = table;
    table += " WHERE Entry=6212 AND Item=9326 AND QuestRequired=0";
    auto count = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    table = original;
    Require(count == 1, "The original dirty ring corpse loot did not load");
}

void CheckCleaningStations()
{
    struct Station
    {
        uint32 Object;
        uint32 Spawn;
        uint32 FirstCleaning;
        uint32 FreeBox;
        uint32 RepeatCleaning;
    };
    constexpr Station stations[] = {
        {142487, 14115, 2951, 2952, 2953}, {175084, 14116, 4601, 4605, 4603}, {175085, 14117, 4602, 4606, 4604}
    };
    InstanceMap dungeon(90, 300, 9999996, DIFFICULTY_NORMAL, nullptr);
    auto session = new WorldSession(0, "Sparklematic fees probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, dungeon, 295300, {-519.316f, 163.12f, -193.73f, 0.0f});
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (auto const& station : stations)
    {
        auto row = WorldDatabase.PQuery("SELECT position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND guid=%u AND map=90 AND (spawnMask & 2) AND phaseMask=1", station.Object, station.Spawn);
        Require(row && row->GetRowCount() == 1, "The current series' original cleaning station is missing");
        auto values = row->Fetch();
        Position position{values[0].GetFloat(), values[1].GetFloat(), values[2].GetFloat(), values[3].GetFloat()};
        G3D::Quat quaternion{values[4].GetFloat(), values[5].GetFloat(), values[6].GetFloat(), values[7].GetFloat()};
        PlacedMachine machine(dungeon, position, quaternion, station.Object, station.Spawn);
        dungeon.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        auto use = [&](uint32 questId, bool applyFee)
        {
            Require(machine.hasQuest(questId) && machine.hasInvolvedQuest(questId), "An authored Sparklematic step lacks its original relations");
            WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
            accept.QuestGiverGUID = machine.GetGUID();
            accept.QuestID = questId;
            session->HandleQuestGiverAcceptQuest(accept);
            if (applyFee)
            {
                Require(player.AddItem(9308, 1), "The controlled inventory could not obtain one original grime-encrusted object");
                player.SetMoney(299);
                Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "A paid cleaning accepted an insufficient balance");
                player.ModifyMoney(1);
            }
            Require(player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(questId), false), "The actual machine did not finish its cleaning step");
            WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            reward.QuestGiverGUID = machine.GetGUID();
            reward.QuestID = questId;
            session->HandleQuestGiverChooseReward(reward);
            Require(!player.HasItemCount(9308, 1) && player.GetMoney() == 0 && !player.IsActiveQuest(questId),
                "The real machine did not take its exact single deposit");
        };
        auto boxes = player.GetItemCount(9363, false);
        use(station.FirstCleaning, true);
        use(station.FreeBox, false);
        use(station.RepeatCleaning, true);
        use(station.RepeatCleaning, true);
        Require(player.GetItemCount(9363, false) == boxes + 3, "Each machine must supply the original box per completed cleaning");
        std::cout << "PASS station " << station.Object << " opening fee, first box and two repeat cleanings\n";
    }
}

void CheckGoldRoute(GoldRoute const& route, bool baseline)
{
    auto machineRow = WorldDatabase.Query("SELECT position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=142487 AND guid=14115 AND map=90 AND (spawnMask & 2) AND phaseMask=1");
    Require(machineRow && machineRow->GetRowCount() == 1, "The original normal Sparklematic is missing");
    auto row = machineRow->Fetch();
    Position machinePosition{row[0].GetFloat(), row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat()};
    G3D::Quat quaternion{row[4].GetFloat(), row[5].GetFloat(), row[6].GetFloat(), row[7].GetFloat()};
    Map city(route.MapId, 300, 0, DIFFICULTY_NONE);
    InstanceMap dungeon(90, 300, 9999995, DIFFICULTY_NORMAL, nullptr);
    auto data = sObjectMgr->GetCreatureData(route.JewelerSpawn);
    Require(data && data->mapid == route.MapId && data->id == route.Jeweler, "The real faction jeweler must be spawned");
    Position cityPosition{data->posX, data->posY, data->posZ, data->orientation};
    auto session = new WorldSession(0, "Gnomeregan ring probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, city, route.Return, cityPosition);
    player.SetRace(route.Race);
    player.setFactionForRace(route.Race);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto jeweler = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(route.MapId, route.Jeweler, route.JewelerSpawn));
    Require(jeweler && jeweler->hasInvolvedQuest(route.Return) && jeweler->hasQuest(route.Upgrade) && jeweler->hasInvolvedQuest(route.Upgrade),
        "The city jeweler does not accept both authored steps");

    auto accept = [&](Object const& source, uint32 quest)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = source.GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto reward = [&](WorldObject const& source, uint32 quest)
    {
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = source.GetGUID();
        session->HandleQuestGiverChooseReward(packet);
    };

    PlacePlayer(player, dungeon, machinePosition);
    PlacedMachine machine(dungeon, machinePosition, quaternion);
    Require(machine.hasInvolvedQuest(CleanQuest) && machine.hasQuest(route.Return), "The real machine does not clean and present its faction branch");
    accept(machine, route.Return);
    Require(player.GetQuestStatus(route.Return) == QUEST_STATUS_NONE, "The device offered a clean ring before cleaning the actual dirty ring");
    auto dwarves = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation FROM gnomeregan_ring_spawns ORDER BY guid");
    Require(dwarves && dwarves->GetRowCount() >= 25, "The original Dark Iron corpse sources are missing");
    do
    {
        auto dwarf = dwarves->Fetch();
        Position location{dwarf[1].GetFloat(), dwarf[2].GetFloat(), dwarf[3].GetFloat(), dwarf[4].GetFloat()};
        dungeon.PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
        Actor victim(&dungeon, 6212, dwarf[0].GetUInt32(), location);
        Require(dungeon.AddToMap(static_cast<Creature*>(&victim)), "An original Dark Iron source could not enter the dungeon");
        victim.LowerPlayerDamageReq(uint32(victim.GetMaxHealth()));
        victim.SetLootRecipient(&player);
        player.Kill(&victim, false);
        WorldPackets::Loot::LootUnit corpse{WorldPacket(CMSG_LOOT_UNIT)};
        corpse.Unit = victim.GetGUID();
        session->HandleLootUnit(corpse);
        if (auto loot = player.GetPersonalLoot(victim.GetGUID()); loot && !loot->isClear)
            TakeLoot(*session, player, *loot, DirtyRing);
        if (!victim.loot.isClear)
            TakeLoot(*session, player, victim.loot, DirtyRing);
        session->DoLootRelease(victim.GetGUID());
        player.RemoveLoot(victim.GetGUID());
    } while (!player.HasItemCount(DirtyRing, 1) && dwarves->NextRow());
    Require(player.GetItemCount(DirtyRing, false) == 1, "No original Dark Iron corpse supplied its native quest-starting ring");

    auto dirty = player.GetItemListByEntry(DirtyRing).front();
    Require(dirty->hasQuest(CleanQuest), "The original ring item does not offer Grime-Encrusted Ring");
    player.SetMoney(299);
    accept(*dirty, CleanQuest);
    Require(player.GetQuestStatus(CleanQuest) == QUEST_STATUS_INCOMPLETE, "The actual item did not start the cleaning step or skipped the fee");
    dungeon.PlayerRelocation(&player, machine.GetPositionX(), machine.GetPositionY(), machine.GetPositionZ(), machine.GetOrientation());
    Require(!player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(CleanQuest), false), "Cleaning bypassed its authentic three silver fee");
    player.ModifyMoney(1);
    if (baseline)
    {
        Require(player.GetMoney() == 300 && player.GetQuestStatus(CleanQuest) == QUEST_STATUS_INCOMPLETE &&
            !player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(CleanQuest), false),
            "The original wallet change must reproduce a stuck accepted cleaning quest");
        std::cout << "EXPECTED_BROKEN earned the final copper but the paid cleaning quest stayed incomplete for faction " << unsigned(route.Race) << '\n';
        return;
    }
    Require(player.GetQuestStatus(CleanQuest) == QUEST_STATUS_COMPLETE, "Earning the last copper did not update the quest log");
    player.ModifyMoney(-1);
    Require(player.GetQuestStatus(CleanQuest) == QUEST_STATUS_INCOMPLETE, "Spending below the cleaning fee did not reopen the quest");
    player.SetMoney(uint64(1) << 32);
    Require(player.GetQuestStatus(CleanQuest) == QUEST_STATUS_COMPLETE, "A valid balance wider than 32 bits did not satisfy the fee");
    player.SetMoney(300);
    reward(machine, CleanQuest);
    Require(player.GetQuestRewardStatus(CleanQuest) && !player.HasItemCount(DirtyRing, 1) && player.GetMoney() == 0,
        "The original machine did not take the fee and the dirty ring");
    auto otherReturn = route.Return == 2947 ? 2949 : 2947;
    accept(machine, otherReturn);
    Require(player.GetQuestStatus(otherReturn) == QUEST_STATUS_NONE, "The native machine accepted the other faction's return quest");
    accept(machine, route.Return);
    Require(player.GetItemCount(CleanRing, false) == 1 && player.GetQuestStatus(route.Return) == QUEST_STATUS_COMPLETE,
        "The authentic Return of the Ring offer did not give its one Brilliant Gold Ring");

    PlacePlayer(player, city, cityPosition);
    accept(*jeweler, route.Upgrade);
    Require(player.GetQuestStatus(route.Upgrade) == QUEST_STATUS_NONE, "The jeweler offered the upgrade before receiving the ring");
    reward(*jeweler, route.Return);
    Require(player.GetQuestRewardStatus(route.Return) && player.GetNextQuest(jeweler->GetGUID(), sQuestDataStore->GetQuestTemplate(route.Return)) ==
        sQuestDataStore->GetQuestTemplate(route.Upgrade), "The actual jeweler did not open the matching upgrade");
    accept(*jeweler, route.Upgrade);
    Require(player.GetItemCount(CleanRing, false) == 1, "The upgrade must provide exactly one ring after the original return");
    Require(player.AddItem(2842, 1) && player.AddItem(1206, 1), "Could not supply the ordinary Silver Bar and Moss Agate");
    player.SetMoney(2999);
    auto quest = sQuestDataStore->GetQuestTemplate(route.Upgrade);
    Require(!player.CanRewardQuest(quest, false), "The upgrade bypassed the thirty silver fare");
    player.ModifyMoney(1);
    reward(*jeweler, route.Upgrade);
    Require(player.GetQuestRewardStatus(route.Upgrade) && player.GetItemCount(route.Reward) == 1 && !player.HasItemCount(CleanRing, 1) &&
        !player.HasItemCount(2842, 1) && !player.HasItemCount(1206, 1) && player.GetMoney() == 0,
        "The genuine jeweler could not exchange one ring, the materials and thirty silver for the original reward");
    std::cout << "PASS Gnomeregan faction " << unsigned(route.Race) << " real dirty ring, cleaning fee, matching offer, jeweler and upgrade " << route.Reward << '\n';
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{90,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{90,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadGoldRoutes();
        bool baseline = sConfigMgr->GetBoolDefault("NativeGnomereganRings.Baseline", false);
        for (auto const& route : GoldRoutes)
            CheckGoldRoute(route, baseline);
        if (!baseline)
            CheckCleaningStations();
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
