#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"

void AddSC_invisible_ramparts();

namespace
{
constexpr uint32 Ramparts = 34780, Zone = 6719;
constexpr uint32 Hataaru = 80075, Crystal = 230856, Console = 230933, Charged = 161644;
constexpr uint64 HataaruSpawn = 352640, CrystalSpawn = 118909, ConsoleSpawn = 118914;
constexpr uint32 PylonEntries[] = {80086, 80148, 80149};

void LoadRamparts()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34779,34780,34781,34782)");
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=352640");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(118909,118913,118914,118918,118922)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34780");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=34781");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest IN(34780,34781)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 49 AND 52");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 49 AND 52) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(80075,80086,80148,80149,80108,230933)) "
        "OR (SourceTypeOrReferenceId=17 AND SourceEntry=161644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(80075,80086,80148,80149,80108)) OR (source_type=1 AND entryorguid=230933) "
        "OR (source_type=9 AND entryorguid IN(8008600,8014800,8014900,8010800,8010801,8010802))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80075,80108)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(80075,80108,8010800,8010801,8010802)");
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
#ifndef INVISIBLE_RAMPARTS_ORIGINAL
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_invisible_ramparts();
    sScriptMgr->SwapScriptContext(true);
#endif
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& FindRampartsObject(LootPlayer& player, uint32 entry, uint64 spawn, bool moveToObject = true)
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

Creature& FindPylon(LootPlayer& player, uint32 entry)
{
    auto const& summons = *player.GetSummonList(entry);
    Require(summons.size() == 1, "The original spell did not publish exactly one pylon");
    auto* pylon = player.GetMap()->GetCreature(summons.front());
    Require(pylon && player.canSeeOrDetect(pylon), "The owner's pylon is missing");
    return *pylon;
}

void ObserveRamparts()
{
    LoadRamparts();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(field, "Elodor crystal courier"), field, 347800, SpawnPoint(HataaruSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    auto& crystal = FindRampartsObject(player, Crystal, CrystalSpawn);
    player.UpdateZone(Zone, 7117);
#ifndef INVISIBLE_RAMPARTS_ORIGINAL
    Require(!crystal.ActivateToQuest(&player), "A crystal is advertised before the quest is accepted");
#endif
    crystal.Use(&player);
    Advance(player,1500);
#ifdef INVISIBLE_RAMPARTS_ORIGINAL
    Require(player.HasAura(Charged), "The old version did not reproduce pre-quest crystal use");
    player.RemoveAurasDueToSpell(Charged);
#else
    Require(!player.HasAura(Charged), "A crystal was usable before the quest was accepted");
#endif

    Move(player, SpawnPoint(HataaruSpawn));
    player.UpdateZone(Zone,7117);
    player.SetPhaseId({5084},false);
    auto& hataaru = FindActor(player,Hataaru,HataaruSpawn);
    player.SetRewardedQuest(34779);
    Accept(player,hataaru,Ramparts);
    Advance(player,1500);
    Require(player.GetQuestStatus(Ramparts) == QUEST_STATUS_INCOMPLETE, "Hataaru did not give the pylon quest");
    for (uint32 entry : PylonEntries)
    {
        auto& pylon = FindPylon(player, entry);
#ifndef INVISIBLE_RAMPARTS_ORIGINAL
        Require(pylon.HasQuestObjectScope(), "A pylon was published without the player's accepted-quest scope");
#endif
        pylon.DespawnOrUnsummon();
    }
    field.RemoveAllObjectsInRemoveList();
    Advance(player,3000);
#ifdef INVISIBLE_RAMPARTS_ORIGINAL
    Require(player.GetQuestStatus(Ramparts) == QUEST_STATUS_INCOMPLETE && !player.FindNearestCreature(80086,120.0f,true),
        "The old version did not reproduce missing pylons after loss");
    std::cout << "EXPECTED COUNTERFACTUAL the original crystal can be used without the quest and the pylons do not recover\n";
#else
    for (uint32 entry : PylonEntries)
        Require(FindPylon(player, entry).HasQuestObjectScope() && !player.GetQuestObjectiveData(Ramparts, entry),
            "Pylon recovery must restore the actor without credit");

    LootPlayer second(KeepSession(field, "Second crystal courier"), field, 347801, SpawnPoint(HataaruSpawn));
    PrepareVisitor(second, RACE_HUMAN);
    second.SetLevel(91);
    second.UpdateZone(Zone, 7117);
    second.SetPhaseId({5084}, false);
    second.SetRewardedQuest(34779);
    Accept(second, hataaru, Ramparts);
    Advance(second, 1500);
    auto& secondaryCourierPylon = FindPylon(second, PylonEntries[0]);
    Require(!second.canSeeOrDetect(&FindPylon(player, PylonEntries[0])),
        "Two simultaneous couriers see each other's pylons");
    auto& foreignCrystal = FindRampartsObject(second, Crystal, 118922);
    foreignCrystal.Use(&second);
    Advance(second, 1500);
    Require(second.HasAura(Charged), "The second courier could not take a crystal");
    auto& primary = FindPylon(player, PylonEntries[0]);
    Move(second, primary.GetPosition());
    primary.AI()->MoveInLineOfSight_Safe(&second);
    Require(second.HasAura(Charged) && !second.GetQuestObjectiveData(Ramparts, PylonEntries[0]),
        "A foreign pylon consumed the second courier's crystal or advanced their quest");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = second.FindQuestSlot(Ramparts);
    second.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(secondaryCourierPylon.IsQuestObjectExpired() && !primary.IsQuestObjectExpired(),
        "Abandonment affected the wrong courier's pylon scope");
    Advance(second, 1000);
    Require(!second.HasAura(Charged), "The dropped assignment retained its charged crystal");

    uint64 const pickupSpawns[] = {CrystalSpawn, 118913, 118918};
    for (unsigned index = 0; index < std::size(PylonEntries); ++index)
    {
        uint32 const entry = PylonEntries[index];
        auto& pylon = FindPylon(player, entry);
        auto& pickup = FindRampartsObject(player, Crystal, pickupSpawns[index]);
        Require(pickup.ActivateToQuest(&player), "The eligible player's original workshop crystal is inactive");
        pickup.Use(&player);
        Advance(player, 1500);
        Require(player.HasAura(Charged) && !pickup.ActivateToQuest(&player), "Only one crystal should be carried at a time");
        pylon.AI()->MoveInLineOfSight_Safe(&player);
        Require(player.HasAura(Charged) && !player.GetQuestObjectiveData(Ramparts, entry), "A distant pylon consumed a crystal");

        Move(player, pylon.GetPosition());
        pylon.AI()->MoveInLineOfSight_Safe(&player);
        Require(!player.HasAura(Charged) && player.GetQuestObjectiveData(Ramparts, entry) == 1,
            "The original pylon did not consume the crystal and award exactly one objective");
        Require(pylon.HasAura(161614), "The original pylon glow did not initialize before activation");
        for (unsigned tick = 0; tick < 5; ++tick)
            pylon.AI()->UpdateAI(200);
        Require(!pylon.HasAura(161614) && pylon.HasAura(161638), "The native activation sequence did not replace the pylon glow");
        pylon.AI()->MoveInLineOfSight_Safe(&player);
        if (index == 0)
        {
            auto& missing = FindPylon(player, PylonEntries[1]);
            auto const old = missing.GetGUID();
            missing.DespawnOrUnsummon();
            pylon.DespawnOrUnsummon();
            field.RemoveAllObjectsInRemoveList();
            Advance(player, 3000);
            Require(player.GetSummonList(entry)->empty() && FindPylon(player, PylonEntries[1]).GetGUID() != old &&
                !player.GetQuestObjectiveData(Ramparts, PylonEntries[1]),
                "Pylon recovery reset an objective or reused the departed summon");
        }
    }

    auto& console = FindRampartsObject(player, Console, ConsoleSpawn);
    Require(player.GetQuestStatus(Ramparts) == QUEST_STATUS_COMPLETE, "The original three objectives did not complete the quest");
    Reward(player, console, Ramparts);
    Require(player.GetQuestRewardStatus(Ramparts), "The original control console did not reward Invisible Ramparts");
    Accept(player, console, 34781);
    Require(player.GetQuestStatus(34781) == QUEST_STATUS_INCOMPLETE, "The original control console did not continue to Defenstrations");
    second.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original crystal pickup, one charge per private pylon, recovery, scope cleanup and console turn-in\n";
#endif
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, ObserveRamparts, false); }
