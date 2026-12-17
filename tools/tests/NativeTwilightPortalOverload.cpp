#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 QuestId = 27659, Yevaa = 46242;
constexpr uint64 YevaaGuid = 192002;

struct Portal
{
    uint32 Controller, Ascendant, Weakened;
    uint64 ControllerGuid, AscendantGuid;
};

constexpr Portal Portals[] = {
    {206018, 46258, 46273, 63634, 192164},
    {206019, 46259, 46270, 63636, 192067},
    {206017, 46256, 46272, 63635, 192285}
};

void Activate(LootPlayer& player, GameObject& controller, bool reportUse)
{
    player.SetMovedUnit(&player);
    if (reportUse)
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = controller.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(report);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = controller.GetGUID();
        player.GetSession()->HandleGameObjectUse(use);
    }
}

Creature* LoadCreature(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "A native spawn row is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
}

void CheckOverload()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27659)");
    LoadBarrensQuests(sql.c_str(), 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(192002,192164,192067,192285)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(63634,63635,63636)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(46256,46258,46259,46270,46272,46273)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=27659");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27659");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(206017,206018,206019,46256,46258,46259)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 193000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 64000);
    HashMapHolder<Pet>::SetSize(10000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    auto map = std::make_unique<Map>(0, 320, 0, DIFFICULTY_NONE);
    auto giver = LoadCreature(*map, Yevaa, YevaaGuid);
    Require(giver, "The original portal caretaker is missing");
    LootPlayer quester(KeepSession(*map, "Portal Overload quester"), *map, 40, giver->GetPosition());
    LootPlayer outsider(KeepSession(*map, "Portal Overload visitor"), *map, 41, giver->GetPosition());
    PrepareVisitor(quester, RACE_HUMAN);
    PrepareVisitor(outsider, RACE_ORC);
    quester.SetLevel(85);
    outsider.SetLevel(85);
    Accept(quester, *giver, QuestId);
    Require(quester.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Yevaa did not offer Portal Overload");

    for (auto const& portal : Portals)
    {
        auto ascendant = LoadCreature(*map, portal.Ascendant, portal.AscendantGuid);
        auto spawn = sObjectMgr->GetGOData(portal.ControllerGuid);
        Require(ascendant && spawn && spawn->id == portal.Controller, "Original portal pair did not load");
        map->LoadGrid(spawn->posX, spawn->posY);
        auto controller = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, portal.Controller, portal.ControllerGuid));
        Require(controller && dynamic_cast<SmartGameObjectAI*>(controller->AI()) && dynamic_cast<SmartAI*>(ascendant->AI()),
            "Original controller and ascendant must have their SmartAI");
        controller->Update(1000);
        Move(outsider, controller->GetPosition());
        Activate(outsider, *controller, false);
        if (baseline)
        {
            Require(ascendant->GetEntry() == portal.Weakened && outsider.GetQuestStatus(QuestId) == QUEST_STATUS_NONE,
                "The unguarded original controller did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL: unqualified visitor can debilitate the ascendant\n";
            return;
        }
        Activate(outsider, *controller, true);
        Require(ascendant->GetEntry() == portal.Ascendant, "Player without the quest changed the encounter");
        Activate(quester, *controller, false);
        Require(ascendant->GetEntry() == portal.Ascendant, "Distant interaction changed the encounter");
        Move(quester, controller->GetPosition());
        quester.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
        Activate(quester, *controller, true);
        quester.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
        Require(ascendant->GetEntry() == portal.Ascendant, "Combat interaction changed the encounter");
        Activate(quester, *controller, portal.Controller == 206019);
        Require(ascendant->GetEntry() == portal.Weakened && !quester.GetQuestObjectiveData(QuestId, portal.Weakened),
            "Controller must transform the actual ascendant and leave kill credit pending");
        Move(quester, ascendant->GetPosition());
        uint64 const health = std::max(ascendant->GetHealth(), ascendant->GetHealth(&quester));
        if (portal.Controller == 206019)
        {
            quester.DealDamage(ascendant, health * 3 / 5);
            Require(ascendant->IsAlive(), "Pet must land the finishing blow");
            LootPet pet(quester, *map);
            pet.DealDamage(ascendant, health);
        }
        else
            quester.DealDamage(ascendant, health);
        Tick(quester, 150);
        Require(!ascendant->IsAlive() && quester.GetQuestObjectiveData(QuestId, portal.Weakened) == 1,
            "The actual weakened ascendant death did not count once");
        std::cout << "PASS controlled portal transformation and actual kill " << portal.Controller << '\n';
    }
    Move(quester, giver->GetPosition());
    Reward(quester, *giver, QuestId);
    Require(quester.GetQuestRewardStatus(QuestId), "Yevaa did not reward the three ascendant kills");
    std::cout << "PASS Portal Overload complete through actual reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOverload, false); }
