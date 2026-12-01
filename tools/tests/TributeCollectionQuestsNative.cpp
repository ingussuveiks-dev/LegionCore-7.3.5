#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GossipDef.h"
#include "MapInstanced.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "ScriptedGossip.h"

void AddSC_boss_tomb_of_seven();
void AddSC_instance_blackrock_depths();

namespace
{
constexpr uint32 SpectralChalice = 4083, WarAtSea = 9268, SmeltDarkIron = 14891;
constexpr uint32 Gloomrel = 9037, Rumsen = 16417, Chalice = 164869;
constexpr uint32 GloomrelSpawn = 254030, RumsenSpawn = 108267, ChaliceSpawn = 104519;

void LoadTributes(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeTributeCollectionQuests.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both original material turn-ins must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(WarAtSea + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addons = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(addons && objectives, "Original tribute requirements must load");
        quest->LoadQuestTemplateAddon(addons->Fetch());
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (original && quest->Id == SpectralChalice)
        {
            quest->RequiredSkillId = 0;
            quest->RequiredSkillPoints = 0;
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(108267,254030)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=104519");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=9268");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=9268");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=4083");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=4083");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=230");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_tomb_of_seven();
    AddSC_instance_blackrock_depths();
    sScriptMgr->SwapScriptContext(true);
}

WorldSession* TributeSession()
{
    return new WorldSession(0, "Tribute probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
}

void PrepareTributePlayer(LootPlayer& player, Races race)
{
    player.SetLevel(52);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

Position CreaturePlacement(uint32 guid, uint32 entry)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "An original tribute actor is missing");
    return {data->posX, data->posY, data->posZ, data->orientation};
}

void TurnInTribute(LootPlayer& player, Object const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void AcceptTribute(LootPlayer& player, Object const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

bool SelectGloomrel(LootPlayer& player, Creature& gloomrel, uint32 action)
{
    auto const& menu = player.PlayerTalkClass->GetGossipMenu().GetMenuItems();
    auto option = std::find_if(menu.begin(), menu.end(), [action](auto const& item) { return item.second.Action == GOSSIP_ACTION_INFO_DEF + action; });
    if (option == menu.end())
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = gloomrel.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option->first;
    player.GetSession()->HandleGossipSelectOption(select);
    return true;
}

void CheckChalice(bool original)
{
    MapInstanced parent(230, 300);
    InstanceMap map(230, 300, 904083, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    Require(map.GetInstanceScript(), "The native Blackrock Depths instance is required");
    auto const origin = CreaturePlacement(GloomrelSpawn, Gloomrel);
    LootPlayer miner(TributeSession(), map, 408301, origin);
    LootPlayer visitor(TributeSession(), map, 408302, origin);
    PrepareTributePlayer(miner, RACE_HUMAN);
    PrepareTributePlayer(visitor, RACE_HUMAN);
    auto gloomrel = miner.FindNearestCreature(Gloomrel, 3.0f);
    Require(gloomrel && gloomrel->GetDBTableGUIDLow() == GloomrelSpawn, "Gloom'rel must spawn at his original place");
    auto goData = sObjectMgr->GetGOData(ChaliceSpawn);
    Require(goData && goData->id == Chalice, "The original Spectral Chalice placement is required");
    map.LoadGrid(goData->posX, goData->posY);
    miner.SetSkill(SKILL_MINING, 4, 229, 300);
    miner.PlayerTalkClass->ClearMenus();
    sScriptMgr->OnGossipHello(&miner, gloomrel);
    Require(!SelectGloomrel(miner, *gloomrel, 2), "Below 230 Mining Gloom'rel must withhold the tribute gossip");
    miner.SetSkill(SKILL_MINING, 4, 230, 300);
    gloomrel->LastUsedScriptID = gloomrel->GetCreatureTemplate()->ScriptID;
    miner.PlayerTalkClass->ClearMenus();
    sScriptMgr->OnGossipHello(&miner, gloomrel);
    Require(SelectGloomrel(miner, *gloomrel, 2) && SelectGloomrel(miner, *gloomrel, 22), "The original tribute dialogue must open the Chalice");
    for (auto player : {&miner, &visitor})
        map.PlayerRelocation(player, goData->posX + 1, goData->posY, goData->posZ, goData->orientation);
    auto chalice = miner.FindNearestGameObject(Chalice, 4.0f);
    Require(chalice && chalice->isSpawned() && chalice->GetDBTableGUIDLow() == ChaliceSpawn &&
        chalice->hasQuest(SpectralChalice) && chalice->hasInvolvedQuest(SpectralChalice), "The real instance Chalice must spawn with both quest relations");
    AcceptTribute(visitor, *chalice, SpectralChalice);
    if (original)
    {
        Require(visitor.GetQuestStatus(SpectralChalice) == QUEST_STATUS_INCOMPLETE, "The original shared Chalice should admit an untrained bystander");
        std::cout << "EXPECTED_BROKEN an untrained bystander accepts the original shared Spectral Chalice quest\n";
        return;
    }
    Require(visitor.GetQuestStatus(SpectralChalice) == QUEST_STATUS_NONE, "A non-miner claimed another player's shared Chalice quest");
    AcceptTribute(miner, *chalice, SpectralChalice);
    Require(miner.GetQuestStatus(SpectralChalice) == QUEST_STATUS_INCOMPLETE, "The eligible miner must be able to accept the original Chalice quest");
    Require(miner.AddItem(7910, 2) && miner.AddItem(3577, 20) && miner.AddItem(6037, 9), "Ordinary tribute materials must enter inventory");
    TurnInTribute(miner, *chalice, SpectralChalice);
    Require(!miner.GetQuestRewardStatus(SpectralChalice), "The incomplete original tribute was rewarded");
    Require(miner.AddItem(6037, 1), "An actual tenth Truesilver Bar is required");
    TurnInTribute(miner, *chalice, SpectralChalice);
    Require(miner.GetQuestRewardStatus(SpectralChalice) && !miner.HasItemCount(7910) && !miner.HasItemCount(3577) && !miner.HasItemCount(6037),
        "The real Chalice reward must consume the exact tribute");
    map.PlayerRelocation(&miner, origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ(), origin.GetOrientation());
    miner.PlayerTalkClass->ClearMenus();
    sScriptMgr->OnGossipHello(&miner, gloomrel);
    Require(SelectGloomrel(miner, *gloomrel, 1) && SelectGloomrel(miner, *gloomrel, 11), "The native reward must unlock the separate teaching dialogue");
    Tick(miner, 5000);
    Require(miner.HasSpell(SmeltDarkIron) && !visitor.HasSpell(SmeltDarkIron), "The real teaching spell must train the quest owner");
    std::cout << "PASS shared Blackrock Depths Chalice, 230 Mining, three original stacks, Gloom'rel reward and Dark Iron recipe\n";
}

void CheckWarAtSea(Races race, uint64 guid)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer player(TributeSession(), map, guid, CreaturePlacement(RumsenSpawn, Rumsen));
    PrepareTributePlayer(player, race);
    auto giver = player.FindNearestCreature(Rumsen, 4.0f);
    auto gadgetzan = sFactionStore.LookupEntry(369);
    auto bloodsail = sFactionStore.LookupEntry(87);
    Require(giver && giver->GetDBTableGUIDLow() == RumsenSpawn && giver->hasQuest(WarAtSea) && giver->hasInvolvedQuest(WarAtSea) && gadgetzan && bloodsail,
        "The original Tanaris actor and reputations must load");
    player.GetReputationMgr().SetReputation(gadgetzan, 0);
    player.GetReputationMgr().SetReputation(bloodsail, 1800);
    AcceptTribute(player, *giver, WarAtSea);
    Require(player.GetQuestStatus(WarAtSea) == QUEST_STATUS_NONE, "Neutral Gadgetzan must not admit the reputation repair quest");
    player.GetReputationMgr().SetReputation(gadgetzan, -1000);
    AcceptTribute(player, *giver, WarAtSea);
    Require(player.GetQuestStatus(WarAtSea) == QUEST_STATUS_INCOMPLETE, "A player with hostile Gadgetzan reputation must be admitted by Rumsen");
    Require(player.AddItem(4338, 39) && player.AddItem(3466, 4), "Native carried Mageweave Cloth and Strong Flux must load");
    TurnInTribute(player, *giver, WarAtSea);
    Require(player.GetQuestStatus(WarAtSea) == QUEST_STATUS_INCOMPLETE, "War at Sea accepted fewer than forty cloth");
    Require(player.AddItem(4338, 1), "The fortieth ordinary Mageweave Cloth must enter inventory");
    TurnInTribute(player, *giver, WarAtSea);
    Require(!player.HasItemCount(4338) && !player.HasItemCount(3466) && player.GetReputationMgr().GetReputation(gadgetzan) == -500 &&
        player.GetReputationMgr().GetReputation(bloodsail) == 1300, "War at Sea must consume both ordinary stacks and grant its original +/-500 changes");
    AcceptTribute(player, *giver, WarAtSea);
    Require(player.GetQuestStatus(WarAtSea) == QUEST_STATUS_INCOMPLETE, "Rumsen must offer the repeat while Gadgetzan remains below neutral");
    std::cout << "PASS original War at Sea repeat, reputation limits, materials and both factions for race " << unsigned(race) << '\n';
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward must use the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}},{230,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}},{230,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeTributeCollectionQuests.Baseline", false);
        LoadTributes(original);
        CheckChalice(original);
        CheckWarAtSea(RACE_HUMAN, 926801);
        CheckWarAtSea(RACE_ORC, 926802);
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
