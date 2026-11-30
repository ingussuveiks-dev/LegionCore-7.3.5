#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SpellPackets.h"

namespace
{
constexpr uint32 Search = 26477;
constexpr uint32 PlayingPossum = 26478;
constexpr uint32 GiverEntry = 3916;
constexpr uint32 GiverSpawn = 113883;
constexpr uint32 ChestEntry = 19022;
constexpr uint32 ChestSpawn = 36093;
constexpr uint32 AncientEntry = 3834;
constexpr uint32 AncientSpawn = 113861;
constexpr uint32 Key = 5475;
constexpr uint32 Shaft = 5464;
constexpr uint32 Unlock = 6527;

void LoadBole()
{
    auto templates = WorldDatabase.Query(
#include "NativeSearchTheBole.inc"
    );
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(PlayingPossum + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    Require(templates && templates->GetRowCount() == 3, "Missing the original Dartol's Rod quest templates");
    do
    {
        auto quest = new Quest(templates->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (templates->NextRow());
    auto objective = WorldDatabase.Query(
        "SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26477");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[2].GetUInt8() == QUEST_OBJECTIVE_ITEM &&
        objective->Fetch()[4].GetUInt32() == Shaft && objective->Fetch()[5].GetUInt32() == 1 && quests[Search]->ItemDrop[1] == Key,
        "The original shaft delivery or Wooden Key changed");
    quests[Search]->LoadQuestObjective(objective->Fetch());
    quests[Search]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=113883");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id=3916 AND quest IN(26477,26478)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id=3916 AND quest=26477");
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
    auto load = [](LootStore& store, char const* filter)
    {
        auto& name = store.*Access(LootTableNameTag{});
        auto original = name;
        name += filter;
        auto count = (store.*Access(LoadLootTableTag{}))();
        name = original;
        Require(count == 1, "Missing an original Wooden Key or Iron Shaft loot source");
    };
    load(LootTemplates_Creature, " WHERE Entry=3834 AND Item=5475 AND QuestRequired=1");
    load(LootTemplates_Gameobject, " WHERE Entry=19022 AND Item=5464 AND QuestRequired=1");
    sQuestDataStore->LoadGameObjectForQuests();
}

void UseWoodenKey(LootPlayer& player, Supply& chest)
{
    auto item = player.GetItemByEntry(Key);
    Require(item, "The unlock requires a real Wooden Key in carried inventory");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = Unlock;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Unlock, chest.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = chest.GetGUID();
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 5500);
}

void CheckBole(bool baseline, Position const& grove)
{
    auto row = WorldDatabase.Query("SELECT spawntimesecs,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE guid=36093 AND id=19022 AND map=1 AND zoneId=331 AND areaId=419");
    auto location = sObjectMgr->GetCreatureData(GiverSpawn);
    Require(row && row->GetRowCount() == 1 && location && location->id == GiverEntry,
        "Missing the original Worn Chest or Shael'dryn");
    auto f = row->Fetch();
    Placement stock{ChestEntry, ChestSpawn, f[0].GetUInt32(),
        {f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat()},
        {f[5].GetFloat(), f[6].GetFloat(), f[7].GetFloat(), f[8].GetFloat()}};
    Position camp{location->posX, location->posY, location->posZ, location->orientation};
    Map ashenvale(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), ashenvale, 2647701, camp);
    LootPlayer visitor(SupplySession(), ashenvale, 2647702, stock.position);
    for (auto player : {&owner, &visitor})
    {
        player->SetRace(RACE_NIGHTELF);
        player->setFactionForRace(RACE_NIGHTELF);
        player->SetLevel(28);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        player->InitDisplayIds();
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
    }
    auto giver = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, GiverEntry, GiverSpawn));
    Require(giver && giver->hasQuest(Search) && giver->hasInvolvedQuest(Search) && giver->hasQuest(PlayingPossum),
        "The original accept, reward and continuation relations are required");
    auto quest = sQuestDataStore->GetQuestTemplate(Search);
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(26476);
    auto accept = [&]
    {
        SupplyMove(owner, camp);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = Search;
        packet.QuestGiverGUID = giver->GetGUID();
        owner.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(owner.GetQuestStatus(Search) == QUEST_STATUS_INCOMPLETE && !owner.HasItemCount(Shaft, 1),
            "The true offer did not start with an unsatisfied Iron Shaft objective");
    };
    auto findKey = [&](bool petKill)
    {
        SupplyMove(owner, grove);
        // Keep the real 50 percent roll. Each iteration publishes the original spawn afresh.
        for (unsigned attempt = 0; attempt != 24 && !owner.HasItemCount(Key, 1); ++attempt)
        {
            Actor enemy(&ashenvale, AncientEntry, AncientSpawn, grove);
            Require(ashenvale.AddToMap(static_cast<Creature*>(&enemy)), "The Crazed Ancient did not enter the map");
            enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
            enemy.SetLootRecipient(&owner);
            if (petKill)
            {
                LootPet pet(owner, ashenvale);
                pet.Kill(&enemy, false);
            }
            else
                owner.Kill(&enemy, false);

            WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
            open.Unit = enemy.GetGUID();
            owner.GetSession()->HandleLootUnit(open);
            WorldPackets::Loot::LootResponse response;
            enemy.loot.BuildLootResponse(response, &owner, ALL_PERMISSION);
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == Key)
                {
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.push_back({enemy.loot.GetGUID(), item.LootListID});
                    owner.GetSession()->HandleAutostoreLootItemOpcode(take);
                }
            WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
            close.Unit = enemy.GetGUID();
            owner.GetSession()->HandleLootRelease(close);
            owner.RemoveLoot(enemy.GetGUID());
        }
        Require(owner.HasItemCount(Key, 1), "The eligible Crazed Ancient did not provide the original key");
        SupplyMove(owner, stock.position);
    };
    Supply chest(ashenvale, stock);
    Require(chest.GetGOInfo()->GetLockId() == 89 && chest.GetGOInfo()->GetLootId() == ChestEntry, "The original Wood Key lock changed");
    GiveSupply(visitor, Key, 1);
    UseWoodenKey(visitor, chest);
    if (baseline)
    {
        Require(visitor.GetLootGUID() == chest.GetGUID() && chest.getLootState() == GO_ACTIVATED && chest.loot.isLooted(),
            "The original outsider empty-loot activation did not reproduce");
        ReleaseSupply(visitor, chest);
        Require(quest->ItemDrop[0] == 0, "The original abandonment metadata unexpectedly includes the Iron Shaft");
        std::cout << "EXPECTED_BROKEN an old Wooden Key opens empty shared loot and abandonment omits the Iron Shaft\n";
        return;
    }
    Require(visitor.GetLootGUID() != chest.GetGUID() && chest.getLootState() == GO_READY,
        "A visitor with a residual Wooden Key exhausted the quest chest");
    accept();
    SupplyMove(owner, stock.position);
    Require(owner.CastSpell(&chest, Unlock, false) != SPELL_CAST_OK && owner.CastSpell(&chest, 1804, false) != SPELL_CAST_OK &&
        chest.getLootState() == GO_READY, "The original lock must reject both a keyless cast and Pick Lock");
    findKey(true);
    UseWoodenKey(owner, chest);
    Require(TakeSupply(owner, chest, Shaft) && owner.GetQuestStatus(Search) == QUEST_STATUS_COMPLETE, "The valid Wooden Key did not lead to the Iron Shaft");
    ReleaseSupply(owner, chest);
    AbandonSupply(owner, Search);
    Require(!owner.HasItemCount(Shaft, 1) && !owner.HasItemCount(Key, 1), "Abandonment retained one of Dartol's temporary quest items");

    chest.Rearm();
    accept();
    findKey(false);
    UseWoodenKey(owner, chest);
    Require(TakeSupply(owner, chest, Shaft), "A legitimate retry no longer opens the original Worn Chest");
    ReleaseSupply(owner, chest);
    SupplyMove(owner, camp);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Search;
    reward.QuestGiverGUID = giver->GetGUID();
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    auto follow = sQuestDataStore->GetQuestTemplate(PlayingPossum);
    Require(owner.GetQuestRewardStatus(Search) && !owner.HasItemCount(Shaft, 1) &&
        owner.GetNextQuest(giver->GetGUID(), quest) == follow && owner.CanTakeQuest(follow, false),
        "Shael'dryn's original hand-in or Playing Possum continuation failed");
    std::cout << "PASS original Wooden Key, excluded visitor, shaft loot, abandonment, retry, and Shael'dryn continuation\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        auto ancient = WorldDatabase.Query(
            "SELECT position_x,position_y,position_z,orientation FROM creature WHERE guid=113861 AND id=3834 AND map=1 AND zoneId=331");
        Require(ancient && ancient->GetRowCount() == 1, "Missing the original Crazed Ancient");
        auto site = ancient->Fetch();
        Position grove{site[0].GetFloat(), site[1].GetFloat(), site[2].GetFloat(), site[3].GetFloat()};
        LoadBole();
        CheckBole(sConfigMgr->GetBoolDefault("NativeSearchTheBole.Baseline", false), grove);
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
