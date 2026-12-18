#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MovementPackets.h"
#include <fstream>

void AddSC_cragplume_cauldron();

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 Prior = 34336;
constexpr uint32 QuestId = 34337;
constexpr uint32 Choluna = 78240;
constexpr uint32 Thisalee = 78187;
constexpr uint32 ArrivalThisalee = 78251;
constexpr uint32 FlyingThisalee = 78242;
constexpr uint32 FlyingAren = 78241;
constexpr uint32 Selection = 157942;

void LoadCauldron()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=301451",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 34336 AND 34340",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 34336 AND 34340",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID BETWEEN 34336 AND 34340",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID BETWEEN 34336 AND 34340"})
        WorldDatabase.DirectExecute(statement);
    auto* migration = std::getenv("LEGION_CAULDRON_UPDATE");
    Require(migration, "Set the staged Cauldron migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Cauldron migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID BETWEEN 34336 AND 34340");
    LoadBarrensQuests(query.c_str(), 5);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cragplume_cauldron();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616930);
    sObjectMgr->LoadCreatures();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

Creature& FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto* spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->mapid == map.GetId() && spawn->id == entry, "A real Cragplume actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The real Cragplume placement did not load");
    return *actor;
}

void TickFlight(LootPlayer& player, uint32 duration)
{
    auto* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto entry : {Choluna, FlyingThisalee, FlyingAren})
        {
            auto const actors = *player.GetSummonList(entry);
            for (auto guid : actors)
                if (auto* actor = map->GetCreature(guid))
                    actor->Update(100);
        }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void Hello(Player& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void TakeFlight(LootPlayer& player, Creature const& guide)
{
    Hello(player, guide);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    auto const& choices = menu.GetMenuItems();
    auto option = std::find_if(choices.begin(), choices.end(),
        [](auto const& choice) { return choice.second.Action == Selection; });
    Require(option != choices.end(), "Choluna's native route choice is missing");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipIndex = option->first;
    select.GossipID = menu.GetMenuId();
    player.GetSession()->HandleGossipSelectOption(select);
    player.GetSession()->HandleGossipSelectOption(select);
    TickFlight(player, 2000);
    auto* bird = player.GetVehicleCreatureBase();
    Require(bird && bird->GetEntry() == Choluna && bird->HasQuestObjectScope() &&
        bird->GetVehicleKit()->GetPassenger(0) == &player && player.GetUnitBeingMoved() == &player &&
        !bird->movespline->Finalized(), "The actual route did not board the original guide");
    Require(player.GetSummonList(Choluna)->size() == 1 && Owned(player, FlyingThisalee) && Owned(player, FlyingAren),
        "The three flight actors did not publish once in the accepted scope");
}

void Land(LootPlayer& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    TickFlight(player, 1000);
}

void CheckRoute(uint8 race, bool logout)
{
    Map map(MapId, 34337 + race, 0, DIFFICULTY_NONE);
    auto& thisalee = FindActor(map, Thisalee, 301451);
    auto& choluna = FindActor(map, Choluna, 19616925);
    auto& receiver = FindActor(map, ArrivalThisalee, 19616926);
    auto& landingCholuna = FindActor(map, 89179, 19616927);
    auto& landingAren = FindActor(map, 74125, 19616928);
    LootPlayer player(KeepSession(map, "Cragplume passenger"), map, 3433700 + race, thisalee.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    auto* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto* prior = sQuestDataStore->GetQuestTemplate(Prior);
    Require(!player.CanTakeQuest(quest, false) && !choluna.AI()->CanBeVisibleFor(&player) && !receiver.AI()->CanBeVisibleFor(&player),
        "A visitor could skip the native prerequisite or see the inactive actors");
    player.AddQuest(prior, nullptr);
    player.CompleteQuest(Prior);
    player.RewardQuest(prior, 0, nullptr, false);
    Accept(player, thisalee, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && choluna.AI()->CanBeVisibleFor(&player),
        "Thisalee did not start the original quest");
    Require(!player.GetQuestObjectiveData(QuestId, Choluna), "Accepting alone granted Choluna credit");
    Move(player, choluna.GetPosition());
    TakeFlight(player, choluna);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Choluna) == 1,
        "The recognized consensual boarding did not credit Choluna");
    Require(!receiver.AI()->CanBeVisibleFor(&player), "Landing actors became visible while the passenger was airborne");

    TickFlight(player, 18000);
    Require(Owned(player, Choluna)->GetExactDist(choluna.GetPosition()) > 60.f, "The original spline did not depart");
    if (logout)
    {
        sScriptMgr->OnPlayerBeforeLogout(&player);
        Require(!player.GetVehicle() && player.IsBeingTeleportedFar() &&
            player.GetTeleportDest().GetExactDist(choluna.GetPosition()) < 2.f &&
            player.GetQuestObjectiveData(QuestId, Choluna) == 1, "Logout failed to save a safe return without discarding the gossip receipt");
        Position const reload = player.GetTeleportDest();
        player.SetSemaphoreTeleportFar(false);
        player.StopMoving();
        player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
        Move(player, reload);
        TickFlight(player, 2000);
        TakeFlight(player, choluna);
    }
    else
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickFlight(player, 2000);
        Land(player);
        Require(!player.GetVehicle() && !Owned(player, Choluna) && !Owned(player, FlyingThisalee) &&
            !Owned(player, FlyingAren) && player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE &&
            player.GetExactDist(choluna.GetPosition()) < 2.f, "Abandoning left an airborne character or private expedition behind");
        Move(player, thisalee.GetPosition());
        Accept(player, thisalee, QuestId);
        Move(player, choluna.GetPosition());
        TakeFlight(player, choluna);
    }

    TickFlight(player, 110000);
    Land(player);
    Require(!player.GetVehicle() && !Owned(player, Choluna) && player.GetExactDist(receiver.GetPosition()) < 6.f &&
        receiver.AI()->CanBeVisibleFor(&player) && landingCholuna.AI()->CanBeVisibleFor(&player) &&
        landingAren.AI()->CanBeVisibleFor(&player), "Landing did not restore Thisalee and the two companions");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(34338), false), "The Descent opened before paying The Giant Cauldron");
    Move(player, receiver.GetPosition());
    auto const money = player.GetMoney();
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetMoney() > money &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(34338), false) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(34339), false) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(34340), false), "The native reward did not unlock the Cauldron quests");
    auto const paid = player.GetMoney();
    Reward(player, receiver, QuestId);
    Require(player.GetMoney() == paid && !choluna.AI()->CanBeVisibleFor(&player) && receiver.AI()->CanBeVisibleFor(&player),
        "The reward duplicated or the destination actors disappeared after turn-in");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE Cragplume flight, " << (logout ? "logout recovery" : "abandonment and restart") <<
        ", both companion actors, and native Thisalee reward, race=" << unsigned(race) << '\n';
}

void CheckCauldron()
{
    LoadCauldron();
    CheckRoute(RACE_HUMAN, true);
    CheckRoute(RACE_ORC, false);
    std::cout << "PASS Cragplume native air convoy and rewards on both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCauldron, false); }
