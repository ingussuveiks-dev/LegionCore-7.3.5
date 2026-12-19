#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

namespace
{
constexpr uint32 Sprouts = 56167;
constexpr uint32 Claws = 11477;
constexpr uint32 AllianceQuest = 25885;
constexpr uint32 HordeQuest = 26040;
constexpr uint32 ClawQuest = 24719;
constexpr uint32 ClawPrevious = 24854;
constexpr uint32 GarlNetQuest = 24686;

void LoadCollections(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template "
        "WHERE ID IN(24686,24719,24854,25885,26040)");
    auto definition = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
    Require(definition && definition->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
        "The collection migration needs a connection-local quest template table");
    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_COLLECTION_DROP_MIGRATION");
        Require(migration, "The collection drop migration is missing");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "The collection drop migration could not be opened");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24686,24719,24854,25885,26040)");
    LoadBarrensQuests(query.c_str(), 5);
    auto net = WorldDatabase.PQuery("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=%u", GarlNetQuest);
    Require(net && net->Fetch()[0].GetUInt32() == 1, "Garl's native follow-up did not provide one net");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(GarlNetQuest))->SourceItemIdCount = net->Fetch()[0].GetUInt32();
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(160668,160669,161206,163754,176517,177146,177148,177149,177272,177279,177281) OR (map=0 AND id=46474 AND areaId=5059)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template "
        "WHERE entry IN(41324,41340,41863,41885,46474,38274,38252,38269,6505,6506,6507)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(24686,24719,24854,25885,26040)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(24686,24719,24854,25885,26040)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(46474,6505,6506,6507)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(41340,41885,6505,6507)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(24686,24719,24854,25885,26040)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 250000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(46474) && loaded.count(6505) && loaded.count(6506) && loaded.count(6507),
        "An original collection loot table was not loaded");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "A native collection actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor, "A native collection actor did not publish");
    return *actor;
}

struct CollectionPet : LootPet
{
    CollectionPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void Abandon(LootPlayer& player, uint32 quest, uint32 item, bool baseline)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "The ordinary abandon packet did not remove the quest from the log");
    if (baseline)
    {
        Require(player.HasItemCount(item), "The original missing quest-drop cleanup no longer reproduces");
        std::cout << "EXPECTED COUNTERFACTUAL quest " << quest << " retained item " << item << " after abandon\n";
    }
    else
        Require(!player.HasItemCount(item), "Abandoning left quest-bound loot in the bags");
}

bool KillAndTake(LootPlayer& player, Unit& killer, Creature& target, uint32 item, uint32 consumedByQuest = 0)
{
    if (!target.IsAlive())
    {
        // A world spawn's corpse is removed before the spawn itself is restored.
        target.Respawn(true, 0);
        target.Respawn(false, 0);
        Require(target.IsAlive(), "The original collection spawn did not become available for the next trial");
    }
    Move(player, target.GetPosition());
    double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A collection creature had invalid scaled health");
    killer.DealDamage(&target, uint32(damage));
    player.Unit::Update(200);
    Require(!target.IsAlive(), "The final hit did not kill a native collection creature");

    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = target.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    if (player.GetLootGUID() != target.GetGUID())
        return false;

    bool taken = false;
    uint32 const before = player.GetItemCount(item);
    bool const alreadyAccepted = consumedByQuest && player.IsActiveQuest(consumedByQuest);
    for (Loot* loot : {&target.loot, player.GetPersonalLoot(target.GetGUID())})
        if (loot && !taken)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const match = std::find_if(response.Items.begin(), response.Items.end(),
                [item](auto const& reward) { return reward.Loot.ItemID == item; });
            if (match != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), match->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                taken = player.GetItemCount(item) == before + 1 ||
                    (consumedByQuest && !alreadyAccepted && player.IsActiveQuest(consumedByQuest));
                Require(taken, "The real loot slot did not deliver the collection item or start its quest");
            }
        }
    if (player.GetLootGUID() == target.GetGUID())
        player.GetSession()->DoLootRelease(target.GetGUID());
    return taken;
}

void CheckClutch(Map& map, bool horde, bool baseline)
{
    uint32 const quest = horde ? HordeQuest : AllianceQuest;
    Creature& giver = horde ? Actor(map, 41863, 163754) : Actor(map, 41324, 160669);
    Creature& receiver = horde ? Actor(map, 41885, 161206) : Actor(map, 41340, 160668);
    LootPlayer player(KeepSession(map, "Vashj'ir Wiggleweed collect"), map, horde ? 6601961 : 6601960, giver.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    Accept(player, giver, horde ? AllianceQuest : HordeQuest);
    Require(!player.IsActiveQuest(horde ? AllianceQuest : HordeQuest), "A Vashj'ir starter admitted the other faction's quest");
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original faction starter did not offer the Wiggleweed quest");

    CollectionPet pet(player, map);
    auto harvesters = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND id=46474 AND areaId=5059 ORDER BY guid");
    Require(harvesters && harvesters->GetRowCount() >= 20, "The placed Shimmerspine Harvester population is incomplete");
    std::vector<uint64> spawns;
    do { spawns.push_back(harvesters->Fetch()[0].GetUInt64()); } while (harvesters->NextRow());

    uint32 petItems = 0;
    uint32 playerItems = 0;
    bool retried = false;
    for (uint32 attempt = 0; attempt < 100 && player.GetItemCount(Sprouts) < 7; ++attempt)
    {
        auto& harvester = Actor(map, 46474, spawns[attempt % spawns.size()]);
        Require(harvester.GetAreaId() == 5059, "The Shimmerspine Harvester was outside the native Clutch area");
        bool const petKill = petItems <= playerItems;
        if (KillAndTake(player, petKill ? static_cast<Unit&>(pet) : player, harvester, Sprouts))
            ++(petKill ? petItems : playerItems);
        if (!retried && player.HasItemCount(Sprouts, 2))
        {
            Abandon(player, quest, Sprouts, baseline);
            if (baseline)
            {
                player.GetSession()->SetPlayer(nullptr);
                return;
            }
            Move(player, giver.GetPosition());
            Accept(player, giver, quest);
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction could not retry the Wiggleweed quest");
            petItems = 0;
            playerItems = 0;
            retried = true;
        }
    }
    std::cout << "COLLECTION " << quest << " retried=" << retried << " pet=" << petItems << " player=" << playerItems
        << " carried=" << player.GetItemCount(Sprouts) << " quest=" << unsigned(player.GetQuestStatus(quest))
        << " objective=" << player.GetQuestObjectiveData(quest, Sprouts) << '\n';
    Require(retried && petItems && playerItems && player.GetItemCount(Sprouts) == 7 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Seven legitimate Wiggleweed sprouts did not complete the original faction quest");
    Move(player, receiver.GetPosition());
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Sprouts),
        "The original Vashj'ir receiver did not consume the seven sprouts and grant the quest reward");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << quest << ' ' << petItems << " pet kills and " << playerItems << " player kills gave the seven sprouts and faction reward\n";
}

void CheckClaws(Map& map, bool baseline)
{
    Creature& garl = Actor(map, 38274, 176517);
    LootPlayer player(KeepSession(map, "Un'Goro white ravasaur claws"), map, 6601962, garl.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(54);
    Accept(player, garl, ClawQuest);
    Require(!player.IsActiveQuest(ClawQuest), "Claws of White opened before Finding Stormclaw was rewarded");
    player.SetRewardedQuest(ClawPrevious);
    Accept(player, garl, ClawQuest);
    Require(player.GetQuestStatus(ClawQuest) == QUEST_STATUS_INCOMPLETE, "Garl did not offer the original claws quest");
    CollectionPet pet(player, map);
    std::pair<uint32, uint64> const ravasaurs[] = {{6507,177146},{6507,177148},{6507,177149},{6506,177272},{6505,177279}};
    Require(KillAndTake(player, pet, Actor(map, 6505, 177281), Claws), "The original claw for testing the retry was not looted");
    Abandon(player, ClawQuest, Claws, baseline);
    if (baseline)
    {
        player.GetSession()->SetPlayer(nullptr);
        return;
    }
    Move(player, garl.GetPosition());
    Accept(player, garl, ClawQuest);
    Require(player.GetQuestStatus(ClawQuest) == QUEST_STATUS_INCOMPLETE, "Garl did not allow the claws quest to be retried");
    for (size_t i = 0; i != std::size(ravasaurs); ++i)
    {
        auto const& [entry, spawn] = ravasaurs[i];
        Require(KillAndTake(player, i % 2 ? static_cast<Unit&>(pet) : player, Actor(map, entry, spawn), Claws),
            "An original Ravasaur corpse did not yield its guaranteed quest claw");
        Require(player.GetItemCount(Claws) == i + 1, "A Ravasaur kill gave duplicate or missing claw loot");
    }
    Move(player, garl.GetPosition());
    Reward(player, garl, ClawQuest);
    Require(player.GetQuestRewardStatus(ClawQuest) && !player.HasItemCount(Claws), "Garl did not consume the original five claws");
    Accept(player, garl, GarlNetQuest);
    Require(player.GetQuestStatus(GarlNetQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(50441),
        "The Garl reward did not open Carried on the Waves and supply its net");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Claws of White admission, five actual ravasaur claws, Garl reward and the next net quest\n";
}

void CheckCollections()
{
    bool const baseline = std::getenv("LEGION_COLLECTION_DROP_BASELINE") != nullptr;
    LoadCollections(baseline);
    Map kalimdor(1, 0, 0, DIFFICULTY_NONE);
    CheckClaws(kalimdor, baseline);
    Map easternKingdoms(0, 0, 0, DIFFICULTY_NONE);
    CheckClutch(easternKingdoms, false, baseline);
    CheckClutch(easternKingdoms, true, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCollections, false); }
