#define LEGION_FOUNDRY_SHARED_FIXTURE
#include "NativeFoundryHeartLoot.cpp"
#undef LEGION_FOUNDRY_SHARED_FIXTURE
#include "FoundryElementalRunes.h"
#include "SpellPackets.h"

namespace
{
using FoundryElementalRunes::Rune;
using FoundryElementalRunes::Source;
using FoundryElementalRunes::Sources;
constexpr uint32 Might = 36013, Tablet = 115509, Assemble = 170470, BlackhandEntry = 77325;

void LoadRuneInputs(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36007,36013)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=36013");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(36007,36013)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET ItemDropQuantity1=1 WHERE ID=36013");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN"
        "(14620011,501923,502065,501883,501189,501122,501161,501764,502339,502331,502372,502370,502369,501681)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE entry IN(1689,1690,1691,1692,1693,1694,1695,1696,1704,1713)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=36013");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=36013");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "entryorguid IN(76877,77182,76806,76973,76974,76814,77692,76865,76906,77231,77477,77557,77325,7680602,7755700,7723100,7747700)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(76877,77182,76806,76973,76974,76814,77692,76865,76906,77231,77477,77557,77325) AND Item<>115510");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry IN(115510,170470)");
    if (update)
    {
        for (auto const* name : {"quest_template", "quest_template_addon", "creature_loot_template"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The rune candidate requires private tables");
        }
        ApplyHighmaulMigration(update);
        auto row = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Item=115510 AND QuestRequired=1 AND LootMode=23");
        Require(row && row->Fetch()[0].GetUInt64() == Sources.size(), "The whole set of native rune loot rows did not load");
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36007,36013)");
    LoadBarrensQuests(sql.c_str(), 2);
    sSmartWaypointMgr->LoadFromDB();
    LoadFoundryCatalog();
    LootIdSet used;
    LootTemplates_Spell.LoadAndCollectLootIds(used);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(360130000);
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360340);
}

Creature& DefeatRuneSource(InstanceMap& raid, Source const& source, LootPlayer& killer, std::span<LootPlayer*> players, bool pet)
{
    auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
    Require(placement, "Missing an original rune boss placement");
    for (auto* player : players)
        Visit(*player, raid, Location(*placement));
    auto* boss = killer.FindNearestCreature(source.Entry, 10.0f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == source.Spawn &&
        !ContainsQuestLoot(killer, *boss, Rune), "The original boss is missing or showed rune loot while alive");
    boss->SetLootRecipient(&killer);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (pet)
    {
        LootPet guardian(killer, raid);
        guardian.*Access(CoinPetOwner{}) = true;
        guardian.Kill(boss, false);
    }
    else
        killer.Kill(boss, false);
    Require(!boss->IsAlive(), "The original Foundry boss did not die through native dispatch");
    for (auto* player : players)
        player->UpdatePosition(boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(), boss->GetOrientation());
    return *boss;
}

void UseRunes(LootPlayer& player)
{
    auto* runes = player.GetItemByEntry(Rune);
    Require(runes, "The native runes are missing from the player's bags");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = runes->GetGUID();
    use.bagIndex = runes->GetBagSlot();
    use.slot = runes->GetSlot();
    use.Cast.SpellID = Assemble;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckAssembly(LootPlayer& player, Creature& khadgar)
{
    FillCoinBags(player);
    UseRunes(player);
    Require(player.GetItemCount(Rune) == 900 && !player.GetItemCount(Tablet), "A full backpack spent runes without granting a tablet");
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    for (uint32 remaining = 900; remaining; remaining -= 300)
    {
        Require(player.GetItemCount(Rune) == remaining && player.GetQuestStatus(Might) == QUEST_STATUS_INCOMPLETE,
            "The original objective completed before the three tablets");
        UseRunes(player);
        Require(player.GetItemCount(Rune) == remaining - 300 && player.GetItemCount(Tablet) == (1200 - remaining) / 300,
            "Native item use did not exchange exactly 300 runes for one tablet");
    }
    Require(player.GetQuestStatus(Might) == QUEST_STATUS_COMPLETE, "The three real tablets did not complete Might");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = khadgar.GetGUID();
    reward.QuestID = Might;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Might) && !player.GetItemCount(Tablet), "The genuine Khadgar turn-in did not consume the tablets");
}

void CheckRuneMode(Map& tower, Creature& khadgar, size_t index, bool fixed)
{
    Difficulty const mode = Difficulties[index];
    uint32 const playerId = 360300 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Foundry rune recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Foundry rune raid member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer late(KeepSession(tower, "Foundry raid member who accepts later"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Foundry rune outsider with quest"), tower, playerId + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &late, &outsider};
    for (auto* player : players)
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
    for (auto* player : {&traveler, &member, &outsider})
    {
        Accept(*player, khadgar, Might);
        Require(player->IsActiveQuest(Might) != fixed, "Unexpected Might admission before the Kirin Tor reward");
        if (fixed)
        {
            player->SetRewardedQuest(KirinTor);
            Accept(*player, khadgar, Might);
            Require(player->IsActiveQuest(Might), "Khadgar did not offer Might after the Kirin Tor upgrade");
        }
    }

    FoundryParty party({&traveler, &member, &late});
    MapInstanced host(FoundryMap, 325);
    uint32 const instanceId = playerId * 100 + mode;
    {
        InstanceMap raid(FoundryMap, 325, instanceId, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        Require(save, "Missing private rune raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto match = [&](Source const& source, bool shouldDrop, bool pet)
        {
            auto& boss = DefeatRuneSource(raid, source, traveler, players, pet);
            Require(!ContainsQuestLoot(outsider, boss, Rune) && !ContainsQuestLoot(late, boss, Rune),
                "A spectator of the encounter or late quest recipient could see the runes");
            for (auto* player : {&traveler, &member})
            {
                uint32 const before = player->GetItemCount(Rune);
                bool const received = ContainsQuestLoot(*player, boss, Rune, shouldDrop, shouldDrop && !before);
                Require(received == shouldDrop, "A Foundry corpse did not match the rune drop expected for this encounter");
                if (!shouldDrop)
                    continue;
                uint32 const count = player->GetItemCount(Rune) - before;
                Require((source.Entry == BlackhandEntry ? count == 27 : (count == 9 || count == 27)) &&
                    !ContainsQuestLoot(*player, boss, Rune), "The actual corpse delivered the wrong rune amount or a duplicate");
            }
        };
        if (!fixed)
        {
            match(Sources.front(), false, false);
            std::cout << "EXPECTED COUNTERFACTUAL missing Foundry runes and early Might admission\n";
            return;
        }
        for (size_t sourceIndex : {0, 1, 2, index % 2 ? 4 : 3, 5, 6, 7, 8})
            match(Sources[sourceIndex], true, sourceIndex == 2);
        Require(traveler.IsPlayerLootCooldown(76973, TYPE_CREATURE, mode) && !traveler.IsPlayerLootCooldown(76974, TYPE_CREATURE, mode),
            "The twins did not use a single native weekly encounter receipt");
        if (index % 2)
        {
            match(Sources[11], false, false);
            match(Sources[10], false, false);
            match(Sources[9], true, true);
        }
        else
        {
            match(Sources[9], false, false);
            match(Sources[10], false, false);
            match(Sources[11], true, false);
        }
        for (auto* player : {&traveler, &member})
            Require(player->AddItem(Rune, 873 - player->GetItemCount(Rune)), "Could not prepare the final 27-rune collection");
        match(Sources.back(), true, true);
    }

    for (auto* player : {&traveler, &member})
        CheckAssembly(*player, khadgar);

    late.SetRewardedQuest(KirinTor);
    Accept(late, khadgar, Might);
    Require(late.IsActiveQuest(Might), "An eligible visitor could not take Might after the first kill");
    Difficulty const repeatMode = Difficulties[(index + 1) % Difficulties.size()];
    {
        InstanceMap raid(FoundryMap, 325, instanceId + 50, repeatMode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), repeatMode, 0, {}, 0, true, true);
        Require(save, "Missing private cross-difficulty rune raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto& sameWeek = DefeatRuneSource(raid, Sources.front(), traveler, players, index % 2);
        Require(!ContainsQuestLoot(late, sameWeek, Rune), "Accepting late or changing difficulty reopened the same weekly raid drop");
    }
    // Replace the recorded reset with the elapsed weekly reset, then let
    // the native cooldown check apply a new future reset on the next kill.
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() - 1;
    late.AddPlayerLootCooldown(Sources.front().WeeklyCredit, 0, TYPE_CREATURE, true, mode);
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    {
        InstanceMap raid(FoundryMap, 325, instanceId + 80, repeatMode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), repeatMode, 0, {}, 0, true, true);
        Require(save, "Missing private post-reset rune raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto& nextWeek = DefeatRuneSource(raid, Sources.front(), traveler, players, false);
        Require(ContainsQuestLoot(late, nextWeek, Rune, true), "The elapsed weekly reset did not reopen the native drop");
    }
    std::cout << "PASS Foundry elemental runes, tablets and actual turn-in for mode " << unsigned(mode) << '\n';
}

void CheckFoundryRunes()
{
    auto const* update = std::getenv("LEGION_FOUNDRY_RUNES_UPDATE");
    LoadRuneInputs(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing original Zangarra receiver");
    Map tower(Talador, 325, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra receiver did not publish");
    size_t const modeCount = update ? Difficulties.size() : 1;
    for (size_t index = 0; index < modeCount; ++index)
        CheckRuneMode(tower, *khadgar, index, bool(update));
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFoundryRunes, false); }
