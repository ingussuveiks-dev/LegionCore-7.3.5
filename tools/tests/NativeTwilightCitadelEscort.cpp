#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "TemporarySummon.h"

void AddSC_twilight_citadel_escort();

namespace
{
constexpr uint32 EasternKingdoms = 0, TwilightHighlands = 4922, Menu = 12090, EscortCredit = 46121;
constexpr uint32 PublicChogall = 46163;
Position const Encounter{-4348.72f, -4335.31f, 328.06f, 3.84129f};

struct CitadelCase
{
    uint32 Quest;
    uint32 Prerequisite;
    uint32 Giver;
    uint64 GiverSpawn;
    uint32 Commander;
    uint64 CommanderSpawn;
    uint32 Leader;
    uint32 Scout;
    uint32 Chogall;
    uint32 Successor;
    uint64 SuccessorSpawn;
    uint32 Followup;
    uint8 Race;
};

constexpr CitadelCase Alliance{27502, 27608, 45669, 153332, 46076, 388430, 46114, 46113, 46137, 45796, 910933, 27636, RACE_HUMAN};
constexpr CitadelCase Horde{27503, 27609, 45665, 153768, 46117, 153757, 46119, 46118, 46163, 45675, 192000, 27638, RACE_ORC};

void LoadCitadel()
{
    LoadBarrensQuests(
#include "NativeTwilightCitadelEscort.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(153332,153768,388430,153757,192315,192000,910933)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27502,27503,27636,27638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27502,27503)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(14,15) AND SourceGroup=12090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=12090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=12090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(16959,16974)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(46114,46119,46137,46163)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=86032");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913901);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_twilight_citadel_escort();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "A Citadel source actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "A Citadel source actor did not publish");
    return *actor;
}

void Arrive(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

bool Talk(Player& player, Creature const& commander)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = commander.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == Menu && menu.GetMenuItems().count(0);
}

void Start(Player& player, Creature const& commander)
{
    Require(Talk(player, commander), "The original Citadel commander did not offer to start the escort");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = commander.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

std::vector<Creature*> PrivateActors(Player& player, uint32 entry)
{
    std::vector<Creature*> result;
    auto const guids = *player.GetSummonList(entry);
    for (auto const& guid : guids)
        if (auto actor = player.GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            result.push_back(actor);
    return result;
}

void Tick(LootPlayer& player, LootPlayer& observer, Creature& commander, Creature& publicChogall, CitadelCase const& route, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        for (auto visitor : {&player, &observer})
        {
            visitor->Unit::Update(100);
            for (auto entry : {route.Scout, route.Leader, route.Chogall})
                for (auto actor : PrivateActors(*visitor, entry))
                    actor->Update(100);
        }
        commander.Update(100);
        publicChogall.Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void CheckCitadel()
{
    LoadCitadel();
    bool const horde = sConfigMgr->GetBoolDefault("NativeTwilightCitadelEscort.Horde", false);
    CitadelCase const& route = horde ? Horde : Alliance;
    Map map(EasternKingdoms, 341, 0, DIFFICULTY_NONE);
    auto& giver = Actor(map, route.Giver, route.GiverSpawn);
    auto& commander = Actor(map, route.Commander, route.CommanderSpawn);
    auto const& otherRoute = horde ? Alliance : Horde;
    auto& otherCommander = Actor(map, otherRoute.Commander, otherRoute.CommanderSpawn);
    auto& publicChogall = Actor(map, PublicChogall, 192315);
    auto& successor = Actor(map, route.Successor, route.SuccessorSpawn);
    LootPlayer player(KeepSession(map, "Citadel escort owner"), map, 810, giver.GetPosition());
    LootPlayer observer(KeepSession(map, "Citadel escort witness"), map, 811, giver.GetPosition());
    for (auto visitor : {&player, &observer})
    {
        PrepareVisitor(*visitor, route.Race);
        visitor->SetLevel(85);
        Arrive(*visitor, giver.GetPosition());
    }

    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The Citadel quest admitted a player before its prerequisite");
    for (auto visitor : {&player, &observer})
    {
        visitor->SetRewardedQuest(route.Prerequisite);
        Accept(*visitor, giver, route.Quest);
        Require(visitor->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The authored Citadel starter did not offer the quest");
        Arrive(*visitor, otherCommander.GetPosition());
        Require(!Talk(*visitor, otherCommander), "The opposing commander offered the same faction's escort option");
        Arrive(*visitor, commander.GetPosition());
        Require(visitor->GetZoneId() == TwilightHighlands, "The commander spawn is outside Twilight Highlands");
    }

    Start(player, commander);
    Start(observer, commander);
    auto leader = PrivateActors(player, route.Leader);
    auto scouts = PrivateActors(player, route.Scout);
    Require(leader.size() == 1 && scouts.size() == 2 && PrivateActors(observer, route.Leader).size() == 1 &&
        !observer.canSeeOrDetect(leader.front()) && !player.canSeeOrDetect(PrivateActors(observer, route.Leader).front()) &&
        player.GetQuestObjectiveData(route.Quest, route.Commander) == 1 && !player.GetQuestObjectiveData(route.Quest, EscortCredit),
        "The commander did not start two independent escorts or granted unearned objective progress");
    Start(player, commander);
    Require(PrivateActors(player, route.Leader) == leader, "Duplicate gossip restarted an active escort");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = observer.FindQuestSlot(route.Quest);
    observer.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(player, observer, commander, publicChogall, route, 1000);
    Require(!Talk(observer, commander) && PrivateActors(observer, route.Leader).empty() && PrivateActors(observer, route.Scout).empty(),
        "Abandoning left an active gossip option or stale squad");

    Position const arrival{-4363.0f, -4347.0f, map.GetHeight(-4363.0f, -4347.0f, 335.0f, true, 55.0f), 0.6f};
    Require(arrival.GetExactDist(&Encounter) < 30.0f, "The upper ramp approach is outside the actual encounter");
    PathGenerator ramp(&player);
    Require(ramp.CalculatePath(arrival) && (ramp.GetPathType() & PATHFIND_NORMAL) && ramp.GetTotalLength() > 25.0f,
        "The map navigation data contains no walkable route up this faction's ramp");
    for (auto const& point : ramp.GetPath())
    {
        Position step{point.x, point.y, point.z, player.GetAngle(point.x, point.y)};
        Arrive(player, step);
        Tick(player, observer, commander, publicChogall, route, 1000);
    }

    Tick(player, observer, commander, publicChogall, route, 4000);
    auto chogall = PrivateActors(player, route.Chogall);
    Require(chogall.size() == 1 && publicChogall.ShouldHideFor(player.GetGUID()) && !publicChogall.ShouldHideFor(observer.GetGUID()) &&
        !observer.canSeeOrDetect(chogall.front()) && !player.GetQuestObjectiveData(route.Quest, EscortCredit),
        "The real approach did not stage a private Cho'gall or credited before the defeat");
    Tick(player, observer, commander, publicChogall, route, 15500);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(route.Quest, EscortCredit) == 1 &&
        !observer.GetQuestObjectiveData(route.Quest, EscortCredit) && publicChogall.IsAlive(),
        "Cho'gall's backhand did not defeat the correct squad exactly once");
    Reward(player, player, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original Citadel tracker did not reward the quest");
    Tick(player, observer, commander, publicChogall, route, 8000);
    Require(PrivateActors(player, route.Chogall).empty() && !publicChogall.ShouldHideFor(player.GetGUID()), "The original Cho'gall remained hidden after completion");
    Arrive(player, successor.GetPosition());
    if (player.GetQuestStatus(route.Followup) == QUEST_STATUS_NONE)
        Accept(player, successor, route.Followup);
    Require(player.GetQuestStatus(route.Followup) != QUEST_STATUS_NONE, "The original Citadel successor did not offer the follow-up");

    Arrive(observer, giver.GetPosition());
    Accept(observer, giver, route.Quest);
    Arrive(observer, commander.GetPosition());
    Start(observer, commander);
    Require(PrivateActors(observer, route.Leader).size() == 1 && !observer.GetQuestObjectiveData(route.Quest, EscortCredit),
        "An abandoned escort could not be accepted afresh");
    Arrive(observer, giver.GetPosition());
    Tick(player, observer, commander, publicChogall, route, 6000);
    Require(PrivateActors(observer, route.Leader).empty() && PrivateActors(observer, route.Scout).empty() &&
        observer.GetQuestObjectiveData(route.Quest, route.Commander) == 1 && !observer.GetQuestObjectiveData(route.Quest, EscortCredit),
        "Leaving the squad behind did not cancel only this escort attempt");
    Arrive(observer, commander.GetPosition());
    Start(observer, commander);
    Require(PrivateActors(observer, route.Leader).size() == 1 && observer.GetQuestObjectiveData(route.Quest, route.Commander) == 1,
        "The commander did not resume an already credited introductory conversation");
    std::cout << "PASS native Twilight Citadel commander, private squad, ramp, Backhand, reward and successor: " << route.Quest << '\n';
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckCitadel, false);
}
