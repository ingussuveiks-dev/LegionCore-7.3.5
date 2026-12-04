#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_zone_dread_wastes();

namespace
{
constexpr uint32 Pandaria = 870, Gambit = 31959, Wrath = 31609, Malik = 62774, Vizier = 66791, Report = 66776;

void LoadGambit()
{
    LoadBarrensQuests(
#include "NativeEmpressGambit.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(239705,256958,239731)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31959,31609)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(31959,31609)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(62774,66791)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=62774");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=62774");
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
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913400);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_dread_wastes();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An authored Klaxxi actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, entry, spawn));
    Require(actor && actor->IsAlive(), "An authored Klaxxi actor did not publish");
    return *actor;
}

void Arrive(LootPlayer& player, Creature const& guide)
{
    Move(player, guide.GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void OpenGossip(LootPlayer& player, Creature& guide)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectGambit(LootPlayer& player, Creature& guide)
{
    OpenGossip(player, guide);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = Malik;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

TempSummon* PrivateActor(Creature& guide, Player& player, uint32 entry)
{
    std::list<Creature*> actors;
    guide.GetCreatureListWithEntryInGrid(actors, entry, 100.0f);
    for (Creature* actor : actors)
        if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() &&
            summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && !summon->IsDespawn())
            return summon;
    return nullptr;
}

void Tick(Creature& guide, LootPlayer& player, LootPlayer& other, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        for (auto visitor : {&player, &other})
            for (auto entry : {Malik, Vizier})
                if (auto actor = PrivateActor(guide, *visitor, entry))
                    actor->Update(100);
        guide.Update(100);
        guide.GetMap()->MoveAllCreaturesInMoveList();
        guide.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void CheckGambit()
{
    LoadGambit();
    Map map(Pandaria, 335, 0, DIFFICULTY_NONE);
    Creature& giver = Actor(map, Malik, 239705);
    Creature& guide = Actor(map, Malik, 256958);
    Creature& smith = Actor(map, 64599, 239731);
    LootPlayer player(KeepSession(map, "Gambit Alliance witness"), map, 773, giver.GetPosition());
    LootPlayer other(KeepSession(map, "Gambit Horde witness"), map, 774, giver.GetPosition());
    for (LootPlayer* visitor : {&player, &other})
    {
        PrepareVisitor(*visitor, visitor == &player ? RACE_HUMAN : RACE_ORC);
        visitor->SetLevel(90);
        Arrive(*visitor, giver);
        Accept(*visitor, giver, Gambit);
        Require(visitor->GetQuestStatus(Gambit) == QUEST_STATUS_INCOMPLETE, "The original Klaxxi'vess Malik did not offer the Gambit");
        SelectGambit(*visitor, giver);
        Require(!PrivateActor(giver, *visitor, Vizier) && giver.IsAlive(), "The camp Malik started a scene or died");
        Arrive(*visitor, guide);
        Require(visitor->GetAreaId() == 6435, "The client area does not match the battlefield gossip condition");
    }

    SelectGambit(player, guide);
    auto allianceVizier = PrivateActor(guide, player, Vizier);
    auto allianceMalik = PrivateActor(guide, player, Malik);
    Require(allianceVizier && allianceMalik && !allianceMalik->movespline->Finalized() && guide.ShouldHideFor(player.GetGUID()) &&
        !guide.ShouldHideFor(other.GetGUID()) && !other.canSeeOrDetect(allianceVizier), "The battlefield scene was not private to the gossip invoker");
    SelectGambit(player, guide);
    Require(PrivateActor(guide, player, Vizier) == allianceVizier, "Duplicate gossip replaced the ongoing private scene");
    Tick(guide, player, other, 25000);
    Require(allianceMalik->movespline->Finalized() && allianceMalik->GetExactDist(177.71f, 4004.1f, 239.96f) < 2.0f &&
        !player.GetQuestObjectiveData(Gambit, Report) && !other.GetQuestObjectiveData(Gambit, Report),
        "Malik did not reach the authored endpoint or the scene credited before the exchange concluded");

    SelectGambit(other, guide);
    Require(PrivateActor(guide, other, Vizier) && PrivateActor(guide, other, Vizier) != allianceVizier, "A second player did not get independent actors");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = other.FindQuestSlot(Gambit);
    other.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(guide, player, other, 1000);
    Require(!guide.ShouldHideFor(other.GetGUID()) && !PrivateActor(guide, other, Vizier), "Abandoning left a hidden source or the old private actors");
    Arrive(other, giver);
    Accept(other, giver, Gambit);
    Arrive(other, guide);

    Tick(guide, player, other, 31000);
    Require(player.GetQuestStatus(Gambit) == QUEST_STATUS_COMPLETE && !other.GetQuestObjectiveData(Gambit, Report) &&
        guide.IsAlive() && giver.IsAlive(), "The private exchange did not complete for its actual witness or damaged a shared Malik");
    Reward(player, player, Gambit);
    Require(player.GetQuestRewardStatus(Gambit), "The original tracker did not reward The Empress' Gambit");
    Arrive(player, smith);
    if (player.GetQuestStatus(Wrath) == QUEST_STATUS_NONE)
        Accept(player, smith, Wrath);
    Require(player.GetQuestStatus(Wrath) == QUEST_STATUS_INCOMPLETE, "The original follow-up was not available after the Gambit");

    SelectGambit(other, guide);
    auto interrupted = PrivateActor(guide, other, Vizier);
    Require(interrupted != nullptr, "Horde could not start a fresh accepted scene");
    interrupted->DespawnOrUnsummon();
    Tick(guide, player, other, 1000);
    Require(!guide.ShouldHideFor(other.GetGUID()) && !PrivateActor(guide, other, Malik) && !other.GetQuestObjectiveData(Gambit, Report),
        "Losing the private Vizier left stale actors or advanced the quest");
    SelectGambit(other, guide);
    Tick(guide, player, other, 56000);
    Require(other.GetQuestStatus(Gambit) == QUEST_STATUS_COMPLETE && other.GetQuestObjectiveData(Gambit, Report) == 1,
        "Horde could not finish the same authored route after abandonment");
    Reward(other, other, Gambit);
    Require(other.GetQuestRewardStatus(Gambit), "The Horde tracker reward failed");
    std::cout << "PASS native Empress Gambit battlefield, independent witnesses, private Malik death, tracker and follow-up\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGambit, false);
}
