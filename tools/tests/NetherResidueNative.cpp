#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

namespace
{
constexpr uint32 MapId = 530, QuestId = 11875, Residue = 35229;

struct Node
{
    uint32 Entry, LootId;
};

constexpr Node Nodes[] = {
    {181270,51500}, {181271,51499}, {181275,51502}, {181276,18114}, {181277,51501},
    {181278,51503}, {181279,51505}, {181280,51506}, {181281,51504}, {181555,51301},
    {181556,51302}, {181557,51305}, {181569,51303}, {181570,51303}
};

void LoadResidue()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10190,11550,11875,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10190,11875,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=42265 AND map=530");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=11875");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=11875");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=11875) OR (SourceTypeOrReferenceId=17 AND SourceEntry=34219)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template "
        "WHERE Entry IN(18114,51301,51302,51303,51305,51499,51500,51501,51502,51503,51504,51505,51506) AND Reference=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE skinning_loot_template AS SELECT * FROM legion_world.skinning_loot_template "
        "WHERE Entry=17133 AND Item=35229");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0 &&
        (LootTemplates_Skinning.*Access(LoadLootTableTag{}))() == 1, "The original object and skinning loot must load");
    sConditionMgr->LoadConditions();
}

void Teach(LootPlayer& player, uint32 spell)
{
    player.learnSpell(spell, false, 0, false);
    Require(player.HasSpell(spell), "The matching profession rank did not load");
}

void CheckLoot(LootStore const& store, uint32 lootId, LootPlayer& player, bool eligible)
{
    Require(store.HaveQuestLootForPlayer(lootId, &player) == eligible, "The original loot key must enforce the active quest");
    if (!eligible)
        return;
    Loot loot;
    Require(loot.FillLoot(lootId, store, &player, true), "The native loot table could not fill");
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(std::any_of(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Residue && item.Quantity > 0; }),
        "An eligible gathering loot view must contain the actual residue");
}

// The fixture exercises the exact pooled placements without starting the
// world's random pool scheduler.
class FelweedPlacement : public GameObject
{
public:
    FelweedPlacement(Map& map, uint32 spawn)
    {
        auto row = WorldDatabase.PQuery("SELECT position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE map=530 AND id=181270 AND guid=%u", spawn);
        Require(bool(row), "The original Felweed placement must exist");
        auto data = row->Fetch();
        Position location{data[0].GetFloat(), data[1].GetFloat(), data[2].GetFloat(), data[3].GetFloat()};
        G3D::Quat rotation{data[4].GetFloat(), data[5].GetFloat(), data[6].GetFloat(), data[7].GetFloat()};
        m_DBTableGuid = spawn;
        map.LoadGrid(location.GetPositionX(), location.GetPositionY());
        Require(Create(spawn, 181270, &map, 1, location, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)),
            "Could not publish the exact Felweed placement");
        Update(10000);
    }

    ~FelweedPlacement()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void GatherFelweed(Map& map, LootPlayer& player, uint32 spawn)
{
    FelweedPlacement node(map, spawn);
    Require(node.GetEntry() == 181270 && node.GetGOInfo()->GetLootId() == 51500, "Expected the original Felweed");
    MovePlayer(player, node);
    Require(player.CastSpell(&node, 28695, false) == SPELL_CAST_OK, "Master Herbalism must open Felweed");
    Tick(player, 4000);
    Require(player.GetLootGUID() == node.GetGUID(), "The real gathering spell did not open the native loot");
    WorldPackets::Loot::LootResponse response;
    node.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == Residue)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({node.loot.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = node.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void Check(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19202, 42265);
    LootPlayer miner(Session(), map, 1187501, giver.GetPosition());
    InitializePlayer(miner, RACE_HUMAN);
    miner.SetLevel(70);
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(quest && giver.hasQuest(QuestId) && giver.hasInvolvedQuest(QuestId), "Mordin's original offer and receiver must load");
    Accept(miner, giver, QuestId);
    Require(miner.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "An untrained character must not start this daily");
    Teach(miner, 29354);
    Require(!miner.GetQuestRewardStatus(11550), "This character must never have completed the Isle introduction");
    Accept(miner, giver, QuestId);
    if (original)
    {
        Require(miner.GetQuestStatus(QuestId) == QUEST_STATUS_NONE &&
            !LootTemplates_Gameobject.GetLootFor(51500) && !LootTemplates_Gameobject.HaveQuestLootFor(51301),
            "The original data must reject a Master miner and lack both working herb and mining residue sources");
        std::cout << "EXPECTED_BROKEN 11875 the retired introduction blocks the offer and two original gather keys lack residue\n";
        return;
    }

    // Amplify the live drop rates only in this test so every eligible source can
    // exercise the loot packet without changing the saved production odds.
    for (Rates rate : {RATE_DROP_ITEM_POOR,RATE_DROP_ITEM_NORMAL,RATE_DROP_ITEM_UNCOMMON,RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC,RATE_DROP_ITEM_LEGENDARY,RATE_DROP_ITEM_ARTIFACT})
        sWorld->setRate(rate, 1000.0f);
    Require(miner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Mordin must accept a Master miner");
    LootPlayer herbalist(Session(), map, 1187502, giver.GetPosition());
    InitializePlayer(herbalist, RACE_ORC);
    herbalist.SetLevel(70);
    Teach(herbalist, 28695);
    Accept(herbalist, giver, QuestId);
    LootPlayer skinner(Session(), map, 1187503, giver.GetPosition());
    InitializePlayer(skinner, RACE_ORC);
    skinner.SetLevel(70);
    Teach(skinner, 32678);
    Accept(skinner, giver, QuestId);
    Require(herbalist.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        skinner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Mordin must accept a Master herbalist or skinner");
    LootPlayer visitor(Session(), map, 1187504, giver.GetPosition());
    InitializePlayer(visitor, RACE_HUMAN);
    visitor.SetLevel(70);
    for (auto const& node : Nodes)
    {
        auto source = sObjectMgr->GetGameObjectTemplate(node.Entry);
        Require(source && source->GetLootId() == node.LootId, "A live node must keep its native loot key");
        auto& eligible = source->type == GAMEOBJECT_TYPE_GATHERING_NODE ? herbalist : miner;
        CheckLoot(LootTemplates_Gameobject, node.LootId, eligible, true);
        CheckLoot(LootTemplates_Gameobject, node.LootId, visitor, false);
    }
    CheckLoot(LootTemplates_Skinning, 17133, skinner, true);
    CheckLoot(LootTemplates_Skinning, 17133, visitor, false);
    herbalist.SetSkill(SKILL_HERBALISM, 4, 375, 375);
    uint32 collected = 0;
    for (uint32 spawn : {1084,1916,1917,1918,1922,1962,1963,4559})
    {
        GatherFelweed(map, herbalist, spawn);
        Require(herbalist.GetItemCount(Residue) == ++collected, "The original Felweed must yield one residue per selected drop");
        Require(herbalist.GetQuestStatus(QuestId) == (collected == 8 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
            "The original objective must complete at eight real collected items");
    }
    MovePlayer(herbalist, giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = giver.GetGUID();
    herbalist.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!herbalist.HasItemCount(Residue) && herbalist.HasItemCount(18253) &&
        herbalist.GetDailyQuestStatus(QuestId) == QUEST_STATUS_REWARDED && !herbalist.SatisfyQuestDay(quest, false),
        "Mordin must take the residue, give the reward and mark the daily as done");
    std::cout << "PASS 11875 all three profession offers, fourteen object templates, skinning, and native eight-item reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private residue fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadResidue();
        Check(sConfigMgr->GetBoolDefault("NativeNetherResidue.Original", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
