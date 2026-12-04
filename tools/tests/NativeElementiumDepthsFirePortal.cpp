#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Item.h"
#include "LootPackets.h"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_elementium_depths_fire_portal();

namespace
{
constexpr uint32 EasternKingdoms = 0, Reunion = 27745, Magmatooth = 46611, Controller = 62394, ControllerSpell = 86873;
constexpr uint32 Portal = 206300, ArrivalCredit = 46677;
Position const Entrance{-5273.22f, -4418.14f, 402.741f, 2.5748f};

struct FirePortalPet : LootPet
{
    FirePortalPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadFirePortal()
{
    LoadBarrensQuests(
#include "NativeElementiumDepthsFirePortal.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(192003,910936,910937)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=910938");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=27745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=27745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=86873");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE ID=86873");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load native NPC strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sScriptDataStore->LoadSpellScriptNames();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=46611";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Magmatooth did not load his own corpse loot");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elementium_depths_fire_portal();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original cave actor was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "An original cave actor did not publish");
    return *actor;
}

void Arrive(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void UseController(LootPlayer& player)
{
    Item* item = player.GetItemByEntry(Controller);
    Require(item && item->IsInWorld(), "The portal controller was not in the actual carried inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ControllerSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 3500);
}

void CheckFirePortal()
{
    LoadFirePortal();
    bool const horde = sConfigMgr->GetBoolDefault("NativeElementiumDepthsFirePortal.Horde", false);
    bool const usePet = sConfigMgr->GetBoolDefault("NativeElementiumDepthsFirePortal.Pet", false);
    Map map(EasternKingdoms, 350, 0, DIFFICULTY_NONE);
    auto& lowerGuide = Actor(map, 46513, 910936);
    auto& upperGuide = Actor(map, 46243, 192003);
    auto& boss = Actor(map, Magmatooth, 910937);
    auto portal = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, Portal, 910938));
    Require(portal && portal->GetExactDist(&boss) < 1.0f, "Fire Portal was absent from Magmatooth's original platform");

    LootPlayer player(KeepSession(map, "A Fiery Reunion"), map, 840, lowerGuide.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(85);
    player.SetRewardedQuest(27742);
    player.SetRewardedQuest(27743);
    Accept(player, lowerGuide, Reunion);
    Require(player.GetQuestStatus(Reunion) == QUEST_STATUS_NONE, "A Fiery Reunion skipped the last rune prerequisite");
    player.SetRewardedQuest(27744);
    Accept(player, lowerGuide, Reunion);
    Require(player.GetQuestStatus(Reunion) == QUEST_STATUS_INCOMPLETE, "The original Goldmine did not offer A Fiery Reunion");

    Arrive(player, boss.GetPosition());
    Require(player.CastSpell(&player, ControllerSpell, true) != SPELL_CAST_OK && !player.HasPendingTeleport(), "The portal accepted a spell without the genuine item");
    Unit* killer = &player;
    std::unique_ptr<FirePortalPet> pet;
    if (usePet)
    {
        pet = std::make_unique<FirePortalPet>(player, map);
        pet->setFaction(player.getFaction());
        killer = pet.get();
    }
    else if (horde)
    {
        auto properties = sSummonPropertiesStore.LookupEntry(67);
        auto guardian = map.SummonCreature(46610, player.GetPosition(), properties, 10000, &player);
        Require(guardian && guardian->GetSummonerGUID() == player.GetGUID() && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
            "Could not create an actual owner-bound combat guardian");
        guardian->setFaction(player.getFaction());
        killer = guardian;
    }
    killer->DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(killer)));
    Advance(player, 150);
    Require(!boss.IsAlive() && !player.HasItemCount(Controller), "The controller appeared before native corpse loot");
    player.SendLoot(boss.GetGUID(), LOOT_CORPSE);
    Loot& loot = boss.IsPersonal() ? player.personalLoot[boss.GetGUID()] : boss.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto controller = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Controller; });
    Require(controller != response.Items.end(), "The eligible slayer could not see the original controller in the corpse loot");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), controller->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(boss.GetGUID());
    Require(player.HasItemCount(Controller) && player.GetQuestStatus(Reunion) == QUEST_STATUS_INCOMPLETE, "Loot alone bypassed the native portal");

    Arrive(player, lowerGuide.GetPosition());
    UseController(player);
    Require(!player.HasPendingTeleport() && !player.GetQuestObjectiveData(Reunion, ArrivalCredit), "The original item teleported the player away from the Fire Portal");
    Arrive(player, portal->GetPosition());
    UseController(player);
    Require(player.IsBeingTeleportedNear() && !player.GetQuestObjectiveData(Reunion, ArrivalCredit), "A native transfer request was missing or granted credit before arrival");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = upperGuide.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(player.IsBeingTeleportedNear() && !player.GetQuestObjectiveData(Reunion, ArrivalCredit), "Another mover acknowledged the portal transfer");
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Advance(player, 750);
    Require(!player.HasPendingTeleport() && player.GetExactDist(&Entrance) <= 5.0f && player.GetQuestObjectiveData(Reunion, ArrivalCredit) == 1 &&
        player.GetQuestStatus(Reunion) == QUEST_STATUS_COMPLETE, "The acknowledged teleport did not grant the one original arrival credit");

    Require(upperGuide.hasInvolvedQuest(Reunion) && player.CanInteractWithQuestGiver(&upperGuide),
        "The return placed the player beyond the original reward interaction");
    Reward(player, upperGuide, Reunion);
    Require(player.GetQuestRewardStatus(Reunion) && !player.HasItemCount(Controller), "The original Goldmine did not reward the quest and consume the portal controller");
    std::cout << "PASS native A Fiery Reunion admission, corpse loot, acknowledged portal transfer and reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFirePortal, false);
}
