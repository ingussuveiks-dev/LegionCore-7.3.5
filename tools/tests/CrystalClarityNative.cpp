#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "CollectionMgr.h"
#include "SpellPackets.h"
#include "ToyPackets.h"

namespace
{
constexpr uint32 Crystal = 155832;
constexpr uint32 Camera = 122637;
constexpr uint32 UpgradeKit = 122661;
constexpr uint32 CameraMkII = 122674;
constexpr uint32 UpgradeSpell = 181883;
constexpr uint32 Matriarch = 130598;
constexpr uint32 MatriarchSpawn = 12869432;

struct CameraRoute
{
    uint32 Quest;
    uint32 Previous;
    uint32 Studio;
    uint32 StudioSpawn;
    uint32 MapId;
    Races Race;
};

constexpr CameraRoute CameraRoutes[] = {
    {32468, 32471, 16926, 12897439, 1, RACE_ORC},
    {32469, 32470, 16908, 12889907, 0, RACE_HUMAN}
};

void LoadCameraRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeCrystalClarity.inc"
    );
    Require(rows && rows->GetRowCount() == 4, "The original camera quests are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(32473);
    sQuestDataStore->*Access(QuestMaxTag{}) = 32472;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(32468,32469)");
    Require(objectives && objectives->GetRowCount() == 2, "Both camera routes require the original crystal objective");
    do
    {
        auto row = objectives->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM && row[4].GetUInt32() == Crystal && row[5].GetUInt32() == 1,
            "The original crystal objective changed");
        auto quest = quests[row[1].GetUInt32()];
        quest->LoadQuestObjective(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        Require(quest->RewardItemId[0] == UpgradeKit, "The original lens upgrade kit reward changed");
    } while (objectives->NextRow());
    for (auto const& route : CameraRoutes)
    {
        auto prerequisite = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", route.Quest);
        Require(prerequisite && prerequisite->Fetch()[0].GetUInt32() == route.Previous, "The actual faction prerequisite changed");
        quests[route.Quest]->prevQuests.push_back(route.Previous);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(12889907,12897439)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32468,32469)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32468,32469)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    auto loadLoot = [](LootStore& store, std::string const& filter)
    {
        auto& table = store.*Access(LootTableNameTag{});
        auto original = table;
        table += filter;
        auto count = (store.*Access(LoadLootTableTag{}))();
        table = original;
        Require(count == 1, "The original crystal or camera loot row is missing");
    };
    loadLoot(LootTemplates_Creature, " WHERE Entry=130598 AND Item=155832 AND QuestRequired=1");
    loadLoot(LootTemplates_Spell, " WHERE Entry=181883 AND Item=122674 AND QuestRequired=0");
    auto spell = sSpellMgr->GetSpellInfo(UpgradeSpell);
    Require(sDB2Manager.IsToyItem(CameraMkII) && !sDB2Manager.IsToyItem(UpgradeKit) && spell && spell->Reagents.Reagent[0] == Camera,
        "The original lens conversion or upgraded native toy changed");
}

void CheckCamera(CameraRoute const& route, Position const& matriarchPosition, bool baseline)
{
    auto spawn = sObjectMgr->GetCreatureData(route.StudioSpawn);
    Require(spawn && spawn->id == route.Studio && spawn->mapid == route.MapId, "The actual faction studio is missing");
    Map city(route.MapId, 300, 0, DIFFICULTY_NONE);
    Map jungle(0, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Crystal Clarity probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, city, route.Quest, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetRace(route.Race);
    player.setFactionForRace(route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto studio = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(route.MapId, route.Studio, route.StudioSpawn));
    Require(studio && studio->hasQuest(route.Quest) && studio->hasInvolvedQuest(route.Quest), "The real faction studio must offer and receive the quest");
    auto accept = [&]
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = route.Quest;
        packet.QuestGiverGUID = studio->GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    accept();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The upgraded camera bypassed the first studio quest");
    player.SetRewardedQuest(route.Previous);
    player.SetLevel(29);
    accept();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The upgrade bypassed its original minimum level");
    player.SetLevel(30);

    auto hunt = [&](bool eligible, bool petKill)
    {
        PlacePlayer(player, jungle, matriarchPosition);
        Actor matriarch(&jungle, Matriarch, MatriarchSpawn, matriarchPosition);
        Require(jungle.AddToMap(static_cast<Creature*>(&matriarch)), "The native crystal matriarch could not enter the map");
        matriarch.LowerPlayerDamageReq(uint32(matriarch.GetMaxHealth()));
        matriarch.SetLootRecipient(&player);
        if (petKill)
        {
            LootPet pet(player, jungle);
            pet.Kill(&matriarch, false);
        }
        else
            player.Kill(&matriarch, false);
        Require(matriarch.isDead(false), "The original matriarch did not die");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = matriarch.GetGUID();
        session->HandleLootUnit(open);
        if (!matriarch.loot.isClear)
            TakeLoot(*session, player, matriarch.loot, Crystal, eligible);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = matriarch.GetGUID();
        session->HandleLootRelease(close);
        player.RemoveLoot(matriarch.GetGUID());
        Require(player.HasItemCount(Crystal, 1) == eligible, "Quest-only matriarch loot did not agree with the active quest");
        PlacePlayer(player, city, studio->GetPosition());
    };
    hunt(false, false);
    accept();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false),
        "The genuine studio offer was unavailable or did not require the crystal");
    hunt(true, route.Race == RACE_ORC);
    WorldPackets::Quest::QuestLogRemoveQuest cancel{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    cancel.Entry = player.FindQuestSlot(route.Quest);
    session->HandleQuestLogRemoveQuest(cancel);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && player.HasItemCount(Crystal, 1) == baseline,
        "Abandonment did not match the expected crystal cleanup");
    if (baseline)
    {
        std::cout << "EXPECTED_BROKEN Crystal Clarity " << route.Quest << " kept the abandoned quest-only crystal\n";
        return;
    }

    accept();
    hunt(true, false);
    Require(player.CanRewardQuest(quest, false), "The reacquired crystal did not unlock the real turn-in");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = studio->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(UpgradeKit, false) == 1 && !player.HasItemCount(Crystal, 1),
        "The studio did not take the actual crystal and give the lens kit");
    auto useKit = [&]
    {
        auto kit = player.GetItemListByEntry(UpgradeKit).front();
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.bagIndex = kit->GetBagSlot();
        use.slot = kit->GetSlot();
        use.itemGUID = kit->GetGUID();
        use.Cast.SpellID = UpgradeSpell;
        use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(route.MapId, UpgradeSpell, route.Quest, SPELL_CAST_TYPE_NORMAL);
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = player.GetGUID();
        session->HandleUseItemOpcode(use);
        Tick(player, 5500);
    };
    useKit();
    Require(player.HasItemCount(UpgradeKit, 1) && !player.HasItemCount(CameraMkII, 1),
        "The lens kit must retain itself without the original camera reagent");
    Require(player.AddItem(Camera, 1), "Could not provide the first quest's previously earned camera");
    useKit();
    Require(player.GetItemCount(CameraMkII) == 1 && !player.HasItemCount(UpgradeKit, 1) && !player.HasItemCount(Camera, 1),
        "The actual kit did not convert the original camera into Camera MkII");
    WorldPackets::Toy::AddToy add{WorldPacket(CMSG_ADD_TOY)};
    add.Guid = player.GetItemListByEntry(CameraMkII).front()->GetGUID();
    session->HandleAddToy(add);
    Require(player.GetCollectionMgr()->HasToy(CameraMkII) && !player.HasItemCount(CameraMkII, 1), "Camera MkII did not enter the toy collection");
    std::cout << "PASS Crystal Clarity " << route.Quest << " actual kill loot, abandonment retry, reward and toy collection\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        auto taken = WorldDatabase.Query("SELECT position_x,position_y,position_z,orientation FROM creature WHERE id=130598 "
            "AND guid=12869432 AND map=0 AND zoneId=33 AND areaId=3357 AND phaseMask=1");
        Require(taken && taken->GetRowCount() == 1, "The real crystal matriarch placement is missing");
        auto row = taken->Fetch();
        Position source{row[0].GetFloat(), row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat()};
        LoadCameraRoutes();
        for (auto const& route : CameraRoutes)
            CheckCamera(route, source, sConfigMgr->GetBoolDefault("NativeCrystalClarity.Baseline", false));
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
