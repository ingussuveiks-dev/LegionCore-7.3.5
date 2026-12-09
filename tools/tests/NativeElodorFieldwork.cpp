#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "LootPackets.h"

namespace
{
constexpr uint32 Council = 34782, Hataaru = 34785, Goren = 34786, Sting = 34790;
constexpr uint32 Scale = 112738, Stinger = 113256;
constexpr uint64 AndrenSpawn = 310912, ChelSpawn = 310447;

void LoadFieldwork()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34782,34785,34786,34790)");
    LoadBarrensQuests(query.c_str(), 4);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(310912,310447) OR (map=1116 AND id IN(81156,81157,82323))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34786,34790)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34786,34790)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE (Entry IN(81156,81157) AND Item=112738) OR (Entry=82323 AND Item=113256)");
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

    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 3, "The original creature loot did not load");
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CollectItem(LootPlayer& player, ObjectGuid source, Loot& nativeLoot, uint32 itemId)
{
    auto* session = player.GetSession();
    for (Loot* loot : {&nativeLoot, player.GetPersonalLoot(source)})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != itemId)
                continue;
            uint32 const before = player.GetItemCount(itemId, false);
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            session->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(itemId, false) == before + item.Quantity, "The original quest loot failed or replayed");
        }
    }

    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source;
    session->HandleLootRelease(release);
}

void TakeCreatureLoot(LootPlayer& player, Creature& enemy, uint32 itemId)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    CollectItem(player, enemy.GetGUID(), enemy.loot, itemId);
    Tick(player, 200);
}

void Gather(LootPlayer& player, Map& field, LootPet& pet, uint32 quest, uint32 item, uint32 amount, char const* spawnsSql)
{
    auto result = WorldDatabase.Query(spawnsSql);
    Require(bool(result), "The original quest creatures are missing");
    std::vector<std::pair<uint64, uint32>> spawns;
    do
    {
        auto fields = result->Fetch();
        spawns.emplace_back(fields[0].GetUInt64(), fields[1].GetUInt32());
    } while (result->NextRow());

    for (size_t attempt = 0; attempt < spawns.size() * 4 && player.GetItemCount(item, false) < amount; ++attempt)
    {
        auto const [spawn, entry] = spawns[attempt % spawns.size()];
        Move(player, SpawnPoint(spawn));
        auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, entry, spawn));
        Require(enemy, "The original loot actor did not publish");
        if (!enemy->IsAlive())
        {
            enemy->Respawn(true, 0);
            enemy->Respawn(false, 0);
        }
        Unit* attacker = &player;
        if (attempt % 2)
        {
            pet.Relocate(player.GetPosition());
            pet.SetPhaseId(player.GetPhases(), false);
            attacker = &pet;
        }
        auto const damage = uint32(std::ceil(enemy->GetHealth(attacker) * enemy->GetHealthMultiplierForTarget(attacker))) + 1;
        attacker->DealDamage(enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!enemy->IsAlive(), "The controlled native combat death did not occur");
        Require(enemy->GetLootRecipient() == &player, "Native combat did not establish the player as loot recipient");
        TakeCreatureLoot(player, *enemy, item);
        if (quest)
            Require(player.GetQuestObjectiveData(quest, item) == player.GetItemCount(item, false),
                "The quest counter differed from actual carried loot");
    }
    std::cout << "Elodor loot item=" << item << " called for=" << amount << " received=" << player.GetItemCount(item, false) << '\n';
    Require(player.HasItemCount(item, amount, false), "The original loot did not provide the required item count");
}

void CheckFieldwork()
{
    LoadFieldwork();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(field, "Elodor fieldwork"), field, 347860, SpawnPoint(AndrenSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    auto& andren = FindActor(player, 81140, AndrenSpawn);
    Move(player, SpawnPoint(ChelSpawn));
    auto& chel = FindActor(player, 82537, ChelSpawn);
    Accept(player, chel, Sting);
    Move(player, SpawnPoint(AndrenSpawn));
    Accept(player, andren, Goren);
    if (std::getenv("QIANA_RECRUITMENT_BASELINE"))
    {
        Require(player.GetQuestStatus(Sting) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Goren) == QUEST_STATUS_INCOMPLETE,
            "The original data did not reproduce both premature quest offers");
        std::cout << "EXPECTED COUNTERFACTUAL Elodor side quests were accepted before both native story prerequisites\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }
    Require(player.GetQuestStatus(Sting) == QUEST_STATUS_NONE && player.GetQuestStatus(Goren) == QUEST_STATUS_NONE,
        "A side quest was accepted before its story prerequisite");

    player.SetRewardedQuest(Council);
    Accept(player, andren, Goren);
    Require(player.GetQuestStatus(Goren) == QUEST_STATUS_NONE, "The Council alone must not open Andren's quest");
    Move(player, SpawnPoint(ChelSpawn));
    Accept(player, chel, Sting);
    Require(player.GetQuestStatus(Sting) == QUEST_STATUS_INCOMPLETE, "The Council did not open Chel's quest");

    player.SetRewardedQuest(Hataaru);
    Move(player, SpawnPoint(AndrenSpawn));
    Accept(player, andren, Goren);
    Require(player.GetQuestStatus(Goren) == QUEST_STATUS_INCOMPLETE, "Hataaru did not open Andren's quest");
    LootPet pet(player, field);
    pet.m_ControlledByPlayer = true;
    char const* gorenSources = "SELECT guid,id FROM creature WHERE map=1116 AND areaId=7167 AND id IN(81156,81157) ORDER BY guid";
    Gather(player, field, pet, Goren, Scale, 4, gorenSources);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Goren);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(player, 300);
    Require(!player.HasQuestForItem(Scale) && player.GetItemCount(Scale, false) == 4,
        "An abandoned quest retained loot eligibility or lost actual scales");
    Move(player, SpawnPoint(AndrenSpawn));
    Accept(player, andren, Goren);
    Require(player.GetQuestObjectiveData(Goren, Scale) == 4, "Original scales did not survive reacceptance");
    Gather(player, field, pet, Goren, Scale, 20, gorenSources);
    Move(player, SpawnPoint(AndrenSpawn));
    Reward(player, andren, Goren);
    Require(player.GetQuestRewardStatus(Goren) && !player.HasItemCount(Scale, 1, false),
        "The original Andren did not consume twenty scales");

    Gather(player, field, pet, Sting, Stinger, 1,
        "SELECT guid,id FROM creature WHERE id=82323 AND map=1116 ORDER BY guid");
    Move(player, SpawnPoint(ChelSpawn));
    Reward(player, chel, Sting);
    Require(player.GetQuestRewardStatus(Sting) && !player.HasItemCount(Stinger, 1, false),
        "The original Chel did not consume the stinger");
    std::cout << "PASS Engorged Goren and The Sting through original loot, pet combat and turn-in\n";

    player.GetSession()->SetPlayer(nullptr);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFieldwork, false); }
