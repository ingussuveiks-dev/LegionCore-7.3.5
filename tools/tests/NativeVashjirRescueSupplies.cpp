#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY

namespace
{
constexpr uint32 RopeObject = 203312;
constexpr uint32 RopeItem = 56183;

void LoadSupplyLoot(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(203311,203312,203409)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41569,41606)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(203311,203312,203409)");
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE gameobject");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The supply probe needs a connection-local gameobject table");
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    HashMapHolder<Pet>::SetSize(300);
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(41569) && loaded.count(41606), "The original Kvaldir loot tables are missing");
    loaded.clear();
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(203311) && loaded.count(203409) && loaded.count(RopeObject), "The three original supply loot tables are missing");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
}

GameObject& SupplyAt(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original supply object has no placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(object && object->isSpawned() && object->GetGOInfo()->GetLockId() == 1691, "The original supply object or its native lock did not load");
    for (uint32 elapsed = 0; object->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        object->Update(1000);

    auto const position = object->GetPosition();
    float const x = position.GetPositionX(), y = position.GetPositionY(), z = position.GetPositionZ();
    float const floor = map.GetHeight(x, y, z + 4.f, true, 12.f);
    std::cout << "POINT " << spawn << " native area=" << map.GetAreaId(x, y, z) << " depth=" << z << " floor=" << floor << '\n';
    Require((map.getLiquidStatus(x, y, z, MAP_ALL_LIQUIDS) & LIQUID_MAP_UNDER_WATER) &&
        floor > INVALID_HEIGHT && std::abs(z - floor) < 4.f, "An archived supply spawn is outside the accessible underwater terrain");
    return *object;
}

bool TakeSupplies(LootPlayer& player, GameObject& object, uint32 item)
{
    Move(player, object.GetPosition());
    Require(object.getLootState() == GO_READY && player.CastSpell(&object, 3365, false) == SPELL_CAST_OK,
        "The original supply chest did not admit its native open cast");
    Advance(player, 9000);
    if (player.GetLootGUID() != object.GetGUID())
        return false;
    auto loot = object.IsPersonal() ? player.GetPersonalLoot(object.GetGUID()) : &object.loot;
    Require(loot, "The original supply chest opened without a native loot object");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const match = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& reward) { return reward.Loot.ItemID == item; });
    auto const count = player.GetItemCount(item);
    if (match != response.Items.end())
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), match->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    player.GetSession()->DoLootRelease(object.GetGUID());
    return player.GetItemCount(item) == count + 1;
}

void CheckRescueSupplies()
{
    char const* admission = std::getenv("LEGION_DESPERATE_ADMISSION_MIGRATION");
    char const* migration = std::getenv("LEGION_VASHJIR_ROPE_MIGRATION");
    Require(admission && *admission, "The supply probe requires the deployed rescue admission migration");
    LoadRescueQuests(admission, nullptr, "(41569,41606)");
    LoadSupplyLoot(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const& route = horde ? Horde : Alliance;
    uint32 const kitQuest = route.Preparations[1], ropeQuest = route.Preparations[2];
    uint32 const kitObject = horde ? 203409 : 203311, kitItem = horde ? 56251 : 56181;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = Actor(map, route.Officer, route.OfficerSpawn);
    Creature& engineer = Actor(map, route.Engineer, route.EngineerSpawn);
    LootPlayer player(KeepSession(map, "Vashj'ir rescue supplies"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    Require(!LootTemplates_Gameobject.HaveQuestLootForPlayer(kitObject, &player) &&
        !LootTemplates_Gameobject.HaveQuestLootForPlayer(RopeObject, &player), "A player without the quests could loot supplies");
    player.SetRewardedQuest(route.LosingGround);
    Accept(player, officer, route.DesperatePlan);
    Move(player, engineer.GetPosition());
    Reward(player, engineer, route.DesperatePlan);
    Require(player.GetQuestRewardStatus(route.DesperatePlan), "Native Desperate Plan handoff did not unlock the supplies");
    Accept(player, engineer, kitQuest);
    Require(player.IsActiveQuest(kitQuest) && LootTemplates_Gameobject.HaveQuestLootForPlayer(kitObject, &player) &&
        !LootTemplates_Gameobject.HaveQuestLootForPlayer(horde ? 203311 : 203409, &player), "The same-faction kit was not scoped to its active quest");
    for (uint64 spawn = horde ? 75797 : 75800, last = horde ? 75799 : 75803;
        spawn <= last && !player.HasItemCount(kitItem); ++spawn)
        TakeSupplies(player, SupplyAt(map, kitObject, spawn), kitItem);
    Require(player.GetQuestStatus(kitQuest) == QUEST_STATUS_COMPLETE && player.GetItemCount(kitItem) == 1,
        "An actual faction kit did not complete Come Prepared");
    Move(player, engineer.GetPosition());
    Reward(player, engineer, kitQuest);
    Require(player.GetQuestRewardStatus(kitQuest) && !player.HasItemCount(kitItem), "The real engineer did not accept the recovered faction kit");

    Accept(player, engineer, ropeQuest);
    Require(player.IsActiveQuest(ropeQuest) && LootTemplates_Gameobject.HaveQuestLootForPlayer(RopeObject, &player),
        "The original rope quest and its loot are not active");
    if (!migration || !*migration)
    {
        Require(!WorldDatabase.Query("SELECT 1 FROM gameobject WHERE id=203312 LIMIT 1"), "The missing coil placement did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native Coil of Kvaldir Rope loot has no world spawns\n";
    }
    else
    {
        for (uint64 spawn = 240151; spawn <= 240164; ++spawn)
        {
            GameObject& coil = SupplyAt(map, RopeObject, spawn);
            if (!player.HasItemCount(RopeItem, 8))
                TakeSupplies(player, coil, RopeItem);
        }
        Require(player.GetItemCount(RopeItem) == 8 && player.GetQuestStatus(ropeQuest) == QUEST_STATUS_COMPLETE,
            "The authentic seabed loot did not provide eight quest ropes");
    }

    if (!migration || !*migration)
    {
        auto enemies = WorldDatabase.Query("SELECT guid,id FROM creature WHERE map=0 AND areaId=4966 AND id IN(41569,41606) ORDER BY guid");
        Require(enemies && enemies->GetRowCount() >= 16, "The Kvaldir do not provide enough distinct loot trials");
        for (uint32 index = 0; index < enemies->GetRowCount() && !player.HasItemCount(RopeItem, 8); ++index)
        {
            auto fields = enemies->Fetch();
            Creature& target = Actor(map, fields[1].GetUInt32(), fields[0].GetUInt64());
            if (index % 2 == 0)
                KillAndTake(player, player, target, RopeItem);
            else
            {
                CollectionPet pet(player, map);
                pet.Relocate(target.GetPosition());
                KillAndTake(player, pet, target, RopeItem);
            }
            enemies->NextRow();
        }
    }

    Require(player.GetItemCount(RopeItem) == 8 && player.GetQuestStatus(ropeQuest) == QUEST_STATUS_COMPLETE,
        "Eight real ropes did not complete Unfurling Plan");
    Move(player, engineer.GetPosition());
    Reward(player, engineer, ropeQuest);
    Require(player.GetQuestRewardStatus(ropeQuest) && !player.HasItemCount(RopeItem), "The real engineer did not accept eight recovered ropes");
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(!player.IsActiveQuest(route.HonorAndPrivilege), "Two genuine supply rewards admitted the rescue without Hostile Waters");
    player.SetRewardedQuest(route.Preparations[0]);
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(player.GetQuestStatus(route.HonorAndPrivilege) == QUEST_STATUS_INCOMPLETE, "The completed preparations did not admit the rescue");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS faction kit and eight genuine " << (migration && *migration ? "seabed" : "Kvaldir-drop")
        << " ropes through the original handoff and rescue admission\n";
}
}

#ifndef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRescueSupplies, false); }
#endif
