#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"

namespace
{
struct Route
{
    uint32 Intro;
    uint32 Weapon;
    uint32 Starter;
    ObjectGuid::LowType StarterSpawn;
    uint32 Trainer;
    ObjectGuid::LowType TrainerSpawn;
    uint32 OldTrainer;
    Classes RequiredClass;
};

constexpr Route Routes[] = {
    {27280, 27397, 51639, 94454, 72939, 264799, 3344, CLASS_SHAMAN},
    {27282, 27402, 43881, 94456, 88705, 264108, 3326, CLASS_WARLOCK}
};

void LoadRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeClassWeaponOffers.inc"
    );
    Require(rows && rows->GetRowCount() == 4, "The class weapon quests or introductions are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(27404);
    sQuestDataStore->*Access(QuestMaxTag{}) = 27403;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(27280,27282,27397,27402)");
    Require(addons && addons->GetRowCount() == 4, "The original class masks and prerequisite metadata are missing");
    do
    {
        auto fields = addons->Fetch();
        auto quest = quests[fields[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(fields);
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto collect = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(27397,27402) ORDER BY QuestID,StorageIndex");
    Require(collect && collect->GetRowCount() == 6, "The original Shadowfang Keep objectives are missing");
    do
    {
        auto fields = collect->Fetch();
        auto quest = quests[fields[1].GetUInt32()];
        Require(fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM, "The weapon quest objective type changed");
        quest->LoadQuestObjective(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (collect->NextRow());

    for (auto route : Routes)
    {
        auto mask = 1u << (route.RequiredClass - 1);
        Require(quests[route.Intro]->AllowableClasses == mask && quests[route.Weapon]->AllowableClasses == mask &&
            quests[route.Weapon]->PrevQuestID == int32(route.Intro) && quests[route.Intro]->NextQuestID == int32(route.Weapon) &&
            quests[route.Intro]->NextQuestIdChain == route.Weapon,
            "The native class and rewarded introduction gates changed");
        auto prior = WorldDatabase.PQuery("SELECT (SELECT COUNT(*) FROM creature WHERE id=%u),"
            "(SELECT COUNT(*) FROM creature_queststarter WHERE id=%u AND quest=%u)",
            route.OldTrainer, route.OldTrainer, route.Weapon);
        Require(prior && !prior->Fetch()[0].GetUInt32() && prior->Fetch()[1].GetUInt32() == 1,
            "The old offer must continue referencing the original unplaced trainer");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(94454,94456,264799,264108)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27280,27282,27397,27402)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27280,27282,27397,27402)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void Check(Route route, bool baseline)
{
    auto start = sObjectMgr->GetCreatureData(route.StarterSpawn);
    auto finish = sObjectMgr->GetCreatureData(route.TrainerSpawn);
    Require(start && finish && start->mapid == 1 && finish->mapid == 1 && start->id == route.Starter && finish->id == route.Trainer,
        "The real Thunder Bluff and Orgrimmar trainers are not present");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Class weapon offer probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, route.Intro, {start->posX, start->posY, start->posZ, start->orientation});
    player.SetLevel(30);
    player.SetRace(RACE_ORC);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.RequiredClass);
    player.setFactionForRace(RACE_ORC);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto starter = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Starter, route.StarterSpawn));
    Require(starter && starter->hasQuest(route.Intro), "The original starter did not offer this introduction");
    map.LoadGrid(finish->posX, finish->posY);
    auto trainer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Trainer, route.TrainerSpawn));
    Require(trainer && trainer->hasInvolvedQuest(route.Intro), "The new trainer cannot receive the original introduction");
    auto accept = [&](Creature const& actor, uint32 quest)
    {
        map.PlayerRelocation(&player, actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ(), actor.GetOrientation());
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = actor.GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto weapon = sQuestDataStore->GetQuestTemplate(route.Weapon);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "The follow-up bypassed the rewarded introduction");
    accept(*starter, route.Intro);
    Require(player.GetQuestStatus(route.Intro) == QUEST_STATUS_COMPLETE, "The original travel introduction did not enter the log");
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "Completion without turn-in admitted the weapon quest");
    WorldPackets::Quest::QuestGiverChooseReward turnIn{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    turnIn.QuestID = route.Intro;
    turnIn.QuestGiverGUID = trainer->GetGUID();
    session->HandleQuestGiverChooseReward(turnIn);
    Require(player.GetQuestRewardStatus(route.Intro) && player.CanTakeQuest(weapon, false), "The actual Orgrimmar trainer could not turn in the introduction");
    if (baseline)
    {
        Require(!trainer->hasQuest(route.Weapon) && !player.GetNextQuest(trainer->GetGUID(), sQuestDataStore->GetQuestTemplate(route.Intro)),
            "The baseline must lack the class weapon offer");
        std::cout << "EXPECTED_BROKEN completed " << route.Intro << " at " << route.Trainer << " with no offer for " << route.Weapon << '\n';
        return;
    }
    Require(trainer->hasQuest(route.Weapon) && player.GetNextQuest(trainer->GetGUID(), sQuestDataStore->GetQuestTemplate(route.Intro)) == weapon,
        "Returning the introduction did not admit the original next-quest window");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "A wrong class accepted the original weapon quest");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.RequiredClass);
    player.SetRace(RACE_HUMAN);
    Require(!player.CanTakeQuest(weapon, false), "A wrong faction could take the original Horde weapon quest");
    player.SetRace(RACE_ORC);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(weapon, false),
        "The required class could not accept the next quest or bypassed the Shadowfang Keep supplies");
    std::cout << "PASS native " << route.Intro << " hand-in, " << route.Trainer << " follow-up " << route.Weapon
        << " offer and acceptance, class and predecessor gates, and real objective requirements\n";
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
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private trainer fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadRoutes();
        for (auto route : Routes)
            Check(route, sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.Baseline", false));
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
