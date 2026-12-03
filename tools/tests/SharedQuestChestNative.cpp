#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectModel.h"
#include "QuestPackets.h"
#include "QuestLootChest.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 MotivationQuest = 30466;
constexpr uint32 HistoryQuest = 13034, HistoryPrerequisite = 13426;
constexpr uint32 ForcedLaborQuest = 25509, ForcedLaborPrerequisite = 25291;
constexpr uint32 EggQuest = 29988, EggPrerequisite = 29987, EggFollowup = 29989;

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
    bool VerifyAbandonment = false;
    uint32 PlayerLevel = 40;
};

Collection const Collections[] = {
    {9442, 23753, 1, 18443, 259, 17123, 13386, 0, 9441, 530, RACE_ORC, {181680}, 9447, true, 0, true, 60},
    {11716, 34974, 10, 23169, 259, 25381, 74429, 0, 0, 571, RACE_ORC, {187902}, 11717, true, 0, true, 60},
    {12514, 38326, 10, 24301, 259, 28062, 55238, 0, 12510, 571, RACE_ORC, {190399}, 0, true, 0, true, 66},
    {24941, 51957, 15, 27894, 43, 38620, 92635, 202335, 0, 1, RACE_HUMAN, {202320, 202321, 202322, 202323, 202324, 202325}},
    {25515, 54809, 10, 202956, 1691, 40475, 140228, 0, 25504, 1, RACE_HUMAN,
        {202956, 202957, 202958, 202959, 202960, 202961}, 25532, false, 0, true},
    {25516, 54809, 10, 202956, 1691, 40487, 140314, 0, 25505, 1, RACE_ORC,
        {202956, 202957, 202958, 202959, 202960, 202961}, 25533, false, 0, true},
    {25767, 55971, 8, 29585, 1691, 40900, 142513, 0, 0, 1, RACE_HUMAN, {203214, 203215, 203216}},
    {26062, 56795, 8, 178104, 99, 3995, 143398, 0, 26061, 1, RACE_ORC, {178104, 178105, 178106}, 26067},
    {28325, 63432, 8, 35870, 43, 2391, 130315, 0, 0, 0, RACE_ORC, {207089, 207090}},
    {27189, 33112, 9, 22355, 259, 23843, 150518, 0, 27188, 1, RACE_HUMAN, {186423}, 27190, true},
    {27413, 33175, 8, 22367, 259, 23570, 150491, 0, 0, 1, RACE_ORC, {186463}, 0, true},
    {27348, 33163, 8, 22364, 1691, 23797, 91581, 0, 0, 1, RACE_HUMAN, {186450}, 11208, false, 91351},
    {27348, 33163, 8, 22364, 1691, 23797, 91581, 0, 0, 1, RACE_ORC, {186450}, 11208, false, 91351},
    {29756, 75214, 10, 40481, 259, 55614, 372223, 0, 0, 870, RACE_ORC, {209825}, 0, true, 0, true, 80}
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
    Require(rows && rows->GetRowCount() == 33, "The original collection quests and their adjacent steps are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(MotivationQuest + 1);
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
    auto plague = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26934");
    Require(plague && plague->GetRowCount() == 1 && plague->Fetch()[4].GetUInt32() == 60679 && plague->Fetch()[5].GetUInt32() == 20,
        "Latent Disease must require 20 Plague Tangles");
    quests[26934]->LoadQuestObjective(plague->Fetch());
    quests[26934]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    auto plagueNext = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=26978");
    Require(plagueNext && plagueNext->Fetch()[0].GetUInt32() == 26934, "Who Needs Cauldrons must follow Latent Disease");
    quests[26978]->prevQuests.push_back(plagueNext->Fetch()[0].GetInt32());

    auto motivation = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=30466 ORDER BY StorageIndex");
    Require(motivation && motivation->GetRowCount() == 2, "Sufficient Motivation must have its original credit and bucket objectives");
    do { quests[MotivationQuest]->LoadQuestObjective(motivation->Fetch()); } while (motivation->NextRow());
    auto motivationAddon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=30466");
    Require(bool(motivationAddon), "The original Sufficient Motivation add-on is required");
    quests[MotivationQuest]->LoadQuestTemplateAddon(motivationAddon->Fetch());
    quests[MotivationQuest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER | QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    auto history = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=13034 ORDER BY StorageIndex");
    Require(history && history->GetRowCount() == 3, "The Witness and the Hero must require the three original scrolls");
    do { quests[HistoryQuest]->LoadQuestObjective(history->Fetch()); } while (history->NextRow());
    auto historyPrior = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=13034");
    Require(historyPrior && historyPrior->Fetch()[0].GetUInt32() == HistoryPrerequisite, "The quest must follow Xarantaur's original introduction");
    quests[HistoryQuest]->prevQuests.push_back(historyPrior->Fetch()[0].GetInt32());
    quests[HistoryQuest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    auto forcedLabor = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=25509");
    Require(forcedLabor && forcedLabor->GetRowCount() == 1, "Forced Labor must retain the original lodestone objective");
    quests[ForcedLaborQuest]->LoadQuestObjective(forcedLabor->Fetch());
    auto laborAddon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=25509");
    Require(laborAddon && laborAddon->Fetch()[4].GetInt32() == ForcedLaborPrerequisite, "Forced Labor must follow the actual Hyjal prerequisite");
    quests[ForcedLaborQuest]->LoadQuestTemplateAddon(laborAddon->Fetch());
    quests[ForcedLaborQuest]->prevQuests.push_back(ForcedLaborPrerequisite);
    quests[ForcedLaborQuest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(13386,74429,55238,56687,91581,91351,92635,136177,140228,140314,142513,143398,130315,147847,150491,150518,254650,372223) UNION ALL "
        "SELECT * FROM legion_world.creature WHERE id=59296 AND map=870 AND phaseMask=1 UNION ALL "
        "SELECT * FROM legion_world.creature WHERE id=1815 AND map=0 AND zoneId=28 AND phaseMask=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=24941");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(9442,9447,11208,11716,11717,12514,13034,24941,25509,25515,25516,25532,25533,25767,26062,26067,26934,26978,27189,27190,27348,27413,28325,29756,30466)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(9442,11208,11716,12514,13034,25509,25515,25516,25767,26062,26934,27189,27348,27413,28325,29756,30466)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(1815,59296,59740)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(13,17) AND SourceEntry=113949");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(59296,59740)");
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
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& lootTable = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootTable;
    lootTable += " WHERE Entry IN(18443,22355,22364,22367,23169,24301,27894,29585,31797,35870,40481,41426,178104,202956)";
    auto loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootTable = original;
    Require(loaded >= 4, "The original shared loot entries were not loaded");
    auto& bearLoot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const originalBearLoot = bearLoot;
    bearLoot += " WHERE Entry=1815";
    auto bearLootCount = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    bearLoot = originalBearLoot;
    Require(bearLootCount > 0, "The bear's regular loot must also be loaded");
    sQuestDataStore->LoadGameObjectForQuests();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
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

    void CheckGatheringPresentation(Player& player, bool available) const
    {
        ByteBuffer update;
        BuildValuesUpdate(UPDATETYPE_VALUES, &update, &player);
        uint8 blocks;
        update >> blocks;
        std::vector<uint32> masks(blocks);
        for (auto& mask : masks)
            update >> mask;
        uint32 dynamicFlags = 0;
        uint32 objectFlags = 0;
        bool sentDynamicFlags = false;
        bool sentObjectFlags = false;
        for (uint16 field = 0; field <= GAMEOBJECT_FIELD_FLAGS; ++field)
        {
            if (field / 32 >= masks.size() || !(masks[field / 32] & (uint32(1) << (field % 32))))
                continue;
            uint32 value;
            update >> value;
            if (field == OBJECT_FIELD_DYNAMIC_FLAGS)
            {
                dynamicFlags = value;
                sentDynamicFlags = true;
            }
            if (field == GAMEOBJECT_FIELD_FLAGS)
            {
                objectFlags = value;
                sentObjectFlags = true;
            }
        }
        uint32 const questFlags = GO_DYNFLAG_LO_ACTIVATE | GO_DYNFLAG_LO_SPARKLE;
        Require(sentDynamicFlags && sentObjectFlags &&
            (dynamicFlags & questFlags) == (available ? questFlags : 0) &&
            bool(objectFlags & GO_FLAG_NOT_SELECTABLE) == !available,
            "The native object update did not send the proper quest activation, sparkle and selection flags");
    }
};

void Relocate(LootPlayer& player, WorldObject const& object)
{
    player.GetMap()->PlayerRelocation(&player, object.GetPositionX(), object.GetPositionY(), object.GetPositionZ(), object.GetOrientation());
}

void ChooseCollectionReward(LootPlayer& player, WorldSession& session, WorldObject const& receiver, Quest const& quest)
{
    Relocate(player, receiver);
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = quest.GetQuestId();
    packet.QuestGiverGUID = receiver.GetGUID();
    if (quest.m_rewChoiceItemsCount)
        packet.ItemChoiceID = quest.RewardChoiceItemId[0];
    else if (auto choices = sDB2Manager.GetQuestPackageItems(quest.PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                packet.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!packet.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest.PackageID); fallback && !fallback->empty())
            packet.ItemChoiceID = fallback->front()->ItemID;
    session.HandleQuestGiverChooseReward(packet);
}

uint32 OpenSpell(uint32 lockId)
{
    auto lock = sLockStore.LookupEntry(lockId);
    Require(lock, "The original lock is missing from the 26972 catalog");
    for (uint8 i = 0; i < 8; ++i)
    {
        if (lock->Type[i] != LOCK_KEY_SPELL)
            continue;
        auto info = sSpellMgr->GetSpellInfo(lock->Index[i]);
        auto effect = info ? info->GetEffect(EFFECT_0) : nullptr;
        if (effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK)
            return info->Id;
    }
    for (uint32 spell : {3365, 6247, 6478, 8386})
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

void CheckTasteForEggs(bool baseline)
{
    constexpr uint32 Pandaria = 870, Giver = 56714, Spawn = 243421;
    struct EggSource
    {
        uint32 Object;
        uint32 Item;
        uint32 Count;
        uint32 Lock;
        uint32 Loot;
    };
    EggSource const sources[] = {
        {209953, 76501, 10, 1995, 40536},
        {209954, 76503, 4, 1994, 40537},
        {209955, 76516, 1, 43, 40538},
        {210520, 76503, 1, 1994, 40537}
    };
    auto questsSql = WorldDatabase.Query(
#include "NativeSharedQuestChest.inc"
    );
    Require(questsSql && questsSql->GetRowCount() == 3, "The three original Bruised Paw quests are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(EggFollowup + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(questsSql->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (questsSql->NextRow());
    auto quest = quests[EggQuest];
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=29988 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 3, "Expected the three original egg objectives");
    do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
    for (uint32 id : {EggQuest, EggFollowup})
    {
        auto predecessor = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", id);
        Require(predecessor && predecessor->Fetch()[0].GetUInt32() == id - 1, "The original egg quest chain changed");
        quests[id]->prevQuests.push_back(id - 1);
    }
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=243421");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (29988,29989)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=29988");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& lootTable = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootTable;
    lootTable += " WHERE Entry IN (40536,40537,40538)";
    auto const loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootTable = original;
    Require(loaded == (baseline ? 1 : 3), "Egg loot table differs from the selected control");

    auto position = sObjectMgr->GetCreatureData(Spawn);
    Require(position && position->mapid == Pandaria && position->id == Giver, "The original Master Bruised Paw placement is missing");
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Egg collection native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, EggQuest, {position->posX, position->posY, position->posZ, position->orientation});
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Giver, Spawn));
    Require(giver && giver->hasQuest(EggQuest) && giver->hasInvolvedQuest(EggQuest), "Master Bruised Paw must offer and receive the quest");
    auto accept = [&]
    {
        Relocate(player, *giver);
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestID = EggQuest;
        request.QuestGiverGUID = giver->GetGUID();
        session->HandleQuestGiverAcceptQuest(request);
    };
    auto gather = [&](EggSource const& source, bool available, uint32 limit)
    {
        auto object = sObjectMgr->GetGameObjectTemplate(source.Object);
        bool const missing = baseline && source.Item != 76516 && source.Object != 210520;
        Require(object && object->type == GAMEOBJECT_TYPE_CHEST && object->GetLockId() == source.Lock &&
            object->GetLootId() == (missing ? 0 : source.Loot), "Egg chest lock or loot key changed");
        auto rows = WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=870 AND phaseMask=1 ORDER BY guid LIMIT %u", source.Object, limit);
        Require(rows && rows->GetRowCount() == limit, "Original egg placements are missing");
        for (uint32 opened = 0; opened < limit; ++opened, rows->NextRow())
        {
            PlacedObject egg(map, rows->Fetch());
            Relocate(player, egg);
            uint32 const before = player.GetItemCount(source.Item);
            Require(player.CastSpell(&egg, OpenSpell(source.Lock), false) == SPELL_CAST_OK, "Native egg chest opening did not start");
            Tick(player, 6000);
            if (player.GetLootGUID() == egg.GetGUID())
            {
                WorldPackets::Loot::LootResponse response;
                egg.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
                for (auto const& item : response.Items)
                {
                    Require(available && item.Loot.ItemID == source.Item && item.Quantity == 1, "Egg chest exposed unexpected loot");
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.push_back({egg.loot.GetGUID(), item.LootListID});
                    session->HandleAutostoreLootItemOpcode(take);
                }
                WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
                close.Unit = egg.GetGUID();
                session->HandleLootRelease(close);
            }
            Require(player.GetItemCount(source.Item) == before + (available ? 1 : 0), "The actual egg loot packet gave an unexpected count");
        }
    };
    accept();
    Require(player.GetQuestStatus(EggQuest) == QUEST_STATUS_NONE, "Egg quest bypassed its prerequisite");
    gather(sources[0], false, 1);
    player.SetRewardedQuest(EggPrerequisite);
    accept();
    Require(player.GetQuestStatus(EggQuest) == QUEST_STATUS_INCOMPLETE, "The actual egg quest acceptance failed");
    if (baseline)
    {
        gather(sources[0], false, 1);
        gather(sources[1], false, 1);
        gather(sources[2], true, 1);
        gather(sources[3], false, 1);
        Require(!player.CanRewardQuest(quest, false), "Original incomplete loot must block the reward");
        std::cout << "EXPECTED_BROKEN 29988 two missing egg sources prevent completion\n";
        return;
    }
    gather(sources[0], true, 1);
    gather(sources[3], true, 1);
    gather(sources[2], true, 1);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(EggQuest);
    session->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(EggQuest) == QUEST_STATUS_NONE, "The actual egg quest abandonment failed");
    for (auto const& source : sources)
        Require(!player.GetItemCount(source.Item), "Abandonment retained quest-only eggs");
    accept();
    for (size_t i = 0; i < 3; ++i)
    {
        Require(!player.CanRewardQuest(quest, false), "The quest became rewardable before collecting all three egg types");
        gather(sources[i], true, sources[i].Count);
    }
    Require(player.CanRewardQuest(quest, false), "The quest must reward after all three collections");
    Relocate(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = EggQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(EggQuest) && player.CanTakeQuest(quests[EggFollowup], false), "The normal egg turn-in did not unlock Trial of Stone");
    for (auto const& source : sources)
        Require(!player.GetItemCount(source.Item), "The native egg reward retained quest items");
    std::cout << "PASS original egg placements, three locks, abandonment/reacceptance, 10/4/1 loot and native reward\n";
}

void CheckPandariaGathering(bool baseline)
{
    constexpr uint32 Pandaria = 870, GatheringLock = 259;
    constexpr uint32 GinaQuest = 30479, GinaSpawn = 366230, Valley = 5805, Halfhill = 5981;
    struct Route
    {
        uint32 Quest;
        uint32 Item;
        uint32 Amount;
        uint32 Loot;
        uint32 Start;
        uint32 End;
        uint32 Min;
        uint32 Max;
        std::vector<uint32> Nodes;
    };
    Route const routes[] = {
        {29581, 76973, 1, 40747, 207424, 207431, 1, 1, {209987}},
        {30130, 78918, 20, 41153, 369619, 369619, 1, 1, {210209}},
        {30351, 78918, 20, 41153, 243513, 243513, 1, 1, {210209}},
        {GinaQuest, 80231, 1, 41463, 207243, GinaSpawn, 1, 1, {211025}},
        {30790, 81250, 10, 41640, 245702, 245702, 1, 1, {211517, 211518}},
        {30943, 82298, 50, 42013, 240016, 240016, 4, 7, {211684}},
        {31086, 84779, 1, 212902, 237362, 237362, 1, 1, {212902}}
    };
    auto questsSql = WorldDatabase.Query(
#include "NativeSharedQuestChest.inc"
    );
    Require(questsSql && questsSql->GetRowCount() == 8, "Missing original Pandaria gathering quests");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(31087);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(questsSql->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (questsSql->NextRow());
    auto predecessor = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=29581");
    Require(predecessor && predecessor->Fetch()[0].GetUInt32() == 29577, "The Golden Dream prerequisite changed");
    quests[29581]->prevQuests.push_back(29577);
    for (auto const& route : routes)
    {
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", route.Quest);
        Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[2].GetUInt8() == QUEST_OBJECTIVE_ITEM &&
            objective->Fetch()[4].GetUInt32() == route.Item && objective->Fetch()[5].GetUInt32() == route.Amount,
            "A Pandaria gathering objective changed");
        quests[route.Quest]->LoadQuestObjective(objective->Fetch());
        quests[route.Quest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN (207424,207431,369619,243513,207243,245702,240016,237362,366230)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN (29581,30130,30351,30479,30790,30943,31086)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN (29581,30130,30351,30479,30790,30943,31086) AND id<>58814");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=5805 AND entry=1");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& table = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry IN (40747,41153,41463,41640,42013,212902)";
    auto const loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded == (baseline ? 0 : 6), "Gathering loot table differs from the selected control");

    for (auto const& route : routes)
    {
        auto const start = sObjectMgr->GetCreatureData(route.Start);
        Require(start && start->mapid == Pandaria, "Missing original gathering questgiver placement");
        Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
        auto session = new WorldSession(0, "Pandaria gathering native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        LootPlayer player(session, map, route.Quest, {start->posX, start->posY, start->posZ, start->orientation});
        auto const race = route.Quest == 30130 ? RACE_ORC : RACE_HUMAN;
        player.SetRace(race);
        player.setFactionForRace(race);
        player.SetLevel(85);
        player.InitDisplayIds();
        player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player.GetReputationMgr().LoadFromDB({});
        auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, start->id, route.Start));
        Require(giver && giver->hasQuest(route.Quest), "The actual gathering questgiver could not offer the quest");
        auto accept = [&]
        {
            Relocate(player, *giver);
            WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
            request.QuestID = route.Quest;
            request.QuestGiverGUID = giver->GetGUID();
            session->HandleQuestGiverAcceptQuest(request);
        };
        auto placements = WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM (SELECT g.*,ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid) AS occurrence FROM gameobject g "
            "WHERE id IN (%s) AND map=870 AND phaseMask=1) placements ORDER BY occurrence,id", Ids(route.Nodes).c_str());
        Require(placements && placements->GetRowCount() * route.Min >= route.Amount, "Insufficient original gathering placements");
        auto const quest = quests[route.Quest];
        if (route.Quest == 29581)
        {
            accept();
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The Golden Dream bypassed its prerequisite");
            player.SetRewardedQuest(29577);
        }
        {
            PlacedObject node(map, placements->Fetch());
            if (!baseline)
            {
                node.CheckGatheringPresentation(player, false);
                Require(QuestLootChest::IsUnavailable(node, &player), "An unaccepted quest node permitted interaction");
            }
        }
        accept();
        if (player.GetQuestStatus(route.Quest) != QUEST_STATUS_INCOMPLETE)
            throw std::runtime_error("Gathering quest accept failed for " + std::to_string(route.Quest));
        if (baseline)
        {
            Require(!LootTemplates_Gameobject.HaveLootFor(route.Loot) && !player.CanRewardQuest(quest, false),
                "Original missing node loot did not reproduce");
            std::cout << "EXPECTED_BROKEN " << route.Quest << " has an empty gathering loot key " << route.Loot << '\n';
            continue;
        }
        auto gather = [&](PlacedObject& node)
        {
            Require(node.GetGOInfo()->GetLootId() == route.Loot && node.GetGOInfo()->GetLockId() == GatheringLock,
                "The actual node loot key or gathering lock changed");
            uint32 const text = node.GetGOInfo()->gatheringNode.openTextID;
            if (route.Loot == 41153 || route.Loot == 41463 || route.Loot == 42013 || route.Loot == 212902)
                Require(!node.GetGOInfo()->gatheringNode.spell && text == (route.Loot == 41153 ? 42231 : 24982) &&
                    sBroadcastTextStore.LookupEntry(text), "Gathering prompt must use its BroadcastText slot");
            node.CheckGatheringPresentation(player, true);
            Require(!QuestLootChest::IsUnavailable(node, &player), "An accepted gathering quest node denied interaction");
            Relocate(player, node);
            auto const count = player.GetItemCount(route.Item);
            Require(player.CastSpell(&node, OpenSpell(GatheringLock), false) == SPELL_CAST_OK, "Native gathering did not start");
            Tick(player, 6000);
            WorldPackets::Loot::LootResponse response;
            node.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
            Require(player.GetLootGUID() == node.GetGUID() && response.Items.size() == 1 &&
                response.Items.front().Loot.ItemID == route.Item, "The gathering node did not expose its original quest item");
            auto const& item = response.Items.front();
            Require(item.Quantity >= route.Min && item.Quantity <= route.Max, "The node changed its original quest item quantity");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({node.loot.GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(route.Item) == count + item.Quantity, "The native loot request lost the gathering item");
            WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
            close.Unit = node.GetGUID();
            session->HandleLootRelease(close);
        };
        {
            PlacedObject node(map, placements->Fetch());
            gather(node);
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(route.Quest);
            session->HandleQuestLogRemoveQuest(abandon);
            node.CheckGatheringPresentation(player, false);
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE &&
                player.GetItemCount(route.Item) == (route.Loot == 41153 ? 1 : 0), "Abandonment changed the expected gathering inventory");
        }
        accept();
        std::set<uint32> opened;
        do
        {
            PlacedObject node(map, placements->Fetch());
            gather(node);
            opened.insert(node.GetEntry());
        } while (player.GetItemCount(route.Item) < route.Amount && placements->NextRow());
        Require(opened.size() == route.Nodes.size() && player.CanRewardQuest(quest, false), "Original nodes did not satisfy the gathering quest");
        auto end = sObjectMgr->GetCreatureData(route.End);
        Require(end, "Missing original gathering quest receiver data");
        map.LoadGrid(end->posX, end->posY);
        auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, end->id, route.End));
        Require(receiver && receiver->hasInvolvedQuest(route.Quest), "Missing original gathering quest receiver");
        if (route.Quest == GinaQuest)
        {
            Relocate(player, *receiver);
            Require(player.GetZoneId() == Valley && player.GetAreaId() == Halfhill, "Gina must be at the real Halfhill Market");
            player.UpdateZone(Valley, Halfhill);
            player.GetPhaseMgr().Recalculate();
            Require(player.HasPhaseId(6824) && !player.HasPhaseId(6800), "The player must use the original Valley base phase");
            Require(!sPhaseStore.LookupEntry(6800) && receiver->GetPhases().empty(),
                "The native phase loader must omit Gina's legacy phase ID absent from 26972");
            Require(player.InSamePhase(receiver) && player.CanInteractWithQuestGiver(receiver),
                "The actual Halfhill receiver must be available in the base phase");
        }
        ChooseCollectionReward(player, *session, *receiver, *quest);
        Require(player.FindQuestSlot(route.Quest) >= MAX_QUEST_LOG_SIZE && !player.GetItemCount(route.Item),
            "The native gathering turn-in did not remove the quest and items");
        std::cout << "PASS Pandaria gathering " << route.Quest << ", native loot, abandonment and receiver reward\n";
    }
}

void CheckKotaBlend(bool baseline, uint32 fairTrade)
{
    constexpr uint32 QuestId = 30744, NextQuest = 30746, Berry = 81054, Bundle = 80944;
    constexpr uint32 Pandaria = 870, Giver = 60503, Spawn = 213974;
    constexpr uint32 Burrberry = 60679, LairSpawn = 480456, CampSpawn = 369645;
    auto questsSql = WorldDatabase.Query(
#include "NativeSharedQuestChest.inc"
    );
    Require(questsSql && questsSql->GetRowCount() == 2, "Kota Blend and A Fair Trade must both exist");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(NextQuest + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(questsSql->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (questsSql->NextRow());
    for (uint32 id : {QuestId, NextQuest})
    {
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", id);
        Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[2].GetUInt8() == QUEST_OBJECTIVE_ITEM &&
            objective->Fetch()[4].GetUInt32() == (id == QuestId ? Berry : Bundle) &&
            objective->Fetch()[5].GetUInt32() == (id == QuestId ? 100 : 1), "Expected the original berry and bundle objectives");
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(addon && addon->Fetch()[15].GetUInt8() == 1, "The original issued item count must be one");
        quests[id]->LoadQuestObjective(objective->Fetch());
        quests[id]->LoadQuestTemplateAddon(addon->Fetch());
        quests[id]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (id == NextQuest)
        {
            Require(addon->Fetch()[4].GetUInt32() == QuestId, "A Fair Trade must require Kota Blend");
            quests[id]->prevQuests.push_back(QuestId);
        }
    }
    Require(quests[QuestId]->HasFlag(QUEST_FLAGS_AUTOCOMPLETE) != baseline && quests[NextQuest]->IsAutoAccept(),
        "Remote turn-in or next quest flags differ from the selected control");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN (213974,369645,480456)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (30744,30746)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=30746");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& table = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry=41595";
    auto const loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded == 1, "The two original berry objects must share the berry loot entry");

    auto start = sObjectMgr->GetCreatureData(Spawn);
    Require(start && start->id == Giver && start->mapid == Pandaria, "Uncle Keenbean's original placement is missing");
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Kota Blend native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, QuestId, {start->posX, start->posY, start->posZ, start->orientation});
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Giver, Spawn));
    Require(giver && giver->hasQuest(QuestId) && !giver->hasInvolvedQuest(QuestId), "Kota Blend must only start with Uncle Keenbean");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Berry) == 1 && !player.HasItemCount(Bundle),
        "Uncle Keenbean must provide one berry at acceptance");
    WorldPackets::Quest::QuestGiverCompleteQuest complete{WorldPacket(CMSG_QUEST_GIVER_COMPLETE_QUEST)};
    complete.QuestID = QuestId;
    complete.FromScript = true;
    complete.QuestGiverGUID = player.GetGUID();
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = player.GetGUID();
    session->HandleQuestgiverCompleteQuest(complete);
    session->HandleQuestGiverChooseReward(reward);
    Require(!player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Bundle), "The remote packet rewarded an incomplete quest");

    auto placements = WorldDatabase.Query("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM (SELECT g.*,ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid) AS occurrence FROM gameobject g "
        "WHERE id IN (211454,211480) AND map=870 AND phaseMask=1) placements ORDER BY occurrence,id");
    Require(bool(placements), "The original berry bushes and piles are missing");
    std::set<uint32> opened;
    do
    {
        PlacedObject node(map, placements->Fetch());
        auto info = node.GetGOInfo();
        Require(info && info->GetLootId() == 41595, "The placed berry source did not use the original loot key");
        Relocate(player, node);
        Require(player.CastSpell(&node, OpenSpell(info->GetLockId()), false) == SPELL_CAST_OK, "The original berry source did not open");
        Tick(player, 6000);
        if (player.GetLootGUID() != node.GetGUID())
            continue;
        WorldPackets::Loot::LootResponse response;
        node.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& item : response.Items)
        {
            Require(item.Loot.ItemID == Berry && item.Quantity >= 6 && item.Quantity <= 12, "Actual berry source yielded unexpected loot");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({node.loot.GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            opened.insert(node.GetEntry());
        }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = node.GetGUID();
        session->HandleLootRelease(close);
    } while (player.GetItemCount(Berry) < 100 && placements->NextRow());
    uint32 const before = player.GetItemCount(Berry);
    Require(opened.size() == 2 && before >= 100 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The native loot path must collect 100 berries from the original bush and pile");
    session->HandleQuestgiverCompleteQuest(complete);
    session->HandleQuestGiverChooseReward(reward);
    if (baseline)
    {
        Require(!player.GetQuestRewardStatus(QuestId) && player.GetItemCount(Berry) == before && !player.HasItemCount(Bundle),
            "The absent remote turn-in flag must reproduce the incomplete handoff");
        std::cout << "EXPECTED_BROKEN 30744 remains complete after the native remote turn-in request\n";
        return;
    }
    Require(player.GetQuestRewardStatus(QuestId) && player.GetItemCount(Berry) == before - 100,
        "Native remote reward must consume 100 berries and record completion");
    bool const exploration = quests[NextQuest]->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
    Require(player.GetQuestStatus(NextQuest) == (exploration ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_COMPLETE) && player.GetItemCount(Bundle) == 1,
        "A Fair Trade must start with its bundle and the configured progression requirement");
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetItemCount(Bundle) == 1 && player.GetItemCount(Berry) == before - 100, "Duplicate remote request changed the reward");
    std::cout << "PASS 30744 original berry loot, remote reward and native A Fair Trade handoff\n";
    if (!fairTrade)
        return;
    auto lair = sObjectMgr->GetCreatureData(LairSpawn);
    auto camp = sObjectMgr->GetCreatureData(CampSpawn);
    Require(camp && camp->id == Burrberry && camp->mapid == Pandaria, "The existing Kota Basecamp receiver must be preserved");
    if (fairTrade == 1)
    {
        Require(exploration && !lair && !player.CanRewardQuest(quests[NextQuest], false),
            "The absent lair receiver and unsupported exploration gate must both reproduce");
        std::cout << "EXPECTED_BROKEN 30746 no receiver at the lair and no reward with the actual bundle\n";
        return;
    }
    Require(!exploration && lair && lair->id == Burrberry && lair->mapid == Pandaria && player.CanRewardQuest(quests[NextQuest], false),
        "A Fair Trade must use the original bundle objective and lair receiver");
    ChooseCollectionReward(player, *session, *giver, *quests[NextQuest]);
    Require(!player.GetQuestRewardStatus(NextQuest) && player.GetItemCount(Bundle) == 1, "Uncle Keenbean must not take the delivery bundle");
    map.LoadGrid(lair->posX, lair->posY);
    auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Burrberry, LairSpawn));
    Require(receiver && receiver->hasInvolvedQuest(NextQuest) && receiver->GetAreaId() == 6156, "Nephew Burrberry must stand at the actual lair");
    ChooseCollectionReward(player, *session, *receiver, *quests[NextQuest]);
    Require(player.GetQuestRewardStatus(NextQuest) && !player.GetItemCount(Bundle), "The original lair receiver did not consume the bundle and reward the quest");
    std::cout << "PASS 30746 actual lair receiver and native bundle turn-in\n";
}

void Check(Collection const& collection, bool originalPlantLoot)
{
    auto spawn = sObjectMgr->GetCreatureData(collection.StartSpawn);
    Require(spawn && spawn->mapid == collection.MapId && spawn->id == collection.StartActor, "The original quest starter is missing");
    Map map(collection.MapId, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Shared quest chest test", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, collection.StartSpawn, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetLevel(collection.PlayerLevel);
    player.SetRace(collection.Race);
    player.setFactionForRace(collection.Race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    // Mag'har Post allows interaction once its preceding chain has made the player neutral.
    if (collection.Quest == 9442)
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(941), 0);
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
        Require(player.GetQuestStatus(collection.Quest) == QUEST_STATUS_NONE, "The original predecessor was bypassed");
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
        bool const canCollect = expectEligible && !originalPlantLoot;
        if (!(collection.Quest == 12514 && originalPlantLoot) && object.ActivateToQuest(&player) != canCollect)
            throw std::runtime_error("The original object had unexpected quest activation for " + std::to_string(collection.Quest));
        if (collection.Quest == 9442 || collection.Quest == 11716 || collection.Quest == 29756 || (collection.Quest == 12514 && !originalPlantLoot))
            object.CheckGatheringPresentation(player, canCollect);
        Relocate(player, object);
        Require(player.CastSpell(&object, spell, false) == SPELL_CAST_OK, "Native opening cast did not start");
        Tick(player, 6000);
        if (player.GetLootGUID() != object.GetGUID())
        {
            Require(!canCollect, "The eligible player did not open the native loot window");
            return;
        }
        WorldPackets::Loot::LootResponse inventory;
        object.loot.BuildLootResponse(inventory, &player, ALL_PERMISSION);
        for (auto const& item : inventory.Items)
            if (item.Loot.ItemID == collection.Item)
            {
                Require(canCollect, "The node exposed an unavailable quest-only item");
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
    if (player.GetQuestStatus(collection.Quest) != QUEST_STATUS_INCOMPLETE)
        throw std::runtime_error("The actual quest accept packet failed for " + std::to_string(collection.Quest));
    auto quest = sQuestDataStore->GetQuestTemplate(collection.Quest);
    if (originalPlantLoot)
    {
        PlacedObject source(map, locations->Fetch());
        gather(source, true);
        Require(!player.HasItemCount(collection.Item) && !player.CanRewardQuest(quest, false),
            "The original table mismatch must block the quest after a real gathering cast");
        std::cout << "EXPECTED_BROKEN " << collection.Quest << " cannot collect the quest item from its original node\n";
        return;
    }
    if (collection.GatheringNode || collection.DeliveryReceiverSpawn || collection.VerifyAbandonment)
    {
        do
        {
            PlacedObject source(map, locations->Fetch());
            gather(source, true);
        } while (!player.GetItemCount(collection.Item) && locations->NextRow());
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

    if (collection.EndObject)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=%u", collection.EndObject, collection.MapId);
        Require(row && row->GetRowCount() == 1, "Paxton's actual cannon placement is missing");
        PlacedObject cannon(map, row->Fetch());
        Require(cannon.hasInvolvedQuest(collection.Quest), "The actual cannon could not receive the quest");
        ChooseCollectionReward(player, *session, cannon, *quest);
    }
    else
        ChooseCollectionReward(player, *session, *starter, *quest);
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
        ChooseCollectionReward(player, *session, *receiver, *sQuestDataStore->GetQuestTemplate(collection.NextQuest));
        Require(player.GetQuestRewardStatus(collection.NextQuest) && !player.GetItemCount(collection.Item),
            "Drazzit did not accept the delivery and consume its crate");
    }
    std::cout << "PASS shared chest " << collection.Quest << ", actual lock " << collection.LockId << " via " << spell
        << ", " << collection.Amount << " quest items, " << opened.size() << " original object entries used and native reward\n";
}

void CheckPlagueTangle()
{
    constexpr uint32 QuestId = 26934;
    constexpr uint32 Item = 60679;
    constexpr uint32 Tangle = 205060;
    constexpr uint32 SummonSpell = 83105;
    constexpr uint32 Bear = 1815;
    constexpr ObjectGuid::LowType DithersSpawn = 136177;
    auto templateData = sObjectMgr->GetGameObjectTemplate(Tangle);
    auto summon = sSpellMgr->GetSpellInfo(SummonSpell);
    auto effect = summon ? summon->GetEffect(EFFECT_0) : nullptr;
    Require(templateData && templateData->GetLootId() == 31797 && templateData->GetLockId() == 1702 &&
        effect && effect->Effect == SPELL_EFFECT_SUMMON_OBJECT_WILD && effect->MiscValue == Tangle && summon->GetDuration() == 60000,
        "The original gathering lock, loot key and Plague Tangle spell are required");
    auto spawn = sObjectMgr->GetCreatureData(DithersSpawn);
    Require(spawn && spawn->id == 11057 && spawn->mapid == 0, "Apothecary Dithers has no original placement");
    Position const start(spawn->posX, spawn->posY, spawn->posZ, spawn->orientation);
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto session = [] { return new WorldSession(0, "Latent Disease native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), map, 26934, start), outsider(session(), map, 26935, start);
    for (auto participant : {&player, &outsider})
    {
        participant->SetRace(RACE_UNDEAD_PLAYER);
        participant->setFactionForRace(RACE_UNDEAD_PLAYER);
        participant->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        participant->SetLevel(40);
        participant->InitDisplayIds();
        participant->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        participant->GetReputationMgr().LoadFromDB({});
    }
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 11057, DithersSpawn));
    Require(giver && giver->hasQuest(QuestId) && giver->hasInvolvedQuest(QuestId), "The original Apothecary must offer and receive Latent Disease");
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto accept = [&]
    {
        Relocate(player, *giver);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = QuestId;
        packet.QuestGiverGUID = giver->GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The actual accept packet rejected Latent Disease");
    };
    accept();
    auto placements = WorldDatabase.Query("SELECT guid FROM creature WHERE id=1815 ORDER BY guid");
    Require(placements && placements->GetRowCount() > 0, "The original Diseased Black Bear placements are required");
    std::vector<ObjectGuid::LowType> bearGuids;
    do
        bearGuids.push_back(placements->Fetch()[0].GetUInt32());
    while (placements->NextRow());
    uint32 const open = OpenSpell(1702);
    std::set<ObjectGuid> seen;
    for (unsigned attempt = 0; attempt < 21; ++attempt)
    {
        auto guid = bearGuids[attempt % bearGuids.size()];
        auto bearSpawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(bearSpawn->posX, bearSpawn->posY);
        auto bear = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bear, guid));
        if (bear && !bear->IsAlive())
        {
            bear->RemoveCorpse(false);
            bear->Respawn();
        }
        Require(bear && bear->IsAlive(), "The original bear is not alive");
        map.PlayerRelocation(&player, bearSpawn->posX + 20.0f, bearSpawn->posY, bearSpawn->posZ, 0.0f);
        bear->LowerPlayerDamageReq(uint32(bear->GetMaxHealth()));
        bear->SetLootRecipient(&player);
        if (seen.empty())
        {
            LootPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.Kill(bear, false);
        }
        else
            player.Kill(bear, false);
        player.Kill(bear, false);
        std::list<GameObject*> nearby;
        bear->GetGameObjectListWithEntryInGrid(nearby, Tangle, 10.0f);
        std::vector<GameObject*> fresh;
        for (auto node : nearby)
            if (node->GetSpellId() == SummonSpell && seen.insert(node->GetGUID()).second)
                fresh.push_back(node);
        Require(fresh.size() == 1, "A bear death must create one native Plague Tangle around the corpse");
        auto node = fresh.front();
        node->Update(10000);
        Require(node->getLootState() == GO_READY, "The native GO tick did not ready the summoned node");
        if (seen.size() == 1)
        {
            Relocate(outsider, *node);
            Require(!node->ActivateToQuest(&outsider), "An unaccepted player can activate the Plague Tangle");
            outsider.CastSpell(node, open, false);
            Tick(outsider, 6000);
            Require(outsider.GetLootGUID() != node->GetGUID() && node->getLootState() == GO_READY,
                "An unaccepted player opened or consumed the quest node");
        }
        Relocate(player, *node);
        Require(node->ActivateToQuest(&player) && player.CastSpell(node, open, false) == SPELL_CAST_OK,
            "An eligible player could not start the native gather cast");
        Tick(player, 6000);
        WorldPackets::Loot::LootResponse response;
        node->loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        Require(player.GetLootGUID() == node->GetGUID() && response.Items.size() == 1 && response.Items.front().Loot.ItemID == Item,
            "The native loot window did not contain exactly one Plague Tangle");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({node->loot.GetGUID(), response.Items.front().LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = node->GetGUID();
        player.GetSession()->HandleLootRelease(close);
        if (seen.size() == 1)
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(QuestId);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Require(!player.GetItemCount(Item), "Abandoning Latent Disease retained a Plague Tangle");
            accept();
        }
    }
    Require(player.GetItemCount(Item) == 20 && player.CanRewardQuest(quest, false), "Twenty bear drops did not complete Latent Disease");
    Relocate(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = giver->GetGUID();
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId) && !player.GetItemCount(Item) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(26978), false), "The original reward did not remove the plants and unlock Who Needs Cauldrons");
    std::cout << "PASS actual player and pet bear deaths create Plague Tangles at the corpse, 20 native pickups and Dithers reward\n";
}

void CheckSufficientMotivation()
{
    constexpr uint32 Pandaria = 870, Nazgrim = 57108, NazgrimSpawn = 254650, Hozen = 59296;
    constexpr uint32 Bucket = 79884, Barrel = 209974, BucketSpell = 113949;
    auto start = sObjectMgr->GetCreatureData(NazgrimSpawn);
    Require(start && start->id == Nazgrim && start->mapid == Pandaria, "The original Nazgrim placement is required");
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Sufficient Motivation native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, MotivationQuest, {start->posX, start->posY, start->posZ, start->orientation});
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);

    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Nazgrim, NazgrimSpawn));
    Require(giver && giver->hasQuest(MotivationQuest) && giver->hasInvolvedQuest(MotivationQuest), "Nazgrim must offer and receive Sufficient Motivation");
    auto barrelTemplate = sObjectMgr->GetGameObjectTemplate(Barrel);
    Require(barrelTemplate && barrelTemplate->GetLootId() == 41426 && barrelTemplate->GetLockId() == 1714,
        "The original Barrel of Slickies loot and lock are required");
    auto row = WorldDatabase.Query("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=209974 AND guid=88298 AND map=870");
    Require(bool(row), "The original Barrel of Slickies placement is missing");
    PlacedObject barrel(map, row->Fetch());
    Require(!barrel.ActivateToQuest(&player), "Barrel must lack quest activation before accepting");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = MotivationQuest;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(MotivationQuest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Bucket),
        "The actual accept packet must begin an incomplete quest without the bucket");

    Relocate(player, barrel);
    Require(barrel.ActivateToQuest(&player) && player.CastSpell(&barrel, OpenSpell(1714), false) == SPELL_CAST_OK,
        "The actual Barrel of Slickies did not open for the active quest");
    Tick(player, 6000);
    WorldPackets::Loot::LootResponse response;
    barrel.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(player.GetLootGUID() == barrel.GetGUID() && response.Items.size() == 1 && response.Items.front().Loot.ItemID == Bucket,
        "The barrel must provide exactly the original bucket");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({barrel.loot.GetGUID(), response.Items.front().LootListID});
    session->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = barrel.GetGUID();
    session->HandleLootRelease(close);

    auto quest = sQuestDataStore->GetQuestTemplate(MotivationQuest);
    auto spell = sSpellMgr->GetSpellInfo(BucketSpell);
    Require(spell, "The original Bucket of Slicky Water spell is missing");
    auto placements = WorldDatabase.Query("SELECT guid FROM creature WHERE id=59296 AND phaseMask=1 ORDER BY guid LIMIT 10");
    Require(placements && placements->GetRowCount() == 10 && player.GetItemCount(Bucket) == 1 && !player.CanRewardQuest(quest, false),
        "The bucket alone must leave ten actual Hozen to motivate");
    uint32 count = 0;
    do
    {
        auto guid = placements->Fetch()[0].GetUInt32();
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "The Lazy Hozen placement is missing");
        map.LoadGrid(spawn->posX, spawn->posY);
        auto hozen = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Hozen, guid));
        auto bucket = player.GetItemByEntry(Bucket);
        Require(hozen && hozen->IsAlive() && dynamic_cast<SmartAI*>(hozen->AI()) && bucket && bucket->IsInWorld(),
            "A live Lazy Hozen running SmartAI and a carried bucket are required");
        Relocate(player, *hozen);
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
        for (uint32 step = 0; step < 100 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) || player.HasSpellCooldown(BucketSpell)); ++step)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            GameTime::UpdateGameTimers();
        }
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = bucket->GetGUID();
        use.bagIndex = bucket->GetBagSlot();
        use.slot = bucket->GetSlot();
        use.Cast.SpellID = BucketSpell;
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = hozen->GetGUID();
        session->HandleUseItemOpcode(use);
        Tick(player, 3000);
        auto credit = player.GetQuestObjectiveData(MotivationQuest, Hozen);
        if (credit != int32(++count))
            throw std::runtime_error("Native bucket use at spawn " + std::to_string(guid) + " gave " +
                std::to_string(credit) + " total credits instead of " + std::to_string(count));
    } while (placements->NextRow());

    Relocate(player, *giver);
    Require(player.CanRewardQuest(quest, false), "Ten real Hozen credits and the bucket must permit the normal reward");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = MotivationQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.FindQuestSlot(MotivationQuest) >= MAX_QUEST_LOG_SIZE && player.GetItemCount(Bucket) == 1,
        "Nazgrim must reward the quest and preserve the original retained bucket");
    std::cout << "PASS original barrel, carried bucket use on ten Lazy Hozen and Nazgrim's native reward\n";
}

void CheckHistoryScrolls()
{
    constexpr uint32 Northrend = 571, Xarantaur = 30381, Spawn = 56687;
    auto location = sObjectMgr->GetCreatureData(Spawn);
    Require(location && location->id == Xarantaur && location->mapid == Northrend, "Missing Xarantaur's original Storm Peaks placement");
    Map map(Northrend, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "History scroll native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, HistoryQuest, {location->posX, location->posY, location->posZ, location->orientation});
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(80);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Northrend, Xarantaur, Spawn));
    Require(giver && giver->hasQuest(HistoryQuest) && giver->hasInvolvedQuest(HistoryQuest), "Xarantaur must offer and receive The Witness and the Hero");

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = HistoryQuest;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(HistoryQuest) == QUEST_STATUS_NONE, "The actual accept packet must enforce the introduction");
    player.SetRewardedQuest(HistoryPrerequisite);
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(HistoryQuest) == QUEST_STATUS_INCOMPLETE, "The actual accept packet did not start the history quest");

    auto scrolls = WorldDatabase.Query("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE map=571 AND guid IN(26224,26241,26279) ORDER BY id");
    Require(scrolls && scrolls->GetRowCount() == 3, "All three original Storm Peaks scroll placements are required");
    auto quest = sQuestDataStore->GetQuestTemplate(HistoryQuest);
    do
    {
        auto row = scrolls->Fetch();
        uint32 const entry = row[1].GetUInt32();
        PlacedObject scroll(map, row);
        auto data = scroll.GetGOInfo();
        Require(data->type == GAMEOBJECT_TYPE_GOOBER && data->goober.questID == HistoryQuest && data->goober.pageID &&
            data->GetLockId() == 1691 && scroll.ActivateToQuest(&player), "An original quest scroll lacks its activation or page");
        Require(!player.CanRewardQuest(quest, false), "The history quest must require each of the three scrolls");
        Relocate(player, scroll);
        Require(player.CastSpell(&scroll, OpenSpell(data->GetLockId()), false) == SPELL_CAST_OK, "The original scroll lock must open");
        Tick(player, 6000);
        Require(player.GetQuestObjectiveData(HistoryQuest, entry) == 1, "The original scroll did not grant its own object credit");
    } while (scrolls->NextRow());

    Relocate(player, *giver);
    Require(player.CanRewardQuest(quest, false), "All three scrolls must permit Xarantaur's reward");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = HistoryQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(HistoryQuest), "The native Xarantaur reward did not record quest completion");
    std::cout << "PASS Xarantaur introduction gate, all three original scrolls and native reward\n";
}

void CheckForcedLabor()
{
    constexpr uint32 Kalimdor = 1, Mylva = 39413, Spawn = 147847;
    constexpr uint32 Pick = 54788, PickSpell = 75594, Lodestone = 202952;
    auto location = sObjectMgr->GetCreatureData(Spawn);
    Require(location && location->id == Mylva && location->mapid == Kalimdor, "Missing Instructor Mylva's original Hyjal placement");
    Map map(Kalimdor, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Darkwhisper Lodestone native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, ForcedLaborQuest, {location->posX, location->posY, location->posZ, location->orientation});
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(80);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Kalimdor, Mylva, Spawn));
    Require(giver && giver->hasQuest(ForcedLaborQuest) && giver->hasInvolvedQuest(ForcedLaborQuest), "Mylva must offer and receive Forced Labor");

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = ForcedLaborQuest;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(ForcedLaborQuest) == QUEST_STATUS_NONE, "Mylva must require the actual preceding quest");
    player.SetRewardedQuest(ForcedLaborPrerequisite);
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(ForcedLaborQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Pick) == 1,
        "The actual accept packet must provide one Twilight Pick");

    auto stones = WorldDatabase.Query("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE map=1 AND guid IN(102219,102220,102221,102222,102223) ORDER BY guid");
    Require(stones && stones->GetRowCount() == 5, "Five original Darkwhisper Lodestones must be placed");
    auto quest = sQuestDataStore->GetQuestTemplate(ForcedLaborQuest);
    auto spell = sSpellMgr->GetSpellInfo(PickSpell);
    Require(spell, "The original Twilight Pick spell is required");
    uint32 count = 0;
    do
    {
        PlacedObject stone(map, stones->Fetch());
        Require(stone.GetEntry() == Lodestone && stone.GetGOInfo()->GetLockId() == 1874 && stone.ActivateToQuest(&player) &&
            !player.CanRewardQuest(quest, false), "The genuine lodestone must be active and required");
        Relocate(player, stone);
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
        for (uint32 step = 0; step < 100 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) || player.HasSpellCooldown(PickSpell)); ++step)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            GameTime::UpdateGameTimers();
        }
        auto pick = player.GetItemByEntry(Pick);
        Require(pick && pick->IsInWorld(), "The Twilight Pick must be carried for every lodestone");
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = pick->GetGUID();
        use.bagIndex = pick->GetBagSlot();
        use.slot = pick->GetSlot();
        use.Cast.SpellID = PickSpell;
        use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        use.Cast.Target.Unit = stone.GetGUID();
        session->HandleUseItemOpcode(use);
        Tick(player, 6000);
        Require(player.GetQuestObjectiveData(ForcedLaborQuest, Lodestone) == int32(++count), "A native pick use must break exactly one lodestone");
    } while (stones->NextRow());

    Relocate(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = ForcedLaborQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(ForcedLaborQuest) && !player.HasItemCount(Pick),
        "The actual reward must end Forced Labor and recover the Twilight Pick");
    std::cout << "PASS Mylva's original Twilight Pick, five placed lodestones and native reward\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}},{571,{}},{870,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{530,{}},{571,{}},{870,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        if (sConfigMgr->GetBoolDefault("NativeSharedQuestChest.TasteForEggs", false))
            CheckTasteForEggs(sConfigMgr->GetBoolDefault("NativeSharedQuestChest.TasteForEggsBaseline", false));
        else if (sConfigMgr->GetBoolDefault("NativeSharedQuestChest.PandariaGathering", false))
            CheckPandariaGathering(sConfigMgr->GetBoolDefault("NativeSharedQuestChest.PandariaGatheringBaseline", false));
        else if (sConfigMgr->GetBoolDefault("NativeSharedQuestChest.KotaBlend", false))
            CheckKotaBlend(sConfigMgr->GetBoolDefault("NativeSharedQuestChest.KotaBlendBaseline", false),
                sConfigMgr->GetIntDefault("NativeSharedQuestChest.KotaFairTrade", 0));
        else
        {
            LoadInputs();
            bool const originalPlantLoot = sConfigMgr->GetBoolDefault("NativeSharedQuestChest.OriginalPlantLoot", false);
            bool const muddlecapBaseline = sConfigMgr->GetBoolDefault("NativeSharedQuestChest.MuddlecapBaseline", false);
            for (auto const& collection : Collections)
                if (muddlecapBaseline ? collection.Quest == 12514 : !originalPlantLoot || collection.Quest == 9442 || collection.Quest == 11716)
                    Check(collection, originalPlantLoot || muddlecapBaseline);
            if (!originalPlantLoot && !muddlecapBaseline)
            {
                CheckPlagueTangle();
                CheckSufficientMotivation();
                CheckHistoryScrolls();
                CheckForcedLabor();
            }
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
