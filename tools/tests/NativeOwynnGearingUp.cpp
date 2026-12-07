#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QuestLootChest.h"

namespace
{
constexpr uint32 Draenor = 1116;
constexpr uint32 GearingUp = 34285;
constexpr uint32 OutOfTheChains = 34281;
constexpr uint32 Owynn = 78056;
constexpr uint64 OwynnSpawn = 337900;

struct EquipmentSite
{
    uint32 Entry;
    uint32 Item;
    float X;
    float Y;
    float NearbyFloor;
};

constexpr EquipmentSite Equipment[] = {
    {228990, 110229, 7403.f, 4463.f, 187.056f},
    {229019, 110232, 7416.f, 4740.f, 180.020f},
    {228577, 110149, 7655.f, 4823.f, 129.159f},
};

void LoadEquipment()
{
    LoadBarrensQuests(
#include "NativeOwynnGearingUp.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=337900");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34281,34285)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34281,34285)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND id IN(228534,228577,228990,229019)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(228534,228577,228990,229019)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(228577,228990,229019)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    sQuestDataStore->LoadGameObjectForQuests();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor,{}}});
}

GameObject* FindEquipment(Map& map, EquipmentSite const& site)
{
    auto spawn = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u", site.Entry);
    if (!spawn)
        return nullptr;
    Require(spawn->GetRowCount() == 1, "Owynn's original source was duplicated");
    return map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Draenor, site.Entry, spawn->Fetch()[0].GetUInt64()));
}

uint32 OpenSpell(GameObject const& chest)
{
    auto lock = sLockStore.LookupEntry(chest.GetGOInfo()->GetLockId());
    Require(lock, "The original Owynn lock is missing");
    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
        if (lock->Type[i] == LOCK_KEY_SKILL)
        {
            if (lock->Index[i] == LOCKTYPE_OPEN)
                return 3365;
            if (lock->Index[i] == LOCKTYPE_OPEN_KNEELING)
                return 6478;
        }
    throw std::runtime_error("Unhandled Owynn opening lock");
}

void Open(LootPlayer& player, GameObject& chest)
{
    Move(player, chest.GetPosition());
    player.CastSpell(&chest, OpenSpell(chest), false);
    Tick(player, 7000);
}

void LootEquipment(LootPlayer& player, GameObject& chest, uint32 item)
{
    Open(player, chest);
    auto* loot = chest.IsPersonal() ? player.GetPersonalLoot(chest.GetGUID()) : &chest.loot;
    Require(player.GetLootGUID() == chest.GetGUID() && loot, "Native opening did not open the equipment chest");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item, "The chest showed the wrong equipment");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(item, false) == 1, "Native loot failed or duplicated Owynn's equipment");
}

void CheckEquipment()
{
    LoadEquipment();
    Map map(Draenor, 509, 0, DIFFICULTY_NONE);
    bool const baseline = std::getenv("OWYNN_GEARING_UP_BASELINE") != nullptr;
    for (auto const& site : Equipment)
    {
        map.LoadGrid(site.X, site.Y);
        float const floor = map.GetHeight(site.X, site.Y, site.NearbyFloor + 4.f, true, 12.f);
        std::cout << "SITE " << site.Entry << ' ' << site.X << ' ' << site.Y << ' ' << floor << '\n';
        Require(std::abs(floor - site.NearbyFloor) <= 8.f, "The 7.3.5 quest point had no nearby cave floor");
        auto* chest = FindEquipment(map, site);
        if (baseline)
            Require(!chest && !LootTemplates_Gameobject.GetLootFor(site.Entry), "Original data already offered Owynn's equipment");
        else
            Require(chest && chest->isSpawned() && std::abs(chest->GetPositionZ() - floor) < .35f,
                "The restored chest was missing or off the cave floor");
    }
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: all three original equipment templates lacked placements and loot\n";
        return;
    }

    auto const* placement = sObjectMgr->GetCreatureData(OwynnSpawn);
    Require(placement, "Owynn's original placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* owynn = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, Owynn, OwynnSpawn));
    Require(owynn && owynn->hasQuest(GearingUp) && owynn->hasInvolvedQuest(GearingUp), "Owynn's offer or receiver is missing");
    LootPlayer alliance(KeepSession(map, "Owynn equipment collector"), map, 821, owynn->GetPosition());
    LootPlayer horde(KeepSession(map, "Wrong faction equipment collector"), map, 822, owynn->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    alliance.SetLevel(100);
    horde.SetLevel(100);
    Accept(alliance, *owynn, GearingUp);
    Require(alliance.GetQuestStatus(GearingUp) == QUEST_STATUS_NONE, "The existing prerequisite was bypassed");
    for (auto* player : {&alliance, &horde})
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(OutOfTheChains);
    Accept(horde, *owynn, GearingUp);
    Require(horde.GetQuestStatus(GearingUp) == QUEST_STATUS_NONE, "The Alliance offer was available to Horde");
    Accept(alliance, *owynn, GearingUp);
    Require(alliance.GetQuestStatus(GearingUp) == QUEST_STATUS_INCOMPLETE, "Owynn did not offer Gearing Up");

    auto* first = FindEquipment(map, Equipment[0]);
    first->Update(5000);
    Require(first->getLootState() == GO_READY, "The original chest had not initialized its loot state");
    Require(QuestLootChest::IsUnavailable(*first, &horde) && !first->ActivateToQuest(&horde),
        "An ineligible visitor saw a quest interaction");
    Open(horde, *first);
    Require(!horde.GetItemCount(Equipment[0].Item, false), "An ineligible visitor received Alliance quest loot");
    Require(first->getLootState() == GO_READY, "An ineligible visitor consumed the equipment source");

    for (auto const& site : Equipment)
    {
        auto* chest = FindEquipment(map, site);
        Require(chest, "The equipment grid unexpectedly unloaded");
        chest->Update(5000);
        LootEquipment(alliance, *chest, site.Item);
        Require((alliance.GetQuestStatus(GearingUp) == QUEST_STATUS_COMPLETE) == (site.Entry == Equipment[2].Entry),
            "The active quest did not require all three different objects");
    }
    Move(alliance, owynn->GetPosition());
    Reward(alliance, *owynn, GearingUp);
    Require(alliance.GetQuestRewardStatus(GearingUp), "Owynn did not reward the quest");
    for (auto const& site : Equipment)
        Require(!alliance.GetItemCount(site.Item, false), "Native reward did not consume the actual quest equipment");
    std::cout << "PASS native prerequisite and faction admission, three original chest openings, exactly-once loot, Owynn reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckEquipment, false);
}
