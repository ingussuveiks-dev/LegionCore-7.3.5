#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "GarrisonMap.h"
#include "MapInstanced.h"
#include <array>
#include <fstream>

namespace
{
constexpr uint32 Note = 234243;
constexpr uint32 Gurgthock = 84637;
constexpr uint32 Nagrand = 1116;
constexpr uint32 Follow = 36220;
constexpr uint32 Trials = 34666;
constexpr uint32 Stonemaul = 36566;
constexpr std::array<uint32, 4> Versions{36219, 36280, 36281, 36282};
constexpr std::array<uint32, 4> GarrisonMaps{1153, 1330, 1159, 1331};
constexpr std::array<uint64, 4> NoteSpawns{19616935, 19616936, 19616937, 106688};
constexpr uint64 ReceiverSpawn = 19616935;

void LoadCampaign()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(34666,36566,36219,36280,36281,36282,36220)",
        "ALTER TABLE quest_template_addon ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(36219,36280,36281,36282,36220)",
        "ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE id=84637",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=234243",
        "ALTER TABLE gameobject ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=234243",
        "CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE id=234243",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE id=84637",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE id=84637"})
        WorldDatabase.DirectExecute(statement);
    auto* path = std::getenv("LEGION_RING_OF_BLOOD_UPDATE");
    Require(path, "Missing staged Ring of Blood update path");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Missing staged Ring of Blood update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto placement = WorldDatabase.Query("SELECT COUNT(*),MIN(id),MIN(map) FROM creature");
    Require(placement && placement->Fetch()[0].GetUInt32() == 1 && placement->Fetch()[1].GetUInt32() == Gurgthock &&
        placement->Fetch()[2].GetUInt32() == Nagrand, "The fixture saw the wrong Gurgthock staging table");
    auto notes = WorldDatabase.Query("SELECT COUNT(*),COUNT(DISTINCT map) FROM gameobject WHERE id=234243");
    Require(notes && notes->Fetch()[0].GetUInt32() == GarrisonMaps.size() &&
        notes->Fetch()[1].GetUInt32() == GarrisonMaps.size(), "Expected one note in each of the four garrison maps");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34666,36566,36219,36280,36281,36282,36220)");
    LoadBarrensQuests(query.c_str(), 7);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(addons && addons->GetRowCount() == 7, "Ring of Blood quest addons missing");
    do
    {
        auto* row = addons->Fetch();
        Quest* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(row);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->GetQuestId());
        if (quest->NextQuestID == Follow)
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Follow))->prevQuests.push_back(quest->GetQuestId());
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616938);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 19616938);
    std::unordered_map<uint32, std::vector<uint32>> mapIds{{Nagrand, {}}};
    for (auto mapId : GarrisonMaps)
        mapIds.emplace(mapId, std::vector<uint32>{});
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(mapIds);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(mapIds);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
}

void EnterNagrand(LootPlayer& player, Map& destination, Position const& position)
{
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.Relocate(position);
    player.SetMap(&destination);
    player.GetSession()->SetMap(&destination);
    destination.LoadGrid(position.GetPositionX(), position.GetPositionY());
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    player.Unit::AddToWorld();
}

void CheckVersion(unsigned site, unsigned history)
{
    uint32 const questId = Versions[history];
    uint64 const playerId = 3621900 + 4 * site + history;
    MapInstanced garrisonBase(GarrisonMaps[site], 300);
    GarrisonMap garrison(GarrisonMaps[site], 300, 2000 + site, &garrisonBase, ObjectGuid::Create<HighGuid::Player>(playerId));
    Map nagrand(Nagrand, 0, 0, DIFFICULTY_NONE);
    auto* noteData = sObjectMgr->GetGOData(NoteSpawns[site]);
    Require(noteData != nullptr, "The original note or restored town hall placement is missing");
    Position start(noteData->posX, noteData->posY, noteData->posZ - 1.5f, noteData->orientation);
    LootPlayer player(KeepSession(garrison, "Ring of Blood native campaign"), garrison, playerId, start);
    std::list<GameObject*> notes;
    player.GetGameObjectListWithEntryInGrid(notes, Note, 8.f);
    Require(notes.size() == 1, "The actual garrison did not spawn exactly one note");
    GameObject* note = notes.front();
    Require(note->GetDBTableGUIDLow() == NoteSpawns[site] && note->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER,
        "The actual note could not be loaded");
    PrepareVisitor(player, site < 2 ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(99);
    player.PrepareQuestMenu(note->GetGUID());
    auto& menu = player.PlayerTalkClass->GetQuestMenu();
    Require(menu.Empty(), "The real note offered the campaign below level 100");
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    if (history & 1)
        player.SetRewardedQuest(Trials);
    if (history & 2)
        player.SetRewardedQuest(Stonemaul);

    player.PrepareQuestMenu(note->GetGUID());
    Require(!menu.Empty() && menu.GetItem(0).QuestId == questId, "The actual note offered the wrong variant");
    for (uint32 other : Versions)
        if (other != questId)
        {
            Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(other), false), "A second letter was available");
            Accept(player, *note, other);
            Require(player.GetQuestStatus(other) == QUEST_STATUS_NONE, "An ineligible version was accepted");
        }
    Accept(player, *note, questId);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The original letter did not complete its objective-free introduction");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(questId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "The accepted note could not be abandoned");
    Accept(player, *note, questId);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The note could not be accepted again");

    if (!(history & 1))
        player.SetRewardedQuest(Trials);
    if (!(history & 2))
        player.SetRewardedQuest(Stonemaul);
    player.PrepareQuestMenu(note->GetGUID());
    Require(menu.Empty(), "An active variant admitted another letter after the arena history changed");

    auto* receiverData = sObjectMgr->GetCreatureData(ReceiverSpawn);
    Require(receiverData && receiverData->id == Gurgthock, "The stash receiver placement is missing");
    Position stash(receiverData->posX, receiverData->posY, receiverData->posZ, receiverData->orientation);
    EnterNagrand(player, nagrand, stash);
    auto* receiver = nagrand.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Nagrand, Gurgthock, ReceiverSpawn));
    Require(receiver && receiver->hasInvolvedQuest(questId), "Gurgthock was absent from the real stash turn-in");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Follow), false), "The follow-up unlocked before the introduction reward");
    auto const money = player.GetMoney();
    Reward(player, *receiver, questId);
    Require(player.GetQuestRewardStatus(questId) && player.GetMoney() > money, "Gurgthock did not pay the real quest reward");
    auto const paid = player.GetMoney();
    Reward(player, *receiver, questId);
    Require(player.GetMoney() == paid, "The Ring of Blood introduction paid twice");
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Follow), false), "The rewarded variant did not unlock the original follow-up");
    if (!player.IsActiveQuest(Follow))
        Accept(player, *receiver, Follow);
    Require(player.IsActiveQuest(Follow), "Gurgthock did not provide How Tough Are You?");
    for (uint32 version : Versions)
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(version), false), "Another letter reopened after finishing the introduction");
    std::cout << "SITE map=" << garrison.GetId() << " history=" << history << " quest=" << questId << " reward and continuation\n";
    player.GetSession()->SetPlayer(nullptr);
}

void TestCampaign()
{
    LoadCampaign();
    for (unsigned site = 0; site < GarrisonMaps.size(); ++site)
        for (unsigned history = 0; history < Versions.size(); ++history)
            CheckVersion(site, history);
    std::cout << "PASS 16 real Ring of Blood letter-to-reward routes, both factions, levels 2 and 3, retry and follow-up\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestCampaign, false); }
