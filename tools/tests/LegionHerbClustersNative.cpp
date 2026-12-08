#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
struct HerbCluster
{
    uint32 Quest, Actor, Credit, Area, Phase, State, Spawn;
};

constexpr HerbCluster HerbClusters[] = {
    {41228, 104376, 103649, 7724, 6404, 10892, 25310475},
    {41544, 104376, 103649, 7725, 6400, 11193, 25310476},
    {41545, 103842, 103843, 7535, 6402, 11194, 25310477},
    {41546, 103844, 103845, 7680, 6403, 11195, 25310478},
};
constexpr uint32 HerbQuestUnlock = 41694;

void LoadHerbClusters(std::string const& migration)
{
    auto const quests = "(41228,41544,41545,41546)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(41228,41544,41545,41546,41694)");
    ShadowWorldTable("quest_objectives", "QuestID IN(41228,41544,41545,41546,41694)");
    ShadowWorldTable("world_quest_update", std::string("QuestID IN") + quests);
    ShadowWorldTable("creature", "guid BETWEEN 25310475 AND 25310478");
    ShadowWorldTable("creature_template", "entry IN(103842,103844,104376)");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry IN(103842,103844,104376)");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(103842,103844,104376)");
    ShadowWorldTable("phase_definitions", "(zoneId,entry) IN((7503,1742),(7503,1743),(7334,1744),(7558,1745))");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND (SourceGroup,SourceEntry) IN"
        "((7503,1742),(7503,1743),(7334,1744),(7558,1745))) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup IN(103842,103844,104376)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(103842,103844,104376))");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionHerbClusters.inc"
        , std::size(HerbClusters) + 1);

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_herb_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_herb_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "The plant probe inherited a persisted world quest rotation");
    if (migration.empty())
        return;

    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, HerbClusters[3].Spawn + 1);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void ClickHerb(LootPlayer& player, Creature const& plant)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = plant.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

Creature* FindHerb(Map& map, HerbCluster const& route)
{
    auto const* placement = sObjectMgr->GetCreatureData(route.Spawn);
    Require(placement && placement->id == route.Actor, "The 7.3.5 quest pin has no plant");
    map.LoadGrid(placement->posX, placement->posY);
    auto* plant = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Actor, route.Spawn));
    Require(plant && plant->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && plant->AI(),
        "The native spellclick herb could not enter its map");
    return plant;
}

void CheckHerbRoute(HerbCluster const& route, uint8 race)
{
    Map map(MapId, route.Quest * 10 + race, 0, DIFFICULTY_NONE);
    auto* plant = FindHerb(map, route);
    auto const pos = plant->GetPosition();
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    LootPlayer player(KeepSession(map, "Herb cluster"), map, route.Quest * 10 + race, pos);
    PrepareVisitor(player, race);
    player.SetLevel(110);
    player.GetPhaseMgr().NotifyStoresReloaded();
    player.SetSkill(SKILL_HERBALISM, 1, 75, 800);
    Require(player.GetAreaId() == route.Area, "The herb is in the wrong native area");
    player.RefreshWorldQuestAreaTasks();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && !player.HasPhaseId(route.Phase),
        "An herbalist without the world quest unlock could see the plant");
    ClickHerb(player, *plant);
    Tick(player, 2000);
    Require(!player.WorldQuestCompleted(route.Quest), "An unqualified click gave a reward");
    player.SetRewardedQuest(HerbQuestUnlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(HerbQuestUnlock), true);
    player.SetSkill(SKILL_HERBALISM, 1, 74, 800);
    player.RefreshWorldQuestAreaTasks();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Skill 74 admitted the world quest");
    player.SetSkill(SKILL_HERBALISM, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Advance(player, 400);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(plant),
        "The correct local rotation did not show the plant to the qualified herbalist");

    auto const other = route.Quest == HerbClusters[0].Quest ? HerbClusters[1] : HerbClusters[0];
    if (route.Actor == other.Actor)
    {
        auto* remote = FindHerb(map, other);
        Require(player.GetQuestStatus(other.Quest) == QUEST_STATUS_NONE && !player.InSamePhase(remote),
            "Concurrent Foxflower tasks leaked their shared actor into the other area");
        Move(player, remote->GetPosition());
        player.UpdateZone(Highmountain, other.Area);
        Advance(player, 400);
        Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE &&
            player.FindQuestSlot(other.Quest) < MAX_QUEST_LOG_SIZE && player.InSamePhase(remote),
            "Travelling between the Foxflower areas kept the wrong local task");
        Move(player, pos);
        player.UpdateZone(Highmountain, route.Area);
        Advance(player, 400);
        Require(player.FindQuestSlot(other.Quest) == MAX_QUEST_LOG_SIZE &&
            player.FindQuestSlot(route.Quest) < MAX_QUEST_LOG_SIZE && player.InSamePhase(plant),
            "Returning to a Foxflower area did not restore its own task");
    }
    map.PlayerRelocation(&player, pos.GetPositionX() + 30.0f, pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    Require(!plant->HandleSpellClick(&player), "A distant gatherer could interact with a cluster");
    map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    ClickHerb(player, *plant);
    Tick(player, 400);
    Require(player.GetQuestObjectiveData(route.Quest, route.Credit) == 0 && !player.WorldQuestCompleted(route.Quest),
        "The plant awarded credit before the gathering spell hit");
    player.CastStop();
    Tick(player, 2000);
    Require(player.GetQuestObjectiveData(route.Quest, route.Credit) == 0 && !player.WorldQuestCompleted(route.Quest),
        "An interrupted gathering spell awarded the herb");
    ClickHerb(player, *plant);
    Tick(player, 6000);
    Advance(player, 400);
    Require(player.WorldQuestCompleted(route.Quest) && !player.CanRewardWorldQuest(quest) && !player.HasPhaseId(route.Phase) &&
        !plant->HandleSpellClick(&player), "The spellclick did not complete exactly once and retire the visible herb");
    if (route.Actor == other.Actor)
        Require(!player.WorldQuestCompleted(other.Quest), "One Foxflower cluster completed both rotations");
    std::cout << "PASS local herb " << route.Quest << " race=" << unsigned(race) << '\n';
}

void CheckHerbClusters()
{
    auto const migration = sConfigMgr->GetStringDefault("LegionHerbClusters.Migration", "");
    LoadHerbClusters(migration);
    for (auto const& route : HerbClusters)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
        Require(quest && quest->IsWorld() && quest->GetObjectives().size() == 1 &&
            quest->GetObjectives().front().ObjectID == int32(route.Credit) && quest->GetObjectives().front().Amount == 1 &&
            task && task->FiltMinSkillID == SKILL_HERBALISM && task->FiltMinSkillValue == 75,
            "A released herb objective or skill requirement changed");
        auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(route.Quest, quest->QuestInfoID, route.State);
        if (migration.empty())
        {
            Require(!rotation && !sObjectMgr->GetCreatureData(route.Spawn), "The original missing herb schedule was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: unregistered herb cluster " << route.Quest << '\n';
            continue;
        }
        Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{route.Area} &&
            sPhaseStore.LookupEntry(route.Phase), "The native herb rotation or area is missing");
        Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "The native herb rotation did not start");
    }
    if (!migration.empty())
        for (auto const& route : HerbClusters)
            for (uint8 race : {RACE_HUMAN, RACE_ORC})
                CheckHerbRoute(route, race);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHerbClusters, false); }
