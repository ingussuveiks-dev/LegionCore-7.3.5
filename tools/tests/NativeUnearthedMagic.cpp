#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MapInstanced.h"

namespace
{
struct MineRoute
{
    uint32 Quest, Map, JuniorMap, Faction, Trainer, Object, Item;
    uint64 TrainerSpawn, StoneSpawn;
    uint8 Race, OppositeRace;
    uint32 Training;
    float X, Y, NearbyFloor;
};

constexpr MineRoute Routes[] = {
    {38241, 1159, 1331, ALLIANCE, 85418, 240357, 122458, 261365, 25300924, RACE_HUMAN, RACE_ORC, 119467, 1906.f, 80.f, 84.f},
    {38242, 1153, 1330, HORDE, 79858, 240358, 122467, 261263, 25300925, RACE_ORC, RACE_HUMAN, 125610, 5478.f, 4452.f, 144.f},
};
constexpr uint32 TrainingStone = 122457;

void LoadMines()
{
    LoadBarrensQuests(
#include "NativeUnearthedMagic.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261365,261263)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38241,38242)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(38241,38242)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(240357,240358) OR guid IN(106975,130638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(240357,240358,232534,233443)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(240357,240358)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(38241,38242)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() >= 1, "The original Alliance Strange Stone lost its loot");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    auto const maps = std::unordered_map<uint32,std::vector<uint32>>{{1153,{}},{1159,{}},{1330,{}},{1331,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

class Visitor : public LootPlayer
{
public:
    Visitor(Map& map, uint32 low, uint8 race, Position const& location) :
        LootPlayer(KeepSession(map, "Strange Stone visitor"), map, low, location)
    {
        PrepareVisitor(*this, race);
        SetLevel(100);
    }

    ~Visitor()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }
};

void CollectStone(Visitor& player, GameObject& chest, MineRoute const& route)
{
    Move(player, chest.GetPosition());
    Require(player.CastSpell(&chest, 3365, false) == SPELL_CAST_OK, "The original Strange Stone lock could not open");
    Tick(player, 7000);
    auto* loot = player.GetPersonalLoot(chest.GetGUID());
    Require(loot && player.GetLootGUID() == chest.GetGUID(), "The real Strange Stone loot window did not open");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == route.Item, "The stone did not supply the faction's quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(route.Item) == 1 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "Native stone loot did not finish the correct objective exactly once");
}

void CheckMine(MineRoute const& route, bool baseline)
{
    bool tierThree = false;
    for (auto const* site : sGarrSiteLevelStore)
        tierThree |= site->MapID == route.Map && site->GarrLevel == 3;
    Require(tierThree, "The tested mine map is not a native tier-three garrison");

    MapInstanced parent(route.Map, 509);
    InstanceMap map(route.Map, 509, route.Map, DIFFICULTY_NORMAL, &parent);
    map.LoadGrid(route.X, route.Y);
    float const floor = map.GetHeight(route.X, route.Y, route.NearbyFloor + 5.f, true, 18.f);
    std::cout << "SITE " << route.Map << ' ' << route.X << ' ' << route.Y << ' ' << floor << '\n';
    Require(std::abs(floor - route.NearbyFloor) <= 12.f, "The original map point has no nearby mine floor");
    auto const* placement = sObjectMgr->GetGOData(route.StoneSpawn);
    if (baseline)
    {
        Require(!placement && (LootTemplates_Gameobject.GetLootFor(route.Object) != nullptr) == (route.Faction == ALLIANCE),
            "The original data did not reproduce the missing Strange Stone source");
        return;
    }

    Require(placement, "The native garrison instance has no Strange Stone placement");
    Visitor player(map, route.Quest * 10, route.Race, Position(route.X, route.Y, floor));
    auto* chest = player.FindNearestGameObject(route.Object, 15.f);
    Require(chest && chest->isSpawned() && chest->IsPersonal() && chest->GetDBTableGUIDLow() == route.StoneSpawn &&
        std::abs(chest->GetPositionZ() - floor) < .35f,
        "The original Strange Stone is missing or off the mine floor");
    auto const* trainerSpawn = sObjectMgr->GetCreatureData(route.TrainerSpawn);
    Require(trainerSpawn, "The original garrison trainer placement is missing");
    Move(player, Position(trainerSpawn->posX, trainerSpawn->posY, trainerSpawn->posZ, trainerSpawn->orientation));
    auto* trainer = player.FindNearestCreature(route.Trainer, 15.f, true);
    Require(trainer && trainer->GetDBTableGUIDLow() == route.TrainerSpawn &&
        trainer->hasQuest(route.Quest) && trainer->hasInvolvedQuest(route.Quest), "The original garrison quest relations are missing");
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Accept(player, *trainer, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Untrained characters received Unearthed Magic");
    {
        MapInstanced juniorParent(route.JuniorMap, 510);
        InstanceMap junior(route.JuniorMap, 510, route.JuniorMap, DIFFICULTY_NORMAL, &juniorParent);
        Visitor trainee(junior, route.Quest * 10 + 1, route.Race, trainer->GetPosition());
        trainee.learnSpell(route.Training, false, 0, false);
        Require(!trainee.CanTakeQuest(quest, false), "The tier-two garrison offered the tier-three assignment");
    }
    Visitor foreign(map, route.Quest * 10 + 2, route.OppositeRace, trainer->GetPosition());
    foreign.learnSpell(route.Training, false, 0, false);
    Accept(foreign, *trainer, route.Quest);
    Require(foreign.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The opposing faction could accept Unearthed Magic");
    player.learnSpell(route.Training, false, 0, false);
    Accept(player, *trainer, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The trained player was denied the original quest");
    Visitor ally(map, route.Quest * 10 + 3, route.Race, trainer->GetPosition());
    ally.learnSpell(route.Training == 119467 ? 125610 : 119467, false, 0, false);
    Accept(ally, *trainer, route.Quest);
    Require(ally.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The alternate training spell was rejected");
    chest->Update(5000);
    Require(chest->ActivateToQuest(&player) && !chest->ActivateToQuest(&foreign),
        "The Strange Stone did not indicate the active quest objective");
    CollectStone(player, *chest, route);
    CollectStone(ally, *chest, route);
    for (auto* collected : {&player, &ally})
    {
        Move(*collected, trainer->GetPosition());
        Reward(*collected, *trainer, route.Quest);
        Require(collected->GetQuestRewardStatus(route.Quest) && !collected->HasItemCount(route.Item) &&
            collected->GetItemCount(TrainingStone) == 1, "The original faction trainer did not award the Ultimate Battle-Training Stone");
    }
}

void CheckMines()
{
    LoadMines();
    bool const baseline = std::getenv("UNEARTHED_MAGIC_BASELINE") != nullptr;
    for (auto const& route : Routes)
        CheckMine(route, baseline);
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: both Strange Stone placements and the Horde loot entry were missing\n";
    else
        std::cout << "PASS both tier-three garrison offers, real Strange Stone loot and native Ultimate Battle-Training Stone rewards\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckMines, false);
}
