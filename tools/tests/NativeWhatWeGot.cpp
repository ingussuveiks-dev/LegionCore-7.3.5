#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "AchievementMgr.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"

namespace
{
constexpr uint32 WhatWeGot = 34824, Skaggit = 80225, SeniorPeon = 86775, Cache = 237191;
constexpr uint64 SkaggitSpawn = 344897, SeniorPeonSpawn = 344954, CacheSpawn = 129572;

void LoadFrostwallIntro(bool baseline)
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34378,34824,34461)");
    LoadBarrensQuests(query.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344918,344897,344954,344937)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=129572");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=237191");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34824");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34824");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(162714,173847)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(80225,86775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(80225,86775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup IN(80225,86775)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(80225,86775))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(80225,86775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80225,86775,80223)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE criteria_id=27157");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1152, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

bool OfferDialogue(LootPlayer& player, Creature& actor)
{
    Move(player, actor.GetPosition());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == actor.GetEntry() && menu.GetItem(0);
}

void SelectDialogue(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = actor.GetEntry();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    actor.Update(200);
    Tick(player, 200);
}

void CheckWhatWeGot()
{
    bool const baseline = std::getenv("WHAT_WE_GOT_BASELINE");
    LoadFrostwallIntro(baseline);
    uint32 const playerId = 348241;
    MapInstanced parent(1152, 0);
    GarrisonMap home(1152, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Frostwall peon work"), home, playerId, SpawnPoint(GazloweSpawn));
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(91);
    uint32 const levelXP = sObjectMgr->GetXPForLevel(player.getLevel());
    Require(levelXP > 0, "The level's XP threshold was not loaded");
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, levelXP);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};

    auto& gazlowe = FindActor(player, Receiver, GazloweSpawn);
    Move(player, SpawnPoint(SkaggitSpawn));
    auto& skaggit = FindActor(player, Skaggit, SkaggitSpawn);
    Require(skaggit.AIM_Initialize(new SmartAI(&skaggit)), "Original Skaggit SmartAI did not initialize");
    Move(player, SpawnPoint(SeniorPeonSpawn));
    auto& senior = FindActor(player, SeniorPeon, SeniorPeonSpawn);
    Require(senior.AIM_Initialize(new SmartAI(&senior)), "Original Senior Peon II SmartAI did not initialize");
    Require(OfferDialogue(player, skaggit) == baseline && OfferDialogue(player, senior) == baseline,
        "The original dialogues offered the wrong options before quest acceptance");

    player.SetRewardedQuest(Establishment);
    Move(player, gazlowe.GetPosition());
    Accept(player, gazlowe, WhatWeGot);
    Require(player.GetQuestStatus(WhatWeGot) == QUEST_STATUS_INCOMPLETE, "Gazlowe did not give What We Got");
    for (auto* peon : {&skaggit, &senior})
    {
        Require(OfferDialogue(player, *peon), "An unfulfilled original Frostwall objective did not offer dialogue");
        SelectDialogue(player, *peon);
        Require(player.GetQuestObjectiveData(WhatWeGot, peon->GetEntry()) == 1, "The original dialogue did not award its objective");
        Require(OfferDialogue(player, *peon) == baseline, "An already fulfilled Frostwall objective offered dialogue in the wrong state");
    }

    auto const* placement = sObjectMgr->GetGOData(CacheSpawn);
    Require(placement && placement->id == Cache, "The original Frostwall cache is missing");
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* cache = player.FindNearestGameObject(Cache, 7.f);
    Require(cache && cache->GetDBTableGUIDLow() == CacheSpawn, "The original cache did not publish");
    cache->Update(5000);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = cache->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    for (uint32 elapsed = 0; elapsed < 5000 && player.GetQuestStatus(WhatWeGot) == QUEST_STATUS_INCOMPLETE; elapsed += 200)
    {
        Tick(player, 200);
        cache->Update(200);
    }
    Require(player.GetCurrency(Resource) == 50, "The original cache spell did not deliver the starting resources");
    Require(player.GetQuestObjectiveData(WhatWeGot, 41325) == 1 && player.GetQuestStatus(WhatWeGot) == QUEST_STATUS_COMPLETE,
        "The native loot spell did not complete the cache investigation objective");
    player.GetSession()->HandleGameObjectUse(use);
    Tick(player, 200);
    Require(player.GetCurrency(Resource) == 50 && player.GetQuestObjectiveData(WhatWeGot, 41325) == 1,
        "Repeating the cache click duplicated resources or quest credit");
    Move(player, gazlowe.GetPosition());
    Reward(player, gazlowe, WhatWeGot);
    Require(player.GetQuestRewardStatus(WhatWeGot), "Gazlowe did not reward What We Got");
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: unaccepted and credited dialogue still appeared; " : "PASS Frostwall dialogue admission; ")
              << "native peon and cache credit, cache replay and Gazlowe reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWhatWeGot, false); }
