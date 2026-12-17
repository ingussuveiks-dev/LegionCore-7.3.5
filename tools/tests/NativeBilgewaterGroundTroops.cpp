#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ScriptsData.h"

void AddSC_awol_grunts();

namespace
{
constexpr uint32 Kalimdor = 1, Quest = 26374, Prior = 26324, Credit = 42893, Grunt = 42646, Krogg = 42641;
constexpr uint32 Hostile = 14, Friendly = 125, ChewingOut = 80017;
constexpr ObjectGuid::LowType KroggSpawn = 101116;
constexpr ObjectGuid::LowType Grunts[] = {101125, 101126, 100977, 100978, 100979, 101015, 101016, 101031,
    101032, 101034, 101035, 101036, 101042, 101043, 101054};

Creature* LoadActor(Map& map, uint32 entry, ObjectGuid::LowType guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == Kalimdor, "The original Bilgewater actor was missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Kalimdor, entry, guid));
    Require(creature && creature->IsAlive(), "The original Bilgewater actor did not load");
    return creature;
}

void Click(Player& player, Creature const& grunt)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = grunt.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void GivePrerequisite(LootPlayer& player, Creature& krogg)
{
    Move(player, krogg.GetPosition());
    Accept(player, krogg, Quest);
    Require(!player.IsActiveQuest(Quest), "Krogg skipped Where Is My Warfleet?");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Prior);
    Accept(player, krogg, Quest);
}

bool Discipline(LootPlayer& player, LootPlayer& bystander, Creature& grunt, int32 nextCount)
{
    Move(player, grunt.GetPosition());
    Click(player, grunt);
    Require(player.IsNonMeleeSpellCast(false, true, true), "The original click did not start Chewing Out");
    Require(player.GetQuestObjectiveData(Quest,Credit) == nextCount - 1, "A click awarded credit before the cast completed");
    Tick(player, 2700);
    bool resisted = grunt.getFaction() == Hostile;
    if (resisted)
    {
        Require(grunt.IsAlive() && player.GetQuestObjectiveData(Quest,Credit) == nextCount - 1,
            "The hostile grunt counted before yielding");
        Move(bystander, grunt.GetPosition());
        auto oldHealth = grunt.GetHealth();
        bystander.DealDamage(&grunt, uint32(oldHealth * 2));
        Require(grunt.GetHealth() == oldHealth && player.GetQuestObjectiveData(Quest,Credit) == nextCount - 1,
            "An unrelated player could win the challenge");
        LootPet pet(player, *player.GetMap());
        pet.DealDamage(&grunt, uint32(std::max(grunt.GetHealth(),grunt.GetHealth(&pet)) * 2));
        Require(grunt.IsAlive() && grunt.getFaction() == Friendly, "A pet's lethal hit killed the grunt instead of forcing surrender");
    }
    Require(player.GetQuestObjectiveData(Quest,Credit) == nextCount && !grunt.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "The completed discipline did not grant exactly one credit and close the interaction");
    Click(player, grunt);
    Tick(player, 2700);
    Require(player.GetQuestObjectiveData(Quest,Credit) == nextCount, "A repeated click advanced the completed encounter");
    return resisted;
}

void CheckGroundTroops()
{
    auto baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26324,26374)");
    LoadBarrensQuests(sql.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND id IN(42641,42646)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26324,26374)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(26324,26374)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=42646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=42646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=80017");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_awol_grunts();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
        sConditionMgr->LoadConditions();
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    ObjectAccessor::SetGuidSize(HighGuid::Pet, 500);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    auto map = std::make_unique<Map>(Kalimdor, 523, 0, DIFFICULTY_NONE);
    auto krogg = LoadActor(*map, Krogg, KroggSpawn);
    LootPlayer horde(KeepSession(*map, "Bilgewater Horde"), *map, 81, krogg->GetPosition());
    LootPlayer alliance(KeepSession(*map, "Bilgewater Alliance"), *map, 82, krogg->GetPosition());
    LootPlayer trainee(KeepSession(*map, "Bilgewater Retry"), *map, 83, krogg->GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(trainee, RACE_GOBLIN);
    for (auto player : {&horde, &alliance, &trainee})
        player->SetLevel(85);
    GivePrerequisite(horde, *krogg);
    Require(horde.IsActiveQuest(Quest), "Krogg did not offer Ready the Ground Troops after the prerequisite");
    auto first = LoadActor(*map, Grunt, Grunts[0]);
    Move(horde, first->GetPosition());
    if (baseline)
    {
        Click(horde, *first);
        Tick(horde, 2700);
        Require(!horde.GetQuestObjectiveData(Quest,Credit) && first->IsAlive() && first->getFaction() == Friendly,
            "The original spell unexpectedly completed the encounter");
        std::cout << "EXPECTED COUNTERFACTUAL: original Chewing Out had no encounter or discipline credit\n";
        return;
    }
    auto adjacent = LoadActor(*map, Grunt, Grunts[1]);
    for (auto outsider : {&alliance, &trainee})
    {
        Move(*outsider, first->GetPosition());
        Click(*outsider, *first);
        Require(!outsider->IsNonMeleeSpellCast(false, true, true), "An ineligible visitor could cast Chewing Out");
    }
    Click(horde, *first);
    Require(horde.IsNonMeleeSpellCast(false, true, true), "The interrupt check never started the native cast");
    horde.InterruptNonMeleeSpells(false);
    Tick(horde, 2700);
    Require(!horde.GetQuestObjectiveData(Quest,Credit) && first->getFaction() == Friendly, "An interrupted cast changed the grunt");
    Click(horde, *first);
    Require(horde.IsNonMeleeSpellCast(false, true, true), "The abandonment check never started the native cast");
    auto oldAttempt = horde.GetQuestCancellationReceipt(Quest);
    WorldPackets::Quest::QuestLogRemoveQuest abandonCasting{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandonCasting.Entry = horde.FindQuestSlot(Quest);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandonCasting);
    Move(horde, krogg->GetPosition());
    Accept(horde, *krogg, Quest);
    Require(horde.IsActiveQuest(Quest) && horde.GetQuestCancellationReceipt(Quest) != oldAttempt, "The new quest did not replace the abandoned attempt");
    Move(horde, first->GetPosition());
    Tick(horde, 2700);
    Require(!horde.GetQuestObjectiveData(Quest,Credit) && first->getFaction() == Friendly,
        "A cast from the abandoned attempt changed the new quest");
    bool immediate = false, surrender = false;
    for (uint32 i = 0; i < 12; ++i)
    {
        auto grunt = LoadActor(*map, Grunt, Grunts[i]);
        bool resisted = Discipline(horde, trainee, *grunt, i + 1);
        immediate |= !resisted;
        surrender |= resisted;
        if (i == 0)
            Require(adjacent->getFaction() == Friendly && !adjacent->IsDespawn() && adjacent->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
                "A single clicked grunt affected its neighbor");
        grunt->Update(2100);
        Require(!grunt->IsAlive(), "A disciplined grunt never left after reporting");
    }
    Move(horde, krogg->GetPosition());
    Reward(horde, *krogg, Quest);
    Require(horde.GetQuestRewardStatus(Quest), "Krogg did not grant the original reward after twelve disciplines");

    GivePrerequisite(trainee, *krogg);
    Require(trainee.IsActiveQuest(Quest), "A second eligible player could not start the quest");
    for (unsigned i = 0; i != 60 && (!immediate || !surrender); ++i)
    {
        if (trainee.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE)
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = trainee.FindQuestSlot(Quest);
            trainee.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Move(trainee, krogg->GetPosition());
            Accept(trainee, *krogg, Quest);
        }
        first->Respawn(false, 0);
        first->Update(100);
        bool resisted = Discipline(trainee, alliance, *first, trainee.GetQuestObjectiveData(Quest,Credit) + 1);
        immediate |= !resisted;
        surrender |= resisted;
        first->Update(2100);
    }
    Require(immediate && surrender, "The native spell did not exercise both reporting and surrender");
    std::cout << "PASS twelve original spell-clicks to Krogg; interruption, adjacent isolation and pet surrender\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGroundTroops, false); }
