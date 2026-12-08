#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Inland = 41296, Shore = 41547, Credit = 103847, ShoreArea = 7863, UnlockQuest = 45727;
constexpr uint32 InlandSpawn = 371919, ShoreSpawn = 25310479;

void LoadFjarnskaggl(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(41296,41547,45727)");
    ShadowWorldTable("quest_objectives", "QuestID IN(41296,41547,45727)");
    ShadowWorldTable("world_quest_update", "QuestID IN(41296,41547)");
    ShadowWorldTable("creature", "guid IN(371919,25310479)");
    ShadowWorldTable("creature_template", "entry IN(103846,104379)");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry IN(103846,104379)");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(103846,104379)");
    ShadowWorldTable("phase_definitions", "zoneId=7541 AND entry IN(128,1746)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=7541 AND SourceEntry IN(128,1746)) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup IN(103846,104379)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(103846,104379))");
    auto const retainedInland = sConfigMgr->GetStringDefault("BilgefinFjarnskaggl.InlandMigration", "");
    Require(!retainedInland.empty(), "The probe requires the retained inland Fjarnskaggl migration");
    ApplyMigration(retainedInland);
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "BilgefinFjarnskaggl.inc"
        , 3, UnlockQuest);
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_fjarnskaggl_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_fjarnskaggl_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadWorldQuestTemplates();
    if (migration.empty())
        return;
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ShoreSpawn + 1);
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

Creature* FindCluster(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "A Fjarnskaggl rotation has no native actor at its quest pin");
    map.LoadGrid(placement->posX, placement->posY);
    auto* cluster = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(cluster && cluster->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Fjarnskaggl actor lacks native spellclick");
    return cluster;
}

void GatherFjarnskaggl(LootPlayer& player, Creature const& plant)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = plant.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Tick(player, 400);
    Require(player.HasUnitState(UNIT_STATE_CASTING), "The authored gathering cast did not start");
    Tick(player, 6000);
    Advance(player, 400);
}

void CheckBilgefin()
{
    auto const migration = sConfigMgr->GetStringDefault("BilgefinFjarnskaggl.Migration", "");
    LoadFjarnskaggl(migration);
    auto const* inland = sQuestDataStore->GetQuestTemplate(Inland);
    auto const* shore = sQuestDataStore->GetQuestTemplate(Shore);
    Require(inland && shore && inland->GetObjectives().size() == 1 && shore->GetObjectives().size() == 1 &&
        shore->GetObjectives().front().ObjectID == Credit && inland->GetObjectives().front().ObjectID == Credit,
        "The two native Fjarnskaggl objectives must share their released credit");
    auto const* inlandRotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(Inland, inland->QuestInfoID, 10966);
    auto const* shoreRotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(Shore, shore->QuestInfoID, 11196);
    Require(inlandRotation && inlandRotation->Timer == 43200, "The existing inland Quest 41296 rotation changed");
    if (migration.empty())
    {
        Require(!shoreRotation, "The original missing Bilgefin Shore rotation already existed");
        std::cout << "EXPECTED COUNTERFACTUAL: unregistered Bilgefin Shore quest 41547\n";
        return;
    }
    Require(shoreRotation && shoreRotation->Timer == 43200 && shoreRotation->AreaIDs == std::vector<uint32>{ShoreArea} &&
        sPhaseStore.LookupEntry(6405), "The Bilgefin native state schedule or area differs");
    Require((sQuestDataStore->*Access(MiningGenerateTag{}))(inlandRotation, inlandRotation->worldQuest) &&
        (sQuestDataStore->*Access(MiningGenerateTag{}))(shoreRotation, shoreRotation->worldQuest), "Could not make both original rotations concurrent");

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, 415470 + race, 0, DIFFICULTY_NONE);
        auto* hills = FindCluster(map, 103846, InlandSpawn);
        auto* coast = FindCluster(map, 104379, ShoreSpawn);
        LootPlayer player(KeepSession(map, "Both Fjarnskaggl rotations"), map, 415470 + race, hills->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_HERBALISM, 1, 75, 800);
        player.SetRewardedQuest(UnlockQuest);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(UnlockQuest), true);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(Inland) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Shore) == QUEST_STATUS_NONE,
            "The shore quest leaked into the inland plant's location");
        Move(player, coast->GetPosition());
        player.UpdateZone(Stormheim, ShoreArea);
        Advance(player, 400);
        Require(player.GetQuestStatus(Shore) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(coast), "The Bilgefin plant is unavailable");
        Require(player.FindQuestSlot(Inland) == MAX_QUEST_LOG_SIZE, "Entering Bilgefin kept the unrelated inland task in the log");
        GatherFjarnskaggl(player, *coast);
        Require(player.WorldQuestCompleted(Shore) && !player.WorldQuestCompleted(Inland),
            "One Fjarnskaggl plant resolved the wrong local world quest");
        Require(!player.HasPhaseId(6405) && !coast->HandleSpellClick(&player), "Completed Bilgefin plant accepted a second click");
        Move(player, hills->GetPosition());
        player.UpdateZone(Stormheim, Stormheim);
        Advance(player, 400);
        Require(player.GetQuestStatus(Inland) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(hills),
            "A Bilgefin harvest blocked the original inland plant");
        GatherFjarnskaggl(player, *hills);
        Require(player.WorldQuestCompleted(Inland) && !player.HasPhaseId(6780) && !hills->HandleSpellClick(&player),
            "The original inland plant failed to award its own one-time completion");
        std::cout << "PASS local Fjarnskaggl quest credit in both areas for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBilgefin, false); }
