#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "DisableMgr.h"
#include "RavenskarArrival.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "WaypointManager.h"

namespace
{
using namespace RavenskarArrival;
constexpr uint32 Rendezvous = 35007;

void LoadArrival()
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character schema");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=325049");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(80481,80740)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(80481,80740)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(80740,80869,80871,8086900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry IN(80740,80869,80871,8086900)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(35007,34922,34923,34938))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(80869,80871)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80740,80869,80871)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartWaypointMgr->LoadFromDB();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, SekaraSpawn + 64);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

class Visitor : public NativePlayer
{
public:
    Visitor(WorldSession& session, Map& map, uint32 low, Position const& position, uint8 race) :
        NativePlayer(&session, map, low, position)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
        setFactionForRace(race);
        session.SetMap(&map);
        SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(getLevel()));
    }

    ~Visitor()
    {
        // NativePlayer skips the full logout path. Remove any retained quest item
        // from the object world before its fixture inventory is destroyed.
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }

    void ArriveWithQuest()
    {
        SetRewardedQuest(35010);
        auto* quest = sQuestDataStore->GetQuestTemplate(Rendezvous);
        Require(CanTakeQuest(quest, false), "The recorded prerequisite did not open Rendezvous");
        AddQuestAndCheckCompletion(quest, nullptr);
        Require(GetQuestStatus(Rendezvous) == QUEST_STATUS_COMPLETE, "The objective-free Rendezvous quest did not become ready");
    }

    void RewardAtSekara(uint32 id, Creature& sekara)
    {
        auto* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(sekara.hasInvolvedQuest(id) && CanRewardQuest(quest, false), "Sekara could not reward the completed quest");
        RewardQuest(quest, 0, &sekara, false);
        Require(IsQuestRewarded(id), "Native reward did not record the quest");
    }

    void FinishObjectives(uint32 id, Creature& sekara)
    {
        auto* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(sekara.hasQuest(id) && CanTakeQuest(quest, false), "Rendezvous did not open the next quest at Sekara");
        AddQuestAndCheckCompletion(quest, &sekara);
        Require(GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE, "The next quest already finished on acceptance");
        for (auto const& objective : quest->GetObjectives())
        {
            // Fixture starts at the return from the field with the required loot or kills earned.
            if (objective.Type == QUEST_OBJECTIVE_ITEM)
                Require(AddItem(objective.ObjectID, objective.Amount), "Fixture could not store earned quest loot");
            else
                SetQuestObjectiveData(quest, &objective, objective.Amount);
        }
        if (CanCompleteQuest(id))
            CompleteQuest(id);
        Require(GetQuestStatus(id) == QUEST_STATUS_COMPLETE, "Native objectives did not make the quest ready");
    }
};

TempSummon* OwnedActor(Player& player, uint32 entry)
{
    TempSummon* found = nullptr;
    for (auto guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid))
        {
            auto* actor = creature->ToTempSummon();
            Require(actor && !found && actor->GetSummonerGUID() == player.GetGUID(), "The player received duplicate or foreign actors");
            found = actor;
        }
    return found;
}

void AdvanceVisitor(Creature& sekara, Visitor& visitor)
{
    for (uint32 tick = 0; tick < 25; ++tick)
        visitor.Unit::Update(150);
    sekara.GetMap()->MoveAllCreaturesInMoveList();
    sekara.GetMap()->RemoveAllObjectsInRemoveList();
}

void Approach(Creature& sekara, Visitor& visitor)
{
    sekara.AI()->UpdateAI(250);
    sekara.AI()->MoveInLineOfSight_Safe(&visitor);
    AdvanceVisitor(sekara, visitor);
}

void CheckArrival(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetCreatureData(SekaraSpawn);
    Require(placement, "Missing original Sekara placement");
    Position const anchor{placement->posX, placement->posY, placement->posZ, placement->orientation};
    map.LoadGrid(anchor.GetPositionX(), anchor.GetPositionY());
    auto* sekara = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Sekara, SekaraSpawn));
    Require(sekara && sekara->AI() && sekara->hasInvolvedQuest(Rendezvous), "Sekara's placed quest turn-in did not load");

    WorldSession allianceSession(0, "Ravenskar Alliance fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Ravenskar Horde fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession passerbySession(0, "Ravenskar passerby fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    Visitor alliance(allianceSession, map, 350071, anchor, RACE_HUMAN);
    Visitor horde(hordeSession, map, 350072, anchor, RACE_ORC);
    Visitor passerby(passerbySession, map, 350073, anchor, RACE_HUMAN);
    alliance.ArriveWithQuest();
    horde.ArriveWithQuest();
    auto trigger = WorldDatabase.Query("SELECT event_flags FROM smart_scripts WHERE entryorguid=80740 AND source_type=0 AND id=0");
    Require(trigger && bool(trigger->Fetch()[0].GetUInt16() & SMART_EVENT_FLAG_NOT_REPEATABLE) == baseline,
        "Fixture is missing the selected LOS revision");

    if (!baseline)
    {
        Approach(*sekara, passerby);
        Approach(*sekara, alliance);
        Require(!passerby.IsQuestRewarded(Marker) && !OwnedActor(passerby, Vakora) &&
            !alliance.IsQuestRewarded(Marker) && !OwnedActor(alliance, Vakora),
            "The scene played for a passerby or before the documented quests");
    }

    alliance.RewardAtSekara(Rendezvous, *sekara);
    horde.RewardAtSekara(Rendezvous, *sekara);
    alliance.FinishObjectives(TheBloodmane, *sekara);
    horde.FinishObjectives(WordsOfTheRavenMother, *sekara);
    if (baseline)
    {
        passerby.ArriveWithQuest();
        passerby.RewardAtSekara(Rendezvous, *sekara);
        passerby.FinishObjectives(WordsOfTheRavenMother, *sekara);
    }
    else
    {
        // Lose the first summon before the delayed second spell. The surviving
        // actor may not grant the marker or block another valid LOS attempt.
        sekara->AI()->UpdateAI(250);
        sekara->AI()->MoveInLineOfSight_Safe(&alliance);
        TempSummon* vakora = nullptr;
        for (uint32 step = 0; step < 100 && !(vakora = OwnedActor(alliance, Vakora)); ++step)
            alliance.Unit::Update(1);
        Require(vakora, "The first native summon did not appear before its companion");
        Require(!alliance.IsQuestRewarded(Marker), "The marker preceded the delayed Krikka summon");
        vakora->UnSummon();
        AdvanceVisitor(*sekara, alliance);
        Require(!alliance.IsQuestRewarded(Marker) && !OwnedActor(alliance, Krikka) && !OwnedActor(alliance, Vakora),
            "A partial pair granted tracking credit or left an actor behind");
    }
    Approach(*sekara, alliance);
    Approach(*sekara, horde);
    if (baseline)
    {
        Approach(*sekara, passerby);
        bool const hordePlayed = horde.IsQuestRewarded(Marker);
        bool const passerbyPlayed = passerby.IsQuestRewarded(Marker);
        Require(!alliance.IsQuestRewarded(Marker), "The pre-fix Words-only condition unexpectedly covered The Bloodmane");
        Require(!(hordePlayed && passerbyPlayed), "The pre-fix shared one-shot unexpectedly covered both Words arrivals");
        Visitor& control = hordePlayed ? horde : passerby;
        if (!hordePlayed && !passerbyPlayed)
        {
            Require(control.CastSpell(&control, ArrivalSpell, true) == SPELL_CAST_OK, "The baseline native spell failed its separate direct-control cast");
            AdvanceVisitor(*sekara, control);
        }
        Require(control.IsQuestRewarded(Marker) && OwnedActor(control, Krikka) && OwnedActor(control, Vakora),
            "The original native spell did not produce both actors and its marker");
        alliance.RewardAtSekara(TheBloodmane, *sekara);
        horde.RewardAtSekara(WordsOfTheRavenMother, *sekara);
        passerby.RewardAtSekara(WordsOfTheRavenMother, *sekara);
        std::cout << "EXPECTED COUNTERFACTUAL: the pre-fix shared LOS and Words-only condition missed an eligible arrival; the original spell can produce both actors\n";
        return;
    }

    for (auto* visitor : {&alliance, &horde})
    {
        auto* krikka = OwnedActor(*visitor, Krikka);
        auto* vakora = OwnedActor(*visitor, Vakora);
        Require(visitor->IsQuestRewarded(Marker) && krikka && vakora, "An eligible visitor lost the native private pair or marker");
        Require(visitor->canSeeOrDetect(krikka) && visitor->canSeeOrDetect(vakora) &&
            !passerby.canSeeOrDetect(krikka) && !passerby.canSeeOrDetect(vakora),
            "The original personal summons were visible to the wrong character");
        Approach(*sekara, *visitor);
        Require(OwnedActor(*visitor, Krikka) == krikka && OwnedActor(*visitor, Vakora) == vakora,
            "A repeated arrival restarted the scene");

        for (auto const& action : sSmartScriptMgr->GetScript(KrikkaDialogue, SMART_SCRIPT_TYPE_TIMED_ACTIONLIST))
            if (action.GetTargetType() == SMART_TARGET_CLOSEST_CREATURE)
            {
                std::unique_ptr<ObjectList> targets(static_cast<SmartAI*>(krikka->AI())->GetScript()->GetTargets(action));
                Require(targets && targets->size() == 1 && targets->front() == vakora,
                    "Dialogue or cleanup selected another visitor's Vakora");
            }
    }

    alliance.RewardAtSekara(TheBloodmane, *sekara);
    horde.RewardAtSekara(WordsOfTheRavenMother, *sekara);
    alliance.FinishObjectives(WordsOfTheRavenMother, *sekara);
    horde.FinishObjectives(TheBloodmane, *sekara);
    Approach(*sekara, alliance);
    Approach(*sekara, horde);
    alliance.RewardAtSekara(WordsOfTheRavenMother, *sekara);
    horde.RewardAtSekara(TheBloodmane, *sekara);
    auto* next = sQuestDataStore->GetQuestTemplate(34938);
    Require(sekara->hasQuest(34938) && alliance.CanTakeQuest(next, false) && horde.CanTakeQuest(next, false),
        "Turning both quests in failed to open the next Sekara offer");

    auto* krikka = OwnedActor(alliance, Krikka);
    auto* hordeVakora = OwnedActor(horde, Vakora);
    Require(krikka && hordeVakora, "The scenes disappeared before their cleanup events");
    auto* ai = static_cast<SmartAI*>(krikka->AI());
    ai->GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_ENDED, nullptr, 1, Krikka);
    for (uint32 step = 0; step < 160; ++step)
    {
        if (auto* actor = OwnedActor(alliance, Krikka))
            actor->AI()->UpdateAI(100);
        if (auto* actor = OwnedActor(alliance, Vakora))
            actor->AI()->UpdateAI(100);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!OwnedActor(alliance, Krikka) && !OwnedActor(alliance, Vakora) && OwnedActor(horde, Vakora) == hordeVakora,
        "The authored cleanup left its own actor behind or despawned another visitor's actor");
    Approach(*sekara, alliance);
    Require(alliance.IsQuestRewarded(Marker) && !OwnedActor(alliance, Krikka) && !OwnedActor(alliance, Vakora),
        "The marker did not prevent another scene after cleanup");
    std::cout << "PASS both faction reward orders, next Sekara offer, partial pair retry, private dialogue and cleanup, one marker per player\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        LoadArrival();
        CheckArrival(std::getenv("RAVENSKAR_ARRIVAL_BASELINE") != nullptr);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
