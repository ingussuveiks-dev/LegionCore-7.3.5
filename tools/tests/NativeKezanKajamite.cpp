#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "SpellPackets.h"

void AddSC_kezan_kajamite();

namespace
{
constexpr uint32 Kajamite = 14124, Bomb = 48768, Blast = 67682, Deposit = 195488, Chunk = 195492, Ore = 48766;
constexpr uint32 MapId = 648, FirstDeposit = 63249, LastDeposit = 63278, RequiredOre = 12;

void LoadKajamite()
{
    std::string const quests = "(14116,14120,14124,14125)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid=189843");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=195488");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195488,195492,195493)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195492");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14124) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(66301,67682))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(59087,91551) AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=67682");
    if (auto const* path = std::getenv("LEGION_KEZAN_KAJAMITE_MIGRATION"))
    {
        auto const scripts = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
        Require(scripts && scripts->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The bomb binding must use the isolated spell-script table");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        std::ifstream input(path);
        Require(bool(input), "The staged bomb binding must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                for (uint8 pass = 0; pass < 2; ++pass)
                    WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 4);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kezan_kajamite();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

GameObject& FindDeposit(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Deposit, "The deposit must use its native Kezan placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* deposit = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Deposit, spawn));
    Require(deposit && deposit->GetGOInfo()->ScriptId, "The deposit must load its original script binding");
    return *deposit;
}

void ThrowBomb(LootPlayer& player, GameObject& deposit)
{
    VisitMulgore(player, deposit);
    deposit.Update(10000);
    auto const* item = player.GetItemByEntry(Bomb);
    Require(item, "The accepted player must carry a bomb");
    Require(deposit.getLootState() == GO_READY && deposit.isSpawned(), "The bomb must reach a live deposit");

    auto bombReady = [&] { return !player.HasSpellCooldown(Blast) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(sSpellMgr->GetSpellInfo(Blast)); };
    for (uint32 step = 0; step < 300 && !bombReady(); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(bombReady(), "The native bomb cooldown must finish before the next throw");

    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Blast;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Blast, deposit.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    Position destination = deposit.GetPosition();
    if (!player.IsWithinLOS(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ()))
        destination = player.GetPosition();
    Require(deposit.GetExactDist(&destination) <= 5.0f &&
        player.IsWithinLOS(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ()),
        "The bomb must land at a visible destination within its original radius of the deposit");
    use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, destination};
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 step = 0; step < 20; ++step)
        Tick(player, 250);
}

std::list<GameObject*> FindFragments(GameObject& deposit)
{
    std::list<GameObject*> fragments;
    deposit.GetGameObjectListWithEntryInGrid(fragments, Chunk, 60.0f);
    fragments.remove_if([&deposit](GameObject const* fragment)
        { return !fragment->isSpawned() || fragment->GetSummonerGUID() != deposit.GetGUID(); });
    fragments.sort();
    fragments.unique();
    return fragments;
}

void CollectChunk(LootPlayer& player, GameObject& object)
{
    VisitMulgore(player, object);
    if (!object.IsWithinDistInMap(&player, INTERACTION_DISTANCE))
        Move(player, object.GetPosition());
    object.Update(10000);
    Require(object.isSpawned() && object.getLootState() == GO_READY && player.HasQuestForItem(Ore),
        "The original chunk must be ready while the player's objective needs ore");
    Require(object.IsWithinDistInMap(&player, INTERACTION_DISTANCE), "The player must actually stand within looting distance of the chunk");
    Require(player.CastSpell(&object, 6478, false) == SPELL_CAST_OK, "The real chunk must open with the native kneeling spell");
    for (uint32 step = 0; step < 20; ++step)
        Tick(player, 250);
    if (player.GetLootGUID() != object.GetGUID())
    {
        std::cerr << "Missing chunk loot for actor " << object.GetGUIDLow() << " from deposit " << object.GetSummonerGUID().GetCounter()
            << ", distance=" << object.GetExactDist(&player) << ", phase=" << object.InSamePhase(&player)
            << ", state=" << object.getLootState() << ", lifetime=" << object.GetRespawnTime() - GameTime::GetGameTime() << '\n';
        throw std::runtime_error("The chunk must open a native loot window");
    }
    auto* loot = object.IsPersonal() ? player.GetPersonalLoot(object.GetGUID()) : &object.loot;
    Require(loot, "Native chunk loot must be present");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto entry = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Ore; });
    Require(entry != response.Items.end(), "The chunk must hold its actual quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), entry->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = object.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckKajamite()
{
    LoadKajamite();
    Map map(MapId, 394, 0, DIFFICULTY_NONE);
    auto& foreman = *Spawn(map, 34872, 189843);
    LootPlayer player(KeepSession(map, "Kajamite miner"), map, 361413, foreman.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 completed : {14116, 14120})
        player.SetRewardedQuest(completed);
    VisitMulgore(player, foreman);
    Accept(player, foreman, Kajamite);
    Require(player.GetQuestStatus(Kajamite) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Bomb) == 1,
        "Foreman Dampwick must offer the quest and the original bomb");

    auto& deposit = FindDeposit(map, FirstDeposit);
    bool const candidate = std::getenv("LEGION_KEZAN_KAJAMITE_MIGRATION") != nullptr;
    if (candidate)
    {
        VisitMulgore(player, deposit);
        deposit.Update(10000);
        WorldPackets::GameObject::GameObjectUse interact{WorldPacket(CMSG_GAME_OBJ_USE)};
        interact.Guid = deposit.GetGUID();
        player.GetSession()->HandleGameObjectUse(interact);
        Require(FindFragments(deposit).empty() && deposit.getLootState() == GO_READY, "An ordinary deposit interaction cannot replace the bomb");
    }
    ThrowBomb(player, deposit);
    auto fragments = FindFragments(deposit);
    Require(!fragments.empty(), "The bomb must liberate real ore chunks");
    if (candidate)
    {
        Require(fragments.size() <= 4, "One native explosion must liberate at most four chunks from this deposit");
        for (auto const* chunk : fragments)
            Require(chunk->GetRespawnTime() - GameTime::GetGameTime() <= 30, "A missed chunk must expire in thirty seconds");
    }
    auto& fragment = *fragments.front();
    CollectChunk(player, fragment);
    Require(player.GetItemCount(Ore) == 1, "The native loot packet must store one genuine ore chunk");
    Abandon(player, Kajamite);
    Require(!player.GetItemCount(Bomb) && !player.GetItemCount(Ore), "Abandonment must remove both the provided bomb and the acquired ore");

    VisitMulgore(player, foreman);
    Accept(player, foreman, Kajamite);
    Require(player.GetQuestStatus(Kajamite) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Bomb) == 1,
        "A fresh acceptance must provide a new bomb and start with no ore");
    for (uint32 spawn = FirstDeposit + 1; spawn <= LastDeposit && player.GetItemCount(Ore) < RequiredOre; ++spawn)
    {
        auto& next = FindDeposit(map, spawn);
        if (next.getLootState() == GO_JUST_DEACTIVATED)
            continue;
        ThrowBomb(player, next);
        auto chunks = FindFragments(next);
        if (chunks.empty())
        {
            Require(next.getLootState() == GO_READY, "An untargeted deposit must remain available");
            std::cout << "The native spell did not reach deposit " << spawn << " from the tested position\n";
            continue;
        }
        Require(chunks.size() <= 4, "Each opened deposit must provide only one set of native chunks");
        for (auto* chunk : chunks)
        {
            if (player.GetItemCount(Ore) == RequiredOre)
                break;
            CollectChunk(player, *chunk);
        }
    }
    Require(player.GetQuestStatus(Kajamite) == QUEST_STATUS_COMPLETE, "Twelve real chunks must complete the original quest");
    VisitMulgore(player, foreman);
    Reward(player, foreman, Kajamite);
    Require(player.GetQuestRewardStatus(Kajamite) && !player.GetItemCount(Bomb) && !player.GetItemCount(Ore),
        "Dampwick must consume the twelve chunks and remove the supplied bomb");
    std::cout << "PASS Liberate the Kaja'mite real bomb, native chunks, abandonment, retry and Dampwick reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKajamite, false); }
