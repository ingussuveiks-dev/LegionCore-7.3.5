#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CombatAI.h"

void AddSC_thousand_needles();

namespace
{
constexpr uint32 Chest = 203090;
constexpr uint32 ChestTreasure = 55138;
constexpr uint32 Tony = 40958;
constexpr uint32 TonySpawn = 141130;
constexpr uint32 CageKey = 55160;
constexpr uint32 OpenChest = 3365;

void LoadHoldfastTreasure()
{
    LoadBarrensQuests(
#include "NativeHoldfastTreasure.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(140408,140405,141021,141023,141130)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1 AND id=203090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25590,25596,25609,25610,25627,25628)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25590,25596,25609,25610,25627,25628)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    for (auto store : {&LootTemplates_Gameobject, &LootTemplates_Creature})
    {
        auto& table = store->*Access(LootTableNameTag{});
        auto original = table;
        table += store == &LootTemplates_Gameobject ? " WHERE Entry=29522" : " WHERE Entry=40958";
        (store->*Access(LoadLootTableTag{}))();
        table = original;
    }
    HashMapHolder<Pet>::SetSize(1000);
    HashMapHolder<GameObject>::SetSize(200000);
}

struct TreasureRoute
{
    uint8 Race;
    uint32 Introduction;
    uint32 Starter;
    uint64 StarterSpawn;
    uint32 Receiver;
    uint64 ReceiverSpawn;
    uint32 TreasureQuest;
    uint32 KeyQuest;
};

void TakeItem(LootPlayer& player, Loot& loot, uint32 entry)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == entry)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
}

void ReleaseLoot(LootPlayer& player, ObjectGuid source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source;
    player.GetSession()->HandleLootRelease(close);
}

GameObject* LoadChest(Map& map, uint64 guid)
{
    auto placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == Chest && placement->mapid == 1, "Original underwater chest placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Chest, guid));
    Require(chest && chest->GetGoType() == GAMEOBJECT_TYPE_CHEST && chest->GetGOInfo()->GetLockId() == 1691, "Original underwater chest type or lock is wrong");
    chest->Update(5000);
    return chest;
}

void KillTony(LootPlayer& player, Creature& tony, bool petKill)
{
    auto lethal = [&tony](Unit& attacker)
    {
        uint64 const health = std::max(tony.GetHealth(), tony.GetHealth(&attacker));
        float const scale = std::max(1.0f, tony.GetHealthMultiplierForTarget(&attacker));
        attacker.DealDamage(&tony, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.SetOwnerGUID(player.GetGUID());
        pet.Relocate(tony.GetPosition());
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing true Tony Two-Tusk pet owner");
        lethal(pet);
        player.SetMinion(&pet, false);
    }
    else
        lethal(player);
    Advance(player, 1000);
    Require(!tony.IsAlive(), "Genuine Tony Two-Tusk survived the lethal hit");
}

void CheckTreasureRoute(TreasureRoute const& route, bool petKill)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto starter = Spawn(map, route.Starter, route.StarterSpawn);
    auto receiver = Spawn(map, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Holdfast native treasure hunter"), map, 2560901 + route.Race, starter->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    Accept(player, *starter, route.Introduction);
    Require(player.GetQuestStatus(route.Introduction) == QUEST_STATUS_COMPLETE, "The original barge breadcrumb was not accepted");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, route.Introduction);
    Require(player.GetQuestRewardStatus(route.Introduction), "The original cliff receiver refused the breadcrumb");
    Accept(player, *receiver, route.TreasureQuest);
    Require(player.GetQuestStatus(route.TreasureQuest) == QUEST_STATUS_INCOMPLETE, "The original Sunken Treasure did not start");
    Accept(player, *receiver, route.KeyQuest);
    Require(player.GetQuestStatus(route.KeyQuest) == QUEST_STATUS_NONE, "The island offered Two-Tusk Takedown before the diving quest");

    for (uint64 guid : {40822,40823,40824,40825,40828,40829,40831,40832,40869,40870,40871,40872,40873,40874,40875,40876})
    {
        auto chest = LoadChest(map, guid);
        Move(player, chest->GetPosition());
        Require(player.CastSpell(chest, OpenChest, false) == SPELL_CAST_OK, "The original diving chest did not admit its native opening cast");
        Advance(player, 6000);
        Require(player.GetLootGUID() == chest->GetGUID(), "The completed real chest lock did not open its loot");
        TakeItem(player, chest->loot, ChestTreasure);
        if (auto personal = player.GetPersonalLoot(chest->GetGUID()))
            TakeItem(player, *personal, ChestTreasure);
        ReleaseLoot(player, chest->GetGUID());
        if (player.GetQuestStatus(route.TreasureQuest) == QUEST_STATUS_COMPLETE)
            break;
    }
    Require(player.GetQuestStatus(route.TreasureQuest) == QUEST_STATUS_COMPLETE && player.GetItemCount(ChestTreasure, false) == 8,
        "Original underwater chests did not provide eight real treasures");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, route.TreasureQuest);
    Require(player.GetQuestRewardStatus(route.TreasureQuest), "The original treasure receiver could not reward the actual chests");
    Accept(player, *receiver, route.KeyQuest);
    Require(player.GetQuestStatus(route.KeyQuest) == QUEST_STATUS_INCOMPLETE, "The key quest did not follow true treasure reward");
    auto tony = Spawn(map, Tony, TonySpawn);
    Require(dynamic_cast<AggressorAI*>(tony->AI()), "Tony Two-Tusk lost his standard combat AI");
    Move(player, tony->GetPosition());
    KillTony(player, *tony, petKill);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = tony->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    TakeItem(player, tony->loot, CageKey);
    if (auto personal = player.GetPersonalLoot(tony->GetGUID()))
        TakeItem(player, *personal, CageKey);
    ReleaseLoot(player, tony->GetGUID());
    std::cout << "Holdfast race=" << unsigned(route.Race) << " real chests completed, pet-kill=" << petKill
        << " loot-recipient=" << (tony->GetLootRecipient() == &player) << " real-key=" << player.HasItemCount(CageKey, 1, false) << '\n';
    Require(player.GetQuestStatus(route.KeyQuest) == QUEST_STATUS_COMPLETE && player.HasItemCount(CageKey, 1, false),
        "The actual Tony Two-Tusk corpse did not deliver the cage key");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, route.KeyQuest);
    Require(player.GetQuestRewardStatus(route.KeyQuest), "The original rider could not turn in the actual cage key");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, []
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_thousand_needles();
        sScriptMgr->SwapScriptContext(true);
        LoadHoldfastTreasure();
        CheckTreasureRoute({RACE_HUMAN,25590,40554,140408,40885,141021,25609,25627}, false);
        CheckTreasureRoute({RACE_ORC,25596,40556,140405,40888,141023,25610,25628}, true);
    });
}
