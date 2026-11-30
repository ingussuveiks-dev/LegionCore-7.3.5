#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectModel.h"
#include "QuestPackets.h"

namespace
{
struct Collection
{
    uint32 Quest;
    uint32 Item;
    uint32 Amount;
    uint32 LootId;
    uint32 LockId;
    uint32 StartActor;
    ObjectGuid::LowType StartSpawn;
    uint32 EndObject;
    uint32 PreviousQuest;
    uint32 MapId;
    Races Race;
    std::vector<uint32> Objects;
    uint32 NextQuest = 0;
    bool GatheringNode = false;
    ObjectGuid::LowType DeliveryReceiverSpawn = 0;
};

Collection const Collections[] = {
    {24941, 51957, 15, 27894, 43, 38620, 92635, 202335, 0, 1, RACE_HUMAN, {202320, 202321, 202322, 202323, 202324, 202325}},
    {25767, 55971, 8, 29585, 1691, 40900, 142513, 0, 0, 1, RACE_HUMAN, {203214, 203215, 203216}},
    {26062, 56795, 8, 178104, 99, 3995, 143398, 0, 26061, 1, RACE_ORC, {178104, 178105, 178106}, 26067},
    {28325, 63432, 8, 35870, 43, 2391, 130315, 0, 0, 0, RACE_ORC, {207089, 207090}},
    {27189, 33112, 9, 22355, 259, 23843, 150518, 0, 27188, 1, RACE_HUMAN, {186423}, 27190, true},
    {27413, 33175, 8, 22367, 259, 23570, 150491, 0, 0, 1, RACE_ORC, {186463}, 0, true},
    {27348, 33163, 8, 22364, 1691, 23797, 91581, 0, 0, 1, RACE_HUMAN, {186450}, 11208, false, 91351},
    {27348, 33163, 8, 22364, 1691, 23797, 91581, 0, 0, 1, RACE_ORC, {186450}, 11208, false, 91351}
};

std::string Ids(std::vector<uint32> const& ids)
{
    std::string result;
    for (uint32 id : ids)
    {
        if (!result.empty())
            result += ",";
        result += std::to_string(id);
    }
    return result;
}

void LoadInputs()
{
    auto rows = WorldDatabase.Query(
#include "NativeSharedQuestChest.inc"
    );
    Require(rows && rows->GetRowCount() == 12, "The original collection quests and their adjacent steps are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(28326);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    std::set<uint32> loadedQuests;
    for (auto const& collection : Collections)
    {
        if (!loadedQuests.insert(collection.Quest).second)
            continue;
        auto quest = quests[collection.Quest];
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", collection.Quest);
        Require(objectives && objectives->GetRowCount() == 1, "The original collection objective is missing");
        auto row = objectives->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM && row[4].GetUInt32() == collection.Item && row[5].GetUInt32() == collection.Amount,
            "The actual required item or amount changed");
        quest->LoadQuestObjective(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (collection.PreviousQuest)
            quest->prevQuests.push_back(collection.PreviousQuest);
        if (collection.NextQuest)
        {
            auto addon = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", collection.NextQuest);
            Require(addon && addon->Fetch()[0].GetUInt32() == collection.Quest, "The actual follow-up does not point back to this collection");
            quests[collection.NextQuest]->prevQuests.push_back(addon->Fetch()[0].GetInt32());
        }
    }
    auto delivery = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=11208");
    Require(delivery && delivery->GetRowCount() == 1 && delivery->Fetch()[4].GetUInt32() == 33163 && delivery->Fetch()[5].GetUInt32() == 1,
        "The original delivery must require one issued crate");
    quests[11208]->LoadQuestObjective(delivery->Fetch());
    quests[11208]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(91581,91351,92635,142513,143398,130315,150491,150518)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=24941");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11208,24941,25767,26062,26067,27189,27190,27348,27413,28325)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(11208,25767,26062,27189,27348,27413,28325)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    auto& lootTable = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootTable;
    lootTable += " WHERE Entry IN(22355,22364,22367,27894,29585,178104,35870)";
    auto loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootTable = original;
    Require(loaded >= 4, "The original shared loot entries were not loaded");
    sQuestDataStore->LoadGameObjectForQuests();
}

class PlacedObject : public GameObject
{
public:
    PlacedObject(Map& map, Field* row)
    {
        m_DBTableGuid = row[0].GetUInt32();
        Position position{row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat(), row[5].GetFloat()};
        G3D::Quat rotation{row[6].GetFloat(), row[7].GetFloat(), row[8].GetFloat(), row[9].GetFloat()};
        auto entry = row[1].GetUInt32();
        map.LoadGrid(position.GetPositionX(), position.GetPositionY());
        Require(Create(m_DBTableGuid, entry, &map, 1, position, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the original object placement");
        Update(10000);
    }

    ~PlacedObject()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void Relocate(LootPlayer& player, WorldObject const& object)
{
    player.GetMap()->PlayerRelocation(&player, object.GetPositionX(), object.GetPositionY(), object.GetPositionZ(), object.GetOrientation());
}

uint32 OpenSpell(uint32 lockId)
{
    auto lock = sLockStore.LookupEntry(lockId);
    Require(lock, "The original lock is missing from the 26972 catalog");
    for (uint32 spell : {3365, 6478, 8386})
    {
        auto info = sSpellMgr->GetSpellInfo(spell);
        auto effect = info ? info->GetEffect(EFFECT_0) : nullptr;
        if (!effect || effect->Effect != SPELL_EFFECT_OPEN_LOCK)
            continue;
        for (uint8 i = 0; i < 8; ++i)
            if (lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == effect->MiscValue && lock->Skill[i] == 0)
                return spell;
    }
    for (uint8 i = 0; i < 8; ++i)
        std::cout << "LOCK " << lockId << " type=" << unsigned(lock->Type[i]) << " index=" << lock->Index[i] << " skill=" << lock->Skill[i] << '\n';
    throw std::runtime_error("No matching normal open spell for shared lock " + std::to_string(lockId));
}

void Check(Collection const& collection)
{
    auto spawn = sObjectMgr->GetCreatureData(collection.StartSpawn);
    Require(spawn && spawn->mapid == collection.MapId && spawn->id == collection.StartActor, "The original quest starter is missing");
    Map map(collection.MapId, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Shared quest chest test", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, collection.StartSpawn, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetLevel(collection.GatheringNode || collection.DeliveryReceiverSpawn ? 40 : 30);
    player.SetRace(collection.Race);
    player.setFactionForRace(collection.Race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto starter = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(collection.MapId, collection.StartActor, collection.StartSpawn));
    Require(starter && starter->hasQuest(collection.Quest), "The actual starter did not offer the quest");
    auto accept = [&](uint32 questId)
    {
        Relocate(player, *starter);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = questId;
        packet.QuestGiverGUID = starter->GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    if (collection.PreviousQuest)
    {
        accept(collection.Quest);
        Require(player.GetQuestStatus(collection.Quest) == QUEST_STATUS_NONE, "The preceding Stonetalon quest was bypassed");
        player.SetRewardedQuest(collection.PreviousQuest);
    }
    auto locations = WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM (SELECT g.*,ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid) AS occurrence FROM gameobject g "
        "WHERE id IN(%s) AND map=%u AND phaseMask=1) placements ORDER BY occurrence,id", Ids(collection.Objects).c_str(), collection.MapId);
    Require(locations && locations->GetRowCount() > collection.Amount / 3, "Original chest placements are missing");
    for (uint32 entry : collection.Objects)
    {
        auto object = sObjectMgr->GetGameObjectTemplate(entry);
        auto const type = collection.GatheringNode ? GAMEOBJECT_TYPE_GATHERING_NODE : GAMEOBJECT_TYPE_CHEST;
        Require(object && object->type == type && object->GetLootId() == collection.LootId &&
            object->GetLockId() == collection.LockId, "A source does not use its original shared loot table and lock");
    }
    auto spell = OpenSpell(collection.LockId);
    auto gather = [&](PlacedObject& object, bool expectEligible)
    {
        Require(object.ActivateToQuest(&player) == expectEligible, "The object's quest activation disagreed with the accepted quest");
        Relocate(player, object);
        Require(player.CastSpell(&object, spell, false) == SPELL_CAST_OK, "Native opening cast did not start");
        Tick(player, 6000);
        if (player.GetLootGUID() != object.GetGUID())
        {
            Require(!expectEligible, "The eligible player did not open the native loot window");
            return;
        }
        WorldPackets::Loot::LootResponse inventory;
        object.loot.BuildLootResponse(inventory, &player, ALL_PERMISSION);
        for (auto const& item : inventory.Items)
            if (item.Loot.ItemID == collection.Item)
            {
                Require(expectEligible, "Unaccepted quest exposed its quest-only item");
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({object.loot.GetGUID(), item.LootListID});
                session->HandleAutostoreLootItemOpcode(take);
            }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = object.GetGUID();
        session->HandleLootRelease(close);
    };

    {
        PlacedObject original(map, locations->Fetch());
        gather(original, false);
        Require(!player.HasItemCount(collection.Item, 1), "The quest-only item was received before accepting");
    }
    if (collection.DeliveryReceiverSpawn)
    {
        accept(collection.NextQuest);
        Require(player.GetQuestStatus(collection.NextQuest) == QUEST_STATUS_NONE, "Moxie offered the delivery before the collection");
    }
    accept(collection.Quest);
    Require(player.GetQuestStatus(collection.Quest) == QUEST_STATUS_INCOMPLETE, "The actual quest accept packet failed");
    auto quest = sQuestDataStore->GetQuestTemplate(collection.Quest);
    if (collection.GatheringNode || collection.DeliveryReceiverSpawn)
    {
        PlacedObject herb(map, locations->Fetch());
        gather(herb, true);
        Require(player.GetItemCount(collection.Item) == 1, "The collection object must yield exactly one quest item");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(collection.Quest);
        session->HandleQuestLogRemoveQuest(abandon);
        Require(!player.GetItemCount(collection.Item) && player.GetQuestStatus(collection.Quest) == QUEST_STATUS_NONE,
            "Abandonment did not remove the collected quest item");
        accept(collection.Quest);
        Require(player.GetQuestStatus(collection.Quest) == QUEST_STATUS_INCOMPLETE, "The quest could not be accepted again");
    }
    std::set<uint32> opened;
    do
    {
        auto row = locations->Fetch();
        if (player.HasItemCount(collection.Item, collection.Amount))
            break;
        PlacedObject chest(map, row);
        Require(!player.CanRewardQuest(quest, false), "The quest could reward early");
        gather(chest, true);
        opened.insert(chest.GetEntry());
    } while (locations->NextRow());
    Require(player.HasItemCount(collection.Item, collection.Amount) && player.CanRewardQuest(quest, false),
        "Actual chest looting did not collect the required items");

    auto reward = [&](WorldObject const& receiver, uint32 questId)
    {
        Relocate(player, receiver);
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = questId;
        packet.QuestGiverGUID = receiver.GetGUID();
        packet.ItemChoiceID = 0;
        session->HandleQuestGiverChooseReward(packet);
    };
    if (collection.EndObject)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=%u", collection.EndObject, collection.MapId);
        Require(row && row->GetRowCount() == 1, "Paxton's actual cannon placement is missing");
        PlacedObject cannon(map, row->Fetch());
        Require(cannon.hasInvolvedQuest(collection.Quest), "The actual cannon could not receive the quest");
        reward(cannon, collection.Quest);
    }
    else
        reward(*starter, collection.Quest);
    Require(player.GetQuestRewardStatus(collection.Quest) && !player.GetItemCount(collection.Item), "The normal receiver did not reward the quest and consume its supplies");
    if (collection.NextQuest)
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(collection.NextQuest), false), "The next quest did not unlock");
    if (collection.DeliveryReceiverSpawn)
    {
        accept(collection.NextQuest);
        Require(player.GetItemCount(collection.Item) == 1 && player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(collection.NextQuest), false),
            "Moxie did not issue one new crate for delivery");
        auto spawn = sObjectMgr->GetCreatureData(collection.DeliveryReceiverSpawn);
        Require(spawn && spawn->mapid == collection.MapId, "The original delivery receiver is missing");
        map.LoadGrid(spawn->posX, spawn->posY);
        auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(collection.MapId, spawn->id, collection.DeliveryReceiverSpawn));
        Require(receiver && receiver->hasInvolvedQuest(collection.NextQuest), "Drazzit cannot receive the delivery");
        reward(*receiver, collection.NextQuest);
        Require(player.GetQuestRewardStatus(collection.NextQuest) && !player.GetItemCount(collection.Item),
            "Drazzit did not accept the delivery and consume its crate");
    }
    std::cout << "PASS shared chest " << collection.Quest << ", actual lock " << collection.LockId << " via " << spell
        << ", " << collection.Amount << " quest items, " << opened.size() << " original object entries used and native reward\n";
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
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private collection fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadInputs();
        for (auto const& collection : Collections)
            Check(collection);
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
