#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

namespace
{
struct Introduction
{
    uint32 Quest;
    uint32 Next;
    uint32 StarterSpawn;
    uint32 ReceiverSpawn;
    uint8 Race;
    Classes Class;
    uint8 Level = 30;
};

constexpr Introduction Introductions[] = {
    {27281, 27365, 94427, 264873, RACE_TAUREN, CLASS_WARRIOR},
    {27281, 27365, 134964, 264873, RACE_UNDEAD_PLAYER, CLASS_WARRIOR},
    {27298, 27434, 11541, 264543, RACE_BLOODELF, CLASS_PALADIN},
    {27298, 27434, 94409, 264543, RACE_BLOODELF, CLASS_PALADIN},
    {27304, 27403, 94409, 264126, RACE_TAUREN, CLASS_PALADIN},
    {28290, 28457, 94427, 264873, RACE_TAUREN, CLASS_WARRIOR, 50},
    {28290, 28457, 134964, 264873, RACE_UNDEAD_PLAYER, CLASS_WARRIOR, 50},
    {28302, 28466, 94409, 264126, RACE_TAUREN, CLASS_PALADIN, 50},
    {28303, 28473, 11541, 264543, RACE_BLOODELF, CLASS_PALADIN, 50},
    {28303, 28473, 94409, 264543, RACE_BLOODELF, CLASS_PALADIN, 50},
    {28299, 28459, 135789, 264108, RACE_UNDEAD_PLAYER, CLASS_WARLOCK, 50},
    {28299, 28459, 11511, 264108, RACE_BLOODELF, CLASS_WARLOCK, 50},
    {28299, 28459, 94456, 264108, RACE_TROLL, CLASS_WARLOCK, 50},
    {28301, 28465, 94454, 264799, RACE_TROLL, CLASS_SHAMAN, 50},
};

void LoadIntroductions()
{
    auto quests = WorldDatabase.Query(
#include "NativeHordeClassIntroductions.inc"
    );
    Require(quests && quests->GetRowCount() == 16, "Original class introductions and continuations must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28474);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,"
            "RequiredMaxRepFaction,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original introduction gates missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
            do
            {
                auto fields = objectives->Fetch();
                quest->LoadQuestObjective(fields);
                switch (fields[2].GetUInt8())
                {
                    case QUEST_OBJECTIVE_ITEM:
                        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
                        break;
                    case QUEST_OBJECTIVE_MONSTER:
                        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
                        break;
                }
            } while (objectives->NextRow());
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(94427,134964,11541,94409,264873,264543,264126,351336,135789,11511,94456,94454,264108,351284,264799)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27281,27298,27304,27365,27403,27434,28290,28299,28301,28302,28303,28457,28459,28465,28466,28473)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27281,27298,27304,28290,28299,28301,28302,28303,28457,28459,28465,28466,28473)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void CheckIntroduction(Introduction const& route, Map& kalimdor, Map& easternKingdoms, Map& silvermoon)
{
    auto start = sObjectMgr->GetCreatureData(route.StarterSpawn);
    auto finish = sObjectMgr->GetCreatureData(route.ReceiverSpawn);
    Require(start && finish && finish->mapid == 1, "Original class trainer spawns must load");
    Map& city = start->mapid == 530 ? silvermoon : (start->mapid == 0 ? easternKingdoms : kalimdor);
    Position sourceLocation(start->posX, start->posY, start->posZ, start->orientation);
    auto session = new WorldSession(0, "Horde class introduction probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, city, route.StarterSpawn, sourceLocation);
    player.SetLevel(route.Level);
    player.SetRace(route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.Class);
    player.setFactionForRace(route.Race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});

    auto starter = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(city.GetId(), start->id, route.StarterSpawn));
    Require(starter && starter->hasQuest(route.Quest), "Original trainer did not offer this introduction");
    kalimdor.LoadGrid(finish->posX, finish->posY);
    auto trainer = kalimdor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, finish->id, route.ReceiverSpawn));
    Require(trainer && trainer->hasInvolvedQuest(route.Quest), "Real introduction receiver is missing");
    auto introduction = sQuestDataStore->GetQuestTemplate(route.Quest);
    auto weapon = sQuestDataStore->GetQuestTemplate(route.Next);
    Require(!player.CanTakeQuest(weapon, false), "Weapon opened before its introduction");

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = starter->GetGUID();
    accept.QuestID = route.Quest;
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Wrong class accepted an introduction");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.Class);
    player.SetRace(RACE_HUMAN);
    Require(!player.CanTakeQuest(introduction, false), "Wrong faction accepted a Horde introduction");
    player.SetRace(route.Race);
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.CanTakeQuest(weapon, false),
        "Original travel introduction did not enter the log or skipped reward gating");

    PlacePlayer(player, kalimdor, trainer->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = trainer->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.CanTakeQuest(weapon, false), "Actual receiver failed to reward the introduction");
    auto missingFollowUp = "Actual receiver did not offer native follow-up " + std::to_string(route.Next) + " after rewarding introduction " + std::to_string(route.Quest);
    Require(trainer->hasQuest(route.Next) && player.GetNextQuest(trainer->GetGUID(), introduction) == weapon, missingFollowUp.c_str());
    if (route.Level == 50)
    {
        accept.QuestGiverGUID = trainer->GetGUID();
        accept.QuestID = route.Next;
        session->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(route.Next) == QUEST_STATUS_INCOMPLETE && trainer->hasInvolvedQuest(route.Next),
            "The actual follow-up must enter the quest log and retain its receiver");
        if (route.Next == 28465)
            Require(player.GetItemCount(64312) == 1, "Terga must provide the original Totem of Freedom on acceptance");
    }
    std::cout << "PASS " << route.Quest << " from " << start->id << " at " << finish->id << " with follow-up " << route.Next << '\n';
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadIntroductions();
        {
            Map kalimdor(1, 300, 0, DIFFICULTY_NONE);
            Map easternKingdoms(0, 300, 0, DIFFICULTY_NONE);
            Map silvermoon(530, 300, 0, DIFFICULTY_NONE);
            for (auto const& route : Introductions)
                CheckIntroduction(route, kalimdor, easternKingdoms, silvermoon);
        }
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
