#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"

void AddSC_wod_dark_portal();

namespace
{
constexpr uint32 MapId = 1265, Zone = 7025, QuestId = 34393, Guldan = 78333, Khadgar = 78558;
constexpr uint32 FreedAura = 159260, FreedScene = 630, EntryCredit = 82573;
constexpr uint64 KhadgarSpawn = 258186, GuldanSpawn = 258104;

void LoadPortalPower()
{
    LoadBarrensQuests(
#include "NativePortalPower.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258104,258186)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(105801,105813,105817,105818)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34393");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34393");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=159260");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(630,756)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(630,756)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 110000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "The original Portal Power actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The original Portal Power actor did not load");
    return actor;
}

void Use(LootPlayer& player, uint32 entry, uint64 guid, uint32 credit)
{
    auto const spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == entry, "An original Soul Engine object is missing");
    player.GetMap()->LoadGrid(spawn->posX, spawn->posY);
    auto* object = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, guid));
    Require(object, "An original Soul Engine object did not load");
    Move(player, object->GetPosition());
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = object->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Tick(player, 4000);
    Require(player.GetQuestObjectiveData(QuestId, credit) == 1, "A real Soul Engine use did not record its native objective");
}

void CheckPortalPower()
{
    LoadPortalPower();
    bool const baseline = sConfigMgr->GetBoolDefault("NativePortalPower.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* giver = FindActor(map, Khadgar, KhadgarSpawn);
    auto* guldan = FindActor(map, Guldan, GuldanSpawn);
    LootPlayer player(KeepSession(map, "Soul Engine native probe"), map, 661, giver->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.UpdateZone(Zone, Zone);
    player.SetPhaseId({3248,3263,3824}, false);
    Require(!player.HasAura(FreedAura) && !player.HasSceneStatus(FreedScene, SCENE_LAUNCH), "The portal scene admitted an inactive quest");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(34392);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Khadgar did not admit Portal Power");

    Move(player, guldan->GetPosition());
    guldan->AI()->MoveInLineOfSight_Safe(&player);
    Tick(player, 2000);
    Require(player.GetQuestObjectiveData(QuestId, EntryCredit) == 1 && player.HasSceneStatus(756, SCENE_LAUNCH),
        "The original Gul'dan actor did not admit the prison and publish its introduction");
    Use(player, 229598, 105817, 78885);
    Use(player, 229599, 105818, 78886);
    Use(player, 229600, 105813, 78887);
    player.UpdateArea(Zone);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasAura(FreedAura), "Missing the final rune allowed the freedom scene");
    Use(player, 233104, 105801, Guldan);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The four original objects and prison arrival did not complete the quest");
    player.UpdateArea(Zone);
    Require(player.HasAura(FreedAura) == !baseline && player.HasSceneStatus(FreedScene, SCENE_LAUNCH) == !baseline,
        "Gul'dan's Freedom publication does not match the live objective completion");
    Move(player, giver->GetPosition());
    player.SetPhaseId({3248,3263,3824}, false);
    Reward(player, *giver, QuestId);
    player.UpdateArea(Zone);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasAura(FreedAura), "The original Khadgar receiver or freedom cleanup failed");
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: the original rule suppresses the Freedom scene after all five native goals\n" :
        "PASS Portal Power admission, Gul'dan prison, four original interactions, Freedom scene and Khadgar\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckPortalPower);
}