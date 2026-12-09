#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "GameObjectPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "PhaseMgr.h"

void AddSC_umbrafen_gather_spore();

namespace
{
constexpr uint32 Zone = 6719;

void LoadCouncil()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34781,34782,34783,34784,34785,34786,34787,34789,34790,34791,34792,35070,35552)");
    LoadBarrensQuests(query.c_str(), 13);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(352847,352899,353160,353238,352950,310929,353241,310256,310261,310264,310265,310301,310304,310306,310307,310311,310348,310350,310351,310352,310353)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(118897,118898,118781,118782,118783,118784,118785,118794,118797,118798,118799,118805,118806,118808)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34782,34783,34784,34785,34787,35070,35552)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34782,34783,34784,34785,34787,35070)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=82328");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 52 AND 58");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 52 AND 58) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(231657,82328,80076,8007600,8007601,8007602)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 34782 AND 34787) "
        "OR (SourceTypeOrReferenceId=18 AND SourceGroup=82328 AND SourceEntry=166018)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(80076,82328)) OR (source_type=1 AND entryorguid=231657) "
        "OR (source_type=9 AND entryorguid IN(8007600,8007601,8007602))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80076)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(80076)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(161671,161725,161726,161728,161706,161720,161721,165611,165619,165612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=166018");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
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
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_umbrafen_gather_spore();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();


    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& FindCouncilObject(LootPlayer& player, uint32 entry, uint64 spawn, bool moveToObject = true)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original workshop object placement is missing");
    if (moveToObject)
        Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, entry, spawn));
    Require(object && object->isSpawned(), "An original workshop object did not load");
    object->Update(3000);
    Require(object->getLootState() == GO_READY, "The original workshop object did not enter its ready state");
    return *object;
}

void CheckCouncil()
{
    LoadCouncil();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const origin = SpawnPoint(352847);
    LootPlayer player(KeepSession(field,"Elodor council visitor"), field, 347820, origin);
    PrepareVisitor(player,RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP,sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    player.SetRewardedQuest(34781);
    player.UpdateZone(Zone,7117);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto& maraad = FindActor(player,82348,352847);
    Require(player.canSeeOrDetect(&maraad),"The actual Maraad starter was not visible");
    Accept(player,maraad,34782);
    Require(player.GetQuestStatus(34782) == QUEST_STATUS_COMPLETE,"The objective-free council trip did not enter the log");
    Move(player,SpawnPoint(352899));
    player.UpdateZone(Zone,7116);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto& othaar = FindActor(player,80076,352899);
    Require(player.canSeeOrDetect(&othaar),"The actual Exarch Othaar receiver was not visible");
    Reward(player,othaar,34782);
    Require(player.GetQuestRewardStatus(34782),"The Exarch Council did not turn in at its original receiver");
    Accept(player,othaar,34783);
    Accept(player,othaar,34785);
    Require(player.GetQuestStatus(34783) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(34785) == QUEST_STATUS_COMPLETE,
        "Othaar did not offer both original Council branches");

    Move(player,SpawnPoint(353160));
    player.UpdateZone(Zone,7119);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto& naielle = FindActor(player,80079,353160);
    Reward(player,naielle,34783);
    Require(player.GetQuestRewardStatus(34783),"The original Naielle did not reward her introduction");
    Accept(player,naielle,34784);
    Require(player.GetQuestStatus(34784) == QUEST_STATUS_INCOMPLETE,"Naielle did not offer Fun with Fungus");

    Move(player,SpawnPoint(352950));
    player.UpdateZone(Zone,7116);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto& hataaru = FindActor(player,80075,352950);
    Reward(player,hataaru,34785);
    Require(player.GetQuestRewardStatus(34785),"The original Hataaru did not reward his introduction");
    Accept(player,hataaru,35070);
    Require(player.GetQuestStatus(35070) == QUEST_STATUS_INCOMPLETE,"Hataaru did not offer Shut 'er Down");

    auto& lever = FindCouncilObject(player,231657,118898);
    player.UpdateZone(Zone,7167);
    WorldPackets::GameObject::GameObjectUse useLever{WorldPacket(CMSG_GAME_OBJ_USE)};
    useLever.Guid = lever.GetGUID();
    player.GetSession()->HandleGameObjectUse(useLever);
    Advance(player,3500);
    Require(player.GetQuestObjectiveData(35070,81506) == 1, "The original override lever did not disable the crystal");

    auto clickSpore = [&](uint64 spawn)
    {
        Move(player,SpawnPoint(spawn));
        auto* spore = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116,82328,spawn));
        Require(spore,"An original Umbrafen spore did not load");
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = spore->GetGUID();
        player.GetSession()->HandleSpellClick(click);
        Advance(player,1700);
    };

    auto& mushroom = FindCouncilObject(player,232533,118781);
    player.UpdateZone(Zone,7225);
    WorldPackets::GameObject::GameObjectUse useMushroom{WorldPacket(CMSG_GAME_OBJ_USE)};
    useMushroom.Guid = mushroom.GetGUID();
    player.GetSession()->HandleGameObjectUse(useMushroom);
    Advance(player,1000);
    Require(player.HasAura(165892), "The original Shimmershroom did not provide the disguise");
    for (uint64 spawn : {310261u,310264u,310265u,310301u,310304u,310306u,310307u,310311u,
            310348u,310350u,310351u,310352u})
    {
        if (player.GetQuestStatus(34784) == QUEST_STATUS_COMPLETE)
            break;
        clickSpore(spawn);
    }
    Require(player.GetQuestStatus(34784) == QUEST_STATUS_COMPLETE,"Twelve gathered spores did not finish Fun with Fungus");
    Move(player,SpawnPoint(353160));
    player.UpdateZone(Zone,7119);
    Reward(player,naielle,34784);
    Require(player.GetQuestRewardStatus(34784),"Naielle did not reward Fun with Fungus");
    Require(!player.GetQuestRewardStatus(35070),"The second branch must be pending for the original admission check");
    Move(player,SpawnPoint(353238));
    auto& akama = FindActor(player,80078,353238);
    auto const* next = sQuestDataStore->GetQuestTemplate(34787);
    Require(next && !player.CanTakeQuest(next,false),"The next quest is listed before both branches are rewarded");
    Accept(player,akama,34787);
    Require(player.GetQuestStatus(34787) == QUEST_STATUS_NONE,"Akama accepted before Shut 'er Down was rewarded");

    Move(player,SpawnPoint(352950));
    player.UpdateZone(Zone,7116);
    Reward(player,hataaru,35070);
    Require(player.GetQuestRewardStatus(35070),"The original Hataaru did not reward Shut 'er Down");
    Move(player,SpawnPoint(353238));
    player.UpdateZone(Zone,7119);
    Accept(player,akama,34787);
    Require(player.GetQuestStatus(34787) == QUEST_STATUS_COMPLETE,"Akama did not offer the next quest after both original rewards");

    Move(player,SpawnPoint(353241));
    player.UpdateZone(Zone,7118);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto& maladaar = FindActor(player,80073,353241);
    Require(player.canSeeOrDetect(&maladaar),"The next original receiver did not appear when the branches converged");
    Reward(player,maladaar,34787);
    Require(player.GetQuestRewardStatus(34787),"The original Exarch Maladaar did not reward the quest");
    Accept(player,maladaar,35552);
    Require(player.GetQuestStatus(35552) == QUEST_STATUS_INCOMPLETE,"Maladaar did not offer Trust No One");

    LootPlayer second(KeepSession(field,"Elodor visitor who helped Hataaru first"), field, 347871, SpawnPoint(353238));
    PrepareVisitor(second,RACE_HUMAN);
    second.SetLevel(91);
    second.SetRewardedQuest(34782);
    second.SetRewardedQuest(34783);
    second.SetRewardedQuest(34785);
    second.SetRewardedQuest(35070);
    second.UpdateZone(Zone,7119);
    second.GetPhaseMgr().Recalculate();
    second.GetPhaseMgr().Update();
    Require(!second.CanTakeQuest(next,false),"Completing only the Hataaru branch allowed skipping Naielle");
    Accept(second,akama,34787);
    Require(second.GetQuestStatus(34787) == QUEST_STATUS_NONE,"The Hataaru-first visitor skipped the remaining branch");
    second.SetRewardedQuest(34784);
    Require(second.CanTakeQuest(next,false),"The reverse completion order does not unlock Akama");
    Accept(second,akama,34787);
    Require(second.GetQuestStatus(34787) == QUEST_STATUS_COMPLETE,"The reverse order did not enter the native quest log");
    second.GetSession()->SetPlayer(nullptr);

    std::cout << "PASS both Council branches and reward orders, guarded Akama offer, Maladaar turn-in and Trust No One\n";
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCouncil, false); }
