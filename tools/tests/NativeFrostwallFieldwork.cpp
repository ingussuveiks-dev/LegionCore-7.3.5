#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "GarrisonMap.h"
#include "LootPackets.h"

namespace
{
constexpr uint32 WhatWeNeed = 34822, OgronQuest = 34823, Salvage = 111907, Boar = 80174, Groog = 80167;
constexpr uint64 GazloweSpawn = 344918, RokhanSpawn = 344921, GroogSpawn = 335496;
constexpr std::array<uint64, 16> BoarSpawns{335385,335388,335390,335396,335399,335402,335407,335504,
    335506,335508,335510,335513,335514,335517,335521,335522};

void LoadFieldwork()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34378,34822,34823)");
    LoadBarrensQuests(query.c_str(), 3);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344918,344921,335496) OR (id=80174 AND map=1116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34822,34823)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34822,34823)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (80167,80174)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0 && LootTemplates_Creature.HaveQuestLootFor(Boar),
        "Original Pack Boar quest loot is missing");
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1152, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TransferForFieldwork(LootPlayer& player, Map& map, Position const& destination)
{
    player.CombatStop(true);
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&map);
    player.Relocate(destination);
    map.LoadGrid(player.GetPositionX(), player.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    player.GetSession()->SetMap(&map);
}

void CollectSalvage(LootPlayer& player, Creature& enemy)
{
    auto* session = player.GetSession();
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy.GetGUID();
    session->HandleLootUnit(open);
    for (Loot* loot : {&enemy.loot, player.GetPersonalLoot(enemy.GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != Salvage)
                continue;
            uint32 const before = player.GetItemCount(Salvage, false);
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            session->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(Salvage, false) == before + item.Quantity, "A salvage packet failed or granted the same loot twice");
        }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = enemy.GetGUID();
    session->HandleLootRelease(release);
}

void GatherSalvage(LootPlayer& player, Map& field, uint32 quantity)
{
    for (uint32 attempt = 0; attempt < 4 * BoarSpawns.size() && player.GetItemCount(Salvage, false) < quantity; ++attempt)
    {
        uint64 const spawn = BoarSpawns[attempt % BoarSpawns.size()];
        Move(player, SpawnPoint(spawn));
        field.LoadGrid(player.GetPositionX(), player.GetPositionY());
        auto* boar = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Boar, spawn));
        Require(boar, "One of the original Frostfire Ridge Pack Boars was not published");
        if (!boar->IsAlive())
        {
            boar->Respawn(true, 0); // Clear the previous corpse.
            boar->Respawn(false, 0);
        }
        Require(boar->IsAlive(), "The original Pack Boar did not respawn");
        Defeat(player, *boar);
        CollectSalvage(player, *boar);
        Tick(player, 200);
        Require(player.GetQuestObjectiveData(WhatWeNeed, Salvage) == std::min(player.GetItemCount(Salvage, false), 10u),
            "Salvage credit did not match the actual stored items");
    }
    Require(player.HasItemCount(Salvage, quantity, false), "Original Pack Boar loot did not provide the required salvage");
}

void CheckFieldwork()
{
    LoadFieldwork();
    uint32 const playerId = 348221;
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(1152, 0);
    GarrisonMap home(1152, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Frostwall fieldwork"), home, playerId, SpawnPoint(GazloweSpawn));
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    struct Detach { LootPlayer& player; ~Detach() { player.GetSession()->SetPlayer(nullptr); } } detach{player};

    auto& gazlowe = FindActor(player, 78466, GazloweSpawn);
    Move(player, SpawnPoint(RokhanSpawn));
    auto& rokhan = FindActor(player, 78487, RokhanSpawn);
    Move(player, gazlowe.GetPosition());
    Accept(player, gazlowe, WhatWeNeed);
    Move(player, rokhan.GetPosition());
    Accept(player, rokhan, OgronQuest);
    Require(player.GetQuestStatus(WhatWeNeed) == QUEST_STATUS_NONE && player.GetQuestStatus(OgronQuest) == QUEST_STATUS_NONE,
        "A Frostwall quest appeared before Establish Your Garrison was rewarded");
    player.SetRewardedQuest(34378);
    Move(player, gazlowe.GetPosition());
    Accept(player, gazlowe, WhatWeNeed);
    Move(player, rokhan.GetPosition());
    Accept(player, rokhan, OgronQuest);
    Require(player.GetQuestStatus(WhatWeNeed) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(OgronQuest) == QUEST_STATUS_INCOMPLETE,
        "Both original starters must accept their quests after Establish Your Garrison");

    TransferForFieldwork(player, field, SpawnPoint(GroogSpawn));
    auto& groog = FindActor(player, Groog, GroogSpawn);
    {
        LootPet pet(player, field);
        pet.m_ControlledByPlayer = true;
        Defeat(pet, groog);
    }
    Tick(player, 200);
    Require(player.GetQuestStatus(OgronQuest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(OgronQuest, Groog) == 1,
        "A real pet kill of the placed Groog did not complete its owner's quest");

    GatherSalvage(player, field, 1);
    uint32 const retained = player.GetItemCount(Salvage, false);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(WhatWeNeed);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(WhatWeNeed) == QUEST_STATUS_NONE && !player.HasQuestForItem(Salvage) &&
        player.GetItemCount(Salvage, false) == retained, "A canceled quest still accepted salvage drops or changed the existing inventory");

    TransferForFieldwork(player, home, gazlowe.GetPosition());
    Accept(player, gazlowe, WhatWeNeed);
    Require(player.GetQuestStatus(WhatWeNeed) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(WhatWeNeed, Salvage) == retained,
        "The new What We Need attempt disagreed with the inventory");
    TransferForFieldwork(player, field, SpawnPoint(BoarSpawns.front()));
    GatherSalvage(player, field, 10);
    Require(player.GetQuestStatus(WhatWeNeed) == QUEST_STATUS_COMPLETE, "The existing loot did not complete What We Need");

    TransferForFieldwork(player, home, gazlowe.GetPosition());
    uint32 const resources = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
    uint32 const stored = player.GetItemCount(Salvage, false);
    Reward(player, gazlowe, WhatWeNeed);
    Require(player.GetQuestRewardStatus(WhatWeNeed) && player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) == resources + 60 &&
        player.GetItemCount(Salvage, false) == stored - 10,
        "Gazlowe did not reward What We Need with 60 Garrison Resources");
    Move(player, rokhan.GetPosition());
    Reward(player, rokhan, OgronQuest);
    Require(player.GetQuestRewardStatus(OgronQuest), "Rokhan did not reward The Ogron Live?");
    std::cout << "PASS Frostwall field quests, salvage replay and restart, pet kill of Groog and both turn-ins\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFieldwork, false); }
