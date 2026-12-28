#define DRAENOR_WAR_PLANNING_NATIVE_SUPPORT_ONLY
#include "NativeDraenorWarPlanning.cpp"
#undef DRAENOR_WAR_PLANNING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 KhadgarTask = 35989, ArchmageCall = 39019, Teron = 35993, Eyes = 35994, SecretPower = 36158;
constexpr uint32 Khadgar = 83823, RequiredCrystals = 4986, PitReward = 1000;
constexpr uint64 KhadgarSpawn = 14620011;
constexpr uint32 FirstOwner = 3615801;

void LoadSecretPowerInputs()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35989,39019,35993,35994,36158)");
    LoadBarrensQuests(sql.c_str(), 5);

    // Mirror the deployed Zangarra placement, quest relations and core-route predicates in temporary fixture tables.
    WorldDatabase.DirectExecute("INSERT INTO creature "
        "(guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "VALUES (14620011,83823,1116,6662,7157,1,1,'',3168,754,81.32,3.8,120)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE 0");
    WorldDatabase.DirectExecute("INSERT INTO creature_queststarter (id,quest) VALUES (83823,35994),(83823,36158)");
    WorldDatabase.DirectExecute("INSERT INTO creature_questender (id,quest) VALUES (83823,35994),(83823,36158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE 0");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES"
        "(19,0,36158,0,0,8,0,35989,0,0,0,0,'','Khadgar Task rewarded'),"
        "(19,0,36158,0,1,8,0,39019,0,0,0,0,'','Archmage handoff rewarded'),"
        "(19,0,35994,0,0,8,0,35993,0,0,0,0,'','Tackling Terongor rewarded'),"
        "(19,0,35994,0,0,8,0,36158,0,0,0,0,'','Secret Power rewarded')");
}

void SelectPitRotation(uint32 occurrence)
{
    auto const choice = std::find_if(War::Choices.begin(), War::Choices.end(), [](auto const& row) { return row.Id == 5101; });
    Require(choice != War::Choices.end(), "The Pit must still be a native board option");
    auto const length = War::Choices.size();
    auto const today = GameTime::GetGameTime() / DAY;
    auto const nextCycle = today / length + 1 + occurrence;
    sWorld->*Access(WarPlanningResetTag{}) = (nextCycle * length + (choice - War::Choices.begin())) * DAY;
}

void RenewPitOrder(LootPlayer& player, Map& field, uint32 occurrence)
{
    // Simulate the character's daily-reset boundary inside the private character schema.
    CharacterDatabase.DirectPExecute("DELETE FROM character_queststatus_daily WHERE guid=" UI64FMTD, player.GetGUIDLow());
    SelectPitRotation(occurrence);
    player.DailyReset();
    for (uint64 spawn : PitSpawns)
    {
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(War::DraenorMap, placement->id, spawn));
        if (enemy && !enemy->IsAlive())
        {
            enemy->Respawn(false, 0);
            if (!enemy->IsAlive())
                enemy->Respawn(false, 0);
        }
    }
}

void CheckSecretPowerDailyPath(std::size_t faction)
{
    auto const& site = War::Assaults[14];
    uint32 const order = site.Order[faction], task = site.Task[faction], owner = FirstOwner + faction;
    uint32 const homeId = War::GarrisonMaps[faction][0];
    uint64 const boardSpawn = faction ? 25394060 : 25394059;
    uint64 const scoutSpawn = faction ? 261223 : 261341;
    MapInstanced parent(homeId, 0);
    GarrisonMap home(homeId, 0, owner, &parent, ObjectGuid::Create<HighGuid::Player>(owner));
    Map field(War::DraenorMap, order, 0, DIFFICULTY_NONE);
    auto const* boardPlacement = sObjectMgr->GetGOData(boardSpawn);
    Require(boardPlacement && sObjectMgr->GetCreatureData(KhadgarSpawn), "The released board and Khadgar placements are required");
    Position const standing{boardPlacement->posX, boardPlacement->posY, boardPlacement->posZ, boardPlacement->orientation};
    LootPlayer player(KeepSession(home, "Draenor's Secret Power daily route"), home, owner, standing);
    struct Detach { LootPlayer& player; ~Detach() { player.GetSession()->SetPlayer(nullptr); } } detach{player};
    SetUp(player, faction ? RACE_ORC : RACE_HUMAN);
    auto* board = player.FindNearestGameObject(War::BoardEntries[faction], 10.f);
    Require(board && board->isSpawned() && board->GetDBTableGUIDLow() == boardSpawn, "The original level-two board failed to publish");
    board->Update(5000);

    Require(player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == 0, "The fixture must begin without any Apexis Crystals");
    Transfer(player, field, SpawnPoint(KhadgarSpawn));
    auto& khadgar = FindActor(player, Khadgar, KhadgarSpawn);
    Accept(player, khadgar, SecretPower);
    Require(player.GetQuestStatus(SecretPower) == QUEST_STATUS_NONE, "Khadgar admitted a character without the ring introduction");
    player.SetRewardedQuest(faction ? ArchmageCall : KhadgarTask);
    player.SetRewardedQuest(Teron);
    Accept(player, khadgar, SecretPower);
    Require(player.GetQuestStatus(SecretPower) == QUEST_STATUS_INCOMPLETE, "Khadgar did not admit the rewarded introduction");

    SelectPitRotation(0);
    for (uint32 day = 0; day < 5; ++day)
    {
        if (day)
            RenewPitOrder(player, field, day);
        Transfer(player, home, standing);
        OpenBoard(player, *board);
        SelectBoard(player, 5102, 5101);
        Require(player.GetQuestStatus(order) == QUEST_STATUS_INCOMPLETE, "The original board did not grant Assault on the Pit");
        Transfer(player, field, SpawnPoint(PitSpawns.front()));
        EnterGroupAssault(player, field, task);
        Require(player.GetQuestStatus(task) == QUEST_STATUS_INCOMPLETE, "The real Pit task did not start");
        DefeatGroupAssault(player, field, site, PitSpawns, faction != 0 && day == 4);
        Transfer(player, home, SpawnPoint(scoutSpawn));
        auto& scout = FindActor(player, faction ? 78495 : 81152, scoutSpawn);
        Reward(player, scout, order);
        uint32 const earned = (day + 1) * PitReward;
        Require(player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == earned && player.IsQuestDailyRewarded(order),
            "The original assault turn-in did not add exactly 1,000 Apexis Crystals");
        RequireStoredWarReward(player, order, earned, true);

        if (day == 3)
        {
            Transfer(player, field, khadgar.GetPosition());
            Reward(player, khadgar, SecretPower);
            Require(player.GetQuestStatus(SecretPower) == QUEST_STATUS_INCOMPLETE && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == earned,
                "The early Khadgar turn-in accepted or consumed the 4,000 earned crystals");
        }
    }

    Transfer(player, field, khadgar.GetPosition());
    Require(player.GetQuestStatus(SecretPower) == QUEST_STATUS_COMPLETE, "The fifth actual daily reward did not complete the currency objective");
    Accept(player, khadgar, Eyes);
    Require(player.GetQuestStatus(Eyes) == QUEST_STATUS_NONE, "Eyes unlocked before the crystal turn-in");
    Reward(player, khadgar, SecretPower);
    uint32 const remaining = 5 * PitReward - RequiredCrystals;
    Require(player.GetQuestRewardStatus(SecretPower) && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == remaining,
        "Khadgar failed to consume exactly 4,986 of the 5,000 earned crystals");
    Reward(player, khadgar, SecretPower);
    Require(player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == remaining, "A repeated turn-in changed the remaining crystals");
    RequireStoredWarReward(player, order, remaining, true);
    auto receipt = CharacterDatabase.PQuery("SELECT COUNT(*) FROM character_queststatus_rewarded WHERE guid=" UI64FMTD " AND quest=%u",
        player.GetGUIDLow(), SecretPower);
    Require(receipt && receipt->Fetch()[0].GetUInt32() == 1, "The native Khadgar reward was not saved exactly once");
    Accept(player, khadgar, Eyes);
    Require(player.IsActiveQuest(Eyes), "The completed crystal and blood steps did not unlock Eyes");
    std::cout << "PASS faction " << player.GetTeam() << ", five native Pit rewards, 4,000 rejected, 4,986 consumed, 14 retained, Eyes accepted\n";
}

void CheckSecretPowerDailies()
{
    SetUnhandledExceptionFilter(WarPlanningCrashTrace);
    UnloadManagedMaps unloadManagedMaps;
    LoadWarPlanning(false, LoadSecretPowerInputs);
    auto const* quest = sQuestDataStore->GetQuestTemplate(SecretPower);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_CURRENCY &&
        quest->GetObjectives().front().ObjectID == CURRENCY_TYPE_APEXIS_CRYSTAL && quest->GetObjectives().front().Amount == RequiredCrystals,
        "The original Draenor's Secret Power currency objective changed");
    CheckSecretPowerDailyPath(0);
    CheckSecretPowerDailyPath(1);
}
}

int main(int argc, char** argv)
{
    int const status = RunBarrensNativeProbe(argc, argv, CheckSecretPowerDailies, false);
    MySQL::Library_End();
    return status;
}
