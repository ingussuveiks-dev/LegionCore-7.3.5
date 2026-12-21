// Real Stormwind EventObject, SmartAI and conversation admission on the deployed map.
// The fixture opens the accepted quest and supplies the earlier grapple receipt.
#define AREA_DIALOGUE_SUPPORT_ONLY
#include "LegionAreaDialogueNative.cpp"
#include "MapManager.h"

namespace
{
constexpr uint32 Imposter = 37689;
constexpr uint32 UnderCoverOfDarkness = 37494;
constexpr uint32 SecondGrapple = 111189;
constexpr uint32 CourtyardCredit = 111190;
constexpr uint32 CourtyardPhase = 7434;
constexpr uint32 Courtyard = 503;
constexpr uint32 Barracks = 504;

void Relocate(NativePlayer& player, Map& map, Position const& position)
{
    map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

void CheckDialogues(NativePlayer& player)
{
    auto const conversations = LiveConversations();
    Require(conversations.size() == 2, "Expected both original barracks conversations");
    std::set<uint32> found;
    for (auto* conversation : conversations)
    {
        Require(conversation->IsInWorld() && conversation->GetCasterGUID() == player.GetGUID(),
            "Native barracks conversation did not belong to the entrant");
        found.insert(conversation->GetEntry());
        auto const* definitions = sConversationDataStore->GetConversationCreature(conversation->GetEntry());
        Require(definitions && !definitions->empty(), "Original conversation actor bindings are missing");
        for (auto const& definition : *definitions)
        {
            auto* real = player.FindNearestCreature(definition.creatureId, player.GetVisibilityRange());
            auto const* actor = conversation->GetCreature(definition.id);
            Require(real && actor && actor->GuidLow == real->GetGUID().GetLowPart() &&
                actor->GuidHight == real->GetGUID().GetHighPart(), "Native barracks line lost the actual scoped creature");
        }
    }
    Require(found == std::set<uint32>{3178, 3180}, "The original root or linked conversation changed");
}

void CheckRoute(Map& map, uint8 race, bool baseline)
{
    auto* eastEntrance = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(0, Courtyard, 400364));
    auto* westEntrance = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(0, Courtyard, 400365));
    auto* barracks = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(0, Barracks, 400366));
    Require(eastEntrance && westEntrance && barracks, "The three real Stormwind EventObject placements did not load");
    WorldSession session(0, "Imposter courtyard fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, race == RACE_HUMAN ? 361454 : 361455, *barracks);
    struct SessionAttachment
    {
        WorldSession& Session;
        ~SessionAttachment() { Session.SetPlayer(nullptr); }
    } attachment{session};
    player.SetRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player.setFactionForRace(race);
    player.SetLevel(100);
    player.InitDisplayIds();
    player.GetMotionMaster()->Initialize();
    session.SetMap(&map);
    player.SetRewardedQuest(UnderCoverOfDarkness);
    player.UpdateZone(1519, 5149);
    player.GetPhaseMgr().Recalculate();
    Require(player.HasPhaseId(CourtyardPhase) && player.GetQuestStatus(Imposter) == QUEST_STATUS_NONE,
        "Expected the native pre-acceptance story phase");

    auto const* quest = sQuestDataStore->GetQuestTemplate(Imposter);
    Require(quest, "The native Imposter quest is missing");
    barracks->Update(1);
    if (baseline)
    {
        Require(barracks->ActivatedForPlayer(&player), "Counterfactual did not consume pre-acceptance barracks entry");
        CheckDialogues(player);
        ClearConversations(map);
        player.AddQuest(quest, nullptr);
        barracks->Update(1);
        Require(LiveConversations().empty(), "Counterfactual unexpectedly retried after quest acceptance in range");
        std::cout << "COUNTERFACTUAL barracks dialogue ran before acceptance and consumed the first approach for race "
            << unsigned(race) << '\n';
        return;
    }
    Require(!barracks->ActivatedForPlayer(&player) && LiveConversations().empty(),
        "A pre-acceptance visit consumed or played the barracks entrance");
    Relocate(player, map, *eastEntrance);
    eastEntrance->Update(1);
    Require(!eastEntrance->ActivatedForPlayer(&player), "A pre-acceptance visit consumed the courtyard entrance");
    player.AddQuest(quest, nullptr);
    player.GetPhaseMgr().Recalculate();
    Require(player.IsActiveQuest(Imposter) && player.HasPhaseId(CourtyardPhase), "The native accepted story phase is missing");
    player.KilledMonsterCredit(SecondGrapple);
    Require(player.GetQuestObjectiveData(Imposter, SecondGrapple) == 1, "The prior grapple receipt was not supplied");

    player.SetPhaseId({1}, false);
    eastEntrance->Update(1);
    Require(!eastEntrance->ActivatedForPlayer(&player), "The courtyard accepted a foreign phase");
    player.GetPhaseMgr().Recalculate();
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    eastEntrance->Update(1);
    Require(!eastEntrance->ActivatedForPlayer(&player), "The courtyard accepted another class");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);

    eastEntrance->Update(1);
    Require(eastEntrance->ActivatedForPlayer(&player) && player.GetQuestObjectiveData(Imposter, CourtyardCredit) == 1,
        "The existing courtyard contact did not credit the newly eligible entrant");
    eastEntrance->Update(1);
    Relocate(player, map, *westEntrance);
    eastEntrance->Update(1);
    westEntrance->Update(1);
    Require(!eastEntrance->ActivatedForPlayer(&player) && westEntrance->ActivatedForPlayer(&player) &&
        player.GetQuestObjectiveData(Imposter, CourtyardCredit) == 1, "The second doorway added another credit or consumed re-entry");

    Relocate(player, map, *barracks);
    barracks->Update(1);
    CheckDialogues(player);
    barracks->Update(1);
    CheckDialogues(player);
    ClearConversations(map);
    Relocate(player, map, *westEntrance);
    barracks->Update(1);
    Require(!barracks->ActivatedForPlayer(&player), "Leaving the barracks did not release its visit");
    Relocate(player, map, *barracks);
    barracks->Update(1);
    CheckDialogues(player);
    ClearConversations(map);
    Relocate(player, map, *westEntrance);
    barracks->Update(1);
    player.RemoveActiveQuest(Imposter);
    Relocate(player, map, *barracks);
    barracks->Update(1);
    Require(!barracks->ActivatedForPlayer(&player) && LiveConversations().empty(), "An abandoned attempt still admitted the barracks");
    player.AddQuest(quest, nullptr);
    barracks->Update(1);
    CheckDialogues(player);
    ClearConversations(map);
    std::cout << "PASS courtyard and native linked barracks dialogue, class/phase gates, existing-contact eligibility, re-entry and abandonment, race "
        << unsigned(race) << '\n';
}

void LoadScopedData(char const* candidate)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM eventobject WHERE guid IN(400364,400365,400366)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM eventobject_template WHERE entry IN(503,504)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM creature WHERE guid IN(11711849,11711850,11711851)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM smart_scripts WHERE source_type=13 AND entryorguid IN(503,504)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM conditions WHERE "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(503,504)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=1519 AND SourceEntry IN(100,101))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM phase_definitions WHERE zoneId=1519 AND entry IN(100,101)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM conversation_creature WHERE entry IN(3178,3180)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM conversation_actor WHERE entry IN(3178,3180)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM conversation_data WHERE entry IN(3178,3180)");
    if (candidate)
        for (unsigned replay = 0; replay < 2; ++replay)
        {
            std::ifstream input(candidate);
            Require(bool(input), "Cannot open the staged courtyard migration");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    auto bindings = WorldDatabase.Query("SELECT COUNT(*),MIN(SourceId),MAX(SourceId) FROM conditions WHERE "
        "SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry IN(503,504) AND ConditionTypeOrReference=9 AND ConditionValue1=37689");
    uint32 const sourceType = candidate ? 13 : 10;
    Require(bindings && bindings->Fetch()[0].GetUInt32() == 2 && bindings->Fetch()[1].GetUInt32() == sourceType &&
        bindings->Fetch()[2].GetUInt32() == sourceType, "Unexpected EventObject active quest bindings");
    auto links = WorldDatabase.Query("SELECT link FROM smart_scripts WHERE entryorguid=503 AND source_type=13 AND id=0");
    Require(links && links->Fetch()[0].GetUInt32() == unsigned(candidate == nullptr), "Unexpected courtyard link");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character schema");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_COURTYARD_MIGRATION");
        LoadScopedData(candidate);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        DisableMgr::LoadDisables();
        LoadRandomEnchantmentsTable();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sEventObjectDataStore->LoadEventObjectTemplates();
        sEventObjectDataStore->LoadEventObjects();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        sObjectMgr->LoadPhaseDefinitions();
        sConversationDataStore->LoadConversationData();
        sObjectMgr->LoadCreatures();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        ObjectAccessor::SetGuidSize(HighGuid::EventObject, 401000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(-8740.07f, 371.946f);
        map.LoadGrid(-8763.33f, 374.753f);
        map.LoadGrid(-8717.99f, 329.751f);
        map.LoadGrid(-8727.15f, 308.177f);
        map.LoadGrid(-8698.67f, 335.184f);
        CheckRoute(map, RACE_HUMAN, !candidate);
        CheckRoute(map, RACE_ORC, !candidate);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; result = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
