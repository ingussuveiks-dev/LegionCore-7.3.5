#define LEGION_FOUNDRY_SHARED_FIXTURE
#include "NativeFoundryHeartLoot.cpp"
#undef LEGION_FOUNDRY_SHARED_FIXTURE
#include "FoundryQuestVault.h"

namespace
{
constexpr uint32 OrbQuest = 36012;
constexpr uint32 VaultEntry = 234745, VaultSpawn = 145566, Orb = 115494, VaultLock = 1691;

void LoadReversePiracy(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36007,36012)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=36012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,502369,502370,502372)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE creditEntry=77557");
    WorldDatabase.DirectExecute("UPDATE instance_encounters SET creditType=0 WHERE entry=1695");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=36012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=36012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(77231,77477,77557,234745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(77231,77477,77557)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=145566");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(232392,232393,234745)");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data30=0,ScriptName='' WHERE entry=234745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=55472");
    WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET LootMode=19 WHERE Entry=55472 AND Item=115494");
    if (update)
    {
        for (auto const* name : {"quest_template_addon", "gameobject_template", "gameobject_loot_template", "instance_encounters"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Vault candidate requires private tables");
        }
        ApplyHighmaulMigration(update);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36007,36012)");
    LoadBarrensQuests(sql.c_str(), 2);
    LoadFoundryCatalog();
    LootIdSet loot;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loot);
    sQuestDataStore->LoadGameObjectForQuests();
    sObjectMgr->LoadGameobjects();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360280);
}

uint32 VaultOpenSpell()
{
    auto const* lock = sLockStore.LookupEntry(VaultLock);
    Require(lock, "The original Vault lock is missing from native DB2");
    for (uint8 i = 0; i < 8; ++i)
        if (lock->Type[i] == LOCK_KEY_SPELL)
        {
            auto const* info = sSpellMgr->GetSpellInfo(lock->Index[i]);
            auto const* effect = info ? info->GetEffect(EFFECT_0) : nullptr;
            if (effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK)
                return info->Id;
        }
    auto const* open = sSpellMgr->GetSpellInfo(3365);
    auto const* effect = open ? open->GetEffect(EFFECT_0) : nullptr;
    Require(effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK, "Native Opening spell is missing");
    for (uint8 i = 0; i < 8; ++i)
        if (lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == effect->MiscValue && !lock->Skill[i])
            return open->Id;
    throw std::runtime_error("No native opening spell matches the Vault lock");
}

bool OpenVault(LootPlayer& player, GameObject& vault)
{
    if (!vault.isSpawned())
        return false;
    if (player.CastSpell(&vault, VaultOpenSpell(), false) == SPELL_CAST_OK)
        Tick(player, 6000);
    return player.GetLootGUID() == vault.GetGUID();
}

bool TakeOrb(LootPlayer& player, GameObject& vault)
{
    for (auto* loot : {&vault.loot, player.GetPersonalLoot(vault.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
            [](auto const& entry) { return entry.Loot.ItemID == Orb; });
        if (slot == response.Items.end())
            continue;
        WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
        request.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        return true;
    }
    return false;
}

void DefeatMaiden(LootPlayer& player, InstanceMap& raid, uint32 entry, uint32 spawn, bool petKiller)
{
    auto const* data = sObjectMgr->GetCreatureData(spawn);
    Require(data, "The original Iron Maiden placement is missing");
    Position const position = Location(*data);
    raid.LoadGrid(position.GetPositionX(), position.GetPositionY());
    player.UpdatePosition(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    auto* maiden = player.FindNearestCreature(entry, 10.0f);
    Require(maiden && maiden->GetDBTableGUIDLow() == spawn, "The original Iron Maiden did not publish");
    maiden->SetLootRecipient(&player);
    maiden->LowerPlayerDamageReq(maiden->GetHealth());
    if (petKiller)
    {
        LootPet pet(player, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(maiden, false);
    }
    else
        player.Kill(maiden, false);
    Require(!maiden->IsAlive(), "The real Iron Maiden did not die");
}

std::pair<uint32, std::string> ReadVaultLockout(Player const& holder, InstanceSave const& save)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE(),@@port");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char" && schema->Fetch()[1].GetUInt32() != 3306,
        "Vault raid save verification requires the isolated character database");

    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_INSTANCE);
    statement->setUInt64(0, holder.GetGUIDLow());
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&result](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the real Iron Maidens raid binding");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    Require(result && result->GetRowCount() == 1, "The native login query did not find the original Vault raid save");
    auto const* fields = result->Fetch();
    Require(fields[0].GetUInt32() == save.GetInstanceId() && fields[1].GetUInt16() == FoundryMap &&
        fields[2].GetUInt8() == save.GetDifficultyID() && fields[3].GetBool(), "The restored Vault raid binding did not match the raid");
    return {fields[4].GetUInt32(), fields[5].GetString()};
}

void CheckVaultMode(Map& tower, Creature& khadgar, size_t index, bool fixed)
{
    Difficulty const mode = Difficulties[index];
    uint32 const playerId = 360240 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Vault first recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Vault second recipient"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer unquested(KeepSession(tower, "Vault visitor without quest"), tower, playerId + 2, khadgar.GetPosition());
    std::array<LootPlayer*, 3> players{&traveler, &member, &unquested};
    for (auto* player : players)
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
    for (auto* player : {&traveler, &member})
    {
        Accept(*player, khadgar, OrbQuest);
        Require(player->IsActiveQuest(OrbQuest) != fixed, "Unexpected Reverse Piracy admission before the Kirin Tor reward");
        if (fixed)
        {
            player->SetRewardedQuest(KirinTor);
            if (player == &traveler)
            {
                Accept(*player, khadgar, OrbQuest);
                Require(player->IsActiveQuest(OrbQuest), "Khadgar did not offer Reverse Piracy after the Kirin Tor reward");
            }
        }
    }

    FoundryParty party(players);
    MapInstanced host(FoundryMap, 325);
    uint32 const instanceId = playerId * 100 + mode;
    time_t const reset = GameTime::GetGameTime() + 7 * DAY;
    auto const* data = sObjectMgr->GetGOData(VaultSpawn);
    Require(data, "Missing original Stolen Sha'tari Vault placement");
    Position const position(data->posX, data->posY, data->posZ, data->orientation);
    std::pair<uint32, std::string> saved;
    {
        InstanceMap raid(FoundryMap, 325, instanceId, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, instanceId, mode, 0, {}, reset, true, true);
        Require(save, "Missing private Vault raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        Visit(traveler, raid, position);
        Visit(unquested, raid, position);
        if (!fixed)
            Visit(member, raid, position);
        auto* vault = traveler.FindNearestGameObject(VaultEntry, 10.0f);
        Require(vault && vault->GetDBTableGUIDLow() == VaultSpawn && vault->GetGoType() == GAMEOBJECT_TYPE_CHEST &&
            vault->GetGOInfo()->GetLockId() == VaultLock, "Missing original Vault, native chest type or lock");
        vault->Update(6000);
        Require(vault->getLootState() == GO_READY, "The original Vault did not finish its normal initialization");

        if (!fixed)
        {
            Require(OpenVault(traveler, *vault), "Original Vault did not accept the native lock opening");
            bool const found = TakeOrb(traveler, *vault);
            if (found != (mode != DIFFICULTY_MYTHIC_RAID))
                std::cout << "POINT Vault mode=" << unsigned(mode) << " loot mode=" << unsigned(raid.GetLootDifficulty()) <<
                    " found=" << found << " has quest item objective=" << traveler.HasQuestForItem(Orb) <<
                    " loot id=" << vault->GetGOInfo()->GetLootId() << " entries=" << vault->loot.quest_items.size() <<
                    " valid loot for player=" << vault->loot.hasItemFor(&traveler) <<
                    " active loot state=" << unsigned(vault->getLootState()) << '\n';
            Require(found == (mode != DIFFICULTY_MYTHIC_RAID), "Original Vault loot did not match its saved difficulty mask");
            if (found)
            {
                Require(traveler.HasItemCount(Orb), "Original Vault request did not store the Orb");
                if (traveler.GetLootGUID() == vault->GetGUID())
                    traveler.GetSession()->DoLootRelease(vault->GetGUID());
                vault->Update(6000);
                Require(!OpenVault(member, *vault), "Original shared Vault unexpectedly stayed available for a second player");
            }
            std::cout << "EXPECTED COUNTERFACTUAL original shared Vault mode " << unsigned(mode) << " orb=" << found << '\n';
            return;
        }

        if (save->CanBeSave())
            Require(traveler.BindToInstance(save, true), "The Vault raid holder did not bind through the native instance path");
        Require(vault->IsNeverVisible(&traveler) && !OpenVault(traveler, *vault), "The Vault opened before the Iron Maidens were defeated");
        std::array<std::pair<uint32, uint32>, 3> maidens{{{77231, 502372}, {77477, 502370}, {77557, 502369}}};
        if (index % 2)
            std::reverse(maidens.begin(), maidens.end());
        for (size_t defeated = 0; defeated < maidens.size(); ++defeated)
        {
            auto const [entry, spawn] = maidens[defeated];
            DefeatMaiden(traveler, raid, entry, spawn, index % 2 && defeated == 2);
            if (defeated < 2)
                Require(!FoundryQuestVault::HasVictory(*raid.GetInstanceScript()) && vault->IsNeverVisible(&traveler),
                    "A partial Iron Maidens kill opened the Vault");
        }
        Require(FoundryQuestVault::HasVictory(*raid.GetInstanceScript()) &&
            save->GetCompletedEncounterMask() == raid.GetInstanceScript()->GetCompletedEncounterMask(),
            "The original Iron Maidens encounter did not persist its completion");
        saved = save->CanBeSave() ? ReadVaultLockout(traveler, *save) :
            std::pair{save->GetCompletedEncounterMask(), save->GetData()};
        Require(saved.first == save->GetCompletedEncounterMask() && saved.second == save->GetData(),
            "The saved raid lost its real encounter state");
        traveler.UpdatePosition(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        Require(vault->IsNeverVisible(&unquested) && !OpenVault(unquested, *vault) && !unquested.HasItemCount(Orb),
            "The Vault opened for a visitor without the quest");
        Require(!vault->IsNeverVisible(&traveler), "The eligible traveler could not see the Vault after the encounter");
        Require(OpenVault(traveler, *vault) && TakeOrb(traveler, *vault) && traveler.GetItemCount(Orb) == 1,
            "The original Vault did not award one Orb to the first traveler");
        if (traveler.GetLootGUID() == vault->GetGUID())
            traveler.GetSession()->DoLootRelease(vault->GetGUID());
        vault->Update(6000);
        Require(!OpenVault(traveler, *vault), "The completed objective reopened the Vault");
    }

    // A previous boss kill receipt belongs to the player. The cleared
    // encounter state belongs to the particular raid that holds the chest.
    auto const alternate = Difficulties[(index + 1) % Difficulties.size()];
    sWorld->*Access(HighmaulWeeklyResetTag{}) = reset;
    for (auto difficulty : {mode, alternate})
        member.AddPlayerLootCooldown(FoundryQuestVault::AdmiralGaran, 0, TYPE_CREATURE, true, difficulty);
    ReloadSavedRaidLockouts(member);
    for (auto difficulty : {mode, alternate})
        Require(member.IsPlayerLootCooldown(FoundryQuestVault::AdmiralGaran, TYPE_CREATURE, difficulty),
            "The original personal Iron Maidens receipt did not reload");
    Accept(member, khadgar, OrbQuest);
    Require(member.IsActiveQuest(OrbQuest), "A visitor with an older boss receipt could not take Reverse Piracy");
    {
        InstanceSave freshSave(FoundryMap, instanceId + 50, mode, 0, {}, reset, true);
        InstanceMap fresh(FoundryMap, 325, instanceId + 50, mode, &host);
        fresh.CreateInstanceData(&freshSave);
        FoundryVisit visit{fresh, tower, khadgar.GetPosition(), players};
        Visit(member, fresh, position);
        auto* vault = member.FindNearestGameObject(VaultEntry, 10.0f);
        Require(vault, "The fresh raid did not publish the original Vault");
        vault->Update(6000);
        Require(vault->IsNeverVisible(&member) && !OpenVault(member, *vault), "A player receipt unlocked the Vault in an undefeated raid");
    }
    {
        InstanceSave restoredSave(FoundryMap, instanceId, mode, saved.first, saved.second, reset, true);
        InstanceMap restored(FoundryMap, 325, instanceId, mode, &host);
        restored.CreateInstanceData(&restoredSave);
        FoundryVisit visit{restored, tower, khadgar.GetPosition(), players};
        Require(FoundryQuestVault::HasVictory(*restored.GetInstanceScript()), "Loading the saved raid lost the Maidens victory");
        Visit(member, restored, position);
        Visit(traveler, restored, position);
        auto* vault = member.FindNearestGameObject(VaultEntry, 10.0f);
        Require(vault, "The restored raid did not publish the original Vault");
        vault->Update(6000);
        Require(!vault->IsNeverVisible(&member), "A visitor with a weekly boss receipt could not see the restored Vault");
        {
            struct RestoreClock
            {
                time_t Original = GameTime::GameTime;
                ~RestoreClock() { GameTime::GameTime = Original; }
            } restoreClock;
            GameTime::GameTime = reset - 1;
            Require(member.IsPlayerLootCooldown(FoundryQuestVault::AdmiralGaran, TYPE_CREATURE, mode) &&
                FoundryQuestVault::CanSee(*vault, member), "The Vault was lost before the boss receipt expired");
            GameTime::GameTime = reset;
            Require(!member.IsPlayerLootCooldown(FoundryQuestVault::AdmiralGaran, TYPE_CREATURE, mode) &&
                FoundryQuestVault::CanSee(*vault, member), "Expiring the personal receipt changed a restored raid's Vault admission");
        }
        Require(vault->IsNeverVisible(&traveler) && !OpenVault(traveler, *vault) && traveler.GetItemCount(Orb) == 1,
            "Restoring the raid reopened the completed Orb objective");
        FillCoinBags(member);
        Require(OpenVault(member, *vault) && TakeOrb(member, *vault) && !member.HasItemCount(Orb),
            "The second raider lost their quest loot or a full backpack accepted it");
        member.GetSession()->DoLootRelease(vault->GetGUID());
        member.DestroyItemCount(25, member.GetItemCount(25), true);
        Require(OpenVault(member, *vault) && TakeOrb(member, *vault) && member.GetItemCount(Orb) == 1,
            "The native Vault did not reopen after freeing a backpack slot");
        Require(!member.IsPlayerLootCooldown(VaultEntry, TYPE_GO, mode), "The quest-only Vault created a separate weekly chest receipt");
        if (member.GetLootGUID() == vault->GetGUID())
            member.GetSession()->DoLootRelease(vault->GetGUID());
    }

    for (auto* player : {&traveler, &member})
    {
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = khadgar.GetGUID();
        reward.QuestID = OrbQuest;
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(OrbQuest) && !player->GetItemCount(Orb), "Khadgar did not consume the actual Orb on turn-in");
        Accept(*player, khadgar, OrbQuest);
        Require(!player->IsActiveQuest(OrbQuest), "The original Orb quest could be accepted after the reward");
    }
    std::cout << "PASS Reverse Piracy restored raid, weekly boss receipts and Orb turn-in, mode " << unsigned(mode) << '\n';
}

void CheckReversePiracy()
{
    auto const* update = std::getenv("LEGION_FOUNDRY_ORB_UPDATE");
    LoadReversePiracy(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing original Zangarra receiver");
    Map tower(Talador, 325, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra receiver did not publish");
    for (size_t index = 0; index < Difficulties.size(); ++index)
        if (update || Difficulties[index] == DIFFICULTY_NORMAL_RAID || Difficulties[index] == DIFFICULTY_MYTHIC_RAID)
            CheckVaultMode(tower, *khadgar, index, bool(update));
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckReversePiracy, false); }
