#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipDef.h"
#include "NPCPackets.h"
#include <fstream>

void AddSC_sunsong_farmhand();

namespace
{
constexpr uint32 MapId = 870, Shrine = 215705, QuestId = 30534, Credit = 59674, FullyExpanded = 30574, Tillers = 1272;
constexpr uint64 ShrineSpawn = 79282;
constexpr uint32 Hire = 31534;
std::string UpdateFile;

struct Route { uint64 Spawn; uint32 Entry; uint32 Reputation; uint32 Tracking; };
constexpr std::array<Route, 10> Routes{{
    {243203, 58709, 1277, 30365}, {366233, 58647, 1275, 30366}, {207719, 58708, 1278, 30367},
    {208258, 58707, 1276, 30368}, {207663, 57402, 1279, 30369}, {240056, 57298, 1283, 30370},
    {207665, 58761, 1280, 30371}, {205629, 58705, 1282, 30372}, {366219, 58710, 1273, 30373},
    {366230, 58706, 1281, 30374},
}};

void LoadFarmhand()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID BETWEEN 30365 AND 30374 OR ID IN(30534,30574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(243203,366233,207719,208258,207663,240056,207665,205629,366219,366230)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=79282");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE quest=30534");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest=30534");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT g.* FROM legion_world.gossip_menu_option g WHERE g.MenuID IN(SELECT t.gossip_menu_id FROM creature_template t JOIN creature c ON c.id=t.entry)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT g.* FROM legion_world.gossip_menu g WHERE g.MenuID IN(SELECT t.gossip_menu_id FROM creature_template t JOIN creature c ON c.id=t.entry)");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged A Second Hand migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The fixture did not consume the staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID BETWEEN 30365 AND 30374 OR ID IN(30534,30574)");
    LoadBarrensQuests(sql.c_str(), 12);
    auto add = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(bool(add), "Farmhand prerequisites and tracking quests are missing");
    do
    {
        auto* fields = add->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        Require(quest, "Loaded farmhand addon refers to a missing quest");
        quest->LoadQuestTemplateAddon(fields);
        if (quest->Id == QuestId)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (add->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14622231);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_sunsong_farmhand();
    sScriptMgr->SwapScriptContext(true);
}

void Go(LootPlayer& player, WorldObject& target)
{
    Move(player, target.GetNearPosition(1.0f, 0.0f));
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

uint32 Invite(LootPlayer& player, Creature const& candidate)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = candidate.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    for (uint32 index = 0; index < 32; ++index)
        if (auto* item = menu.GetItem(index); item && item->Action == Hire)
            return index;
    return 32;
}

void HireFriend(LootPlayer& player, Creature const& candidate, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = candidate.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckFarmhand()
{
    LoadFarmhand();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    Position const site{-187.592f, 637.087f, 165.409f};
    map.LoadGrid(site.GetPositionX(), site.GetPositionY());
    auto* shrine = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Shrine, ShrineSpawn));
    Require(shrine && shrine->hasQuest(QuestId) && shrine->hasInvolvedQuest(QuestId), "The native shrine is missing its quest relations");

    uint64 guid = 3053400;
    for (auto const& route : Routes)
    {
        LootPlayer player(KeepSession(map, "Sunsong applicant"), map, ++guid, site);
        PrepareVisitor(player, guid % 2 ? RACE_HUMAN : RACE_ORC);
        player.SetLevel(90);
        Go(player, *shrine);
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Tillers), 42000);
        Accept(player, *shrine, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The shrine offered the quest before the boulder expansion");
        player.SetRewardedQuest(FullyExpanded);
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Tillers), 41999);
        Accept(player, *shrine, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The shrine accepted a player below Exalted");
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Tillers), 42000);
        Accept(player, *shrine, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The eligible player could not accept at the real shrine");

        auto* data = sObjectMgr->GetCreatureData(route.Spawn);
        Require(data && data->id == route.Entry, "The original friend placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto* candidate = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Entry, route.Spawn));
        Require(candidate, "The original friend did not spawn");
        Go(player, *candidate);
        auto const* friendship = sFactionStore.LookupEntry(route.Reputation);
        player.GetReputationMgr().SetReputation(friendship, 41999);
        Require(Invite(player, *candidate) == 32, "A player below Best Friend could hire the actor");
        player.GetReputationMgr().SetReputation(friendship, 42000);
        auto option = Invite(player, *candidate);
        Require(option < 32, "The actual friend did not offer the native invitation");
        player.GetReputationMgr().SetReputation(friendship, 41999);
        HireFriend(player, *candidate, option);
        Require(player.GetQuestObjectiveData(QuestId, Credit) == 0, "Stale dialogue awarded credit after friendship fell");
        player.GetReputationMgr().SetReputation(friendship, 42000);
        option = Invite(player, *candidate);
        Require(option < 32, "The invitation did not reopen after friendship recovery");
        HireFriend(player, *candidate, option);
        std::cout << "SITE " << route.Entry << " status=" << unsigned(player.GetQuestStatus(QuestId)) << " objective="
            << player.GetQuestObjectiveData(QuestId, Credit) << " tracking=" << player.GetQuestRewardStatus(route.Tracking)
            << " script=" << candidate->GetScriptId() << " last=" << candidate->LastUsedScriptID << '\n';
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Credit) == 1 &&
            player.GetQuestRewardStatus(route.Tracking), "The actual invitation did not record exactly one chosen farmhand and credit");
        Require(Invite(player, *candidate) == 32, "The completed invitation remained on the original actor");

        Go(player, *shrine);
        sScriptMgr->OnUpdate(&player, 1000);
        auto const& actors = *player.GetSummonList(route.Entry);
        Require(actors.size() == 1, "The selected farmhand did not appear at the farm");
        auto* helper = map.GetCreature(actors.front());
        Require(helper && helper->GetCreatorGUID() == player.GetGUID() && helper->IsInPersonnalVisibilityList(player.GetGUID()),
            "The hired actor is not personal to the selecting player");
        sScriptMgr->OnUpdate(&player, 1000);
        Require(actors.size() == 1, "The personal farmhand duplicated on a repeat update");
        if (route.Entry == Routes.front().Entry)
        {
            LootPlayer visitor(KeepSession(map, "Unrelated Sunsong visitor"), map, 3053499, site);
            PrepareVisitor(visitor, RACE_HUMAN);
            Require(!visitor.canSeeOrDetect(helper), "Another player saw the hired farmhand");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(QuestId);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            sScriptMgr->OnUpdate(&player, 1000);
            map.RemoveAllObjectsInRemoveList();
            Require(actors.empty() && player.GetQuestRewardStatus(route.Tracking), "Abandoning left the helper out or lost the chosen friend");
            Accept(player, *shrine, QuestId);
            Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Abandoning prevented ordinary reacceptance");
            Go(player, *candidate);
            option = Invite(player, *candidate);
            Require(option < 32, "The same friend did not allow the player to retry the quest");
            HireFriend(player, *candidate, option);
            Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "Reacceptance did not restore exactly one credit after a real invitation");
            Go(player, *shrine);
        }
        Reward(player, *shrine, QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "The real shrine did not deliver the A Second Hand reward");
        sScriptMgr->OnUpdate(&player, 1000);
        Require(actors.size() == 1, "The rewarded quest did not retain the chosen farmhand at the ranch");
        sScriptMgr->OnPlayerBeforeLogout(&player);
        map.RemoveAllObjectsInRemoveList();
        Require(actors.empty(), "The personal actor was left behind after logout");
        std::cout << "PASS " << route.Entry << " admission, personal hiring, shrine reward and cleanup\n";
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckFarmhand, false);
}
