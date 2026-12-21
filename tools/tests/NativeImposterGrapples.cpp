#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "MapManager.h"
#include "MoveSpline.h"
#include "SpellPackets.h"
#include <fstream>

void AddSC_stormwind_city();

namespace
{
constexpr uint32 Imposter = 37689;
constexpr uint32 FirstGrapple = 111183;
constexpr uint32 SecondGrapple = 111189;
constexpr uint32 FirstJump = 221316;
constexpr uint32 SecondJump = 221506;
constexpr uint32 Phase = 7434;
constexpr uint64 FirstSpawn = 11711853;
constexpr uint64 SecondSpawn = 11711854;
Position const Boat{-8689.9f, 1099.53f, 0.853942f, 0.0f};

void Click(NativePlayer& player, Creature const& grapple)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = grapple.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    player.Unit::Update(20);
}

void SetFixturePosition(NativePlayer& player, Map& map, Position const& location)
{
    map.PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
    player.UpdateZone(1519, 8411);
    player.SetPhaseId({Phase}, false);
}

void WaitForArrival(NativePlayer& player)
{
    for (uint32 step = 0; step < 300 && !player.movespline->Finalized(); ++step)
        player.Unit::Update(50);
    Require(player.movespline->Finalized(), "The real grapple spline did not finish");
}

void CheckLaunch(NativePlayer& player, Map& map, Creature& anchor, uint32 jump)
{
    auto const* target = sSpellMgr->GetSpellTargetPosition(jump);
    Require(target && target->target_mapId == 0, "The original jump's landing is missing");
    Require(anchor.GetExactDist(target->target_X, target->target_Y, target->target_Z) < 1.f,
        "The candidate landing is off its actual anchor");
    float const floor = map.GetHeight(player.GetPhases(), target->target_X, target->target_Y, target->target_Z + 2.0f, true, 8.0f, nullptr, &player);
    std::cout << "POINT between verified positions jump=" << jump << " caster=" << player.GetPositionX() << ',' << player.GetPositionY()
        << ',' << player.GetPositionZ() << " anchorZ=" << target->target_Z << " floor=" << floor
        << " sight=" << player.IsWithinLOSInMap(&anchor) << " distance=" << player.GetExactDist(&anchor) << std::endl;
    Require(std::abs(floor - target->target_Z) < 3.f, "The expected Lion's Rest landing has no nearby floor");
    uint32 const before = player.movespline->GetId();
    Click(player, anchor);
    Require(!player.movespline->Finalized() && player.movespline->GetId() != before,
        "The normal spell-click did not start a native grapple spline");
    Require(player.movespline->FinalDestination().fuzzyEq(G3D::Vector3(target->target_X,target->target_Y,target->target_Z)),
        "The native jump ended at a different ledge");
}

void CheckRoute(Map& map, uint8 race)
{
    WorldSession session(0, "Imposter isolated fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, race == RACE_HUMAN ? 361452 : 361453, Boat);
    struct SessionAttachment
    {
        WorldSession& Session;
        ~SessionAttachment(){ Session.SetPlayer(nullptr); }
    } attachment{session};
    player.SetRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player.setFactionForRace(race);
    player.SetLevel(100);
    player.InitDisplayIds();
    player.GetMotionMaster()->Initialize();
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    session.SetMap(&map);
    SetFixturePosition(player, map, Boat);

    auto* first = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, FirstGrapple, FirstSpawn));
    auto* second = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, SecondGrapple, SecondSpawn));
    Require(first && second, "The real Lion's Rest hooks were not loaded");
    Click(player, *first);
    Require(player.movespline->Finalized(), "A player without The Imposter used the story grapple");
    auto const* quest = sQuestDataStore->GetQuestTemplate(Imposter);
    Require(quest, "The actual Imposter quest is missing");
    player.AddQuest(quest, nullptr);
    Require(player.IsActiveQuest(Imposter) && !player.GetQuestObjectiveData(Imposter, SecondGrapple),
        "The fixture must start with an accepted, uncredited attempt");

    player.SetPhaseId({1}, false);
    Click(player, *first);
    Require(player.movespline->Finalized(), "The first grapple admitted a foreign phase");
    player.SetPhaseId({Phase}, false);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    Click(player, *first);
    Require(player.movespline->Finalized(), "The story grapple admitted a different class");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);

    CheckLaunch(player, map, *first, FirstJump);
    Require(!player.GetQuestObjectiveData(Imposter, SecondGrapple), "The first launch credited the second point");
    WaitForArrival(player);
    auto const* firstLanding = sSpellMgr->GetSpellTargetPosition(FirstJump);
    Require(player.GetExactDist(firstLanding->target_X, firstLanding->target_Y, firstLanding->target_Z) < 1.f,
        "The real first jump did not bring the player to the intermediate ledge");

    CheckLaunch(player, map, *second, SecondJump);
    Require(player.GetQuestObjectiveData(Imposter, SecondGrapple) == 1, "The second native launch did not advance The Imposter");
    uint32 const secondSpline = player.movespline->GetId();
    Click(player, *second);
    Require(player.movespline->GetId() == secondSpline &&
        player.GetQuestObjectiveData(Imposter, SecondGrapple) == 1, "A repeated click replaced the active jump or duplicated credit");
    WaitForArrival(player);
    auto const* lastLanding = sSpellMgr->GetSpellTargetPosition(SecondJump);
    Require(player.GetExactDist(lastLanding->target_X, lastLanding->target_Y, lastLanding->target_Z) < 1.f &&
        player.GetQuestStatus(Imposter) == QUEST_STATUS_INCOMPLETE, "The second jump did not land or completed later objectives by itself");

    SetFixturePosition(player, map, Position{*first});
    CheckLaunch(player, map, *second, SecondJump);
    Require(player.GetQuestObjectiveData(Imposter, SecondGrapple) == 1, "Returning via the grapple added a second credit");
    WaitForArrival(player);
    std::cout << "PASS native Lion's Rest grapples, phase and class gates, second launch credit, repeated click and re-entry for race "
        << unsigned(race) << std::endl;
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Expected an isolated character schema");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11711853,11711854)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(111183,111189)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(221316,221506,221776)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(221311,221316,221506)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN(111183,111189)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(111183,111189) AND source_type=0");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_GRAPPLE_MIGRATION");
        Require(candidate, "Missing the staged Lion's Rest migration");
        for (auto pass : {1, 2})
        {
            std::ifstream input(candidate);
            Require(bool(input), "Cannot open the staged grapple migration");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
        auto retired = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=111189 AND source_type=0 AND action_type=33 AND action_param1=111189");
        Require(retired && retired->Fetch()[0].GetUInt32() == 0, "The old unacknowledged second-point credit remains");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_stormwind_city();
        sScriptMgr->SwapScriptContext(true);
        DisableMgr::LoadDisables();
        LoadRandomEnchantmentsTable();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sConditionMgr->LoadConditions();
        sObjectMgr->LoadNPCSpellClickSpells();
        sSpellMgr->LoadSpellTargetPositions();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sObjectMgr->LoadCreatures();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0,{}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(Boat.GetPositionX(), Boat.GetPositionY());
        map.LoadGrid(-8648.37f, 1089.3f);
        map.LoadGrid(-8712.62f, 1054.73f);
        CheckRoute(map, RACE_HUMAN);
        CheckRoute(map, RACE_ORC);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}