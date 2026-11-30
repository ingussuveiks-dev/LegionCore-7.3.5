#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"

namespace
{
constexpr uint32 Fiona = 45417;
constexpr uint32 Tarenar = 45729;
constexpr uint32 BlindFury = 27524;
constexpr uint32 Guardians = 27525;
constexpr uint32 Missive = 27551;
constexpr uint32 GidwinRescue = 27526;
constexpr uint32 Placements[][2] = {{Fiona,125444}, {Tarenar,25190041}, {45867,126095}, {45868,126102}};

void LoadFury()
{
    auto quests = WorldDatabase.Query(
#include "NativePlaguewoodTarenar.inc"
    );
    Require(quests && quests->GetRowCount() == 5, "The original Plaguewood quest progression is required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Missive + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        if (quest->Id == 27522)
            continue;
        auto previous = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (previous && previous->Fetch()[0].GetUInt32())
            quest->prevQuests.push_back(previous->Fetch()[0].GetInt32());
    } while (quests->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=27525 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Two actual guardians are required");
    for (uint32 enemy : {45867,45868})
    {
        auto row = objectives->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER && row[4].GetUInt32() == enemy && row[5].GetUInt32() == 1,
            "The original guardian objective changed");
        indexed[Guardians]->LoadQuestObjective(row);
        objectives->NextRow();
    }
    indexed[Guardians]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(125444,25190041,126095,126102)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27524,27525,27526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27524,27525,27526,27551)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const ordinary = loot;
    loot += " WHERE Entry IN(45867,45868)";
    auto loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = ordinary;
    Require(loaded >= 2, "The ordinary loot for the two guardians is required");
}

void CheckFury(uint8 race)
{
    auto origin = sObjectMgr->GetCreatureData(Placements[0][1]);
    Require(origin && origin->id == Fiona, "Fiona's original placement is required");
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Plaguewood native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 2752400 + race, {origin->posX, origin->posY, origin->posZ, origin->orientation});
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(39);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto move = [&](Position const& destination)
    {
        map.PlayerRelocation(&player, destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), destination.GetOrientation());
    };
    auto at = [&](uint32 index)
    {
        auto [entry, guid] = Placements[index];
        auto record = sObjectMgr->GetCreatureData(guid);
        Require(record && record->id == entry && record->mapid == 0, "Original quest actor placement missing");
        move({record->posX,record->posY,record->posZ,record->orientation});
        map.LoadGrid(record->posX, record->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
        Require(actor && actor->IsAlive(), "The quest actor's placed spawn is not alive");
        return actor;
    };
    auto accept = [&](uint32 quest, Creature& giver)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestID = quest;
        request.QuestGiverGUID = giver.GetGUID();
        session->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [&](uint32 questId, Creature& receiver)
    {
        WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        request.QuestID = questId;
        request.QuestGiverGUID = receiver.GetGUID();
        auto quest = sQuestDataStore->GetQuestTemplate(questId);
        if (quest->m_rewChoiceItemsCount)
            request.ItemChoiceID = quest->RewardChoiceItemId[0];
        if (!request.ItemChoiceID)
            if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
                for (auto item : *choices)
                    if (player.CanSelectQuestPackageItem(item))
                    {
                        request.ItemChoiceID = item->ItemID;
                        break;
                    }
        if (!request.ItemChoiceID)
            if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
                request.ItemChoiceID = fallback->front()->ItemID;
        session->HandleQuestGiverChooseReward(request);
    };
    auto fiona = at(0);
    Require(fiona->hasQuest(BlindFury), "Fiona's original offer was lost");
    accept(BlindFury, *fiona);
    Require(player.GetQuestStatus(BlindFury) == QUEST_STATUS_NONE, "The original prerequisite was bypassed");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(27522);
    accept(BlindFury, *fiona);
    Require(player.GetQuestStatus(BlindFury) == QUEST_STATUS_COMPLETE && !fiona->hasInvolvedQuest(BlindFury),
        "The original delivery must require actual Tarenar turn-in");
    auto receiver = at(1);
    Require(receiver->GetAreaId() == 2277 && receiver->hasInvolvedQuest(BlindFury) &&
        receiver->hasQuest(Guardians) && receiver->hasInvolvedQuest(Missive) && receiver->hasQuest(GidwinRescue),
        "Tarenar lost a Plaguewood quest relation");
    float const floor = receiver->GetHeight(receiver->GetPositionX(), receiver->GetPositionY(), receiver->GetPositionZ() + 1.0f, true, 6.0f);
    Require(std::abs(floor - receiver->GetPositionZ()) < 0.1f, "Tarenar is not on the original POI's ground");
    reward(BlindFury, *receiver);
    Require(player.GetQuestRewardStatus(BlindFury), "Tarenar could not receive Blind Fury");
    accept(Guardians, *receiver);
    Require(player.GetQuestStatus(Guardians) == QUEST_STATUS_INCOMPLETE, "Tarenar did not offer his guardian quest");
    for (uint32 index : {2,3})
    {
        auto enemy = at(index);
        enemy->LowerPlayerDamageReq(uint32(enemy->GetMaxHealth()));
        enemy->SetLootRecipient(&player);
        if (index == 2)
        {
            LootPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.Kill(enemy, false);
        }
        else
            player.Kill(enemy, false);
        Tick(player, 1000);
        Require(!enemy->IsAlive() && player.GetQuestObjectiveData(Guardians, enemy->GetEntry()) == 1,
            "A real guardian death failed native credit");
        Require(player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(Guardians), false) == (index == 3),
            "Guardians can reward only after both deaths");
    }
    move(receiver->GetPosition());
    reward(Guardians, *receiver);
    Require(player.GetQuestRewardStatus(Guardians) && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(GidwinRescue), false),
        "The guardian reward or the separate Baroness's Missive gate was lost");
    std::cout << "PASS Plaguewood race=" << unsigned(race) << " Fiona to Tarenar, original guardians, owner/pet credit and both rewards\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Plaguewood fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Creature>::SetSize(Placements[1][1] + 1);
        GameTime::UpdateGameTimers();
        LoadFury();
        CheckFury(RACE_HUMAN);
        CheckFury(RACE_ORC);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
