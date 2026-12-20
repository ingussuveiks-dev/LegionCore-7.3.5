#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 LostIsles = 648, GetOurStuffBack = 14014, Tools = 46828, Crate = 195201;

void LoadToolCrates()
{
    std::string const quests = "(14014,14237,14245,14248,14474,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=189984");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=195201 AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=14014)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=67851 AND quest_start=14014");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The crate probe requires an isolated phase table");
    // Load the deployed shore-phase row into the older disposable fixture.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE area=4720 AND autocast=1 AND aura_spell=0 AND quest_end=14237 AND quest_end_status=74");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 7);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

GameObject& FindLostIslesObject(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original game object placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, entry, spawn));
    Require(object && object->IsInWorld(), "The original game object must load into the grid");
    return *object;
}

void LootQuestChestItem(LootPlayer& player, GameObject& crate, uint32 item, bool allowOtherLoot = false)
{
    VisitMulgore(player, crate);
    Require(crate.InSamePhase(&player) && crate.ActivateToQuest(&player), "An eligible player must see the real quest crate");
    crate.Update(10000);
    Require(crate.getLootState() == GO_READY, "The loaded crate must finish its native readiness update");
    auto const* lock = sLockStore.LookupEntry(crate.GetGOInfo()->GetLockId());
    Require(lock, "The original DB2 crate lock is missing");
    uint32 spell = 0;
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL && (lock->Index[index] == LOCKTYPE_OPEN || lock->Index[index] == LOCKTYPE_OPEN_KNEELING))
        {
            spell = lock->Index[index] == LOCKTYPE_OPEN ? 3365 : 6478;
            break;
        }
    Require(spell, "The crate must use an ordinary lock category");
    Require(player.CastSpell(&crate, spell, false) == SPELL_CAST_OK, "The original crate lock opening must start");
    Tick(player, 6000);
    Require(player.GetLootGUID() == crate.GetGUID(), "The lock must open actual crate loot");
    auto* loot = crate.IsPersonal() ? player.GetPersonalLoot(crate.GetGUID()) : &crate.loot;
    Require(loot, "The opened crate must own its loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    if (response.Items.empty())
        std::cout << "POINT empty crate spawn=" << crate.GetDBTableGUIDLow() << " personal=" << crate.IsPersonal()
            << " state=" << unsigned(crate.getLootState()) << " generated=" << loot->quest_items.size()
            << " eligible=" << player.HasQuestForItem(item) << " team=" << player.GetTeam() << std::endl;
    auto const questItem = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& entry) { return entry.Loot.ItemID == item; });
    Require(questItem != response.Items.end() && (allowOtherLoot || response.Items.size() == 1), "The chest must expose the affected quest item");
    auto const before = player.GetItemCount(item);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), questItem->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(item) == before + 1, "The actual loot packet must store a quest item");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = crate.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckToolCrates()
{
    LoadToolCrates();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 35650, 189984);
    LootPlayer player(KeepSession(map, "Lost Isles tool crates"), map, 361410, sassy.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, sassy);
    Accept(player, sassy, GetOurStuffBack);
    Require(!player.IsActiveQuest(GetOurStuffBack), "The original prerequisite must gate Sassy's offer");
    player.SetRewardedQuest(14474);
    Accept(player, sassy, GetOurStuffBack);
    Require(player.IsActiveQuest(GetOurStuffBack), "Sassy must offer the quest after the prerequisite");
    VisitMulgore(player, sassy);
    Require(player.HasAura(67851), "The accepted quest must publish the shore phase");

    LootQuestChestItem(player, FindLostIslesObject(map, Crate, 63356), Tools);
    Abandon(player, GetOurStuffBack);
    auto const* baseline = std::getenv("LEGION_LOST_ISLES_CRATES_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Require(player.GetItemCount(Tools) == 1, "The original logic must reproduce retaining the looted tool");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 14014 retains a tool from the original crate on abandonment" << std::endl;
        return;
    }

    Require(!player.GetItemCount(Tools), "Quest abandonment must clear the looted tool");
    Require(!FindLostIslesObject(map, Crate, 63357).ActivateToQuest(&player), "An inactive quest must not enable an unused crate's quest loot");
    VisitMulgore(player, sassy);
    Accept(player, sassy, GetOurStuffBack);
    for (uint32 spawn = 63357; spawn <= 63364; ++spawn)
        LootQuestChestItem(player, FindLostIslesObject(map, Crate, spawn), Tools);
    Require(player.GetQuestStatus(GetOurStuffBack) == QUEST_STATUS_COMPLETE, "Eight actual crate tools must complete the original objective");
    VisitMulgore(player, sassy);
    Reward(player, sassy, GetOurStuffBack);
    Require(player.GetQuestRewardStatus(GetOurStuffBack) && !player.GetItemCount(Tools), "Sassy must take the eight tools and reward the quest");
    std::cout << "PASS Quest 14014 native acceptance, nine original tool crates, abandonment, reacceptance and reward" << std::endl;
}
}

#ifndef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckToolCrates, false); }
#endif
