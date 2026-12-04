#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"

namespace
{
constexpr uint32 EasternKingdoms = 0, DemonChainQuest = 28123, Previous = 28043, FuryUnbound = 28133;
constexpr uint32 Chain = 206724, ItemChain = 63036, Zaela = 47417, Narkrall = 47618;
constexpr uint32 Opening = 6478;

void LoadDemonChain()
{
    LoadBarrensQuests(
#include "NativeTwilightDemonChain.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(152578,910940)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=47618");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=910939");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28123,28133)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28123,28133)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load native NPC strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureTemplateAddons();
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
    loot += " WHERE Entry=206724";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original chain loot was not loaded");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original Dragonmaw actor placement was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor, "An original Dragonmaw actor did not publish");
    return *actor;
}

void CheckDemonChain()
{
    LoadDemonChain();
    Map map(EasternKingdoms, 352, 0, DIFFICULTY_NONE);
    auto& zaela = Actor(map, Zaela, 152578);
    auto& narkrall = Actor(map, Narkrall, 910940);
    auto chain = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, Chain, 910939));
    Require(chain && chain->GetExactDist(&narkrall) < 4.0f && chain->GetGOInfo()->GetLockId() == 43 &&
        narkrall.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && narkrall.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC) &&
        narkrall.getStandState() == UNIT_STAND_STATE_DEAD,
        "The original chain and fallen Narkrall were not placed together");

    LootPlayer horde(KeepSession(map, "The Demon Chain Horde"), map, 846, zaela.GetPosition());
    LootPlayer alliance(KeepSession(map, "The Demon Chain Alliance"), map, 847, zaela.GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    horde.SetLevel(85);
    alliance.SetLevel(85);
    Accept(horde, zaela, DemonChainQuest);
    Require(horde.GetQuestStatus(DemonChainQuest) == QUEST_STATUS_NONE, "Zaela skipped the prior Dragonmaw quest");
    alliance.SetRewardedQuest(Previous);
    Accept(alliance, zaela, DemonChainQuest);
    Require(alliance.GetQuestStatus(DemonChainQuest) == QUEST_STATUS_NONE &&
        !LootTemplates_Gameobject.HaveQuestLootForPlayer(Chain, &alliance), "The Alliance could accept or loot the Dragonmaw quest");
    horde.SetRewardedQuest(Previous);
    Accept(horde, zaela, DemonChainQuest);
    Require(horde.GetQuestStatus(DemonChainQuest) == QUEST_STATUS_INCOMPLETE && LootTemplates_Gameobject.HaveQuestLootForPlayer(Chain, &horde),
        "Zaela did not offer the original quest and its quest loot");

    horde.CastSpell(chain, Opening, false);
    Advance(horde, 9000);
    Require(horde.GetLootGUID() != chain->GetGUID() && !horde.HasItemCount(ItemChain), "The chain opened while the player was still at Zaela");
    Move(horde, chain->GetPosition());
    for (uint32 elapsed = 0; chain->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        chain->Update(1000);
    Require(chain->getLootState() == GO_READY, "The chain did not reach its native ready state");
    auto lock = sLockStore.LookupEntry(chain->GetGOInfo()->GetLockId());
    Require(lock && lock->Type[1] == LOCK_KEY_SKILL && lock->Index[1] == LOCKTYPE_OPEN_KNEELING &&
        horde.CastSpell(chain, Opening, false) == SPELL_CAST_OK, "The original chain did not accept the native kneeling opening spell");
    Advance(horde, 9000);
    auto loot = chain->IsPersonal() ? horde.GetPersonalLoot(chain->GetGUID()) : &chain->loot;
    Require(loot && horde.GetLootGUID() == chain->GetGUID(), "The chain opened without its native loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &horde, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == ItemChain, "The chain did not offer its one authentic quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), response.Items.front().LootListID);
    horde.GetSession()->HandleAutostoreLootItemOpcode(take);
    horde.GetSession()->HandleAutostoreLootItemOpcode(take);
    horde.GetSession()->DoLootRelease(chain->GetGUID());
    Require(horde.GetItemCount(ItemChain) == 1 && horde.GetQuestStatus(DemonChainQuest) == QUEST_STATUS_COMPLETE,
        "The native loot repeated the item or failed to complete the quest");
    Move(horde, zaela.GetPosition());
    Reward(horde, zaela, DemonChainQuest);
    Require(horde.GetQuestRewardStatus(DemonChainQuest) && !horde.HasItemCount(ItemChain), "Zaela did not reward the quest and receive the chain");
    if (horde.GetQuestStatus(FuryUnbound) == QUEST_STATUS_NONE)
        Accept(horde, zaela, FuryUnbound);
    Require(horde.GetQuestStatus(FuryUnbound) == QUEST_STATUS_INCOMPLETE, "Zaela did not offer Fury Unbound after receiving the chain");
    std::cout << "PASS native The Demon Chain faction admission, original opening, loot, reward and Fury Unbound\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDemonChain, false);
}
