#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

namespace
{
constexpr uint32 BloodsailQuest = 9259;
constexpr uint32 BlackfathomQuest = 26897;
constexpr uint32 RetiredIntroduction = 26898;
constexpr uint32 AkuMai = 34672;
constexpr uint32 TraitorSpawn = 4141;
constexpr uint32 ShindrellSpawn = 113868;
constexpr uint32 AluwynSpawn = 1841856;

void LoadQuestRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeBlackfathomBloodsail.inc"
    );
    Require(rows && rows->GetRowCount() == 4, "A real Blackfathom or Bloodsail quest is missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(AkuMai + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = AkuMai + 1;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=9259");
    Require(addon && addon->GetRowCount() == 1, "The native faction threshold is missing");
    quests[BloodsailQuest]->LoadQuestTemplateAddon(addon->Fetch());
    Require(quests[BloodsailQuest]->RequiredMaxRepFaction == 21 && quests[BloodsailQuest]->RequiredMaxRepValue == 0 &&
        quests[BloodsailQuest]->IsRepeatable(), "The original repeatable neutral threshold changed");
    auto materials = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=9259 ORDER BY StorageIndex");
    Require(materials && materials->GetRowCount() == 2, "The original Silk Cloth and Red Dye are required");
    do
        quests[BloodsailQuest]->LoadQuestObjective(materials->Fetch());
    while (materials->NextRow());
    quests[BloodsailQuest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(4141,113868,1841856)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(9259,26897,26898,34672)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(9259,26897,26898)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sWorld->setRate(RATE_REPUTATION_GAIN, sConfigMgr->GetFloatDefault("Rate.Reputation.Gain", 1));
    sWorld->setRate(RATE_REPUTATION_LOWLEVEL_QUEST, sConfigMgr->GetFloatDefault("Rate.Reputation.LowLevel.Quest", 1));
    sWorld->setRate(RATE_DROP_MONEY, sConfigMgr->GetFloatDefault("Rate.Drop.Money", 1));
}

Position SpawnPosition(uint32 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn, "An original named questgiver placement is missing");
    return {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
}

void Prepare(LootPlayer& player, Races race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
}

void Accept(LootPlayer& player, Creature const& actor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = actor.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void Reward(LootPlayer& player, Creature const& actor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = actor.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(packet);
}

void CheckBlackfathom()
{
    Map ashenvale(1, 300, 0, DIFFICULTY_NONE);
    InstanceMap dungeon(48, 300, 9999998, DIFFICULTY_NORMAL, nullptr);
    auto session = new WorldSession(0, "Blackfathom introduction probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, ashenvale, 26897, SpawnPosition(ShindrellSpawn));
    Prepare(player, RACE_ORC);
    auto shindrell = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 3845, ShindrellSpawn));
    Require(shindrell && shindrell->hasQuest(BlackfathomQuest) && !shindrell->hasQuest(RetiredIntroduction),
        "The Ashenvale actor must carry the real introduction");
    Accept(player, *shindrell, BlackfathomQuest);
    bool hordeAccepted = player.GetQuestStatus(BlackfathomQuest) != QUEST_STATUS_NONE;
    std::cout << "CASE Shindrell direct Horde admission=" << hordeAccepted << '\n';
    Require(!hordeAccepted, "The original Alliance introduction was available to the Horde");
    Prepare(player, RACE_NIGHTELF);
    Accept(player, *shindrell, BlackfathomQuest);
    auto quest = sQuestDataStore->GetQuestTemplate(BlackfathomQuest);
    Require(player.GetQuestStatus(BlackfathomQuest) == QUEST_STATUS_COMPLETE && quest->RewardMoney > 0,
        "The real travel offer or its ordinary coin reward was missing");
    player.SetMoney(1000);
    player.SetMoney(0);
    Require(player.GetQuestStatus(BlackfathomQuest) == QUEST_STATUS_COMPLETE,
        "An ordinary gold-rewarding quest became incomplete after spending unrelated money");
    PlacePlayer(player, dungeon, SpawnPosition(AluwynSpawn));
    auto aluwyn = player.FindNearestCreature(75606, 10.0f);
    Require(aluwyn && aluwyn->GetDBTableGUIDLow() == AluwynSpawn && aluwyn->hasInvolvedQuest(BlackfathomQuest) && aluwyn->hasQuest(AkuMai),
        "The placed Sentinel must accept the introduction and offer the dungeon quest");
    Reward(player, *aluwyn, BlackfathomQuest);
    Require(player.GetQuestRewardStatus(BlackfathomQuest), "The current Sentinel did not accept the original introduction");
    std::cout << "PASS Shindrell to the current Aluwyn, ordinary gold reward status and the instance follow-up\n";
}

void CheckBloodsail(Races race, bool baseline)
{
    Map stranglethorn(0, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Bloodsail materials probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, stranglethorn, 925900 + race, SpawnPosition(TraitorSpawn));
    Prepare(player, race);
    auto traitor = stranglethorn.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 16399, TraitorSpawn));
    auto bootyBay = sFactionStore.LookupEntry(21);
    auto bloodsail = sFactionStore.LookupEntry(87);
    Require(traitor && traitor->hasQuest(BloodsailQuest) && traitor->hasInvolvedQuest(BloodsailQuest) && bootyBay && bloodsail,
        "The placed traitor and the original reputation factions are required");
    auto& rep = player.GetReputationMgr();
    rep.SetReputation(bootyBay, 0);
    Accept(player, *traitor, BloodsailQuest);
    Require(!player.IsActiveQuest(BloodsailQuest), "Booty Bay neutral wrongly admitted this recovery hand-in");
    rep.SetReputation(bootyBay, -2900);
    rep.SetReputation(bloodsail, 5000);
    auto quest = sQuestDataStore->GetQuestTemplate(BloodsailQuest);
    for (unsigned turn = 0; turn < 2; ++turn)
    {
        Accept(player, *traitor, BloodsailQuest);
        Require(player.GetQuestStatus(BloodsailQuest) == QUEST_STATUS_INCOMPLETE, "The original cloth repair quest was not repeatable below neutral");
        Require(player.AddItem(4306, 40) && player.AddItem(2604, 3) && !player.CanRewardQuest(quest, false), "The real quest requires forty silk and four dye");
        Require(player.AddItem(2604, 1), "The fourth ordinary red dye could not enter inventory");
        int32 oldBootyBay = rep.GetReputation(bootyBay);
        int32 oldBloodsail = rep.GetReputation(bloodsail);
        Reward(player, *traitor, BloodsailQuest);
        std::cout << "CASE Bloodsail turn " << turn << " log=" << player.IsActiveQuest(BloodsailQuest) << " cloth="
            << player.GetItemCount(4306) << " dye=" << player.GetItemCount(2604) << " Booty Bay=" << oldBootyBay << "->"
            << rep.GetReputation(bootyBay) << " pirates=" << oldBloodsail << "->" << rep.GetReputation(bloodsail) << '\n';
        Require(!player.IsActiveQuest(BloodsailQuest) && !player.HasItemCount(4306, 1) && !player.HasItemCount(2604, 1) &&
            rep.GetReputation(bootyBay) == oldBootyBay + 500, "The real hand-in did not consume the supplies and grant 500 Booty Bay reputation");
        if (baseline)
        {
            Require(rep.GetReputation(bloodsail) == 42000, "The original negative reward must reproduce the unsigned reputation jump");
            std::cout << "EXPECTED_BROKEN Bloodsail reputation penalty read as an unsigned positive reward\n";
            return;
        }
        Require(rep.GetReputation(bloodsail) == oldBloodsail - 500, "The real hand-in did not subtract its 500 Bloodsail reputation");
    }
    std::cout << "PASS Bloodsail faction " << unsigned(race) << " materials, native reputation limit and repeatable reward\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{48,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{48,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadQuestRoutes();
        CheckBlackfathom();
        bool baseline = sConfigMgr->GetBoolDefault("NativeBlackfathomBloodsail.Baseline", false);
        CheckBloodsail(RACE_HUMAN, baseline);
        CheckBloodsail(RACE_ORC, baseline);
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
