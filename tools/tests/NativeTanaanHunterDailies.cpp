#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "PoolMgr.h"
#include <filesystem>

namespace
{
constexpr uint32 Tanaan = 1464, Tooth = 128438;
constexpr std::array<uint32, 3> Alliance{39581, 39582, 39586}, Horde{39519, 39529, 39532};

struct HunterPet : LootPet
{
    HunterPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadHunterDailies()
{
    LoadBarrensQuests(
#include "NativeTanaanHunterDailies.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=1464 AND (guid IN(299488,299599) OR id IN(89745,89935,90517,89810))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE id IN(93396,96147)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE id IN(93396,96147)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_template AS SELECT * FROM legion_world.pool_template WHERE entry IN(66000,66001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_quest AS SELECT * FROM legion_world.pool_quest WHERE pool_entry IN(66000,66001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_creature AS SELECT * FROM legion_world.pool_creature WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_gameobject AS SELECT * FROM legion_world.pool_gameobject WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_pool AS SELECT * FROM legion_world.pool_pool WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE game_event_pool AS SELECT * FROM legion_world.game_event_pool WHERE 1=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "The original daily offer strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto& table = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry IN(89745,89935,90517,89810)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The wild hatchling lacks its original quest loot");
    table = original;
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
    sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
}

Creature& Actor(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->zoneId == 6723, "An original Tanaan placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, placement->id, spawn));
    Require(actor && actor->IsAlive(), "An original Tanaan actor did not publish");
    return *actor;
}

uint32 CheckOneOffer(Creature const& giver, std::array<uint32, 3> const& quests, uint32 pool)
{
    uint32 active = 0;
    for (uint32 quest : quests)
    {
        Require(sPoolMgr->IsPartOfAPool<Quest>(quest) == pool, "An original daily is missing from its faction pool");
        auto offers = sQuestDataStore->GetCreatureQuestRelationBounds(giver.GetEntry());
        auto count = std::count_if(offers.first, offers.second, [quest](auto const& offer) { return offer.second == quest; });
        if (sPoolMgr->IsSpawnedObject<Quest>(quest))
        {
            Require(!active && count == 1, "A faction published multiple offers or duplicated its active relation");
            active = quest;
        }
        else
            Require(!count, "An inactive daily still had its native start relation");
    }
    Require(active != 0, "The faction had no active daily");
    return active;
}

void Kill(Unit& killer, Creature& enemy, LootPlayer& player)
{
    Move(player, enemy.GetPosition());
    killer.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&killer)));
    Advance(player, 150);
    Require(enemy.getDeathState() == CORPSE, "An original enemy did not leave its native corpse");
}

void LootTooth(LootPlayer& player, Creature& enemy)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    auto personal = enemy.IsPersonal() ? player.GetPersonalLoot(enemy.GetGUID()) : nullptr;
    auto& loot = personal ? *personal : enemy.loot;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& slot : response.Items)
        if (slot.Loot.ItemID == Tooth)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot.GetGUID(), slot.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            break;
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CompleteDaily(LootPlayer& player, Map& map, Creature& giver, uint32 quest, size_t index)
{
    if (index == 1)
    {
        Require(player.HasQuestForItem(Tooth), "The accepted objective did not activate original quest loot");
        for (auto guid : {296662, 296663, 296664, 296679, 296685, 296687, 296691, 296693})
        {
            auto& beast = Actor(map, guid);
            Kill(player, beast, player);
            LootTooth(player, beast);
            if (player.HasItemCount(Tooth, 1))
                break;
        }
        Require(player.HasItemCount(Tooth, 1), "Native corpse loot did not provide any quest teeth");
        auto count = player.GetItemCount(Tooth);
        Require(count > 0 && count < 100 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
            "The first loot bypassed the 100-tooth requirement");
        Require(player.AddItem(Tooth, 99 - count) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
            player.AddItem(Tooth, 1), "The objective did not require the hundredth carried tooth");
    }
    else
    {
        uint32 const credit = index == 0 ? 96060 : 96066;
        int32 const required = index == 0 ? 20 : 25;
        auto rows = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=1464 AND id IN(%s) ORDER BY guid LIMIT %d",
            index == 0 ? "90517" : "89935,89810", required);
        Require(rows && rows->GetRowCount() == uint64(required), "Not enough original valid kill targets placed");
        auto& wrong = Actor(map, 296662);
        Kill(player, wrong, player);
        Require(player.GetQuestObjectiveData(quest, credit) == 0, "An unrelated beast counted for a kill daily");
        for (int32 count = 1; count <= required; ++count)
        {
            auto& enemy = Actor(map, rows->Fetch()[0].GetUInt64());
            Move(player, enemy.GetPosition());
            std::unique_ptr<HunterPet> pet;
            Unit* killer = &player;
            if (count == 2)
            {
                pet = std::make_unique<HunterPet>(player, map);
                pet->setFaction(player.getFaction());
                killer = pet.get();
            }
            Kill(*killer, enemy, player);
            std::cout << "Daily " << quest << " spawn " << enemy.GetDBTableGUIDLow() << " credit "
                << player.GetQuestObjectiveData(quest, credit) << '/' << count << '\n';
            Require(player.GetQuestObjectiveData(quest, credit) == count, "A real kill did not award its original native template alias once");
            killer->DealDamage(&enemy, 1);
            Advance(player, 150);
            Require(player.GetQuestObjectiveData(quest, credit) == count, "A repeated blow to the corpse counted again");
            rows->NextRow();
        }
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original daily did not reach completion");
    Move(player, giver.GetPosition());
    Reward(player, giver, quest);
    Require(player.IsQuestDailyRewarded(quest), "The original giver did not reward the completed daily");
}

void CheckHunterDailies()
{
    int32 const index = sConfigMgr->GetIntDefault("NativeTanaanHunterDailies.Index", 0);
    Require(index >= 0 && size_t(index) < Alliance.size(), "Unknown daily selection");
    LoadHunterDailies();
    auto configured = sConfigMgr->GetStringDefault("NativeTanaanHunterDailies.CharacterFixturePath", "");
    auto identity = CharacterDatabase.Query("SELECT DATABASE(),@@datadir");
    Require(identity && identity->Fetch()[0].GetString() == "fixture_char" && !configured.empty() &&
        std::filesystem::equivalent(identity->Fetch()[1].GetString(), configured), "Use the private Tanaan character fixture");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("DELETE FROM pool_quest_save WHERE pool_id IN(66000,66001)");
    CharacterDatabase.DirectPExecute("INSERT INTO pool_quest_save (pool_id,quest_id) VALUES (66000,%u),(66001,%u)", Alliance[index], Horde[index]);
    sPoolMgr->LoadFromDB();
    for (bool horde : {false, true})
    {
        auto const& quests = horde ? Horde : Alliance;
        Map map(Tanaan, horde ? 371 : 370, 0, DIFFICULTY_NONE);
        auto& giver = Actor(map, horde ? 299599 : 299488);
        Require(CheckOneOffer(giver, quests, horde ? 66001 : 66000) == quests[index], "A saved faction daily did not survive startup");
        LootPlayer player(KeepSession(map, "Tanaan daily participant"), map, horde ? 995 : 994, giver.GetPosition());
        PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
        player.SetLevel(100);
        for (uint32 quest : quests)
            if (quest != quests[index])
            {
                Accept(player, giver, quest);
                Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "An inactive daily accepted a direct start packet");
            }
        Accept(player, giver, quests[index]);
        Require(player.GetQuestStatus(quests[index]) == QUEST_STATUS_INCOMPLETE, "The original giver did not accept the selected daily");
        CompleteDaily(player, map, giver, quests[index], index);
    }
    Map map(Tanaan, 372, 0, DIFFICULTY_NONE);
    auto& parvink = Actor(map, 299488);
    auto& nimi = Actor(map, 299599);
    sPoolMgr->ChangeDailyQuests();
    Require(CheckOneOffer(parvink, Alliance, 66000) != Alliance[index] && CheckOneOffer(nimi, Horde, 66001) != Horde[index],
        "Daily reset did not publish one new offer for each faction");
    std::cout << "PASS Tanaan hunter daily index " << index << ": faction offers, real quest credit, native rewards, next daily selection\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckHunterDailies, false);
}
