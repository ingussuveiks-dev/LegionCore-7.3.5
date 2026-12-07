#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Tanaan = 1464;
constexpr uint32 EyeQuest = 38274;
constexpr uint32 Prerequisite = 38272;
constexpr uint32 Holder = 240570;
constexpr uint32 ChieftainEye = 122575;
constexpr uint32 KilroggEye = 122574;
constexpr uint32 Guardian = 91538;
constexpr uint64 FirstHolder = 116235;

void LoadHolders()
{
    LoadBarrensQuests(
#include "NativeEyeOfKilroggHolders.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=297741");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=38274");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1464 AND id=240570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=240570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=240570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN (240570,91538)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=91538");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=4 AND SourceGroup=240570) OR (SourceTypeOrReferenceId=22 AND SourceEntry=240570) OR (SourceTypeOrReferenceId=30 AND SourceEntry IN (122574,122575))");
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
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    sQuestDataStore->LoadGameObjectForQuests();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
}

GameObject& FindHolder(Map& map, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == Holder, "An original Eye Holder is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Tanaan, Holder, guid));
    Require(object && object->isSpawned() && object->IsPersonal(), "The original personal Eye Holder did not load");
    object->Update(5000);
    return *object;
}

void Open(LootPlayer& player, GameObject& holder)
{
    Move(player, holder.GetPosition());
    auto lock = sLockStore.LookupEntry(holder.GetGOInfo()->GetLockId());
    Require(lock, "The holder is missing its original lock");
    bool opensNormally = false;
    for (uint8 slot = 0; slot < MAX_LOCK_CASE; ++slot)
        opensNormally |= lock->Type[slot] == LOCK_KEY_SKILL && lock->Index[slot] == LOCKTYPE_OPEN;
    Require(opensNormally, "The holder no longer accepts the native opening spell");
    player.CastSpell(&holder, 3365, false);
    Tick(player, 7000);
}

void Take(LootPlayer& player, GameObject& holder, uint32 item, bool canStore = true)
{
    uint32 const before = player.GetItemCount(item, false);
    auto loot = player.GetPersonalLoot(holder.GetGUID());
    Require(player.GetLootGUID() == holder.GetGUID() && loot, "The native spell did not open the personal loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    if (response.Items.size() != 1 || response.Items.front().Loot.ItemID != item)
        throw std::runtime_error("Expected eye " + std::to_string(item) + " from holder " + std::to_string(holder.GetDBTableGUIDLow()) +
            " after " + std::to_string(player.GetItemCount(ChieftainEye, false)) + " chieftain eyes. Visible items: " +
            std::to_string(response.Items.size()));
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = holder.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(item, false) == before + uint32(canStore), "The native packet lost or duplicated the eye");
}

uint16 FillBackpack(LootPlayer& player)
{
    uint16 lastPosition = 0;
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec position;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, 25, 1);
        if (result == EQUIP_ERR_INV_FULL)
            return lastPosition;
        Require(result == EQUIP_ERR_OK && !position.empty() && player.StoreNewItem(position, 25, true),
            "The test could not fill the backpack");
        lastPosition = position.front().pos;
    }
    throw std::runtime_error("The backpack did not become full");
}

void CheckHolders()
{
    LoadHolders();
    Map map(Tanaan, 538, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetCreatureData(297741);
    Require(placement, "Braknoth's original placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, 91324, 297741));
    Require(giver && giver->hasQuest(EyeQuest), "Braknoth's original offer did not load");
    LootPlayer alliance(KeepSession(map, "Eye of Kilrogg Alliance"), map, 834, giver->GetPosition());
    LootPlayer horde(KeepSession(map, "Eye of Kilrogg Horde"), map, 835, giver->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto player : {&alliance, &horde})
    {
        player->SetLevel(100);
        Accept(*player, *giver, EyeQuest);
        Require(player->GetQuestStatus(EyeQuest) == QUEST_STATUS_NONE, "The offer bypassed its prerequisite");
    }

    auto& first = FindHolder(map, FirstHolder);
    Require(!first.ActivateToQuest(&horde), "The holder shows a quest interaction without the quest");
    const_cast<RewardedQuestSet&>(alliance.getRewardedQuests()).insert(Prerequisite);
    Accept(alliance, *giver, EyeQuest);
    Require(alliance.GetQuestStatus(EyeQuest) == QUEST_STATUS_INCOMPLETE, "The Alliance could not accept Braknoth's quest");
    if (std::getenv("EYE_HOLDER_BASELINE"))
    {
        Require(!first.GetGOInfo()->GetLootId() && LootTemplates_Gameobject.GetLootFor(Holder), "The expected disconnected loot source was absent");
        Open(alliance, first);
        auto loot = alliance.GetPersonalLoot(first.GetGUID());
        Require(!loot || !loot->hasItemFor(&alliance), "The original holder already dispensed quest loot");
        std::cout << "EXPECTED COUNTERFACTUAL: native holder opens with an existing but unreachable loot table\n";
        return;
    }

    Open(horde, first);
    auto deniedLoot = horde.GetPersonalLoot(first.GetGUID());
    Require(!deniedLoot || !deniedLoot->hasItemFor(&horde), "The holder dispensed an eye without quest admission");
    Require(!horde.IsPlayerLootCooldown(first.GetGUIDLow(), TYPE_GUID) && horde.GetSummonList(Guardian)->empty(),
        "An ineligible attempt consumed the holder or summoned its guardian");
    Move(horde, giver->GetPosition());
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(Prerequisite);
    Accept(horde, *giver, EyeQuest);
    Require(horde.GetQuestStatus(EyeQuest) == QUEST_STATUS_INCOMPLETE, "The Horde could not accept Braknoth's quest");
    for (uint64 offset = 0; offset < 6; ++offset)
    {
        auto& holder = FindHolder(map, FirstHolder + offset);
        uint32 const item = offset < 5 ? ChieftainEye : KilroggEye;
        for (auto player : {&alliance, &horde})
        {
            Require(holder.ActivateToQuest(player), "The holder did not show an active quest interaction");
            if (offset == 5 && player == &alliance)
            {
                uint16 position = FillBackpack(*player);
                Require(position, "The full backpack did not contain a removable item");
                Open(*player, holder);
                Take(*player, holder, item, false);
                Require(!player->IsPlayerLootCooldown(holder.GetGUIDLow(), TYPE_GUID) && !player->GetQuestObjectiveData(EyeQuest, KilroggEye),
                    "Full bags consumed the holder or credited the eye");
                player->DestroyItem(uint8(position >> 8), uint8(position & 0xFF), true);
            }
            size_t const guardians = player->GetSummonList(Guardian)->size();
            Open(*player, holder);
            Take(*player, holder, item);
            Require(player->IsPlayerLootCooldown(holder.GetGUIDLow(), TYPE_GUID), "Storing the eye did not consume this holder for the looter");
            Require(player->GetSummonList(Guardian)->size() == guardians + size_t(offset < 5), "The guardian did not match the holder stage");
            Require(player->GetQuestStatus(EyeQuest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(EyeQuest, 91475),
                "Looting the eye completed the still pending ritual");
        }
    }
    Require(alliance.GetItemCount(ChieftainEye, false) == 5 && alliance.GetItemCount(KilroggEye, false) == 1 &&
        horde.GetItemCount(ChieftainEye, false) == 5 && horde.GetItemCount(KilroggEye, false) == 1,
        "The native twelve openings returned the wrong faction or stage loot");
    std::cout << "PASS quest admission, two factions sharing six personal holders, first-five guardians, full-bag retry, duplicate loot packets and pending ritual\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckHolders, false);
}
