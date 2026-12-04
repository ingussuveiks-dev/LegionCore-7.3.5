#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 MapId = 1116, Shards = 33066, Portents = 33112, Heart = 33168, Forge = 33114;
constexpr uint32 Shadow = 33116, ShardBundle = 109224, SoulTrap = 109225, ForgeSpell = 147002;
constexpr uint32 ForgeFocus = 223080;
constexpr uint64 ForgeSpawn = 400832;

void LoadGulvar()
{
    LoadBarrensQuests(
#include "NativeGulvarSoulShards.inc"
        , 5);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(33114,33116)");
    Require(addons && addons->GetRowCount() == 2, "The original Gul'var quest items are missing");
    do
    {
        auto fields = addons->Fetch();
        uint32 const id = fields[0].GetUInt32();
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(id == Forge ? QUEST_SPECIAL_FLAGS_DELIVER : QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    }
    while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(307784,307786,307871,307917,400829,400831)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33066,33168,33114,33116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33066,33168,33114,33116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(72647,72674,72677,77488) AND Item IN(106986,109186,109187,109205)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=223080");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=223080");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=147002");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400832);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, ForgeSpawn + 1);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadGameObjectTemplate();
    if (!sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ForgeBaseline", false) &&
        !sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Baseline", false))
    {
        sObjectMgr->LoadGameobjects();
        sConditionMgr->LoadConditions();
    }
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 4, "The original Gul'var quest loot rows did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "An original Gul'var placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original Gul'var actor failed to load");
    return *actor;
}

void LootQuestItem(LootPlayer& player, Creature& enemy, uint32 item, bool petKill, bool expected = true)
{
    Move(player, enemy.GetPosition());
    for (uint8 attempt = 0; attempt < 8 && !player.HasItemCount(item, 1, false); ++attempt)
    {
        if (!enemy.IsAlive())
        {
            enemy.RemoveCorpse(false);
            enemy.Respawn(false);
        }
        Require(enemy.IsAlive(), "The original enemy could not respawn");
        enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
        enemy.SetLootRecipient(&player);
        if (petKill)
        {
            LootPet pet(player, *enemy.GetMap());
            pet.Kill(&enemy, false);
        }
        else
            player.Kill(&enemy, false);
        Require(enemy.getDeathState() == CORPSE, "The quest source did not leave its native corpse");

        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        enemy.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& slot : response.Items)
            if (slot.Loot.ItemID == item)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({enemy.loot.GetGUID(), slot.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }

        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        player.RemoveLoot(enemy.GetGUID());
        if (!expected)
            break;
    }
    Require(player.HasItemCount(item, 1, false) == expected, "The native quest loot did not respect acquisition eligibility");
}

void UseShardBundle(LootPlayer& player)
{
    auto bundle = player.GetItemByEntry(ShardBundle);
    Require(bundle && bundle->IsInWorld() && player.CanUseItem(bundle) == EQUIP_ERR_OK, "The issued shard bundle is unusable");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = bundle->GetGUID();
    use.bagIndex = bundle->GetBagSlot();
    use.slot = bundle->GetSlot();
    use.Cast.SpellID = ForgeSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, ForgeSpell, Forge, SPELL_CAST_TYPE_NORMAL);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(ForgeSpell));
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 6000);
}

void CheckForge(LootPlayer& player, Creature& projection, Map& map)
{
    Require(player.GetItemCount(ShardBundle, false) == 1, "Accepting the forge quest did not provide the original shard bundle");
    Accept(player, projection, Shadow);
    Require(player.GetQuestStatus(Shadow) == QUEST_STATUS_NONE, "The projection offered the follow-up before forging");

    map.LoadGrid(1393.0f, 1001.0f);
    float const floor = map.GetHeight(1393.0f, 1001.0f, 140.0f, true, 30.0f);
    std::cout << "Native forge POI floor=" << floor << '\n';
    Require(floor > 125.0f && floor < 139.0f, "The original forge POI is not on the projection's level");

    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ForgeBaseline", false))
    {
        Require(!WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=223080"), "The baseline unexpectedly contains the forge");
        Move(player, {1393.0f, 1001.0f, floor, 0.0f});
        UseShardBundle(player);
        Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
            "The original packet created a trap without its spell focus");
        std::cout << "EXPECTED COUNTERFACTUAL: the original forge location cannot cast with its focus absent\n";
        return;
    }

    auto focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, ForgeFocus, ForgeSpawn));
    Require(focus && focus->isSpawned() && focus->GetGOInfo()->spellFocus.spellFocusType == 1829 &&
        focus->GetGOInfo()->spellFocus.radius == 12 && focus->GetAreaId() == 6857 &&
        std::abs(focus->GetPositionZ() - floor) < 0.1f,
        "The original spell focus is absent or not on the usable forge floor");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Forge);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_NONE && !player.HasItemCount(ShardBundle),
        "Abandonment retained an active quest or its issued bundle");
    LootPlayer visitor(KeepSession(map, "Gul'var visitor without the forge quest"), map, 8312, focus->GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(94);
    Require(visitor.AddItem(ShardBundle, 1), "Could not give the unqualified fixture visitor a stray shard bundle");
    UseShardBundle(visitor);
    Require(visitor.HasItemCount(ShardBundle, 1, false) && !visitor.HasItemCount(SoulTrap),
        "A visitor without the forge quest turned a stray bundle into a quest trap");
    Accept(player, projection, Forge);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(ShardBundle, false) == 1,
        "Reaccepting the quest did not replace the abandoned bundle once");

    Move(player, {1393.0f, 1001.0f, floor - 18.0f, 0.0f});
    UseShardBundle(player);
    Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
        "Forging worked from another floor or consumed the shard bundle at a distance");

    Move(player, {1393.0f, 1001.0f, floor, 0.0f});
    std::vector<uint8> filled;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            position.emplace_back((INVENTORY_SLOT_BAG_0 << 8) | slot, sObjectMgr->GetItemTemplate(2589)->GetMaxStackSize());
            Require(player.StoreNewItem(position, 2589, true), "Cannot fill the native bag for the forge retry");
            filled.push_back(slot);
        }
    UseShardBundle(player);
    Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
        "A full bag consumed the shard bundle before creating the trap");
    for (uint8 slot : filled)
        player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);

    UseShardBundle(player);
    Require(!player.HasItemCount(ShardBundle) && player.GetItemCount(SoulTrap, false) == 1 &&
        player.GetQuestStatus(Forge) == QUEST_STATUS_COMPLETE, "The native cast did not exchange the shard bundle for one quest trap");

    Move(player, projection.GetPosition());
    Reward(player, projection, Forge);
    Accept(player, projection, Shadow);
    Require(player.GetQuestRewardStatus(Forge) && !player.HasItemCount(SoulTrap) &&
        player.GetQuestStatus(Shadow) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(109246, 1, false),
        "The projection did not take the forged trap and issue the next quest trap");
    std::cout << "PASS original Gul'var spell focus, quest admission, abandonment and retries, native crafting, reward, and Shadow provision\n";
}

void CheckGulvar()
{
    LoadGulvar();
    Map map(MapId, 421, 0, DIFFICULTY_NONE);
    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Baseline", false))
    {
        Require(!sObjectMgr->GetCreatureData(400831) && sQuestDataStore->GetQuestTemplate(Heart)->prevQuests.empty(),
            "The original absence of the projection or prerequisite was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Khadgar's original turn-in projection is missing and Heart on Fire has no predecessor\n";
        return;
    }

    auto& khadgar = Actor(map, 77184, 400829);
    auto& projection = Actor(map, 77417, 400831);
    auto const& site = projection.GetPosition();
    float const floor = map.GetHeight(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 4.0f, true, 30.0f);
    if (std::abs(floor - site.GetPositionZ()) > 1.0f)
        std::cerr << "Native Khadgar projection floor=" << floor << '\n';
    Require(std::abs(floor - site.GetPositionZ()) < 1.0f, "The projection is not at usable Gul'var terrain");

    LootPlayer player(KeepSession(map, "Gul'var soul shard visitor"), map, 8311, khadgar.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(94);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_NONE, "Khadgar skipped Ominous Portents");
    auto& hagra = Actor(map, 72677, 307786);
    LootQuestItem(player, hagra, 109186, false, false);
    Move(player, khadgar.GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Portents);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Khadgar did not offer Soul Shards of Summoning");
    Move(player, projection.GetPosition());
    Accept(player, projection, Heart);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_NONE, "The projection offered Heart on Fire before the shards");

    LootQuestItem(player, hagra, 109186, false);
    LootQuestItem(player, Actor(map, 72674, 307784), 109187, true);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Two shards completed the three-source quest");
    LootQuestItem(player, Actor(map, 72647, 307917), 106986, false);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_COMPLETE, "The three genuine shards did not complete their quest");
    Move(player, projection.GetPosition());
    Reward(player, projection, Shards);
    Accept(player, projection, Heart);
    Require(player.GetQuestRewardStatus(Shards) && player.GetQuestStatus(Heart) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the shards and open Heart on Fire");
    Accept(player, projection, Forge);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_NONE, "The projection offered the forge before the heart");

    LootQuestItem(player, Actor(map, 77488, 307871), 109205, true);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_COMPLETE, "Krosnis's actual loot did not complete Heart on Fire");
    Move(player, projection.GetPosition());
    Reward(player, projection, Heart);
    Accept(player, projection, Forge);
    Require(player.GetQuestRewardStatus(Heart) && player.GetQuestStatus(Forge) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the heart and open Forging the Soul Trap");
    std::cout << "PASS native Gul'var sources, player and pet loot, both original projection rewards, and the next quest gate\n";
    CheckForge(player, projection, map);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGulvar);
}
