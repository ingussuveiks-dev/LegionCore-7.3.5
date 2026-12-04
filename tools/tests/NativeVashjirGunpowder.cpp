#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"

void AddSC_vashjir_gunpowder();

namespace
{
constexpr uint32 EasternKingdoms = 0, GunpowderQuest = 25602, QuestPrevious = 25384;
constexpr uint32 Samir = 39884, BuddsKeg = 203113, Gunpowder = 55143, Bonfire = 203106, LitFire = 203114, SeeLitFire = 76503;

void LoadGunpowder()
{
    LoadBarrensQuests(
#include "NativeVashjirGunpowder.inc"
        , 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(161539,161601,161131,161553)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(910944,910945,910946)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25602,25358,25459,25651)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25602,25358,25459,25651)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(25358,25459,25651)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=76503");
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
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=203113";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "Budd's original keg did not load exactly one quest loot item");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_vashjir_gunpowder();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original Vashj'ir actor was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "An original Vashj'ir actor did not publish");
    return *actor;
}

GameObject& ObjectAt(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "An original Vashj'ir object was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, entry, spawn));
    Require(object && object->isSpawned(), "An original Vashj'ir object did not publish");
    for (uint32 elapsed = 0; object->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        object->Update(1000);
    return *object;
}

void Arrive(Player& player, Position const& location)
{
    Move(player, location);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void CheckGunpowder()
{
    LoadGunpowder();
    bool const horde = sConfigMgr->GetBoolDefault("NativeVashjirGunpowder.Horde", false);
    Map map(EasternKingdoms, 358, 0, DIFFICULTY_NONE);
    auto& samir = Actor(map, Samir, 161539);
    auto& mack = Actor(map, 40983, 161131);
    auto& adarrah = Actor(map, 39883, 161601);
    auto& budd = Actor(map, 46338, 161553);
    auto& keg = ObjectAt(map, BuddsKeg, 910944);
    auto& bonfire = ObjectAt(map, Bonfire, 910945);
    auto& lit = ObjectAt(map, LitFire, 910946);
    Require(bonfire.GetExactDist(&lit) < 0.1f && keg.GetGOInfo()->GetLockId() == 1691, "Samir's bonfire or the original keg lock was displaced");

    LootPlayer player(KeepSession(map, "Samir's gunpowder"), map, 856, samir.GetPosition());
    LootPlayer observer(KeepSession(map, "Samir's unqualified visitor"), map, 857, samir.GetPosition());
    for (auto visitor : {&player, &observer})
    {
        PrepareVisitor(*visitor, horde ? RACE_ORC : RACE_HUMAN);
        visitor->SetLevel(80);
        Arrive(*visitor, samir.GetPosition());
        Accept(*visitor, samir, GunpowderQuest);
        Require(visitor->GetQuestStatus(GunpowderQuest) == QUEST_STATUS_NONE, "Samir admitted a player without his previous quest");
        Require(!visitor->HasAura(SeeLitFire) && !visitor->canSeeOrDetect(&lit), "The unlit camp already showed its reward fire");
    }
    player.SetRewardedQuest(QuestPrevious);
    Accept(player, samir, GunpowderQuest);
    Require(player.GetQuestStatus(GunpowderQuest) == QUEST_STATUS_INCOMPLETE, "Samir did not offer the original gunpowder quest");
    Require(LootTemplates_Gameobject.HaveQuestLootForPlayer(BuddsKeg, &player) && !LootTemplates_Gameobject.HaveQuestLootForPlayer(BuddsKeg, &observer),
        "The keg's quest loot was not scoped to the current player");

    Arrive(player, keg.GetPosition());
    Require(keg.getLootState() == GO_READY && player.CastSpell(&keg, 3365, false) == SPELL_CAST_OK, "The original keg did not open through its native lock");
    Advance(player, 9000);
    auto loot = keg.IsPersonal() ? player.GetPersonalLoot(keg.GetGUID()) : &keg.loot;
    Require(loot && player.GetLootGUID() == keg.GetGUID(), "The keg did not open a native loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Gunpowder, "Budd's original keg did not offer its one quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), response.Items.front().LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(keg.GetGUID());
    Require(player.GetItemCount(Gunpowder) == 1 && player.GetQuestStatus(GunpowderQuest) == QUEST_STATUS_COMPLETE && !player.HasAura(SeeLitFire),
        "Loot did not complete the original quest or lit the fire before turn-in");

    Arrive(player, samir.GetPosition());
    Reward(player, samir, GunpowderQuest);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(GunpowderQuest) && !player.HasItemCount(Gunpowder), "Samir did not reward the quest and receive its gunpowder");
    Arrive(player, lit.GetPosition());
    Arrive(observer, lit.GetPosition());
    std::cout << "Bonfire area=" << player.GetAreaId() << " displayed=" << player.canSeeOrDetect(&lit)
        << " aura=" << player.HasAura(SeeLitFire) << " observer=" << observer.canSeeOrDetect(&lit) << '\n';
    Require(player.HasAura(SeeLitFire) && player.canSeeOrDetect(&lit) && !observer.canSeeOrDetect(&lit),
        "The original bonfire did not show only after rewarding Samir's quest");
    for (auto const& offer : {std::pair{&mack,25358u}, std::pair{&adarrah,25459u}, std::pair{&budd,25651u}})
    {
        Arrive(player, offer.first->GetPosition());
        Arrive(observer, offer.first->GetPosition());
        Accept(player, *offer.first, offer.second);
        Accept(observer, *offer.first, offer.second);
        Require(player.GetQuestStatus(offer.second) != QUEST_STATUS_NONE && observer.GetQuestStatus(offer.second) == QUEST_STATUS_NONE,
            "The original follow-up offer did not respect Samir's bonfire prerequisite");
    }
    std::cout << "PASS native Vashj'ir gunpowder authentic loot, Samir's reward bonfire and three follow-up offers\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGunpowder, false);
}
