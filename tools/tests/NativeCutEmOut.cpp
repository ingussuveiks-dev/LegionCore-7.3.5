#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_wod_frostfire_ridge();

namespace
{
constexpr uint32 MapId = 1116, QuestId = 36516, Prerequisite = 36505;
constexpr uint32 Knife = 116246, KnifeSpell = 171204, Hide = 116195, Pitch = 116351;
constexpr uint32 Clefthoof = 72162;
constexpr uint32 Sootweed = 235888;
constexpr uint64 FirstPlant = 25190501, LastPlant = 25190515;

void LoadCutEmOut()
{
    LoadBarrensQuests(
#include "NativeCutEmOut.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(336501,336055,336058,336059,336063,336066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=36516");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=36516");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=171204");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=171204");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=72162");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE skinning_loot_template AS SELECT * FROM legion_world.skinning_loot_template WHERE Entry=72162");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=235888 AND map=1116");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=235888");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=235888");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_frostfire_ridge();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    if (!sConfigMgr->GetBoolDefault("NativeCutEmOut.Baseline", false))
        sConditionMgr->LoadConditions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original clefthoof loot did not load");
    Require((LootTemplates_Skinning.*Access(LoadLootTableTag{}))() == 2, "Original clefthoof skinning loot did not load");
    if (!sConfigMgr->GetBoolDefault("NativeCutEmOut.Baseline", false))
    {
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, uint32(LastPlant + 1));
        sObjectMgr->LoadGameObjectTemplate();
        sObjectMgr->LoadGameobjects();
        Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "Original pitch loot did not load");
        sQuestDataStore->LoadGameObjectForQuests();
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "A required Frostfire actor has no original spawn");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "A required Frostfire actor did not load");
    return actor;
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void UseKnife(LootPlayer& player)
{
    auto knife = player.GetItemByEntry(Knife);
    Require(knife && knife->IsInWorld() && player.CanUseItem(knife) == EQUIP_ERR_OK, "The original issued knife is absent or unusable");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = knife->GetGUID();
    use.bagIndex = knife->GetBagSlot();
    use.slot = knife->GetSlot();
    use.Cast.SpellID = KnifeSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, KnifeSpell, QuestId, SPELL_CAST_TYPE_NORMAL);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(KnifeSpell));
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

GameObject* FindSootweed(Map& map, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == Sootweed && spawn->mapid == MapId, "A camp plant is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto plant = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Sootweed, guid));
    Require(plant && plant->isSpawned() && plant->GetAreaId() == 6850, "The original plant template is unavailable in the camp");
    float const ground = map.GetHeight(spawn->posX, spawn->posY, spawn->posZ + 3.0f, true, 6.0f);
    Require(std::abs(ground - spawn->posZ) < 0.1f, "Reconstructed plant is off its terrain floor");
    return plant;
}

void OpenPlant(LootPlayer& player, GameObject& plant)
{
    auto lock = sLockStore.LookupEntry(plant.GetGOInfo()->GetLockId());
    Require(lock, "Sootweed lost its native lock");
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL && (lock->Index[index] == LOCKTYPE_OPEN || lock->Index[index] == LOCKTYPE_OPEN_KNEELING))
        {
            uint32 const spell = lock->Index[index] == LOCKTYPE_OPEN ? 3365 : 6478;
            player.CastSpell(&plant, spell, false);
            Tick(player, 4000);
            return;
        }
    Require(false, "Unexpected Sootweed lock action");
}

uint32 TakePitch(LootPlayer& player, GameObject& plant)
{
    Require(player.GetLootGUID() == plant.GetGUID(), "Eligible player did not open the native plant loot");
    auto loot = player.GetPersonalLoot(plant.GetGUID());
    Require(loot && loot->personal, "Sootweed lost its native personal container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Pitch &&
        response.Items.front().Quantity >= 1 && response.Items.front().Quantity <= 2, "Original pitch roll changed");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = plant.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return response.Items.front().Quantity;
}

void CheckCutEmOut()
{
    LoadCutEmOut();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCutEmOut.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto giver = FindActor(map, 85751, 336501);
    LootPlayer player(KeepSession(map, "Cut Em Out native probe"), map, 687, giver->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    player.SetPhaseId({3362}, false);
    WalkTo(player, giver->GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Prerequisite);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Knife, 1),
        "The original questgiver did not start the quest and issue the knife");

    uint32 hides = 0;
    for (uint64 guid : {336055u, 336058u, 336059u, 336063u})
    {
        auto corpse = FindActor(map, Clefthoof, guid);
        WalkTo(player, corpse->GetPosition());
        UseKnife(player);
        Require(player.GetItemCount(Hide) == hides, "A living clefthoof yielded a quest hide");
        corpse->LowerPlayerDamageReq(uint32(corpse->GetMaxHealth()));
        corpse->SetLootRecipient(&player);
        if (hides == 1)
        {
            LootPet pet(player, map);
            pet.Kill(corpse, false);
        }
        else
            player.Kill(corpse, false);
        Require(corpse->getDeathState() == CORPSE && corpse->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE),
            "The original clefthoof did not leave a native skinnable corpse");
        if (!baseline && !hides)
        {
            std::vector<uint8> filled;
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
                if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    ItemPosCountVec position;
                    position.emplace_back((INVENTORY_SLOT_BAG_0 << 8) | slot, sObjectMgr->GetItemTemplate(2589)->GetMaxStackSize());
                    Require(player.StoreNewItem(position, 2589, true), "Cannot fill the native bag for the refund check");
                    filled.push_back(slot);
                }
            UseKnife(player);
            Require(!player.HasItemCount(Hide, 1) && !corpse->HasAura(KnifeSpell),
                "A full bag consumed the corpse without storing the hide");
            for (uint8 slot : filled)
                player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        }
        UseKnife(player);
        if (baseline)
        {
            Require(!player.GetItemCount(Hide), "The baseline unexpectedly produced a quest hide");
            std::cout << "EXPECTED COUNTERFACTUAL: unbound native knife does not award the hide from a valid corpse\n";
            return;
        }
        ++hides;
        Require(player.GetItemCount(Hide) == hides && corpse->HasAura(KnifeSpell) &&
            corpse->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE), "The native transform did not yield one hide and preserve ordinary skinning");
        UseKnife(player);
        Require(player.GetItemCount(Hide) == hides, "Cutting the same corpse repeatedly awarded another hide");
    }

    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Pitch, 1),
        "The hide route bypassed the independent sootweed objective");

    auto first = FindSootweed(map, FirstPlant);
    LootPlayer visitor(KeepSession(map, "Ineligible Sootweed visitor"), map, 688, first->GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetPhaseId({3362}, false);
    OpenPlant(visitor, *first);
    Require(visitor.GetLootGUID() != first->GetGUID() && !visitor.HasItemCount(Pitch, 1), "An ineligible visitor opened an active player's plant");
    uint32 collected = 0;
    for (uint64 guid = FirstPlant; guid <= LastPlant; ++guid)
    {
        auto plant = FindSootweed(map, guid);
        if (collected >= 15)
            continue;
        WalkTo(player, plant->GetPosition());
        OpenPlant(player, *plant);
        collected += TakePitch(player, *plant);
        Require(player.GetItemCount(Pitch) == collected, "The advertised pitch was not stored");
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && collected >= 15,
        "The original hide and pitch counts did not complete the quest");

    WalkTo(visitor, giver->GetPosition());
    visitor.SetLevel(90);
    const_cast<RewardedQuestSet&>(visitor.getRewardedQuests()).insert(Prerequisite);
    Accept(visitor, *giver, QuestId);
    WalkTo(visitor, first->GetPosition());
    OpenPlant(visitor, *first);
    Require(TakePitch(visitor, *first) == visitor.GetItemCount(Pitch), "The second player did not get independent native plant loot");
    WorldPackets::Quest::QuestLogRemoveQuest discard{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    discard.Entry = visitor.FindQuestSlot(QuestId);
    visitor.GetSession()->HandleQuestLogRemoveQuest(discard);
    Require(visitor.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !visitor.HasItemCount(Knife, 1) && !visitor.HasItemCount(Pitch, 1),
        "Abandoning left the issued knife or its collected pitch");
    WalkTo(visitor, giver->GetPosition());
    Accept(visitor, *giver, QuestId);
    Require(visitor.HasItemCount(Knife, 1) && !visitor.HasItemCount(Pitch, 1), "The restarted quest did not issue a fresh knife");

    // The last plant can yield two pitch when the player still needs one.
    // Exercise that valid reward inventory even if this run rolled exactly fifteen.
    if (collected == 15)
        Require(player.AddItem(Pitch, 1), "The fixture could not prepare the extra pitch from a final two-item roll");
    Require(player.GetItemCount(Pitch) == 16, "The reward check requires the possible surplus pitch");
    WalkTo(player, giver->GetPosition());
    Reward(player, *giver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Hide, 1) && !player.HasItemCount(Pitch, 1),
        "Original Gaoda must reward the quest and remove the remaining quest-only materials");
    std::cout << "PASS native quest knife, four player/pet corpses, duplicate denial, native camp loot and Gaoda reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckCutEmOut);
}
