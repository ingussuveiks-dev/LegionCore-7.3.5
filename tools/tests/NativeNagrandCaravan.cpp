#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "LootPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Caravan = 34598, Goods = 34514, Gobnapped = 34515;
constexpr uint32 Pyxni = 79310, Greezlex = 79312, Trader = 78991;
constexpr uint32 Cage = 230115, TraderCredit = 79011, GoodsChest = 230148, StolenGoods = 110719;
constexpr uint64 PyxniSpawn = 318345, GreezlexSpawn = 318186;
constexpr uint64 FirstCage = 121021, FirstTrader = 318514;

void LoadCaravan()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34598,34514,34515)");
    LoadBarrensQuests(query.c_str(), 3);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(318345,318186) OR (map=1116 AND id=78991)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34598,34514,34515)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34598,34514,34515)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND areaId=7052 AND id IN(230115,230148)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=230148");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(79310,79312,78991)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(79310,79312,78991)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=19 AND SourceEntry IN(34598,34514,34515)) OR (SourceTypeOrReferenceId=13 AND SourceEntry=130873) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(78991,230115))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions");
    if (conditions && conditions->Fetch()[0].GetUInt32())
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original Stolen Goods loot did not load");

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& OriginalCaravanObject(LootPlayer& player, Map& field, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original Sabermaw object is missing");
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = field.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, entry, spawn));
    Require(object, "An original Sabermaw object did not publish");
    object->Update(3000);
    return *object;
}

void TakeStolenGoods(LootPlayer& player, GameObject& chest)
{
    auto* session = player.GetSession();
    uint32 const before = player.GetItemCount(StolenGoods, false);
    for (Loot* loot : {&chest.loot, player.GetPersonalLoot(chest.GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != StolenGoods)
                continue;
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            session->HandleAutostoreLootItemOpcode(take);
        }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = chest.GetGUID();
    session->HandleLootRelease(release);
    Require(player.GetItemCount(StolenGoods, false) == before + 1, "An original chest did not yield exactly one item");
}

void CheckCaravan()
{
    LoadCaravan();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(field, "Sabermaw caravan"), field, 345980, SpawnPoint(PyxniSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(110);
    auto& pyxni = FindActor(player, Pyxni, PyxniSpawn);
    Move(player, SpawnPoint(GreezlexSpawn));
    auto& greezlex = FindActor(player, Greezlex, GreezlexSpawn);
    Accept(player, greezlex, Gobnapped);
    Accept(player, greezlex, Goods);
    auto const original = std::getenv("QIANA_RECRUITMENT_BASELINE") != nullptr;
    Require(player.IsActiveQuest(Gobnapped) == original && player.IsActiveQuest(Goods) == original,
        "The caravan continuation admission differs from the original/repaired case");
    if (!original)
    {
        auto& locked = OriginalCaravanObject(player, field, Cage, FirstCage);
        player.CastSpell(&locked, 3365, true);
        Tick(player, 200);
        Require(locked.getLootState() == GO_READY, "The cage opened before Gobnapped was active");
    }
    Move(player, SpawnPoint(PyxniSpawn));
    Accept(player, pyxni, Caravan);
    Require(player.GetQuestStatus(Caravan) == QUEST_STATUS_COMPLETE, "The original caravan breadcrumb is missing");
    Move(player, SpawnPoint(GreezlexSpawn));
    Reward(player, greezlex, Caravan);
    Require(player.GetQuestRewardStatus(Caravan), "Greezlex did not reward the breadcrumb");
    Accept(player, greezlex, Gobnapped);
    Accept(player, greezlex, Goods);
    Require(player.IsActiveQuest(Gobnapped) && player.IsActiveQuest(Goods), "The post-caravan follow-ups did not open");

    auto& cage = OriginalCaravanObject(player, field, Cage, FirstCage);
    auto* trader = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Trader, FirstTrader));
    Require(trader, "The original first trader did not publish");
    player.CastSpell(&cage, 3365, true);
    for (uint32 time = 0; time < 1200; time += 100)
    {
        Tick(player, 100);
        trader->Update(100);
    }
    Require(cage.getLootState() == GO_ACTIVATED && player.GetQuestObjectiveData(Gobnapped, Cage) == 1 &&
        player.GetQuestObjectiveData(Gobnapped, TraderCredit) == 1, "The original cage and flare did not free the first trader");
    if (original)
        std::cout << "EXPECTED COUNTERFACTUAL both Greezlex offers start before the caravan breadcrumb\n";
    else
    {
        for (uint64 spawn : {121015u,121020u,121023u,121026u,121031u,121032u,121037u,121045u,121086u,121088u})
        {
            auto& chest = OriginalCaravanObject(player, field, GoodsChest, spawn);
            player.CastSpell(&chest, 3365, true);
            Tick(player, 200);
            TakeStolenGoods(player, chest);
        }
        Require(player.GetQuestStatus(Goods) == QUEST_STATUS_COMPLETE, "The ten original Stolen Goods did not complete the quest");
        Move(player, SpawnPoint(PyxniSpawn));
        Reward(player, pyxni, Goods);
        Require(player.GetQuestRewardStatus(Goods) && !player.GetItemCount(StolenGoods, false),
            "Pyxni did not reward the actual stolen goods");
        std::cout << "PASS Greezlex opens both follow-ups after the caravan, the original cage releases a trader, and Pyxni rewards ten goods\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCaravan, false); }
