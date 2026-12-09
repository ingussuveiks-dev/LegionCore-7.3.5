#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "ScriptsData.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"

void AddSC_exarch_follower_choice();

namespace
{
constexpr uint32 Zone = 6719;
constexpr uint32 Choice = 34788, Traitor = 34792, Supply = 35905, ChooseCredit = 83451;
constexpr uint64 NaielleSpawn = 353349;
struct Candidate
{
    uint32 Entry, Menu, Marker, Selection, Reward, Follower;
    uint64 Spawn;
};
constexpr Candidate Candidates[] = {
    {82489, 16745, 35626, 171656, 166130, 184, 353351},
    {82491, 16741, 35628, 171655, 166135, 185, 353350},
    {82492, 16744, 35629, 171657, 166136, 186, 353352}
};

void LoadFollowerChoices()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34788,34792,35626,35628,35629,35905)");
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(353349,353350,353351,353352)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34788,35905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34788,35905,35626,35628,35629)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry=60");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry=60) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(34788,35905)) "
        "OR (SourceTypeOrReferenceId=15 AND SourceGroup IN(16741,16744,16745))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(161671,161725,161726,161728,161706,161720,161721,165611,165619,165612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34788,35905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(16741,16744,16745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(16741,16744,16745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(24342,24345,24346)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sGarrisonMgr.Initialize();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1158, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

bool OpenChoices(LootPlayer& player, Creature& actor, Candidate const& candidate)
{
    Move(player, actor.GetPosition());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.PlayerTalkClass->ClearMenus();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == candidate.Menu && menu.GetItem(0);
}

void SelectOption(LootPlayer& player, Creature& actor, Candidate const& candidate, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = candidate.Menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

bool HasCandidate(Garrison& estate, uint32 record)
{
    auto const& followers = estate.GetFollowers(GARRISON_TYPE_GARRISON);
    return std::any_of(followers.begin(), followers.end(), [record](auto const& follower)
    {
        return follower.second.PacketInfo.GarrFollowerID == record;
    });
}

void CheckCandidate(Candidate const& candidate)
{
    constexpr uint32 Home = 1158;
    uint32 const playerId = 347880 + candidate.Follower;
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Home, 0);
    GarrisonMap home(Home, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Council follower recruiter"), home, playerId, Position{5576.29f, 4507.17f, 131.82f});
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(SITE_ID_GARRISON_ALLIANCE, true), "The player's native Lunarfall garrison could not be established");

    player.SetRewardedQuest(Traitor);
    EnterQuestMap(player, field, SpawnPoint(NaielleSpawn));
    player.UpdateZone(Zone, 7120);
    Advance(player, 300);
    auto* naielle = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, 80079, NaielleSpawn));
    auto* actor = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, candidate.Entry, candidate.Spawn));
    Require(player.HasPhaseId(2554) && naielle && actor && player.canSeeOrDetect(actor), "The original candidate phase did not load");
#ifdef ELODOR_FOLLOWER_ORIGINAL_BUILD
    Move(player, naielle->GetPosition());
    Accept(player, *naielle, Choice);
    Require(player.GetQuestStatus(Choice) == QUEST_STATUS_INCOMPLETE, "Naielle did not offer Friend of the Exarchs");
    bool const menu = OpenChoices(player, *actor, candidate);
    Require(menu == (candidate.Entry == 82489), "The old gossip setup changed");
    if (menu)
        SelectOption(player, *actor, candidate, 0);
    Advance(player, 500);
    Require(!player.GetQuestObjectiveData(Choice, ChooseCredit) && !player.GetQuestRewardStatus(candidate.Marker) &&
        !HasCandidate(estate, candidate.Follower), "The original missing follower choice did not reproduce");
    std::cout << "EXPECTED COUNTERFACTUAL original applicant " << candidate.Entry << " has no working recruitment\n";
#else
    Require(!OpenChoices(player, *actor, candidate), "The applicant offered a choice before the quest");
    SelectOption(player, *actor, candidate, 0);
    Require(!player.GetQuestRewardStatus(candidate.Marker), "A stale packet selected a follower before acceptance");
    Move(player, naielle->GetPosition());
    Accept(player, *naielle, Choice);
    Require(player.GetQuestStatus(Choice) == QUEST_STATUS_INCOMPLETE, "Naielle did not offer Friend of the Exarchs");
    Require(OpenChoices(player, *actor, candidate), "The original candidate's choice menu did not open");
    SelectOption(player, *actor, candidate, 1);
    Require(!player.GetQuestObjectiveData(Choice, ChooseCredit), "Declining the choice granted a follower");
    Require(OpenChoices(player, *actor, candidate), "The candidate could not be reconsidered");
    SelectOption(player, *actor, candidate, 0);
    Advance(player, 500);
    Require(player.GetQuestObjectiveData(Choice, ChooseCredit) == 1 && player.GetQuestRewardStatus(candidate.Marker) &&
        player.GetQuestStatus(Choice) == QUEST_STATUS_COMPLETE && !HasCandidate(estate, candidate.Follower),
        "The native selection did not persist its marker or prematurely recruited the candidate");
    for (Candidate const& other : Candidates)
        if (other.Entry != candidate.Entry)
        {
            auto* alternative = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, other.Entry, other.Spawn));
            Require(alternative && !OpenChoices(player, *alternative, other), "A second candidate remained selectable");
            SelectOption(player, *alternative, other, 0);
            Require(!player.GetQuestRewardStatus(other.Marker), "Visiting another applicant overwrote the prior selection");
        }

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Choice);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 500);
    Require(player.GetQuestStatus(Choice) == QUEST_STATUS_NONE && player.GetQuestRewardStatus(candidate.Marker),
        "Abandonment erased the already confirmed follower choice");
    Move(player, naielle->GetPosition());
    Accept(player, *naielle, Choice);
    Advance(player, 500);
    Require(player.GetQuestStatus(Choice) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Choice, ChooseCredit) == 1,
        "An actual reacceptance did not recover the existing confirmed choice");

    player.CastSpell(&player, 171662, true);
    Advance(player, 500);
    Require(!HasCandidate(estate, candidate.Follower), "Finalize recruited before Naielle awarded the quest");

    bool const delayedDelivery = candidate.Entry == 82489;
    if (delayedDelivery)
        player.*Access(ResourceGarrisonTag{}) = nullptr;
    Reward(player, *naielle, Choice);
    Advance(player, 800);
    if (delayedDelivery)
    {
        Require(player.GetQuestRewardStatus(Choice) && !HasCandidate(estate, candidate.Follower),
            "The simulated missing garrison did not retain the earned choice for later delivery");
        player.*Access(ResourceGarrisonTag{}) = &estate;
        sScriptMgr->OnPlayerLogin(&player);
        Advance(player, 500);
    }
    Require(player.GetQuestRewardStatus(Choice) && HasCandidate(estate, candidate.Follower),
        "The original reward did not recruit the selected garrison follower");
    for (Candidate const& other : Candidates)
        if (other.Entry != candidate.Entry)
            Require(!player.GetQuestRewardStatus(other.Marker) && !HasCandidate(estate, other.Follower),
                "Reward recruited an alternative follower without a choice");
    player.CastSpell(&player, 171662, true);
    Advance(player, 500);
    Require(estate.GetFollowers(GARRISON_TYPE_GARRISON).size() == 1, "The original finalize replay recruited twice");
    Accept(player, *naielle, Supply);
    Require(player.GetQuestStatus(Supply) != QUEST_STATUS_NONE, "Naielle did not offer Supply Drop");
    std::cout << "PASS original applicant " << candidate.Entry << " choice, recovery, native reward and Supply Drop offer\n";
#endif
}

void CheckFollowerChoices()
{
    LoadFollowerChoices();
#ifndef ELODOR_FOLLOWER_ORIGINAL_BUILD
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_exarch_follower_choice();
    sScriptMgr->SwapScriptContext(true);
#endif
    for (Candidate const& candidate : Candidates)
        CheckCandidate(candidate);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFollowerChoices, false); }
