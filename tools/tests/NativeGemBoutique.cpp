#define main InnReferenceMain
#include "NativeDraenorInnGuests.cpp"
#undef main
#include "DraenorGemBoutique.h"
#include "ItemEnchantmentMgr.h"
#include "QueryCallback.h"
#include <thread>

namespace
{
void CheckSavedAssignment(InnPlayer& owner, uint64 followerId, uint32 expectedBuilding)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    owner.Estate.SaveToDB(transaction);
    auto write = CharacterDatabase.AsyncCommitTransaction(transaction);
    Require(write.m_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && write.m_future.get(),
        "Native garrison save failed in the character fixture");

    auto fetch = [&owner](CharacterDatabaseStatements id)
    {
        auto* statement = CharacterDatabase.GetPreparedStatement(id);
        statement->setUInt64(0, owner.GetGUIDLow());
        PreparedQueryResult result;
        auto read = CharacterDatabase.AsyncQuery(statement);
        read.WithPreparedCallback([&result](PreparedQueryResult rows) { result = std::move(rows); });
        auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!read.InvokeIfReady())
        {
            Require(std::chrono::steady_clock::now() < deadline, "Timed out loading native garrison data");
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return result;
    };

    Garrison restored(&owner);
    Require(restored.LoadFromDB(fetch(CHAR_SEL_CHARACTER_GARRISON), {}, fetch(CHAR_SEL_CHARACTER_GARRISON_BUILDINGS),
        fetch(CHAR_SEL_CHARACTER_GARRISON_FOLLOWERS), fetch(CHAR_SEL_CHARACTER_GARRISON_FOLLOWER_ABILITIES), {}, {}, {}),
        "Saved garrison could not be loaded");
    auto const* follower = restored.GetFollower(followerId);
    Require(follower && follower->PacketInfo.CurrentBuildingID == expectedBuilding &&
        follower->PacketInfo.AbilityID == std::vector<uint32>{DraenorGemBoutique::Trait},
        "Loading the garrison did not retain the saved worker assignment and trait");
}

void CheckOrders(uint8 race, uint32 mapId)
{
    constexpr uint32 PlotId = 18;
    uint32 const OwnerId = 2456090 + race, FollowerId = 7421 + race;
    MapInstanced parent(mapId, 300);
    InstanceMap map(mapId, 300, OwnerId, DIFFICULTY_NORMAL, &parent);
    auto const* anchor = sGarrisonMgr.GetPlotGameObject(mapId, PlotId);
    Require(anchor, "The native small plot has no model anchor");
    WorldSession session(0, "Gem Boutique fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer owner(session, map, OwnerId, {anchor->Position.X, anchor->Position.Y, anchor->Position.Z, 0.f}, race);
    struct InventoryCleanup
    {
        InnPlayer& Player;
        ~InventoryCleanup()
        {
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < Player.GetInventoryEndSlot(); ++slot)
                if (Player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    Player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, false);
        }
    } inventory{owner};
    owner.SetSkill(SKILL_JEWELCRAFTING, 9, 700, 700);
    auto* plot = owner.Estate.GetPlot(PlotId);
    Require(plot, "The actual garrison manager did not initialize a small plot");
    auto& follower = owner.Estate.GetFollowers(GARRISON_TYPE_GARRISON)[FollowerId];
    follower.PacketInfo.DbID = FollowerId;
    for (auto const* link : sGarrFollowerXAbilityStore)
        if (link->GarrAbilityID == DraenorGemBoutique::Trait && link->FactionIndex == owner.Estate.GetFaction())
        {
            auto const* entry = sGarrFollowerStore.LookupEntry(link->GarrFollowerID);
            if (entry && entry->GarrTypeID == GARRISON_TYPE_GARRISON)
            {
                follower.PacketInfo.GarrFollowerID = entry->ID;
                break;
            }
        }
    Require(follower.PacketInfo.GarrFollowerID, "No matching native Draenor Jewelcrafting follower");
    follower.PacketInfo.FollowerLevel = 100;
    follower.PacketInfo.Quality = 4;
    WorldPackets::Garrison::GarrisonBuildingInfo info{};
    info.GarrBuildingID = 131;
    info.GarrPlotInstanceID = PlotId;
    plot->BuildingInfo.PacketInfo = info;
    Require(owner.Estate.AssignGemBoutiqueFollower(FollowerId, PlotId) == GARRISON_ERROR_INVALID_PLOT_BUILDING,
        "An unfinished workroom accepted a follower");
    plot->BuildingInfo.PacketInfo->Active = true;
    owner.MoveTo(map, plot->PacketInfo.PlotPos);
    auto* building = plot->CreateGameObject(&map, owner.Estate.GetFaction(), &owner.Estate);
    Require(building && map.AddToMap(building), "The authentic Gem Boutique model did not publish");

    Require(owner.Estate.AssignGemBoutiqueFollower(FollowerId, PlotId) == GARRISON_ERROR_FOLLOWER_INVALID_FOR_BUILDING,
        "The workroom accepted an unrelated follower trait");
    follower.PacketInfo.AbilityID.push_back(DraenorGemBoutique::Trait);
    follower.db_state_ability = DB_STATE_CHANGED;
    follower.PacketInfo.CurrentMissionID = 1;
    Require(owner.Estate.AssignGemBoutiqueFollower(FollowerId, PlotId) == GARRISON_ERROR_FOLLOWER_ALREADY_ON_MISSION,
        "A follower on a mission was assigned");
    follower.PacketInfo.CurrentMissionID = 0;
    auto const architectSpawn = race == RACE_ORC ? 261234u : 261339u;
    auto const* placement = sObjectMgr->GetCreatureData(architectSpawn);
    Require(placement, "The native architect table is missing");
    owner.MoveTo(map, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto const architectGuid = ObjectGuid::Create<HighGuid::Creature>(mapId, placement->id, architectSpawn);
    auto* architect = map.GetCreature(architectGuid);
    if (!architect)
    {
        auto table = std::make_unique<Creature>();
        Require(table->LoadCreatureFromDB(architectSpawn, &map), "Could not load the native architect table");
        architect = table.release();
    }
    WorldPackets::Garrison::GarrisonAssignFollowerToBuilding assign{WorldPacket(CMSG_GARRISON_ASSIGN_FOLLOWER_TO_BUILDING)};
    assign.NpcGUID = architect->GetGUID();
    std::cout << "TABLE " << architect->GetGUID().ToString() << ' ' << architect->GetUInt32Value(UNIT_FIELD_NPC_FLAGS2)
              << ' ' << owner.GetDistance(architect) << ' ' << architect->IsHostileTo(&owner) << '\n';
    Require(owner.GetNPCIfCanInteractWith(assign.NpcGUID, UNIT_NPC_FLAG_NONE, UNIT_NPC_FLAG2_GARRISON_ARCHITECT) == architect,
        "The real architect was not interactable in the fixture");
    assign.FollowerDBID = FollowerId;
    assign.PlotInstanceID = PlotId;
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    Require(follower.PacketInfo.CurrentBuildingID == 131 && follower.DbState == DB_STATE_CHANGED,
        "A qualified follower was not assigned and marked for persistence");
    Require(owner.Estate.AssignGemBoutiqueFollower(FollowerId, PlotId) == GARRISON_ERROR_FOLLOWER_IN_BUILDING,
        "A replayed assignment succeeded");

    auto const entry = race == RACE_ORC ? DraenorGemBoutique::HordeWorker : DraenorGemBoutique::AllianceWorker;
    auto* worker = FindGuest(*plot, map, entry);
    Require(worker && building->GetExactDist(worker) < 10.f && worker->IsInPersonnalVisibilityList(owner.GetGUID()),
        "The active shop did not publish its personal worker");
    auto const& orders = DraenorGemBoutique::Orders;
    constexpr uint32 Spells[]{170710, 170709, 170719, 170720, 0, 0};
    constexpr uint32 Products[]{115993, 115992, 115803, 115804, 109118, 109119};
    constexpr uint32 Amounts[]{2, 1, 1, 2, 20, 20};
    for (std::size_t n = 0; n < orders.size(); ++n)
    {
        (sWorld->*Access(DailyResetTimeTag{})) = time_t(20004 + n) * DAY;
        owner.DailyReset();
        auto const order = orders[n];
        Accept(owner, *worker, orders[(n + 1) % orders.size()]);
        Require(owner.GetQuestStatus(orders[(n + 1) % orders.size()]) == QUEST_STATUS_NONE, "An off-rotation order was offered");
        Accept(owner, *worker, order);
        Require(owner.GetQuestStatus(order) == QUEST_STATUS_INCOMPLETE, "The assigned worker refused today's order");
        if (Spells[n])
        {
            auto const* spell = sSpellMgr->GetSpellInfo(Spells[n]);
            Require(spell, "Missing native craft recipe");
            owner.learnSpell(Spells[n], false);
            for (std::size_t i = 0; i < MAX_SPELL_REAGENTS; ++i)
                if (spell->Reagents.Reagent[i] > 0)
                    Require(owner.AddItem(spell->Reagents.Reagent[i], spell->Reagents.ReagentCount[i] * Amounts[n]),
                        "Failed to store craft reagents");
            for (uint32 count = 0; count < Amounts[n]; ++count)
            {
                Require(owner.CastSpell(&owner, Spells[n], false) == SPELL_CAST_OK, "The real crafting spell failed");
                for (uint32 tick = 0; tick < 100; ++tick)
                    owner.Unit::Update(100);
            }
        }
        else
            Require(owner.AddItem(Products[n], Amounts[n]), "Could not store the order's ore");
        Require(owner.GetQuestStatus(order) == QUEST_STATUS_COMPLETE, "The ordinary material route did not finish the order");

        auto const before = owner.GetCurrency(824);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = worker->GetGUID();
        reward.QuestID = order;
        auto const canReward = owner.CanRewardQuest(sQuestDataStore->GetQuestTemplate(order), 0, false);
        owner.GetSession()->HandleQuestGiverChooseReward(reward);
        std::cout << "ORDER " << order << " canReward " << canReward << " rewarded " << owner.IsQuestDailyRewarded(order)
                  << " gold currency " << owner.GetCurrency(824) - before << " goods " << owner.GetItemCount(Products[n]) << '\n';
        Require(owner.IsQuestDailyRewarded(order) && owner.GetCurrency(824) == before + 250 && !owner.GetItemCount(Products[n]),
            "The native order reward did not consume the goods and award 250 Garrison Resources");
        owner.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(owner.GetCurrency(824) == before + 250, "The daily reward paid twice");
        std::cout << "PASS workroom order " << order << " rewarded on map " << mapId << '\n';
    }

    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 132;
    auto* upgraded = plot->CreateGameObject(&map, owner.Estate.GetFaction(), &owner.Estate);
    Require(upgraded && map.AddToMap(upgraded), "The level-three model did not publish");
    Refresh(owner);
    auto* higherWorker = FindGuest(*plot, map, entry);
    Require(follower.PacketInfo.CurrentBuildingID == 132 && higherWorker && upgraded->GetExactDist(higherWorker) < 10.f,
        "The existing assignment did not survive the level-three upgrade");
    plot->db_state_building = DB_STATE_CHANGED;
    CheckSavedAssignment(owner, FollowerId, 132);
    owner.MoveTo(map, architect->GetPosition());
    WorldPackets::Garrison::GarrisonRemoveFollowerFromBuilding unassign{WorldPacket(CMSG_GARRISON_REMOVE_FOLLOWER_FROM_BUILDING)};
    unassign.NpcGUID = architect->GetGUID();
    unassign.FollowerDBID = FollowerId;
    owner.GetSession()->HandleGarrisonRemoveFollowerFromBuilding(unassign);
    Require(!follower.PacketInfo.CurrentBuildingID, "Removing the follower did not clear the assignment");
    map.RemoveAllObjectsInRemoveList();
    Require(!FindGuest(*plot, map, entry), "The removed worker remained in the building");
    CheckSavedAssignment(owner, FollowerId, 0);
    std::cout << "PASS follower assignment, upgrade, removal and native save and reload on map " << mapId << '\n';
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        LoadRandomEnchantmentsTable();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_garrison_general();
        sScriptMgr->SwapScriptContext(true);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Expected isolated character schema");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 "
            "AND SourceEntry IN(37319,37320,37321,37323,37324,37325)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(88545,88546)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(88545,88546)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261234,261339)");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sObjectMgr->LoadCreatures();
        sConditionMgr->LoadConditions();
        sGarrisonMgr.Initialize();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{1153,{}},{1159,{}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckOrders(RACE_HUMAN, 1159);
        CheckOrders(RACE_ORC, 1153);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
