#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MovementPackets.h"
#include "SlashingWinds.h"
#include <fstream>

void AddSC_slashing_winds();

namespace
{
using namespace SlashingWinds;
constexpr uint32 Summit = 29326;
constexpr uint32 Travel = 29335;
constexpr uint32 Doubt = 29327;
constexpr uint32 SummitAggra = 54312;
constexpr uint64 SummitAggraSpawn = 146894661;
constexpr uint32 TravelMenu = 12985;
constexpr uint32 TeleportToUldum = 100509;

void LoadWinds()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=146894661",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=100509",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(id)",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=12985",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29335,29327)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(29335,29327)"})
        WorldDatabase.DirectExecute(statement);
    auto* path = std::getenv("LEGION_SLASHING_WINDS_UPDATE");
    Require(path, "Missing staged Slashing Winds update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Slashing Winds update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29326,29327,29335,29395)");
    LoadBarrensQuests(query.c_str(), 4);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_slashing_winds();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* destination = sSpellMgr->GetSpellTargetPosition(TeleportToUldum);
    Require(destination && destination->target_mapId == MapId, "The original Uldum teleport has no validation destination");
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, SummitAggraSpawn + 1);
    sObjectMgr->LoadCreatures();
}

Creature& FindTraveler(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "The original traveler is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(creature && creature->IsAlive(), "The real travel actor could not load");
    return *creature;
}

void RequestTravel(LootPlayer& player, Creature const& guide)
{
    WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    packet.GossipUnit = guide.GetGUID();
    packet.GossipID = TravelMenu;
    packet.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(packet);
    Tick(player, 200);
}

void TestRoute(uint8 race, bool bySpell)
{
    Map map(MapId, Travel, 0, DIFFICULTY_NONE);
    auto& guide = FindTraveler(map, SummitAggra, SummitAggraSpawn);
    auto& elemental = FindTraveler(map, Cyclonas, CyclonasSpawn);
    auto& companion = FindTraveler(map, BluffAggra, BluffAggraSpawn);
    LootPlayer traveler(KeepSession(map, "Slashing Winds"), map, 2933500 + race, guide.GetPosition());
    LootPlayer visitor(KeepSession(map, "Bluff visitor"), map, 2933600 + race, elemental.GetPosition());
    PrepareVisitor(traveler, race);
    PrepareVisitor(visitor, race);
    traveler.SetLevel(85);
    traveler.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(traveler.getLevel()));
    Require(!Speak(traveler, guide), "Aggra offered travel before the quest");
    RequestTravel(traveler, guide);
    Require(!traveler.IsBeingTeleportedNear(), "An unsolicited request could travel without the quest");
    Require(!elemental.AI()->CanBeVisibleFor(&visitor) && !companion.AI()->CanBeVisibleFor(&visitor) &&
        !visitor.GetNPCIfCanInteractWith(elemental.GetGUID(), UNIT_NPC_FLAG_QUESTGIVER), "An unrelated visitor saw the story actors");

    traveler.SetRewardedQuest(Summit);
    Accept(traveler, guide, Travel);
    Require(traveler.GetQuestStatus(Travel) == QUEST_STATUS_COMPLETE && !traveler.HasPendingTeleport(),
        "Aggra did not offer the original travel quest before the gossip choice");
    if (bySpell)
    {
        Require(Speak(traveler, guide) && traveler.PlayerTalkClass->GetGossipMenu().GetMenuId() == TravelMenu,
            "The original Uldum option did not open");
        RequestTravel(traveler, guide);
        Require(traveler.IsBeingTeleportedNear() && traveler.GetTeleportDest().GetExactDist(elemental.GetPosition()) < 12.f,
            "The real teleport spell did not send the player to the bluff");
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = traveler.GetGUID();
        traveler.GetSession()->HandleMoveTeleportAck(ack);
        Tick(traveler, 200);
        Require(!traveler.HasPendingTeleport() && traveler.GetAreaId() == 5824, "The actual teleport acknowledgement missed the bluff");
    }
    else
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(Travel);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        RequestTravel(traveler, guide);
        Require(!traveler.HasPendingTeleport() && !Speak(traveler, guide), "An abandoned quest retained the travel option");
        Accept(traveler, guide, Travel);
        Require(traveler.GetQuestStatus(Travel) == QUEST_STATUS_COMPLETE, "Aggra did not allow the travel quest to be retried");
        Move(traveler, elemental.GetPosition());
    }
    Require(elemental.AI()->CanBeVisibleFor(&traveler) && companion.AI()->CanBeVisibleFor(&traveler),
        "The original companion or Cyclonas was missing on the bluff");
    Move(traveler, elemental.GetPosition());
    int32 const reputation = traveler.GetReputationMgr().GetReputation(1135);
    Reward(traveler, elemental, Travel);
    Require(traveler.GetQuestRewardStatus(Travel) && traveler.GetReputationMgr().GetReputation(1135) > reputation,
        "Cyclonas did not grant the original travel quest reward");
    int32 const rewarded = traveler.GetReputationMgr().GetReputation(1135);
    Reward(traveler, elemental, Travel);
    Require(traveler.GetReputationMgr().GetReputation(1135) == rewarded, "The travel reward repeated");
    Move(traveler, guide.GetPosition());
    Require(!Speak(traveler, guide), "The rewarded player was offered another trip from Hyjal");
    Move(traveler, elemental.GetPosition());
    Accept(traveler, elemental, Doubt);
    Require(traveler.GetQuestStatus(Doubt) == QUEST_STATUS_INCOMPLETE, "Cyclonas did not offer Elemental Bonds: Doubt");
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " actual reward, " <<
        (bySpell ? "native teleport with arrival acknowledgement" : "abandon, retry and manual arrival") << '\n';
}

void TestWinds()
{
    LoadWinds();
    TestRoute(RACE_ORC, true);
    TestRoute(RACE_HUMAN, true);
    TestRoute(RACE_DWARF, false);
    std::cout << "PASS both factions and independent travel, private bluff actors, real reward and continuation\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestWinds, false); }
