#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MiscPackets.h"

void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 TerraceArea = 5090, Tunnel = 41304, Terrace = 41303;
constexpr uint32 TempleEntrance = 5971, TempleCredit = 41982, FinalVisionCredit = 41222;
Position const TunnelFloor{-6943.68f, 5076.04f, -417.938f};
Position const NorthwestFloor{-7099.12f, 5190.84f, -426.72f};
Position const TempleDoorway{-7266.17f, 5074.22f, -271.605f};

void LoadScouting()
{
    LoadBarrensQuests(
#include "NativeVashjirScouting.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(161597,160823,161905,161907)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25626,25754,25965,26135)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25626,25754,25965,26135)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);
}

void Visit(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    sScriptMgr->OnUpdate(&player, 200);
}

void CheckScouting(Races race, uint64 spawn, uint32 npc, uint32 quest, uint32 previous, uint32 guid, bool baseline)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == npc, "The original Gauging Success giver is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, npc, spawn));
    Require(actor && actor->IsAlive(), "The original giver failed to load");
    LootPlayer player(KeepSession(map, "Gauging Success native probe"), map, guid, actor->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(80);

    Visit(player, TunnelFloor);
    Require(player.GetAreaId() == TerraceArea && player.IsInAreaTriggerRadius(5924), "The original tunnel coordinate is outside its native trigger");
    Require(!player.GetQuestObjectiveData(quest, Tunnel), "An unaccepted quest earned exploration credit");
    Visit(player, actor->GetPosition());
    Accept(player, *actor, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The original giver skipped Swift Action");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(previous);
    Accept(player, *actor, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original giver did not offer Gauging Success");

    Visit(player, {NorthwestFloor.GetPositionX(), NorthwestFloor.GetPositionY(), -350.f});
    Require(player.IsInAreaTriggerRadius(5923) && !player.GetQuestObjectiveData(quest, Terrace), "The floor above the terrace earned exploration credit");
    Visit(player, {NorthwestFloor.GetPositionX(), NorthwestFloor.GetPositionY(), -510.f});
    Require(!player.GetQuestObjectiveData(quest, Terrace), "The floor below the terrace earned exploration credit");
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = 5923;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
    Require(!player.GetQuestObjectiveData(quest, Terrace), "A packet from the lower floor earned exploration credit");

    Visit(player, TunnelFloor);
    if (baseline)
    {
        Visit(player, NorthwestFloor);
        Require(!player.GetQuestObjectiveData(quest, Tunnel) && !player.GetQuestObjectiveData(quest, Terrace),
            "The original build unexpectedly had a working scouting route");
        return;
    }

    Require(player.GetQuestObjectiveData(quest, Tunnel) == 1 && !player.GetQuestObjectiveData(quest, Terrace), "The tunnel did not award its separate credit");
    sScriptMgr->OnUpdate(&player, 200);
    Require(player.GetQuestObjectiveData(quest, Tunnel) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
        "A repeated visit skipped the required second location");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Visit(player, actor->GetPosition());
    Accept(player, *actor, quest);
    Visit(player, NorthwestFloor);
    Require(player.GetAreaId() == TerraceArea && player.IsInAreaTriggerRadius(5923), "The original terrace coordinate is outside its native trigger");
    Require(player.GetQuestObjectiveData(quest, Terrace) == 1 && !player.GetQuestObjectiveData(quest, Tunnel), "The new attempt retained the old tunnel credit");
    Visit(player, TunnelFloor);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "Visiting both native scouting positions did not complete Gauging Success");
    Visit(player, actor->GetPosition());
    Reward(player, *actor, quest);
    Require(player.GetQuestRewardStatus(quest), "The original actor did not reward Gauging Success");
}

void CheckTempleInfiltration(Races race, uint64 spawn, uint32 npc, uint32 quest, uint32 guid, bool baseline)
{
    Map map(0, 301, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == npc, "The original Rise from the Deep quest giver is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, npc, spawn));
    Require(actor && actor->IsAlive(), "The original Wavespeaker did not publish");
    LootPlayer player(KeepSession(map, "Quel'Dormir Temple entrance"), map, guid, actor->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(81);

    Visit(player, TempleDoorway);
    Require(player.GetZoneId() == 5144 && player.IsInAreaTriggerRadius(TempleEntrance) &&
        !player.GetQuestObjectiveData(quest, TempleCredit), "The native doorway or its inactive-quest admission was incorrect");
    Visit(player, actor->GetPosition());
    Accept(player, *actor, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(55171, 1),
        "The original Wavespeaker did not give the quest and its blade");

    Visit(player, {-7263.79f, 5071.66f, -243.356f});
    Require(!player.IsInAreaTriggerRadius(TempleEntrance) && !player.GetQuestObjectiveData(quest, TempleCredit),
        "The upper vision focus incorrectly substituted for the physical entrance");
    Visit(player, {-7266.17f, 5074.22f, -312.0f});
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = TempleEntrance;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
    Require(!player.GetQuestObjectiveData(quest, TempleCredit), "A packet from beneath the Temple awarded its entrance credit");

    Visit(player, TempleDoorway);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(quest, TempleCredit), "The original server unexpectedly credited the native entrance");
        return;
    }

    Require(player.GetQuestObjectiveData(quest, TempleCredit) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(quest, FinalVisionCredit), "The doorway failed to award its own single objective");
    player.GetSession()->HandleAreaTrigger(packet);
    sScriptMgr->OnUpdate(&player, 200);
    Require(player.GetQuestObjectiveData(quest, TempleCredit) == 1, "Repeated position events duplicated Temple entrance credit");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.GetQuestObjectiveData(quest, TempleCredit), "An abandoned quest retained the Temple milestone");
    Visit(player, actor->GetPosition());
    Accept(player, *actor, quest);
    Require(!player.GetQuestObjectiveData(quest, TempleCredit), "A new quest attempt inherited Temple credit");
    Visit(player, TempleDoorway);
    Require(player.GetQuestObjectiveData(quest, TempleCredit) == 1 && !player.GetQuestObjectiveData(quest, FinalVisionCredit),
        "The second attempt did not earn its own entrance credit");
}

void RunScouting()
{
    LoadScouting();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeVashjirScouting.Baseline", false);
    if (sConfigMgr->GetBoolDefault("NativeVashjirScouting.Temple", false))
    {
        CheckTempleInfiltration(RACE_HUMAN, 161905, 39881, 25626, 755, baseline);
        CheckTempleInfiltration(RACE_ORC, 161907, 40919, 26135, 756, baseline);
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: the original Temple entrance grants neither faction credit\n" :
            "PASS native Quel'Dormir entrance, vertical guards, repeat protection and two faction attempts\n");
        return;
    }
    CheckScouting(RACE_HUMAN, 161597, 40643, 25754, 25752, 741, baseline);
    CheckScouting(RACE_ORC, 160823, 40916, 25965, 25963, 742, baseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: both original factions reach the locations without credit\n" :
        "PASS native Vashj'ir volumes, vertical guards, separate progress, reacceptance and both faction rewards\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunScouting, false);
}
