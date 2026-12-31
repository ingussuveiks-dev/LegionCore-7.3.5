#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_twilight_shores();

namespace
{
constexpr uint32 Wings = 27516, NextQuest = 27537, PreviousQuest = 27515, Menu = 45172;
constexpr uint32 Lightning = 45768, Guide = 45770, Credit = 45767;

void LoadWings(char const* migration)
{
    std::string const quests = "(27515,27516,27537,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Wings Over Highbank checks require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN(27516,27537)");
    shadow("creature_questender", "quest=27516");
    shadow("creature", "guid IN(154498,154072,153766)");
    shadow("creature_template", "1=1");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry IN(205831,207686)");
    shadow("spell_target_position", "id IN(85375,85378)");
    shadow("spell_script_names", "spell_id IN(88983,91976)");
    shadow("conditions", "SourceTypeOrReferenceId=23 AND SourceGroup=4922");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_parting_package' WHERE entry=49384");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_gullet_spirit_shrine' WHERE entry IN(47838,47839,47840)");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_twilight_highlands_portal' WHERE entry=207686");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 88983,'spell_gullet_purifying_light' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=88983 AND ScriptName='spell_gullet_purifying_light')");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 91976,'spell_highbank_plant_parting_package' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=91976 AND ScriptName='spell_highbank_plant_parting_package')");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Wings Over Highbank migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    auto const positions = WorldDatabase.Query("SELECT COUNT(*) FROM spell_target_position WHERE id IN (85375,85378) AND target_map=0");
    Require(positions && positions->Fetch()[0].GetUInt32() == (migration ? 2 : 0), "Both native spell positions must load exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14, 50242);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    if (migration)
    {
        sSpellMgr->LoadSpellTargetPositions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_twilight_shores();
        sScriptMgr->SwapScriptContext(true);
    }
}

bool OffersFlight(LootPlayer& player, Creature& thordun)
{
    VisitMulgore(player, thordun);
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = thordun.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == Menu && menu.GetMenuItems().count(0);
}

void SelectFlight(LootPlayer& player, Creature& thordun)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = thordun.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* PrivateActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
            return creature;
    return nullptr;
}

void TickFlight(LootPlayer& player, uint32 millis, bool followGuide = false)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        player.Unit::Update(100);
        auto* guide = PrivateActor(player, Guide);
        auto* gryphon = PrivateActor(player, Lightning);
        if (guide)
        {
            guide->Update(100);
            if (followGuide && !player.GetVehicle() && !guide->GetVehicle() && elapsed % 1000 == 0)
                VisitMulgore(player, *guide);
        }
        if (gryphon)
            gryphon->Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckWings()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadWings(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& thordun = *Spawn(map, 45172, 154498);
    auto& highbankThordun = *Spawn(map, 45172, 154072);
    auto& kurdran = *Spawn(map, 45167, 153766);
    LootPlayer player(KeepSession(map, "Highbank Gryphon rider"), map, 361457, thordun.GetPosition());
    LootPlayer observer(KeepSession(map, "Highbank Gryphon witness"), map, 361458, thordun.GetPosition());
    for (auto* visitor : {&player, &observer})
    {
        PrepareVisitor(*visitor, RACE_HUMAN);
        visitor->SetLevel(85);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
        visitor->SetRewardedQuest(PreviousQuest);
    }
    Require(!OffersFlight(observer, thordun), "Thordun must require an accepted quest for the flight");
    VisitMulgore(player, thordun);
    Accept(player, thordun, Wings);
    Require(!OffersFlight(player, highbankThordun), "The standing Thordun at Highbank must retain unrelated quest behavior");

    bool const offers = OffersFlight(player, thordun);
    if (!migration)
    {
        Require(!offers && !PrivateActor(player, Lightning), "The baseline must lack the original quest flight");
        std::cout << "PASS expected counterfactual: shoreline Thordun lacked the Lightning flight" << std::endl;
        return;
    }

    Require(offers, "The original shoreline Thordun must offer the flight");
    SelectFlight(player, thordun);
    TickFlight(player, 1500);
    auto* gryphon = PrivateActor(player, Lightning);
    auto* guide = PrivateActor(player, Guide);
    Require(gryphon && guide && !observer.canSeeOrDetect(gryphon) && !observer.canSeeOrDetect(guide) &&
        gryphon->GetVehicleKit()->GetPassenger(0) == guide && gryphon->GetVehicleKit()->GetPassenger(1) == &player,
        "The original Lightning seats must contain Thordun and the accepted quest owner");
    Require(!player.GetQuestObjectiveData(Wings, Credit), "Neither gossip nor boarding can award the flight credit");
    Abandon(player, Wings);
    TickFlight(player, 1000);
    Require(!PrivateActor(player, Lightning) && !PrivateActor(player, Guide) && !player.GetVehicle(),
        "Abandonment must clean up both actors and restore the rider");
    VisitMulgore(player, thordun);
    Accept(player, thordun, Wings);
    Require(OffersFlight(player, thordun), "Reaccepting Wings Over Highbank must allow another flight");
    SelectFlight(player, thordun);
    TickFlight(player, 5000);
    Require(player.GetVehicle() && !player.GetQuestObjectiveData(Wings, Credit), "The original trip must continue after restart");
    TickFlight(player, 180000, true);
    Require(!player.GetVehicle() && !PrivateActor(player, Lightning) && !PrivateActor(player, Guide), "Both flight actors must clean up after the handoff");
    Require(player.GetQuestStatus(Wings) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Wings, Credit) == 1 &&
        !observer.GetQuestObjectiveData(Wings, Credit), "Only the participating player must receive the native arrival credit");
    VisitMulgore(player, kurdran);
    Reward(player, kurdran, Wings);
    Accept(player, kurdran, NextQuest);
    Require(player.GetQuestRewardStatus(Wings) && player.IsActiveQuest(NextQuest), "Kurdran must reward Wings and offer Any Portal in a Storm");
    std::cout << "PASS repaired native Lightning boarding, abandonment, retry, physical arrival, Thordun handoff and Kurdran reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWings, false); }
