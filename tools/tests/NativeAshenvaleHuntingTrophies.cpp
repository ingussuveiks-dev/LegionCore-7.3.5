#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DisableMgr.h"
#include "LootPackets.h"
#include <fstream>

namespace
{
struct Hunt
{
    uint32 Quest;
    uint32 ItemId;
    uint32 Beast;
    uint32 BeastSpawn;
    uint32 Receiver;
    uint32 ReceiverSpawn;
};

constexpr Hunt Hunts[] = {
    {2, 16305, 12676, 111044, 12696, 111047},
    {23, 16303, 12678, 111046, 34559, 112344},
    {24, 16304, 12677, 111045, 34359, 112225}
};

void LoadHunt(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(2,23,24,247,6383)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(247,6383)");
    WorldDatabase.DirectExecute("ALTER TABLE disables ADD PRIMARY KEY(sourceType,entry)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(111044,111045,111046,111047,112344,112225)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(2,23,24,247) OR (id=12696 AND quest=13967)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(2,23,24,247)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE (Entry,Item) IN((12676,16305),(12677,16304),(12678,16303))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=1 AND (SourceGroup,SourceEntry) IN((12676,16305),(12677,16304),(12678,16303))");
    if (!baseline)
    {
        auto migration = std::getenv("LEGION_ASHENVALE_TROPHIES_MIGRATION");
        Require(migration, "A staged Ashenvale migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Ashenvale migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(2,23,24,247,6383,13967)");
    LoadBarrensQuests(query.c_str(), 6);
    auto chance = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Chance>0 AND Chance<=100 AND QuestRequired=0 AND MinCount=1 AND MaxCount=1");
    Require(chance && chance->Fetch()[0].GetUInt64() == std::size(Hunts), "The authored item-start loot rows must remain intact");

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
    DisableMgr::LoadDisables();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 113000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.size() == std::size(Hunts), "The three native trophy loot templates must load");
    sConditionMgr->LoadConditions();

    // Keep the database probabilities intact and take the random roll out of these admission checks.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 1000.f);
}

struct HuntingPet : LootPet
{
    HuntingPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

void HuntBeast(Hunt const& hunt, bool baseline, uint8 race, bool pet, uint64 guid)
{
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* beast = Spawn(map, hunt.Beast, hunt.BeastSpawn);
    auto* receiver = Spawn(map, hunt.Receiver, hunt.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Ashenvale trophy probe"), map, guid, beast->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(22);
    auto defeat = [beast](Unit& hitter)
    {
        double const damage = std::ceil(double(beast->GetHealth(&hitter)) * beast->GetHealthMultiplierForTarget(&hitter)) + 1;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid trophy beast damage");
        hitter.DealDamage(beast, uint32(damage));
    };
    if (pet)
    {
        HuntingPet hunterPet(player, map);
        defeat(hunterPet);
    }
    else
        defeat(player);
    Tick(player, 200);
    Require(!beast->IsAlive(), "The original hunting beast survived the final blow");

    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = beast->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    Loot* trophyLoot = nullptr;
    uint32 trophySlot = 0;
    for (auto* loot : { &beast->loot, player.GetPersonalLoot(beast->GetGUID()) })
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto item = std::find_if(response.Items.begin(), response.Items.end(),
                [&hunt](auto const& item) { return item.Loot.ItemID == hunt.ItemId; });
            if (item != response.Items.end())
            {
                trophyLoot = loot;
                trophySlot = item->LootListID;
                break;
            }
        }
    if (baseline || race == RACE_NIGHTELF)
    {
        Require(!trophyLoot && !player.HasItemCount(hunt.ItemId), "An ineligible hunter saw the trophy");
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL retired introduction blocked trophy " : "PASS wrong faction cannot loot trophy ") << hunt.ItemId << '\n';
    }
    else
    {
        Require(trophyLoot && player.GetLootGUID() == beast->GetGUID(), "The eligible Horde hunter did not receive the trophy in the loot window");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(trophyLoot->GetGUID(), trophySlot);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->DoLootRelease(beast->GetGUID());
        Item* trophy = player.GetItemByEntry(hunt.ItemId);
        Require(trophy && player.GetItemCount(hunt.ItemId) == 1, "The original corpse loot did not enter inventory");
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestID = hunt.Quest;
        accept.QuestGiverGUID = trophy->GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(hunt.Quest) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(6383),
            "The original trophy did not start its quest without the retired introduction");
        if (hunt.Receiver != 12696)
        {
            auto* oldReceiver = Spawn(map, 12696, 111047);
            Move(player, oldReceiver->GetPosition());
            Reward(player, *oldReceiver, hunt.Quest);
            Require(!player.GetQuestRewardStatus(hunt.Quest), "The classic receiver rewarded a relocated trophy");
        }
        Move(player, receiver->GetPosition());
        Reward(player, *receiver, hunt.Quest);
        Require(player.GetQuestRewardStatus(hunt.Quest) && !player.HasItemCount(hunt.ItemId), "The released receiver did not consume and reward the trophy");
        std::cout << "PASS harvested and rewarded original trophy " << hunt.ItemId << ", pet=" << pet << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckHunts()
{
    bool const baseline = std::getenv("LEGION_ASHENVALE_TROPHIES_BASELINE") != nullptr;
    LoadHunt(baseline);
    uint64 guid = 6601800;
    for (auto const& hunt : Hunts)
    {
        HuntBeast(hunt, baseline, RACE_ORC, !baseline && hunt.Quest == 24, guid++);
        if (!baseline)
            HuntBeast(hunt, false, RACE_NIGHTELF, false, guid++);
    }
    if (!baseline)
    {
        Map map(1, 0, 0, DIFFICULTY_NONE);
        auto* senani = Spawn(map, 12696, 111047);
        Require(senani->hasQuest(13967), "Senani's unrelated offer did not load");
        LootPlayer veteran(KeepSession(map, "Retired Ashenvale finale"), map, guid, senani->GetPosition());
        PrepareVisitor(veteran, RACE_ORC);
        veteran.SetLevel(22);
        for (auto const& hunt : Hunts)
            veteran.SetRewardedQuest(hunt.Quest);
        Require(!veteran.CanTakeQuest(sQuestDataStore->GetQuestTemplate(247), false), "The original finale is still accessible after all three trophies");
        veteran.GetSession()->SetPlayer(nullptr);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHunts, false); }
