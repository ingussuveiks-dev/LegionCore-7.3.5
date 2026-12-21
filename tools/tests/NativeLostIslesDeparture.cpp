#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GossipData.h"
#include "MapManager.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Victory = 25265, Emissary = 25266, Message = 25267, PrideOfKezan = 25066;
constexpr uint32 Package = 52582, Emblem = 52581, SassyMenu = 11146, Departure = 1;
constexpr uint32 LostIsles = 648, Kalimdor = 1, DeparturePhase = 74025;

struct DepartureSession
{
    DepartureSession(WorldSession& owner, Map& source) : Session(owner), Destination(*sMapMgr->CreateBaseMap(Kalimdor))
    {
        Destination.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[Kalimdor];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(Session.GetAccountId(), WorldSessionPtr(&Session, [](WorldSession*) {})).second,
            "The departure fixture must register its own world session");
        Session.SetMap(&source);
    }

    ~DepartureSession()
    {
        WorldSessionPtr queued;
        while (Destination.addSessQueue.next(queued))
            queued.reset();
        Destination.m_sessions.erase(Session.GetAccountId());
        const_cast<SessionMap&>(sWorld->GetAllSessions()).erase(Session.GetAccountId());
        Session.SetMap(nullptr);
    }

    WorldSession& Session;
    Map& Destination;
};

void LoadDeparture(char const* migration)
{
    std::string const quests = "(14245,24958,25066,25213,25251,25265,25266,25267)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(243122,243138,79300,350400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=11146) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry=38387 AND SourceGroup IN(6,10))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=15516");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=11146");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=11146");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=38387 AND source_type=0 AND event_type=62");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=74029");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=74025");
    if (migration && *migration)
    {
        for (auto const* name : {"conditions", "creature_queststarter"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The departure migrations require isolated condition and quest starter tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY "
            "(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY (id,quest)");
        std::ifstream input(migration);
        Require(bool(input), "The staged departure migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sObjectMgr->LoadInstanceTemplate();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kalimdor, {}}, {LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kalimdor, {}}, {LostIsles, {}}});
}

void StandWith(LootPlayer& player, Creature& actor)
{
    VisitMulgore(player, actor);
    Require(player.GetNPCIfCanInteractWith(actor.GetGUID(), UNIT_NPC_FLAG_NONE) == &actor,
        Trinity::StringFormat("Departure actor %u could not be reached in map %u, distance %.2f, same phase %u",
            actor.GetEntry(), player.GetMapId(), player.GetExactDist(&actor), unsigned(actor.InSamePhase(&player))).c_str());
}

bool OpenOption(LootPlayer& player, Creature& sassy, uint32 option)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = sassy.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    return gossip.GetMenuId() == SassyMenu && gossip.GetItem(option);
}

void ChooseDeparture(LootPlayer& player, Creature& sassy)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = sassy.GetGUID();
    select.GossipID = SassyMenu;
    select.GossipIndex = Departure;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 tick = 0; tick < 30 && !player.IsBeingTeleportedFar(); ++tick)
    {
        sassy.Unit::Update(100);
        player.Update(100);
    }
}

bool OffersQuest(LootPlayer& player, Creature& giver, uint32 quest)
{
    player.PrepareQuestMenu(giver.GetGUID());
    return player.PlayerTalkClass->GetQuestMenu().HasItem(quest);
}

void CheckDocksideRecovery(LootPlayer& player, Map& destination, Creature& loyalist, ObjectGuid const& oldPackage)
{
    Abandon(player, Emissary);
    Require(!player.HasItemCount(Package) && player.GetQuestStatus(Emissary) == QUEST_STATUS_NONE,
        "Abandonment on the dock must withdraw the real quest item");
    bool const available = OffersQuest(player, loyalist, Emissary);
    Accept(player, loyalist, Emissary);
    if (std::getenv("LEGION_LOST_ISLES_RECOVERY_BASELINE"))
    {
        Require(!available && !player.IsActiveQuest(Emissary) && !player.HasItemCount(Package),
            "The original dockside receiver must reproduce the stranded quest state");
        std::cout << "EXPECTED COUNTERFACTUAL The original dockside receiver cannot reissue Emissary after abandonment" << std::endl;
        return;
    }

    Item const* package = player.GetItemByEntry(Package);
    Require(available && package && package->GetGUID() != oldPackage && player.GetItemCount(Package) == 1 &&
        player.GetQuestStatus(Emissary) == QUEST_STATUS_COMPLETE && !OffersQuest(player, loyalist, Message),
        "The original dockside receiver must reissue a fresh single package through normal acceptance");
    Accept(player, loyalist, Emissary);
    Require(player.GetItemCount(Package) == 1 && player.GetItemByEntry(Package) == package,
        "A repeated acceptance must leave the same unique delivery item");
    Reward(player, loyalist, Emissary);
    Require(player.GetQuestRewardStatus(Emissary) && !player.HasItemCount(Package) && !OffersQuest(player, loyalist, Emissary),
        "The actual dockside reward must consume the replacement and close the recovery offer");
    Accept(player, loyalist, Message);
    Require(player.GetQuestStatus(Message) == QUEST_STATUS_COMPLETE && player.GetItemCount(Emblem) == 1,
        "The real onward message must follow the recovered delivery");

    LootPlayer visitor(KeepSession(destination, "Bladefist Bay recovery eligibility"), destination, 361411, loyalist.GetPosition());
    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.SetLevel(10);
    StandWith(visitor, loyalist);
    Require(!OffersQuest(visitor, loyalist, Emissary), "A visitor without Victory must not see the recovery offer");
    Accept(visitor, loyalist, Emissary);
    Require(!visitor.IsActiveQuest(Emissary) && !visitor.HasItemCount(Package),
        "The dockside receiver must obey the original Victory prerequisite");
    visitor.SetRewardedQuest(Victory);
    Require(OffersQuest(visitor, loyalist, Emissary), "A qualified goblin left on the dock by older data must see the recovery offer");
    Accept(visitor, loyalist, Emissary);
    Require(visitor.GetQuestStatus(Emissary) == QUEST_STATUS_COMPLETE && visitor.GetItemCount(Package) == 1,
        "A qualifying legacy arrival must receive the item through the original quest start");
    std::cout << "PASS Dockside abandonment, unique reissue, reward and onward offer, Victory gate and legacy arrival" << std::endl;
}

void CheckDeparture()
{
    LoadDeparture(std::getenv("LEGION_LOST_ISLES_DEPARTURE_MIGRATION"));
    Map source(LostIsles, 397, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(source, 38387, 243138);
    auto& thrall = *Spawn(source, 38935, 243122);
    WorldSession& session = *KeepSession(source, "Goblin Lost Isles departure");
    DepartureSession trip(session, source);
    LootPlayer player(&session, source, 361410, sassy.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    char const* baseline = std::getenv("LEGION_LOST_ISLES_DEPARTURE_BASELINE");
    bool const expectedBaseline = baseline && std::string_view(baseline) == "1";

    Require(!player.HasAura(DeparturePhase) && !sassy.InSamePhase(&player), "The original departure phase must wait for Victory");
    player.SetRewardedQuest(Victory);
    StandWith(player, sassy);
    Require(player.HasAura(DeparturePhase), "The native Lost Isles area rule must apply the departure phase");
    player.SetQuestStatus(PrideOfKezan, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, PrideOfKezan);
    Require(OpenOption(player, sassy, 0), "The unrelated Pride of Kezan option must remain available");
    Abandon(player, PrideOfKezan);
    StandWith(player, sassy);
    if (expectedBaseline)
    {
        Require(OpenOption(player, sassy, Departure), "The old gossip offer must be reproducible without the Emissary quest");
        ChooseDeparture(player, sassy);
        Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Kalimdor && !player.GetItemCount(Package),
            "The old gossip can leave the island without the delivery item");
        std::cout << "EXPECTED COUNTERFACTUAL native Lost Isles departure without Warchief's Emissary" << std::endl;
        return;
    }
    Require(!OpenOption(player, sassy, Departure), "Victory alone cannot publish the departure offer");

    StandWith(player, thrall);
    Accept(player, thrall, Emissary);
    Require(player.GetQuestStatus(Emissary) == QUEST_STATUS_COMPLETE && player.GetItemCount(Package) == 1,
        "Thrall must give one original delivery item");
    StandWith(player, sassy);
    Require(OpenOption(player, sassy, Departure), "The complete delivery must publish the original departure");
    Abandon(player, Emissary);
    Require(!player.GetItemCount(Package), "Abandonment must take back the delivery item");
    ChooseDeparture(player, sassy);
    Require(!player.HasPendingTeleport() && !OpenOption(player, sassy, Departure), "Abandonment must cancel the previously offered trip");

    StandWith(player, thrall);
    Accept(player, thrall, Emissary);
    auto const* package = player.GetItemByEntry(Package);
    Require(package && player.GetItemCount(Package) == 1, "The new accepted delivery must issue exactly one item");
    auto const packageGuid = package->GetGUID();
    StandWith(player, sassy);
    Require(OpenOption(player, sassy, Departure), "The new accepted delivery must open the original route");
    ChooseDeparture(player, sassy);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Kalimdor &&
        player.GetTeleportDest().GetExactDist(1468.8f, -5012.29f, 11.7693f) < 0.1f &&
        player.m_homebindMapId == Kalimdor, "The original spell must transfer and bind at Bladefist Bay");
    session.HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMapId() == Kalimdor && player.GetItemByEntry(Package) &&
        player.GetItemByEntry(Package)->GetGUID() == packageGuid, "The actual arrival must preserve the same delivery item");
    auto& loyalist = *Spawn(trip.Destination, 39609, 79300);
    StandWith(player, loyalist);
    Require(!player.HasAura(DeparturePhase), "The Lost Isles phase must clear at the destination");
    if (std::getenv("LEGION_LOST_ISLES_DOCKSIDE_RECOVERY"))
    {
        CheckDocksideRecovery(player, trip.Destination, loyalist, packageGuid);
        return;
    }
    Reward(player, loyalist, Emissary);
    Require(player.GetQuestRewardStatus(Emissary) && !player.GetItemCount(Package), "The dockside Loyalist must consume the actual delivery");
    Accept(player, loyalist, Message);
    Require(player.GetQuestStatus(Message) == QUEST_STATUS_COMPLETE && player.GetItemCount(Emblem) == 1,
        "The dockside Loyalist must then provide the real SI:7 Emblem");
    std::cout << "PASS original gossip, reacceptance, native travel and Bladefist Bay handoff" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDeparture, false); }
