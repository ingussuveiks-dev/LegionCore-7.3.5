#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Original actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original actor did not publish");
    return *actor;
}

void CheckFishgut(Map& map)
{
    auto const* data = sObjectMgr->GetGOData(105422);
    Require(data && data->id == 201578, "The original Wrenchmen poster is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* poster = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 201578, 105422));
    Require(poster, "The original Wrenchmen poster did not publish");
    Creature& molotov = Actor(map, 36749, 101089);

    LootPlayer horde(KeepSession(map, "Fishgut Horde"), map, 12, poster->GetPosition());
    PrepareVisitor(horde, RACE_GOBLIN);
    Accept(horde, *poster, 14478);
    Require(horde.GetQuestStatus(14478) == QUEST_STATUS_COMPLETE, "The real Goblin poster did not offer travel");
    Move(horde, molotov.GetPosition());
    Reward(horde, molotov, 14478);
    Require(horde.GetQuestRewardStatus(14478), "The original commander did not reward travel");

    LootPlayer alliance(KeepSession(map, "Fishgut Alliance"), map, 13, poster->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    Accept(alliance, *poster, 14478);
    Require(alliance.GetQuestStatus(14478) == QUEST_STATUS_NONE, "The Horde poster admitted an Alliance visitor");
    std::cout << "PASS 14478 original poster, faction gate and Commander Molotov reward\n";
}

void CheckWilson(Map& kalimdor, Map& hillsbrad)
{
    constexpr uint32 Quest = 41395;
    Creature& johnny = Actor(kalimdor, 52562, 170440);
    Creature& wilson = Actor(hillsbrad, 104110, 12773553);
    Require(wilson.HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Wilson's native spellclick flag is missing");

    LootPlayer player(KeepSession(kalimdor, "Due Reward"), kalimdor, 15, johnny.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(110);
    Accept(player, johnny, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Johnny offered Due Reward before Service with a Smile");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(41394);
    Accept(player, johnny, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Johnny did not offer the original grave quest");
    Reward(player, player, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Remote turn-in paid before the actual objective");

    kalimdor.RemovePlayerFromMap(&player, false);
    player.SetMap(&hillsbrad);
    player.Relocate(wilson.GetPosition());
    player.GetSession()->SetMap(&hillsbrad);
    Require(hillsbrad.AddPlayerToMap(&player, false), "Player could not enter the real Hillsbrad map");
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(110);

    LootPlayer outsider(KeepSession(hillsbrad, "Wilson outsider"), hillsbrad, 16, wilson.GetPosition());
    PrepareVisitor(outsider, RACE_ORC);
    outsider.SetLevel(110);
    ClickDebris(outsider, wilson);
    Require(outsider.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Wilson admitted a player with no quest");
    ClickDebris(player, wilson);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Wilson's native spellclick did not finish the objective");
    ClickDebris(player, wilson);
    Require(player.GetQuestObjectiveData(Quest, 104099) == 1, "Wilson objective was duplicated or lost");
    Reward(player, player, Quest);
    Require(player.GetQuestRewardStatus(Quest), "The completed objective did not support native remote reward");
    std::cout << "PASS 41395 Johnny prerequisite, Wilson native spellclick and remote reward\n";
}

void CheckRoutes()
{
    std::string quests =
#include "NativeAshranReportingQuests.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(14478,41394,41395)");
    LoadBarrensQuests(quests.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(101089,170440,12773553)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=201578");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=105422");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(14478,41395)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(14478,41395)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE id=201578 AND quest=14478");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=104110");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=104110");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 12773600);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 110000);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}},{1, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}},{1, {}}});
    Map kalimdor(1, 302, 0, DIFFICULTY_NONE);
    Map hillsbrad(0, 303, 0, DIFFICULTY_NONE);
    CheckFishgut(kalimdor);
    CheckWilson(kalimdor, hillsbrad);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRoutes, false); }