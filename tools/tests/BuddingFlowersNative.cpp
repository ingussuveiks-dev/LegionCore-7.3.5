#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectModel.h"
#include "QuestPackets.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 Bloom = 24542;
constexpr uint32 GroundUp = 25028;
constexpr uint32 Bud = 49815;
constexpr uint32 LootEntry = 27751;
constexpr uint32 OpeningKneeling = 6478;

void LoadInputs(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeBuddingFlowers.inc"
    );
    Require(rows && rows->GetRowCount() == 3, "The two faction variants and original prerequisite are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(GroundUp + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(24542,25028) ORDER BY QuestID");
    Require(objectives && objectives->GetRowCount() == 2, "The original objectives are missing");
    do
    {
        auto row = objectives->Fetch();
        auto quest = quests[row[1].GetUInt32()];
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM && row[4].GetUInt32() == Bud && row[5].GetInt32() == 10,
            "Each faction must gather ten buds");
        quest->LoadQuestObjective(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (quest->Id == Bloom)
            quest->prevQuests.push_back(24539);
    } while (objectives->NextRow());

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    auto& lootTable = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootTable;
    lootTable += " WHERE Entry IN(27751,201737,201738)";
    auto loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootTable = original;
    auto a = sObjectMgr->GetGameObjectTemplate(201737);
    auto b = sObjectMgr->GetGameObjectTemplate(201738);
    Require(a && b && a->type == GAMEOBJECT_TYPE_GATHERING_NODE && b->type == a->type &&
        a->GetLockId() == 259 && b->GetLockId() == 259 && a->GetLootId() == LootEntry && b->GetLootId() == LootEntry,
        "Both native flower models must use their original lock and loot reference");
    Require(loaded == (baseline ? 2 : 3) && LootTemplates_Gameobject.HaveQuestLootFor(LootEntry) != baseline,
        "The native GetLootId does not have the expected quest loot");
}

struct Flower : GameObject
{
    Flower(Map& map, uint32 entry, uint32 offset)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=1 AND zoneId=4709 ORDER BY guid LIMIT %u,1", entry, offset);
        Require(bool(row), "Original Budding Flower placement is unavailable");
        auto f = row->Fetch();
        m_DBTableGuid = f[0].GetUInt32();
        Position const pos(f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat());
        G3D::Quat const rot(f[5].GetFloat(), f[6].GetFloat(), f[7].GetFloat(), f[8].GetFloat());
        Require(Create(m_DBTableGuid, entry, &map, 1, pos, rot, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the original flower");
        Update(10000);
        Require(getLootState() == GO_READY && !IsPersonal(), "Expected a ready, shared gathering node");
    }

    ~Flower()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void Open(LootPlayer& player, Flower& flower)
{
    auto p = flower.GetPosition();
    player.GetMap()->PlayerRelocation(&player, p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), p.GetOrientation());
    Require(player.CastSpell(&flower, OpeningKneeling, false) == SPELL_CAST_OK, "The original Opening Kneeling cast did not start");
    Tick(player, 6000);
}

void Gather(LootPlayer& player, Flower& flower, bool tryFullBags)
{
    Require(flower.ActivateToQuest(&player), "Eligible flower is missing quest activation");
    Open(player, flower);
    Require(flower.getLootState() == GO_ACTIVATED && player.GetLootGUID() == flower.GetGUID(), "The normal gathering-loot window did not open");
    WorldPackets::Loot::LootResponse response;
    flower.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Bud && response.Items.front().Quantity == 1,
        "A gathering cast must expose exactly one bud");
    auto const take = [&]
    {
        WorldPackets::Loot::AutoStoreLootItem packet{WorldPacket(CMSG_LOOT_ITEM)};
        packet.Loot.push_back({flower.loot.GetGUID(), response.Items.front().LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(packet);
    };
    auto before = player.GetItemCount(Bud);
    if (tryFullBags)
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        {
            ItemPosCountVec destinations{{uint16(INVENTORY_SLOT_BAG_0 << 8 | slot), 1}};
            Require(player.StoreNewItem(destinations, 2589, true), "Could not fill the bag for rejection test");
        }
        take();
        Require(player.GetItemCount(Bud) == before && !flower.loot.isLooted(), "Full bags consumed a flower bud");
        player.DestroyItemCount(2589, INVENTORY_SLOT_ITEM_END - INVENTORY_SLOT_ITEM_START, true);
    }
    take();
    Require(player.GetItemCount(Bud) == before + 1, "The native loot packet did not store a bud");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = flower.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckFlowers()
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = [] { return new WorldSession(0, "Budding Flower native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start(-1106.33f, -1795.31f, 80.4193f);
    LootPlayer horde(session(), map, 24542, start), alliance(session(), map, 25028, start), outsider(session(), map, 49815, start);
    horde.SetRace(RACE_ORC);
    alliance.SetRace(RACE_HUMAN);
    outsider.SetRace(RACE_ORC);
    for (auto player : {&horde, &alliance, &outsider})
    {
        player->setFactionForRace(player->getRace());
        player->SetLevel(29);
    }
    auto bloom = sQuestDataStore->GetQuestTemplate(Bloom);
    auto groundUp = sQuestDataStore->GetQuestTemplate(GroundUp);
    Require(!horde.CanTakeQuest(bloom, false), "A Curious Bloom bypassed its prerequisite");
    horde.SetRewardedQuest(24539);
    Require(horde.CanTakeQuest(bloom, false) && alliance.CanTakeQuest(groundUp, false) &&
        !horde.CanTakeQuest(groundUp, false) && !alliance.CanTakeQuest(bloom, false), "Faction or predecessor admission changed");
    horde.AddQuestAndCheckCompletion(bloom, nullptr);
    alliance.AddQuestAndCheckCompletion(groundUp, nullptr);

    {
        Flower flower(map, 201737, 0);
        Require(!flower.ActivateToQuest(&outsider), "An outsider acquired quest activation");
        Open(outsider, flower);
        Require(flower.getLootState() == GO_READY && !outsider.GetLootGUID(), "Unaccepted quest consumed a shared flower");
        Gather(horde, flower, true);
    }
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(Bloom);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!horde.GetItemCount(Bud) && horde.GetQuestStatus(Bloom) == QUEST_STATUS_NONE, "Abandoning kept a quest-only flower bud");
    horde.AddQuestAndCheckCompletion(bloom, nullptr);

    for (auto player : {&horde, &alliance})
    {
        auto quest = player == &horde ? bloom : groundUp;
        for (uint32 count = 0; count < 10; ++count)
        {
            Require(!player->CanRewardQuest(quest, false), "The quest can be rewarded before ten buds");
            Flower flower(map, count % 2 ? 201737 : 201738, count);
            Gather(*player, flower, false);
        }
        Require(player->GetItemCount(Bud) == 10 && player->CanRewardQuest(quest, false), "Ten actual buds did not unlock reward");
        Flower unused(map, 201737, 12);
        Require(!unused.ActivateToQuest(player), "A completed objective is still activated");
        Open(*player, unused);
        Require(unused.getLootState() == GO_READY && !player->GetLootGUID(), "Complete quest could consume a fresh flower");
        Actor naralex(&map, 37570, player->GetGUIDLow() + 1, player->GetPosition());
        Require(map.AddToMap(static_cast<Creature*>(&naralex)), "The original recipient could not enter the world");
        player->RewardQuest(quest, 0, &naralex, false);
        Require(player->GetQuestRewardStatus(quest->Id) && !player->GetItemCount(Bud), "Naralex reward did not consume ten buds");
    }
    std::cout << "PASS native Opening Kneeling and loot for both flower models and factions, full-bag retry, abandonment, and both Naralex rewards\n";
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
        bool baseline = sConfigMgr->GetBoolDefault("NativeBuddingFlowers.Baseline", false);
        LoadInputs(baseline);
        if (baseline)
            std::cout << "EXPECTED_BROKEN the flower gathering-loot reference has no rows despite both original quest item rows\n";
        else
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_the_barrens();
            sScriptMgr->SwapScriptContext(true);
            auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
            auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
            Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
                chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Reward requires private test databases");
            LoginDatabase.SetConnectionInfo(login, 1, 1);
            Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
            CharacterDatabase.SetConnectionInfo(chars, 1, 1);
            Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
            dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
            MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
            HashMapHolder<Player>::SetSize(32);
            HashMapHolder<GameObject>::SetSize(32);
            GameTime::UpdateGameTimers();
            CheckFlowers();
            CharacterDatabase.Close();
            LoginDatabase.Close();
        }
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
