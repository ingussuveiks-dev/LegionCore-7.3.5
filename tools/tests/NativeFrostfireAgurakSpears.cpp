#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"
#include "MoveSplineInit.h"

namespace
{
constexpr uint32 Draenor = 1116, ObjectQuest = 34069, ScoutQuest = 34093, RopeQuest = 34070;
constexpr uint32 Item = 109056, Opening = 6478, Offer = 227504, Spear = 230858, Scout = 77210;

void LoadSpears()
{
    LoadBarrensQuests(
#include "NativeFrostfireAgurakSpears.inc"
        , 5);
    for (uint32 id : {ObjectQuest, ScoutQuest})
    {
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(addon), "Missing the original spear quest addon");
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->LoadQuestTemplateAddon(addon->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        Require(quest->ExclusiveGroup == ObjectQuest, "The two original spear offers did not share an exclusive group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=333405");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 910947 AND 910955");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34069,34093,34070)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34069,34093,34070)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=34069");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=34070");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load native NPC strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=230858";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "A lootable spear did not have its one quest item");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor,{}}});
}

GameObject& SpearAt(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 6994, "Missing a reconstructed Agurak spear placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto spear = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Draenor, entry, spawn));
    Require(spear && spear->isSpawned(), "A spear did not publish inside the Bones of Agurak");
    for (uint32 elapsed = 0; spear->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        spear->Update(1000);
    return *spear;
}

void WalkTo(LootPlayer& player, WorldObject const& target)
{
    if (player.IsWithinDistInMap(&target, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&target))
        return;
    PathGenerator route(&player);
    route.SetPathLengthLimit(1000.0f);
    Require(route.CalculatePath(target.GetPosition()) && (route.GetPathType() & PATHFIND_NORMAL) && route.GetTotalLength() > 0.0f,
        "A restored spear or the scout could not be reached on foot");
    Movement::MoveSplineInit movement(player);
    movement.MovebyPath(route.GetPath());
    movement.SetVelocity(player.GetSpeed(MOVE_RUN));
    auto duration = movement.Launch();
    Require(duration > 0, "The real walking spline did not launch");
    Advance(player, duration + 1000);
    Require(player.IsWithinDistInMap(&target, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&target),
        "The real walking spline did not reach the interaction point");
}

void Gather(LootPlayer& player, GameObject& spear)
{
    uint32 const before = player.GetItemCount(Item);
    WalkTo(player, spear);
    Require(spear.GetGOInfo()->GetLockId() == 43 && spear.getLootState() == GO_READY &&
        player.CastSpell(&spear, Opening, false) == SPELL_CAST_OK,
        "A restored spear did not open through the original kneeling lock");
    Advance(player, 9000);
    auto loot = spear.IsPersonal() ? player.GetPersonalLoot(spear.GetGUID()) : &spear.loot;
    Require(loot && player.GetLootGUID() == spear.GetGUID(), "The spear did not open its native loot window");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Item, "The ground spear did not offer exactly its one quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), response.Items.front().LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(spear.GetGUID());
    Require(player.GetItemCount(Item) == before + 1, "Repeated loot changed the amount from a single spear");
}

void CheckSpears()
{
    LoadSpears();
    bool const useScout = sConfigMgr->GetBoolDefault("NativeFrostfireAgurakSpears.Scout", false);
    uint32 const quest = useScout ? ScoutQuest : ObjectQuest;
    Map map(Draenor, 363, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(333405);
    Require(placement && placement->id == Scout, "Scout Ruk'Gan did not retain the original placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto scout = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, Scout, 333405));
    Require(scout && scout->IsAlive(), "Scout Ruk'Gan did not publish");
    auto& offer = SpearAt(map, Offer, 910947);
    LootPlayer player(KeepSession(map, "Getting the Points"), map, 869, scout->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    Accept(player, *scout, RopeQuest);
    Require(player.GetQuestStatus(RopeQuest) == QUEST_STATUS_NONE, "Scout Ruk'Gan offered the harpoon before the materials");

    if (useScout)
        Accept(player, *scout, quest);
    WalkTo(player, offer);
    Accept(player, offer, ObjectQuest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        player.GetItemCount(Item) == (useScout ? 0u : 1u), "The selected spear offer did not preserve its original starting item count");
    if (useScout)
        Require(player.GetQuestStatus(ObjectQuest) == QUEST_STATUS_NONE, "The scout offer allowed its duplicate object quest");

    for (uint64 spawn = 910948; player.GetItemCount(Item) < 5 && spawn <= 910952; ++spawn)
        Gather(player, SpearAt(map, Spear, spawn));
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Item) == 5,
        "The five legitimate spears did not complete the quest");
    WalkTo(player, *scout);
    Accept(player, *scout, ScoutQuest);
    if (!useScout)
        Require(player.GetQuestStatus(ScoutQuest) == QUEST_STATUS_NONE, "The object offer allowed its duplicate scout quest");
    Reward(player, *scout, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Item), "Scout Ruk'Gan did not reward the quest and receive its spears");
    Accept(player, *scout, RopeQuest);
    Require(player.GetQuestStatus(RopeQuest) == QUEST_STATUS_NONE, "The spears bypassed the independent coil prerequisite");
    player.SetRewardedQuest(useScout ? 34264 : 34067);
    Accept(player, *scout, RopeQuest);
    Require(player.GetQuestStatus(RopeQuest) == QUEST_STATUS_INCOMPLETE, "The genuine materials did not unlock the original harpoon offer");
    std::cout << "PASS native Getting the Points original offer, walking route, spear loot, reward and harpoon offer: " << quest << '\n';
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckSpears, false);
}
