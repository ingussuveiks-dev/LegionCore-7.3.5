#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"

namespace
{
constexpr uint32 Soup = 1204;
constexpr uint32 Bugs = 1258;
constexpr uint32 Morgan = 4794;
constexpr ObjectGuid::LowType MorganSpawn = 150331;

void LoadQuests()
{
    auto rows = WorldDatabase.Query(
#include "NativeMorganStern.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Both original Morgan Stern quests are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Bugs + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(1204,1258) ORDER BY QuestID");
    Require(objectives && objectives->GetRowCount() == 2, "Both ingredient objectives are required");
    for (auto [questId, ingredient, count] : {std::tuple{Soup, 5883u, 8}, {Bugs, 5938u, 12}})
    {
        auto row = objectives->Fetch();
        Require(row[1].GetUInt32() == questId && row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM &&
            row[4].GetUInt32() == ingredient && row[5].GetInt32() == count, "The original ingredient amount changed");
        indexed[questId]->LoadQuestObjective(row);
        indexed[questId]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        objectives->NextRow();
    }
    auto addons = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(1204,1258) ORDER BY ID");
    Require(addons && addons->GetRowCount() == 2 && !addons->Fetch()[1].GetInt32(), "The obsolete Morgan breadcrumb still blocks the first offer");
    addons->NextRow();
    Require(addons->Fetch()[1].GetUInt32() == Soup, "The active predecessor for ... and Bugs changed");
    indexed[Bugs]->prevQuests.push_back(addons->Fetch()[1].GetInt32());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=150331 OR "
        "(map=1 AND zoneId=15 AND id IN(4397,44390))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(1204,1258)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(1204,1258)");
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
    auto const original = loot;
    loot += " WHERE Entry IN(4397,44390) AND Reference=0";
    auto count = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(count > 2, "The original turtle and crab loot did not load");
}

void CheckChain()
{
    auto spawn = sObjectMgr->GetCreatureData(MorganSpawn);
    Require(spawn && spawn->id == Morgan && spawn->mapid == 1, "Morgan's actual Theramore placement is missing");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Morgan Stern native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 1204, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Morgan, MorganSpawn));
    Require(giver && giver->hasQuest(Soup) && giver->hasInvolvedQuest(Soup) && giver->hasQuest(Bugs) && giver->hasInvolvedQuest(Bugs),
        "Morgan must offer and receive both quests");
    auto move = [&](WorldObject const& target)
    {
        map.PlayerRelocation(&player, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
    };
    auto accept = [&](uint32 questId)
    {
        move(*giver);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = questId;
        packet.QuestGiverGUID = giver->GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    accept(Bugs);
    Require(player.GetQuestStatus(Bugs) == QUEST_STATUS_NONE, "Morgan offered the crab quest before the turtle quest");
    for (auto [questId, enemy, ingredient, needed] : {std::tuple{Soup, 4397u, 5883u, 8u}, {Bugs, 44390u, 5938u, 12u}})
    {
        accept(questId);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "Morgan's ordinary quest-accept packet was rejected");
        auto placements = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid", enemy);
        Require(placements && placements->GetRowCount() >= needed, "Not enough original ingredient sources");
        bool abandoned = false;
        bool testPet = true;
        do
        {
            auto guid = placements->Fetch()[0].GetUInt32();
            auto enemySpawn = sObjectMgr->GetCreatureData(guid);
            map.LoadGrid(enemySpawn->posX, enemySpawn->posY);
            auto victim = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, enemy, guid));
            Require(victim && victim->IsAlive(), "Original ingredient creature failed to spawn");
            move(*victim);
            victim->LowerPlayerDamageReq(uint32(victim->GetMaxHealth()));
            victim->SetLootRecipient(&player);
            if (testPet)
            {
                LootPet pet(player, map);
                pet.setFaction(player.getFaction());
                pet.Kill(victim, false);
                testPet = false;
            }
            else
                player.Kill(victim, false);
            Tick(player, 1000);
            if (victim->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE))
            {
                WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
                open.Unit = victim->GetGUID();
                session->HandleLootUnit(open);
                WorldPackets::Loot::LootResponse response;
                victim->loot.BuildLootResponse(response, &player, ALL_PERMISSION);
                for (auto const& item : response.Items)
                    if (item.Loot.ItemID == ingredient)
                    {
                        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                        take.Loot.push_back({victim->loot.GetGUID(), item.LootListID});
                        session->HandleAutostoreLootItemOpcode(take);
                    }
                WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
                close.Unit = victim->GetGUID();
                session->HandleLootRelease(close);
            }
            if (!abandoned && player.GetItemCount(ingredient))
            {
                WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
                abandon.Entry = player.FindQuestSlot(questId);
                session->HandleQuestLogRemoveQuest(abandon);
                Require(!player.GetItemCount(ingredient), "The gathered ingredient remained after abandoning");
                accept(questId);
                abandoned = true;
            }
        } while (player.GetItemCount(ingredient) < needed && placements->NextRow());
        auto quest = sQuestDataStore->GetQuestTemplate(questId);
        Require(abandoned && player.GetItemCount(ingredient) == needed && player.CanRewardQuest(quest, false),
            "Native ingredient loot did not finish the quest after reaccepting");
        move(*giver);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = questId;
        reward.QuestGiverGUID = giver->GetGUID();
        if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto choice : *choices)
                if (player.CanSelectQuestPackageItem(choice))
                {
                    reward.ItemChoiceID = choice->ItemID;
                    break;
                }
        if (!reward.ItemChoiceID)
            if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
                reward.ItemChoiceID = fallback->front()->ItemID;
        session->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(questId) && !player.GetItemCount(ingredient), "Morgan's normal reward did not consume the ingredients");
        std::cout << "PASS Morgan Stern quest " << questId << ", native loot, abandon/reaccept and reward\n";
    }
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Morgan Stern fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadQuests();
        CheckChain();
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
