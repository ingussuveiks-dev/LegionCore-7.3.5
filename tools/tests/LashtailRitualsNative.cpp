#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "QuestPackets.h"
#include "Vehicle.h"

void AddSC_stranglethorn_vale();

namespace
{
constexpr uint32 VisionSummon = 79834;
constexpr uint32 EscapeSummon = 79952;
constexpr uint32 VisionHatchling = 42840;
constexpr uint32 EscapeHatchling = 42870;

struct Branch
{
    uint32 Priestess;
    uint32 Spawn;
    uint32 Menu;
    uint32 MindVision;
    uint32 SeeRaptor;
    uint32 MindControl;
    uint32 BeRaptor;
    Races Race;
};

constexpr Branch Branches[] = {
    {42812, 144979, 42752, 26351, 26359, 26360, 26362, RACE_ORC},
    {44017, 343678, 50738, 26772, 26773, 26774, 26775, RACE_HUMAN}
};

void LoadInputs(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeLashtailRituals.inc"
    );
    Require(rows && rows->GetRowCount() == 10, "The original quests for both factions are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(26777);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(26359,26362,26773,26775) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 10, "The two vision and eight escape objectives are required");
    do
    {
        auto row = objectives->Fetch();
        auto quest = quests[row[1].GetUInt32()];
        auto index = row[3].GetUInt8();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER && row[5].GetInt32() == 1 &&
            row[4].GetUInt32() == ((quest->Id == 26359 || quest->Id == 26773) ? VisionHatchling : 42881 + index),
            "The native ritual objective sequence changed");
        quest->LoadQuestObjective(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (objectives->NextRow());

    for (auto branch : Branches)
    {
        quests[branch.SeeRaptor]->prevQuests.push_back(branch.MindVision);
        quests[branch.MindControl]->prevQuests.push_back(branch.SeeRaptor);
        quests[branch.BeRaptor]->prevQuests.push_back(branch.MindControl);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(144979,343678)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26359,26360,26362,26386,26773,26774,26775,26776)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(26359,26362,26773,26775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(42752,50738)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup IN(42752,50738)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(79834,79845)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=42842");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
    {
        sGossipDataStore->LoadGossipMenuItems();
        sConditionMgr->LoadConditions();
        sSpellMgr->LoadSpellTargetPositions();
        sCreatureTextMgr->LoadCreatureTexts();
    }
}

void MoveVisions(LootPlayer& player, uint32 ms, bool acknowledge)
{
    auto& map = *player.GetMap();
    for (uint32 now = 0; now < ms; now += 50)
    {
        GameTime::UpdateGameTimers();
        sScriptMgr->OnUpdate(&player, 50);
        Tick(player, 50);
        if (acknowledge && player.IsBeingTeleportedNear())
        {
            auto const& dst = player.GetTeleportDest();
            map.LoadGrid(dst.GetPositionX(), dst.GetPositionY());
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        for (uint32 entry : {42842u, VisionHatchling})
        {
            auto owned = *player.GetSummonList(entry);
            for (auto guid : owned)
                if (auto actor = map.GetCreature(guid))
                    actor->Update(50);
        }
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        if (auto camera = player.GetVehicleCreatureBase())
            camera->GetVehicleKit()->RelocatePassengers();
    }
}

void Check(Branch const& branch, bool baseline)
{
    auto spawn = sObjectMgr->GetCreatureData(branch.Spawn);
    Require(spawn && spawn->mapid == 0 && spawn->id == branch.Priestess, "The original priestess placement is missing");
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Lashtail ritual probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, branch.Spawn, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetLevel(28);
    player.SetRace(branch.Race);
    player.setFactionForRace(branch.Race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    auto priestess = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, branch.Priestess, branch.Spawn));
    Require(priestess && priestess->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "The original priestess is unavailable");
    auto accept = [&](uint32 quest)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest box{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        box.QuestID = quest;
        box.QuestGiverGUID = priestess->GetGUID();
        session->HandleQuestGiverAcceptQuest(box);
    };
    auto gossip = [&](bool eligible)
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = priestess->GetGUID();
        session->HandleGossipHelloOpcode(hello);
        Require(bool(player.PlayerTalkClass->GetGossipMenu().GetItem(0)) == eligible && !player.GetVehicle(),
            "The original ritual option did not follow the quest");
        if (!baseline)
        {
            WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
            select.GossipUnit = priestess->GetGUID();
            select.GossipID = branch.Menu;
            select.GossipIndex = 0;
            session->HandleGossipSelectOption(select);
        }
    };
    accept(branch.SeeRaptor);
    Require(player.GetQuestStatus(branch.SeeRaptor) == QUEST_STATUS_NONE, "Recovering the ritual bypassed its real prerequisite");
    gossip(false);
    Require(!player.IsBeingTeleported(), "An ineligible ritual selection sent a player away");
    player.SetRewardedQuest(branch.MindVision);
    accept(branch.SeeRaptor);
    Require(player.GetQuestStatus(branch.SeeRaptor) == QUEST_STATUS_INCOMPLETE, "The original vision quest did not accept");
    if (baseline)
        Require(!priestess->GetCreatureTemplate()->GossipMenuId && !sObjectMgr->GetCreatureTemplate(VisionHatchling)->VehicleId,
            "The original ritual-less configuration is already repaired");
    gossip(!baseline);
    Require(!player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling), "Talking granted unauthored vision credit");
    accept(branch.BeRaptor);
    Require(player.GetQuestStatus(branch.BeRaptor) == QUEST_STATUS_NONE, "The escape bypassed Mind Control");
    if (baseline)
    {
        player.SetRewardedQuest(branch.MindControl); // Isolate the later quest without rewarding its missing vision.
        accept(branch.BeRaptor);
        Require(player.GetQuestStatus(branch.BeRaptor) == QUEST_STATUS_INCOMPLETE, "The original escape quest did not accept");
        gossip(false);
        Require(!player.GetQuestObjectiveData(branch.BeRaptor, 42881), "Talking granted the first escape checkpoint");
        std::cout << "EXPECTED_BROKEN accepted " << branch.SeeRaptor << '/' << branch.BeRaptor
            << " from " << branch.Priestess << ", but neither ritual is offered\n";
        return;
    }

    Require(player.IsBeingTeleportedNear() && !player.GetVehicle(), "The native entry teleport was not issued by gossip");
    MoveVisions(player, 500, false);
    Require(!player.GetVehicle() && player.GetSummonList(VisionHatchling)->empty(), "Vision began before the entry was acknowledged");
    MoveVisions(player, 1000, true);
    Require(player.GetVehicleCreatureBase() && player.GetVehicleCreatureBase()->GetEntry() == VisionHatchling &&
        player.GetVehicleCreatureBase()->GetVehicleKit()->GetPassenger(0) == &player &&
        player.HasPhaseId(234) && !player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling),
        "Real entry did not board the original hatchling and apply its phase");
    {
        auto spectatorSession = new WorldSession(0, "Lashtail privacy probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        auto camera = player.GetVehicleCreatureBase();
        LootPlayer spectator(spectatorSession, map, branch.Spawn + 500000, camera->GetPosition());
        spectator.SetPhaseId({234}, true);
        Require(!spectator.canSeeOrDetect(camera), "An unrelated player in the same phase saw the personal hatchling");
    }

    player.ExitVehicle();
    MoveVisions(player, 1000, true);
    Require(!player.GetVehicle() && !player.HasPhaseId(234) && !player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling) &&
        player.GetExactDist(priestess) < INTERACTION_DISTANCE, "Premature exit failed to return or credited the vision");

    gossip(true);
    MoveVisions(player, 1000, true);
    Require(player.GetVehicle() && player.HasAura(79821), "Retry did not return to the original route");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(branch.SeeRaptor);
    session->HandleQuestLogRemoveQuest(abandon);
    MoveVisions(player, 1000, true);
    Require(!player.GetVehicle() && !player.HasPhaseId(234) && player.GetQuestStatus(branch.SeeRaptor) == QUEST_STATUS_NONE &&
        player.GetExactDist(priestess) < INTERACTION_DISTANCE, "Abandonment left a phased player at the remote ritual site");
    accept(branch.SeeRaptor);
    gossip(true);
    MoveVisions(player, 1000, true);
    Require(player.GetVehicle() && player.HasAura(79821), "Reacceptance of the vision did not start a distinct attempt");
    sScriptMgr->OnPlayerBeforeLogout(&player);
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(priestess) < INTERACTION_DISTANCE &&
        !player.GetVehicle() && !player.HasAura(79821), "The logout hook did not restore the priestess destination before saving");
    MoveVisions(player, 800, true);
    Require(!player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling), "The logout path credited the vision");

    gossip(true);
    MoveVisions(player, 1000, true);
    Require(player.GetVehicleCreatureBase() && player.HasAura(79821), "The same accepted quest could not retry the ritual");
    for (uint32 t = 0; !player.IsBeingTeleportedNear() && t < 285000; t += 250)
    {
        if (t % 5000 == 0)
        {
            auto guides = player.GetSummonList(42842);
            auto guide = guides->empty() ? nullptr : map.GetCreature(guides->back());
            auto camera = player.GetVehicleCreatureBase();
            if (guide && camera)
                std::cout << "WALK millis=" << t << " guide=" << guide->GetPositionX() << ',' << guide->GetPositionY() << ',' << guide->GetPositionZ()
                    << " camera=" << camera->GetPositionX() << ',' << camera->GetPositionY() << ',' << camera->GetPositionZ()
                    << " aura=" << player.HasAura(79821) << '\n';
        }
        MoveVisions(player, 250, false);
    }
    Require(player.IsBeingTeleportedNear() && !player.GetVehicle() && !player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling),
        "The real walk did not reach its return teleport or credited before return");
    MoveVisions(player, 300, true);
    Require(player.GetExactDist(priestess) < INTERACTION_DISTANCE && !player.HasPhaseId(234) &&
        player.GetQuestStatus(branch.SeeRaptor) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(branch.SeeRaptor, VisionHatchling) == 1,
        "The acknowledged return did not complete the original vision exactly once");

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = branch.SeeRaptor;
    reward.QuestGiverGUID = priestess->GetGUID();
    reward.ItemChoiceID = 0;
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(branch.SeeRaptor) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(branch.MindControl), false),
        "Native turn-in did not unlock Mind Control");
    std::cout << "PASS priestess gossip, privacy, exit, abandonment, pre-save recovery, real movement and Mind Control offer for " << branch.SeeRaptor << '\n';
}

void ShowTerrain()
{
    Position const start{-12161.7f, -1818.5f, 94.0228f};
    Position const checkpoints[] = {
        {-12156.4f, -1919.0f, 153.647f},
        {-12280.6f, -1910.51f, 130.272f},
        {-12237.3f, -1820.09f, 129.506f},
        {-12044.0f, -1654.3f, 40.7604f},
        {-11916.4f, -1263.7f, 91.0713f}
    };
    Map map(0, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(start.GetPositionX(), start.GetPositionY());
    Actor mandokir(&map, 42842, 42745, start);
    Require(map.AddToMap(static_cast<Creature*>(&mandokir)), "The native vision actor will not publish");
    for (auto const& p : checkpoints)
    {
        auto x = p.GetPositionX(), y = p.GetPositionY(), z = p.GetPositionZ();
        map.LoadGrid(x, y);
        auto floor = map.GetHeight(x, y, z + 2.0f, true, 16.0f);
        PathGenerator path(&mandokir);
        bool found = path.CalculatePath(p);
        std::cout << "TERRAIN " << x << ' ' << y << ' ' << z << " ground=" << floor
            << " area=" << map.GetAreaId(x, y, z) << " path=" << found << '/' << unsigned(path.GetPathType())
            << " points=" << path.GetPath().size() << '\n';
        if (path.GetPathType() == PATHFIND_NORMAL && path.GetPath().size() > 3)
            for (auto const& step : path.GetPath())
                std::cout << "PATH " << step.x << ' ' << step.y << ' ' << step.z << '\n';
        Require(floor > INVALID_HEIGHT, "The archived ritual point lies outside the extracted maps");
    }

    Position const yard{-12197.2f, -1913.19f, 130.684f};
    Position const approach{-12178.0f, -1924.47f, 145.129f};
    Position const platform{-12167.8f, -1927.25f, 153.73f};
    for (auto const& segment : {std::pair{yard, approach}, {yard, platform}, {approach, platform}})
    {
        PathGenerator path(&mandokir);
        path.CalculatePath(segment.first, segment.second);
        auto p = path.GetActualEndPosition();
        std::cout << "SEGMENT " << segment.first.GetPositionX() << ' ' << segment.second.GetPositionX()
            << " type=" << unsigned(path.GetPathType()) << " reachable-end=" << p.x << ' ' << p.y << ' ' << p.z << '\n';
    }
    for (float y = -1970.0f; y <= -1900.0f; y += 2.5f)
        for (float x = -12210.0f; x <= -12144.0f; x += 2.5f)
        {
            float z = map.GetHeight(x, y, 160.0f, true, 45.0f);
            if (z < 128.0f || z > 158.0f)
                continue;
            PathGenerator path(&mandokir);
            path.CalculatePath(yard, {x, y, z});
            std::cout << "SCAN " << x << ' ' << y << ' ' << z << ' ' << unsigned(path.GetPathType()) << '\n';
        }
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
        AddSC_stranglethorn_vale();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private ritual fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        Require(sSpellMgr->GetSpellInfo(VisionSummon)->GetEffect(EFFECT_0)->MiscValue == VisionHatchling &&
            sSpellMgr->GetSpellInfo(EscapeSummon)->GetEffect(EFFECT_0)->MiscValue == EscapeHatchling,
            "The matching Legion raptor summons changed");
        bool baseline = sConfigMgr->GetBoolDefault("NativeLashtailRituals.Baseline", false);
        LoadInputs(baseline);
        if (sConfigMgr->GetBoolDefault("NativeLashtailRituals.TerrainOnly", false))
            ShowTerrain();
        else
            for (auto branch : Branches)
                Check(branch, baseline);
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
