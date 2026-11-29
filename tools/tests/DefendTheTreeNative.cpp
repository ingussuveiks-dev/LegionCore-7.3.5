#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "Vehicle.h"

void AddSC_ashenvale();

namespace
{
constexpr uint32 QuestId = 13935;
constexpr uint32 Shade = 3831;
constexpr uint32 Halannia = 34377;
constexpr uint32 ShadeSummon = 61872;
constexpr uint32 Phase = 170;
constexpr uint32 Menu = 10506;
constexpr uint32 WarCredit = 32856;
Position const Origin{2710.25f, -1891.08f, 207.921f};

void LoadInputs()
{
    auto rows = WorldDatabase.Query(
#include "NativeDefendTheTree.inc"
    );
    Require(rows && rows->GetRowCount() == 3, "Missing Defend the Tree and its original neighbors");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(26457);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    quests[QuestId]->prevQuests.push_back(13928);
    quests[26456]->prevQuests.push_back(QuestId);
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=13935");
    Require(objectives && objectives->GetRowCount() == 1, "Missing original Warsong objective");
    auto row = objectives->Fetch();
    Require(row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER && row[4].GetUInt32() == 32856 && row[5].GetUInt32() == 50,
        "The objective must require 50 genuine Warsong deaths");
    quests[QuestId]->LoadQuestObjective(row);
    quests[QuestId]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(112277,113872) OR id IN(32850,32856,34390)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13935,26456)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=13935");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=10506");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10506");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=65405");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=3831");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    if (!sConfigMgr->GetBoolDefault("NativeDefendTheTree.Baseline", false))
    {
        sCreatureTextMgr->LoadCreatureTexts();
        Require(sCreatureTextMgr->TextExist(Shade, 0) && sCreatureTextMgr->TextExist(Shade, 1),
            "The restored shade is missing an original driver prompt");
    }
}

void Move(Map& map, LootPlayer& player, Position const& destination)
{
    map.LoadGrid(destination.GetPositionX(), destination.GetPositionY());
    map.PlayerRelocation(&player, destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), destination.GetOrientation());
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

void ShowPlacementAreas()
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z FROM creature "
        "WHERE guid BETWEEN 146981170 AND 146981203 ORDER BY guid");
    Require(rows && rows->GetRowCount() == 34, "The archived placements are not in the private fixture");
    do
    {
        auto row = rows->Fetch();
        auto x = row[1].GetFloat(), y = row[2].GetFloat(), z = row[3].GetFloat();
        uint32 zone = 0, area = 0;
        map.LoadGrid(x, y);
        map.GetZoneAndAreaId(zone, area, x, y, z);
        std::cout << "PLACEMENT " << row[0].GetUInt64() << ' ' << zone << ' ' << area << '\n';
        Require(zone && area, "A Warsong coordinate is outside the matching extracted terrain");
    } while (rows->NextRow());
}

void Invoke(LootPlayer& player, Creature const& giver, bool eligible)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = giver.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(bool(gossip.GetItem(0)) == eligible, "The original menu option did not follow the accepted quest");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = giver.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 elapsed = 0; !player.GetVehicle() && elapsed < 2000; elapsed += 50)
        Tick(player, 50);
    if (auto shade = player.GetVehicleCreatureBase())
        shade->Update(50);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void Check(Map& map, WorldSession& session, bool baseline)
{
    LootPlayer player(&session, map, 26935, Origin);
    player.SetRace(RACE_NIGHTELF);
    player.setFactionForRace(RACE_NIGHTELF);
    player.SetLevel(23);
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Halannia, 112277));
    Require(giver && giver->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER), "The original Halannia is missing");
    if (!baseline)
    {
        Require(giver->GetCreatureTemplate()->GossipMenuId == Menu, "The restored quest is missing Halannia's original menu");
        Invoke(player, *giver, false);
        Require(!player.GetVehicle(), "An ineligible gossip selection summoned the shade");
    }
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = giver->GetGUID();
    session.HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The quest no longer needs Recover the Fallen");
    player.SetRewardedQuest(13928);
    session.HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original quest was not accepted");
    auto summon = sSpellMgr->GetSpellInfo(ShadeSummon);
    auto ride = sSpellMgr->GetSpellInfo(65396);
    auto properties = sSummonPropertiesStore.LookupEntry(1821);
    auto vehicle = sVehicleStore.LookupEntry(227);
    auto seat = vehicle ? sVehicleSeatStore.LookupEntry(vehicle->SeatID[0]) : nullptr;
    Require(summon && summon->GetEffect(EFFECT_0)->MiscValue == Shade && summon->GetEffect(EFFECT_0)->CalcValue() == 65396 &&
        ride && ride->HasAura(SPELL_AURA_CONTROL_VEHICLE), "The matching native summon and control effects changed");
    std::cout << "CATALOG properties=" << bool(properties) << " phase=" << bool(sPhaseStore.LookupEntry(Phase))
        << " seat0=" << (seat ? seat->ID : 0) << " flags=" << (seat ? seat->Flags : 0) << std::endl;
    Require(!player.GetVehicle() && !player.GetQuestObjectiveData(QuestId, 32856),
        "Acceptance alone should never give a vehicle or a kill");
    if (baseline)
    {
        Require(!giver->GetCreatureTemplate()->GossipMenuId && !sObjectMgr->GetCreatureTemplate(Shade)->VehicleId,
            "The original broken configuration has been replaced");
        std::cout << "EXPECTED_BROKEN accepted quest uses a Halannia with no ritual menu and a Shade with no vehicle layout\n";
        return;
    }

    Invoke(player, *giver, true);
    auto shade = player.GetVehicleCreatureBase();
    Require(shade && shade->GetEntry() == Shade && shade->GetVehicleKit()->GetPassenger(0) == &player && shade->HasQuestObjectScope() &&
        player.HasAura(65396) && player.HasPhaseId(Phase) && shade->HasPhaseId(Phase), "Gossip did not board the actual driver seat and apply the Legion phase");
    auto firstGuid = shade->GetGUID();
    player.ExitVehicle();
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(!player.GetVehicle() && !player.HasAura(65396) && !player.HasPhaseId(Phase), "Manual exit left the player phased");
    shade->Update(200);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(firstGuid), "Manual exit left a private shade behind");
    Move(map, player, Origin);
    Invoke(player, *giver, true);
    shade = player.GetVehicleCreatureBase();
    Require(shade && shade->GetGUID() != firstGuid && !player.GetQuestObjectiveData(QuestId, WarCredit),
        "Retry failed or gave progression");

    auto foeSpawn = sObjectMgr->GetCreatureData(146981170);
    Require(foeSpawn, "The first invader placement is missing");
    map.LoadGrid(foeSpawn->posX, foeSpawn->posY);
    auto attacker = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, foeSpawn->id, 146981170));
    Require(attacker && attacker->IsAlive(), "The first invader is missing");
    map.CreatureRelocation(shade, foeSpawn->posX - 1.5f, foeSpawn->posY, foeSpawn->posZ, 0.0f);
    map.MoveAllCreaturesInMoveList();
    shade->SetHealth(1); // Exercise the final hit on an already wounded shade.
    auto defeatedGuid = shade->GetGUID();
    attacker->DealDamage(shade, 500, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(shade->isDead(false), "The invader's actual attack did not defeat the wounded shade");
    shade->Update(250);
    Tick(player, 250);
    Require(!player.GetVehicle() && player.IsBeingTeleportedNear() &&
        player.GetTeleportDest().GetExactDist(Origin) < 0.2f && !player.GetQuestObjectiveData(QuestId, WarCredit),
        "Defeat did not send the real rider back to Halannia without credit");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    session.HandleMoveTeleportAck(ack);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    map.RemoveAllObjectsInRemoveList();
    Require(!player.IsBeingTeleported() && !player.HasPhaseId(Phase) && !map.GetCreature(defeatedGuid),
        "Return acknowledgement left an old phase or shade");
    Invoke(player, *giver, true);
    shade = player.GetVehicleCreatureBase();
    Require(shade, "The player could not retry after a real defeat");
    auto canceledGuid = shade->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    session.HandleQuestLogRemoveQuest(abandon);
    Tick(player, 250);
    map.RemoveAllObjectsInRemoveList();
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.GetVehicle() && !player.HasPhaseId(Phase) &&
        !map.GetCreature(canceledGuid), "Abandonment left a vehicle, active quest or native phase behind");
    Move(map, player, Origin);
    session.HandleQuestGiverAcceptQuest(accept);
    Invoke(player, *giver, true);
    shade = player.GetVehicleCreatureBase();
    Require(shade && shade->GetGUID() != canceledGuid, "A new accepted attempt could not start a distinct shade");

    uint32 credits = 0;
    auto kill = [&](uint64 guid, bool respawn)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn && spawn->phaseMask == 2 && spawn->PhaseID.count(Phase), "Warsong placement lost the original quest phase");
        map.LoadGrid(spawn->posX, spawn->posY);
        auto enemy = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, spawn->id, guid));
        if (!enemy)
            throw std::runtime_error("Warsong placement " + std::to_string(guid) + " did not publish after " + std::to_string(credits) + " credits");
        if (respawn)
        {
            // Advance the ordinary corpse and repopulation intervals.
            enemy->Respawn(true, 0);
            enemy->Respawn();
        }
        map.CreatureRelocation(shade, spawn->posX - 1.5f, spawn->posY, spawn->posZ, 0.0f);
        map.MoveAllCreaturesInMoveList();
        if (!enemy->IsAlive() || !shade->InSamePhase(enemy) || !shade->IsValidAttackTarget(enemy))
        {
            std::cout << "TARGET guid=" << guid << " health=" << enemy->GetHealth() << '/' << enemy->GetMaxHealth()
                << " alive=" << enemy->IsAlive() << " phase=" << shade->GetPhaseMask() << '/' << enemy->GetPhaseMask()
                << " same=" << shade->InSamePhase(enemy) << " faction=" << shade->getFaction() << '/' << enemy->getFaction()
                << " hostile=" << shade->IsHostileTo(enemy) << " flags=" << enemy->GetUInt32Value(UNIT_FIELD_FLAGS) << std::endl;
            throw std::runtime_error("A restored Warsong enemy is unavailable to the native shade");
        }
        // Relocation stands in for driving across the three native formations.
        for (uint32 cast = 0; enemy->IsAlive() && cast < 50; ++cast)
        {
            Require(shade->CastSpell(enemy, 65402, true) == SPELL_CAST_OK, "The native Swipe failed on a Warsong enemy");
            shade->Update(50);
        }
        Tick(player, 200);
        Require(enemy->isDead(false) && player.GetQuestObjectiveData(QuestId, WarCredit) == int32(++credits),
            "An eligible Shade kill failed to record one real credit");
        Require(player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(QuestId), false) == (credits == 50),
            "The native reward threshold was not exactly 50 genuine deaths");
    };
    for (uint64 guid = 146981170; guid <= 146981203; ++guid)
        kill(guid, false);
    for (uint64 guid = 146981170; guid < 146981186; ++guid)
        kill(guid, true);

    player.ExitVehicle();
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto receiverSpawn = sObjectMgr->GetCreatureData(113872);
    Require(receiverSpawn && receiverSpawn->id == 3880, "The original Sentinel Melyria Frostshadow is unavailable");
    Move(map, player, {receiverSpawn->posX, receiverSpawn->posY, receiverSpawn->posZ, receiverSpawn->orientation});
    auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 3880, 113872));
    Require(receiver, "The original reward receiver failed to publish");
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = receiver->GetGUID();
    auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(quest->PackageID == 1683 && package, "The original Legion reward package is unavailable");
    for (auto item : *package)
        if (player.CanSelectQuestPackageItem(item))
        {
            reward.ItemChoiceID = item->ItemID;
            break;
        }
    Require(reward.ItemChoiceID && player.CanRewardQuest(quest, reward.ItemChoiceID, false), "The original reward choice is missing");
    session.HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetItemCount(reward.ItemChoiceID) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(26456), false), "The genuine reward did not unlock Report from the Northern Front");
    std::cout << "PASS native ritual, driver seat, phase, defeat return, abandonment, 50 Warsong kills and Sentinel Melyria's reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ashenvale();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private databases for the native session");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Creature>::SetSize(146981203);
        GameTime::UpdateGameTimers();
        if (sConfigMgr->GetBoolDefault("NativeDefendTheTree.PlacementCatalog", false))
            ShowPlacementAreas();
        else
        {
            LoadInputs();
            Map map(1, 300, 0, DIFFICULTY_NONE);
            auto session = new WorldSession(0, "Defend the Tree probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
            Check(map, *session, sConfigMgr->GetBoolDefault("NativeDefendTheTree.Baseline", false));
        }
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
