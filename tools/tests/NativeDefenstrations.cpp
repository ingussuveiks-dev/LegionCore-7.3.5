#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "PhaseMgr.h"

void AddSC_elodor_defense_witness();

namespace
{
constexpr uint32 Ramparts = 34780, Zone = 6719;
constexpr uint32 Console = 230933, Witness = 231016;
constexpr uint64 ConsoleSpawn = 118914;

void LoadDefenstrations()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34779,34780,34781,34782,34783)");
    LoadBarrensQuests(query.c_str(), 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(352773,352780,352784,352785,352786,352787,352788,352791,352798,352802,352847,352899)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(118909,118913,118914,118918,118922)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34782,34783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=34781");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest IN(34780,34781)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 49 AND 52");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 49 AND 52) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(230933,231016,82287,82288,82291)) "
        "OR (SourceTypeOrReferenceId=17 AND SourceEntry=161644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(231016,82287,82288,82291)) OR (source_type=1 AND entryorguid=230933) "
        "OR (source_type=9 AND entryorguid IN(8228700))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(82287,82288,82291)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(82287,82288,82291)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(161671,161725,161726,161728,161706,161720,161721,165611,165619,165612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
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
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elodor_defense_witness();
    sScriptMgr->SwapScriptContext(true);
    LootTemplates_Creature.*Access(LootTableNameTag{}) += " WHERE Entry IN (82111,82112)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0,"The original invader loot did not load");

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& FindControlConsole(LootPlayer& player, uint32 entry, uint64 spawn, bool moveToObject = true)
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

void CheckDefenstrations()
{
    LoadDefenstrations();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetGOData(ConsoleSpawn);
    Require(placement, "Missing control console");
    LootPlayer player(KeepSession(field, "Defenstrations defender"), field, 347810,
        Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP,sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    player.UpdateZone(Zone,7117);
    auto& console = FindControlConsole(player,Console,ConsoleSpawn);
    player.SetRewardedQuest(34779);
    player.SetRewardedQuest(Ramparts);
    Accept(player,console,34781);
    Require(player.GetQuestStatus(34781) == QUEST_STATUS_INCOMPLETE,"The central console did not offer Defenstrations");
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.HasPhaseId(5086),"The accepted defense did not enter the original combat phase");

    LootPet pet(player,field);
    pet.m_ControlledByPlayer = true;
    struct Invader { uint32 Entry; uint64 Spawn; };
    Invader const enemies[] = {{82111,352773},{82111,352780},{82112,352784},{82111,352785},
        {82112,352786},{82111,352787},{82111,352788},{82112,352791}};
    uint32 count = 0;
    for (auto const& enemy : enemies)
    {
        Move(player,SpawnPoint(enemy.Spawn));
        auto* invader = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116,enemy.Entry,enemy.Spawn));
        Require(invader && invader->IsAlive() && player.canSeeOrDetect(invader),"An original invader could not participate in combat");
        invader->LowerPlayerDamageReq(invader->GetMaxHealth());
        if (count % 2)
        {
            pet.Relocate(player.GetPosition());
            pet.SetPhaseId(player.GetPhases(),false);
            pet.Kill(invader,false,nullptr);
        }
        else
            player.Kill(invader,false,nullptr);
        Advance(player,200);
        std::cout << "Defenstrations death " << enemy.Entry << " by pet=" << bool(count % 2)
                  << ", quest count=" << player.GetQuestObjectiveData(34781,82111) << '\n';
        Require(player.GetQuestObjectiveData(34781,82111) == ++count,"A native raider or priestess death did not count for its player");
    }

    Require(player.GetQuestStatus(34781) == QUEST_STATUS_COMPLETE,"Eight invaders did not complete the defense");
    FindControlConsole(player,Console,ConsoleSpawn);
    Reward(player,console,34781);
    Require(player.GetQuestRewardStatus(34781),"The central console did not issue the quest's reward");
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.HasPhaseId(5088), "The original aftermath phase did not appear after the reward");
    Require(player.GetSummonList(Witness)->empty(), "The witness began indoors before the defender reached the cue");

    Position const cuePoint{1161.03f, -1508.44f, -5.4362f};
    Move(player, cuePoint);
    Advance(player, 1500);
    auto findWitness = [&](LootPlayer& defender)
    {
        auto const& witnesses = *defender.GetSummonList(Witness);
        Require(witnesses.size() == 1, "The defender did not receive exactly one original witness cue");
        auto* witness = field.GetCreature(witnesses.front());
        Require(witness && witness->HasQuestObjectScope() && !witness->IsQuestObjectExpired(),
            "The original cue was not bound to the defender's aftermath");
        return witness;
    };
    auto findScene = [&](Creature* witness, uint32 entry)
    {
        auto const& summoned = *witness->GetSummonList(entry);
        Require(summoned.size() == 1, "An original native witness spell did not publish its actor");
        auto* actor = field.GetCreature(summoned.front());
        Require(actor && actor->HasQuestObjectScope() && actor->GetQuestObjectScope().lock() == witness->GetQuestObjectScope().lock(),
            "An original scene actor escaped the private encounter");
        return actor;
    };
    Creature* first = findWitness(player);
    auto* firstNaielle = findScene(first, 82287);
    auto* firstHataaru = findScene(first, 82288);
    auto* firstGiant = findScene(first, 82291);
    Require(player.canSeeOrDetect(firstNaielle) && player.canSeeOrDetect(firstHataaru) && player.canSeeOrDetect(firstGiant),
        "The defender cannot see the personal original scene actors");

    LootPlayer second(KeepSession(field, "Defenstrations second defender"), field, 347811,
        Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    PrepareVisitor(second, RACE_HUMAN);
    second.SetLevel(91);
    second.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(second.getLevel()));
    second.GetAchievementMgr()->CheckAllAchievementCriteria(&second);
    second.UpdateZone(Zone, 7117);
    second.SetRewardedQuest(34779);
    second.SetRewardedQuest(Ramparts);
    Accept(second, console, 34781);
    Move(second, cuePoint);
    Advance(second, 1500);
    Require(second.GetSummonList(Witness)->empty(), "An unrewarded defender started the aftermath");
    FindControlConsole(second, Console, ConsoleSpawn);
    for (unsigned index = 0; index != 8; ++index)
        second.KilledMonsterCredit(82111);
    Reward(second, console, 34781);
    Require(second.GetQuestRewardStatus(34781), "The second test defender did not receive the actual control-console reward");

    Move(second, cuePoint);
    Advance(second, 1500);
    auto* other = findWitness(second);
    auto* otherGiant = findScene(other, 82291);
    ObjectGuid const otherGiantGuid = otherGiant->GetGUID();
    Require(first != other && !player.canSeeOrDetect(otherGiant) && !second.canSeeOrDetect(firstGiant) &&
        !firstNaielle->CanTargetQuestObject(otherGiant), "Simultaneous defenders shared actors or cross-targeted their giant");
    Advance(second, 2500);
    Require(findWitness(second) == other, "Repeated updates duplicated the second player's aftermath");

    sScriptMgr->OnPlayerBeforeLogout(&second);
    Require(otherGiant->IsQuestObjectExpired() && !firstGiant->IsQuestObjectExpired(),
        "Leaving the second session disturbed the first defender's aftermath");
    field.RemoveAllObjectsInRemoveList();
    Advance(second, 1500);
    Require(findScene(findWitness(second), 82291)->GetGUID() != otherGiantGuid,
        "The already-rewarded defender could not recover the scene through the login path");

    Position const originalNaielle = firstNaielle->GetPosition();
    ObjectGuid const firstGiantGuid = firstGiant->GetGUID();
    for (uint32 elapsed = 0; elapsed < 48000; elapsed += 100)
    {
        first->Update(100);
        firstNaielle->Update(100);
        firstHataaru->Update(100);
        if (auto* giant = field.GetCreature(firstGiantGuid))
            giant->Update(100);
        Advance(player, 100);
        field.MoveAllCreaturesInMoveList();
        field.RemoveAllObjectsInRemoveList();
        if (auto* giant = field.GetCreature(firstGiantGuid); !giant || !giant->IsAlive())
            break;
    }
    Require(firstNaielle->GetExactDist(originalNaielle) > 10.0f, "Naielle did not walk the original aftermath path");
    Require(!field.GetCreature(firstGiantGuid) || !field.GetCreature(firstGiantGuid)->IsAlive(),
        "The original Naielle timeline did not end the giant encounter");

    Move(player, SpawnPoint(352847));
    auto& maraad = FindActor(player, 82348, 352847);
    Require(player.canSeeOrDetect(&maraad), "Maraad did not appear in the post-defense phase");
    Accept(player, maraad, 34782);
    Require(player.GetQuestStatus(34782) != QUEST_STATUS_NONE, "Maraad did not start The Exarch Council");
    Move(player, cuePoint);
    Advance(player, 1500);
    Require(findWitness(player) == first, "Accepting The Exarch Council started a second aftermath");

    sScriptMgr->OnPlayerBeforeLogout(&second);
    sScriptMgr->OnPlayerBeforeLogout(&player);
    second.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original combat phase, player and pet invader credit, console reward, private aftermath recovery and Maraad follow-up\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDefenstrations, false); }
