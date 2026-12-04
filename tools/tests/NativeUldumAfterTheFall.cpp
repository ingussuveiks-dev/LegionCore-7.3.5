#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"

namespace
{
constexpr uint32 Kalimdor = 1, AfterTheFall = 27624, Previous = 27431, DoTheHonors = 27669, Harrison = 45296;
constexpr uint32 Opening = 6477;
struct WatcherHead
{
    uint32 Entry, Item;
    uint64 Spawn;
};
constexpr WatcherHead Heads[] = {{205884,61044,910941}, {205886,61975,910942}, {205887,61977,910943}, {205889,61976,36968}};

void LoadAfterTheFall()
{
    LoadBarrensQuests(
#include "NativeUldumAfterTheFall.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=259908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(910941,910942,910943,36968)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27624,27669)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27624,27669)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load native NPC strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN (34757,34758,34759,34760)";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 4, "Each original Watcher Head must load one quest orb");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kalimdor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kalimdor,{}}});
}

void CollectOrb(LootPlayer& player, GameObject& head, uint32 item)
{
    Move(player, head.GetPosition());
    for (uint32 elapsed = 0; head.getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        head.Update(1000);
    Require(head.getLootState() == GO_READY, "A Watcher Head did not reach its native ready state");
    Require(head.GetGOInfo()->GetLockId() == 93 && player.CastSpell(&head, Opening, false) == SPELL_CAST_OK,
        "A Watcher Head did not accept the native tinkering opening spell");
    Advance(player, 9000);
    auto loot = head.IsPersonal() ? player.GetPersonalLoot(head.GetGUID()) : &head.loot;
    Require(loot && player.GetLootGUID() == head.GetGUID(), "The head did not open a native loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item, "A Watcher Head offered another object's orb");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), response.Items.front().LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(head.GetGUID());
    Require(player.GetItemCount(item) == 1, "A native Watcher Head failed to give exactly one orb");
}

void CheckAfterTheFall()
{
    LoadAfterTheFall();
    bool const horde = sConfigMgr->GetBoolDefault("NativeUldumAfterTheFall.Horde", false);
    Map map(Kalimdor, 355, 0, DIFFICULTY_NONE);
    auto& harrison = *Spawn(map, Harrison, 259908);
    LootPlayer player(KeepSession(map, "After the Fall"), map, 852, harrison.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(85);
    Accept(player, harrison, AfterTheFall);
    Require(player.GetQuestStatus(AfterTheFall) == QUEST_STATUS_NONE, "Harrison skipped Tipping the Balance");
    player.SetRewardedQuest(Previous);
    Accept(player, harrison, AfterTheFall);
    Require(player.GetQuestStatus(AfterTheFall) == QUEST_STATUS_INCOMPLETE, "Harrison did not offer the original quest");
    for (auto const& head : Heads)
    {
        auto placement = sObjectMgr->GetGOData(head.Spawn);
        Require(placement && placement->id == head.Entry && placement->areaId == 5431, "A Watcher Head lost its original chamber placement");
        map.LoadGrid(placement->posX, placement->posY);
        auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Kalimdor, head.Entry, head.Spawn));
        Require(object && object->isSpawned(), "A Watcher Head did not publish");
        CollectOrb(player, *object, head.Item);
    }
    Require(player.GetQuestStatus(AfterTheFall) == QUEST_STATUS_COMPLETE, "The four original orbs did not complete the quest");
    Move(player, harrison.GetPosition());
    Reward(player, harrison, AfterTheFall);
    Require(player.GetQuestRewardStatus(AfterTheFall), "Harrison did not reward the quest");
    for (auto const& head : Heads)
        Require(!player.HasItemCount(head.Item), "Harrison did not receive an original orb");
    if (player.GetQuestStatus(DoTheHonors) == QUEST_STATUS_NONE)
        Accept(player, harrison, DoTheHonors);
    Require(player.GetQuestStatus(DoTheHonors) == QUEST_STATUS_INCOMPLETE, "Harrison did not offer Do the Honors");
    std::cout << "PASS native After the Fall four original Watcher Heads, distinct orb loot, reward and Do the Honors\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckAfterTheFall, false);
}
