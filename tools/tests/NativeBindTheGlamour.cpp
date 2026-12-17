#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "ScriptedGossip.h"
#include <fstream>

void AddSC_bind_the_glamour();

namespace
{
constexpr uint32 MapId = 870;
constexpr uint32 Prerequisite = 31082;
constexpr uint32 QuestId = 31084;
constexpr uint32 ChiefEntry = 62771;
constexpr uint32 ChiefSpawn = 238991;
constexpr uint32 RitualChief = 63118;
constexpr uint32 Credit = 63119;
constexpr uint32 ParadeScene = 80;
constexpr uint32 Chant = 122957;
Position const RitualSite{587.0f,4000.0f,204.214f};
std::string UpdateFile;

void LoadVillage()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31082,31084)");
    LoadBarrensQuests(sql.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=238991");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31082,31084)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(31082,31084)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=63118");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue=80");
    WorldDatabase.DirectExecute("ALTER TABLE spell_scene ADD PRIMARY KEY(SceneScriptPackageID,MiscValue)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "Unable to read the staged Rikkitun migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete staged Rikkitun migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_bind_the_glamour();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellScene();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 240000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PersonalChief(Player& player)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(RitualChief))
        if (auto* chief = player.GetMap()->GetCreature(guid); chief && !chief->IsDespawn() && !chief->IsQuestObjectExpired())
        {
            Require(!result, "Duplicate Rikkitun ritual actor");
            result = chief;
        }
    return result;
}

void Start(LootPlayer& player, Creature& chief)
{
    Move(player, chief.GetNearPosition(1.0f,0.0f));
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = chief.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    uint32 index = 0;
    for (; index < 16; ++index)
        if (auto const* item = menu.GetItem(index); item && item->Action == GOSSIP_ACTION_INFO_DEF + QuestId)
            break;
    Require(index < 16, "The active quest did not expose the original Rikkitun gossip choice");

    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = chief.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = index;
    player.GetSession()->HandleGossipSelectOption(select);
    auto* actor = PersonalChief(player);
    Require(actor && actor->HasQuestObjectScope() && actor->GetExactDist(chief.GetPosition()) < 2.0f &&
        !actor->movespline->Finalized(), "The accepted start did not publish the real private walking chief");
}

void Tick(LootPlayer& player, Creature& publicChief, uint32 duration, bool follow)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* chief = PersonalChief(player))
        {
            chief->Update(100);
            map.MoveAllCreaturesInMoveList();
            if (follow && !chief->IsDespawn())
                Move(player,chief->GetPosition());
        }
        publicChief.Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
}

void FinishVillage()
{
    LoadVillage();
    Map map(MapId,300,0,DIFFICULTY_NONE);
    auto const* pose = sObjectMgr->GetCreatureData(ChiefSpawn);
    Require(pose, "Original Rikkitun spawn is missing");
    map.LoadGrid(pose->posX,pose->posY);
    auto* chief = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId,ChiefEntry,ChiefSpawn));
    Require(chief, "Original village questgiver did not load");
    auto const* prerequisite = sQuestDataStore->GetQuestTemplate(Prerequisite);
    Require(prerequisite, "Earlier Great Vessel quest is missing");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map,"Rikkitun ritual visitor"),map,3108400+race,chief->GetPosition());
        PrepareVisitor(player,race);
        player.SetLevel(90);
        Accept(player,*chief,QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The quest accepted a player missing Great Vessel");
        player.RewardQuest(prerequisite,0,chief,false);
        Accept(player,*chief,QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !PersonalChief(player),
            "Acceptance did not preserve the later explicit ritual start");
        Start(player,*chief);
        Tick(player,*chief,2000,true);
        Require(player.HasSceneStatus(ParadeScene,SCENE_LAUNCH) && !player.GetQuestObjectiveData(QuestId,Credit),
            "The native parade was not published or credit arrived before travel");

        if (race == RACE_HUMAN)
        {
            LootPlayer guest(KeepSession(map,"Nearby non-owner"),map,3108499,chief->GetPosition());
            PrepareVisitor(guest,RACE_HUMAN);
            auto* active = PersonalChief(player);
            Require(active && !guest.canSeeOrDetect(active) && !chief->AI()->CanBeVisibleFor(&player) && chief->AI()->CanBeVisibleFor(&guest),
                "The procession replaced the public chief for an unrelated player");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(QuestId);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Tick(player,*chief,800,false);
            Require(!PersonalChief(player) && chief->AI()->CanBeVisibleFor(&player) && !player.GetQuestObjectiveData(QuestId,Credit),
                "Abandoning left the ritual visible or awarded credit");
            Move(player,chief->GetPosition());
            Accept(player,*chief,QuestId);
            Start(player,*chief);
            Move(player,RitualSite);
            Tick(player,*chief,6500,false);
            Require(!PersonalChief(player) && !player.GetQuestObjectiveData(QuestId,Credit), "Leaving the moving chief awarded credit or prevented a retry");
            Start(player,*chief);
        }

        for (uint32 elapsed = 0; elapsed < 60000 && player.GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE; elapsed += 100)
            Tick(player,*chief,100,true);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId,Credit) == 1 &&
            player.GetExactDist(RitualSite) < 6.0f && !player.HasAura(Chant), "The confirmed walk and enchantment did not finish in the ritual area");
        Tick(player,*chief,51000,true);
        Require(!PersonalChief(player) && chief->AI()->CanBeVisibleFor(&player), "The chief did not return to the original questgiver");
        Move(player,chief->GetPosition());
        Reward(player,*chief,QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "The original Chief Rikkitun did not award the finished rite");
        std::cout << "PASS " << unsigned(race) << " real procession, timed ritual, native scene and questgiver reward\n";
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, FinishVillage, false);
}
