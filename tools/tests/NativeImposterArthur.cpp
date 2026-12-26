// Isolated native conversation on the original SI:7 upper storey.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "Conversation.h"
#include "PathGenerator.h"

namespace
{
constexpr uint32 Arthur = 106075;
constexpr uint64 BarracksArthurGuid = 11712102;
constexpr uint64 DalaranArthurGuid = 272999;
constexpr uint32 OrdinaryArthur = 51998;
constexpr uint64 OrdinaryArthurGuid = 265946;
constexpr uint32 ArthurConversation = 3179;
constexpr uint32 PassedOut = 174794;
Position const Landing{-8701.f, 335.1f, 108.377f};
Position const LowerFloor{-8701.f, 335.1f, 102.03f};

LONG WINAPI TraceArthurFailure(EXCEPTION_POINTERS* error)
{
    std::cerr << "Arthur executable fault RVA 0x" << std::hex
        << (reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress) -
            reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))) << std::dec << '\n';
    return CrashTrace(error);
}

std::vector<Conversation*> ArthurConversations(Map& map)
{
    std::vector<Conversation*> result;
    for (uint32 low = 0; low < 20000; ++low)
        if (auto* conversation = HashMapHolder<Conversation>::FindLow(low);
            conversation && conversation->GetMap() == &map && conversation->GetEntry() == ArthurConversation)
            result.push_back(conversation);
    return result;
}

void CheckArthur(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(Landing.GetPositionX(), Landing.GetPositionY());
    auto* ordinary = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, OrdinaryArthur, OrdinaryArthurGuid));
    auto* speaker = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Arthur, BarracksArthurGuid));
    Require(ordinary && ordinary->HasPhaseId(7435), "The ordinary SI:7 Arthur must remain in phase 7435");
    auto const* originalLines = sConversationDataStore->GetConversationData(ArthurConversation);
    Require(originalLines && originalLines->size() == 1 && originalLines->front().id == 6700,
        "The original Arthur dialogue was not loaded");

    WorldSession playerSession(0, "Arthur staircase fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Arthur staircase visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361478, Landing, race);
    RolePlayer visitor(visitorSession, map, 361479, Landing, race);
    player.UpdateZone(1519, 8361);
    visitor.UpdateZone(1519, 8361);
    player.SetPhaseId({Phase}, false);
    visitor.SetPhaseId({Phase}, false);
    ScopedParty party({&player, &visitor});
    if (baseline)
    {
        player.Accept(true);
        player.SetPhaseId({Phase}, false);
        Require(!speaker && ArthurConversations(map).empty(), "The previous deployment already has Arthur's staircase dialogue");
        std::cout << "COUNTERFACTUAL the native 3179 line has no Arthur in the quest phase\n";
        return;
    }

    Require(speaker && !speaker->HasAura(PassedOut) && speaker->HasPhaseId(Phase) &&
        speaker->GetScriptName() == "npc_stormwind_imposter_arthur" && !speaker->InSamePhase(ordinary),
        "The awake Arthur must use the quest phase, separate from the ordinary actor");
    float const floor = map.GetHeight(speaker->GetPhases(), speaker->GetPositionX(), speaker->GetPositionY(),
        speaker->GetPositionZ() + 1.f, true, 4.f, nullptr, speaker);
    float const landingFloor = map.GetHeight(player.GetPhases(), player.GetPositionX(), player.GetPositionY(),
        player.GetPositionZ() + 1.f, true, 4.f, nullptr, &player);
    std::cout << "POINT Arthur floor=" << floor << " landing floor=" << landingFloor << " landing area=" << player.GetAreaId() << '\n';
    PathGenerator approach(&player);
    Require(std::abs(floor - speaker->GetPositionZ()) < 0.3f && std::abs(landingFloor - player.GetPositionZ()) < 0.35f &&
        player.GetAreaId() == 8361 && player.IsWithinLOSInMap(speaker) &&
        approach.CalculatePath(*speaker) && approach.GetPathType() == PATHFIND_NORMAL,
        "The walking approach or Arthur's position is incompatible with the upper barracks");
    std::cout << "POINT Arthur approach length=" << approach.GetTotalLength() << '\n';

    auto tick = [&]()
    {
        for (unsigned step = 0; step < 22; ++step)
        {
            speaker->Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto expectQuiet = [&]()
    {
        tick();
        Require(ArthurConversations(map).empty(), "Arthur played for an ineligible or already-served visit");
    };
    expectQuiet();
    player.Accept(false);
    player.SetPhaseId({Phase}, false);
    expectQuiet();
    player.KilledMonsterCredit(111189);
    expectQuiet();
    player.KilledMonsterCredit(111190);
    player.SetPhaseId({7435}, false);
    expectQuiet();
    player.SetPhaseId({Phase}, false);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    expectQuiet();
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player.Move(LowerFloor);
    expectQuiet();
    player.Move(Landing);
    speaker->SetPhaseId({7435}, false);
    expectQuiet();
    speaker->SetPhaseId({Phase}, false);

    auto expectConversation = [&](RolePlayer& entrant, RolePlayer& excluded)
    {
        tick();
        auto const conversations = ArthurConversations(map);
        Require(conversations.size() == 1, "The upper stair approach must publish exactly one Arthur dialogue");
        auto* dialogue = conversations.front();
        auto const* actor = dialogue->GetCreature(0);
        auto const* line = dialogue->GetLine(0);
        Require(dialogue->GetCasterGUID() == entrant.GetGUID() && dialogue->HasQuestObjectScope() &&
            !dialogue->CanNeverSee2(&entrant) && dialogue->CanNeverSee2(&excluded) &&
            actor && actor->GuidLow == speaker->GetGUID().GetLowPart() && actor->GuidHight == speaker->GetGUID().GetHighPart() &&
            line && line->id == 6700 && !entrant.GetQuestObjectiveData(Imposter, Credit),
            "The dialogue was not private to its entrant, used the wrong actor/line or granted boss credit");
        return dialogue;
    };
    auto* dialogue = expectConversation(player, visitor);
    tick();
    Require(ArthurConversations(map).size() == 1, "Standing at the top duplicated the line");
    dialogue->Remove();
    map.RemoveAllObjectsInRemoveList();
    player.Move(LowerFloor);
    expectQuiet();
    player.Move(Landing);
    expectQuiet();

    visitor.Accept(true);
    visitor.SetPhaseId({Phase}, false);
    auto* visitorDialogue = expectConversation(visitor, player);
    visitor.RemoveActiveQuest(Imposter);
    Require(visitorDialogue->IsQuestObjectExpired() && !visitorDialogue->IsInWorld(),
        "Abandonment did not remove the participant's authored line immediately");
    map.RemoveAllObjectsInRemoveList();
    expectQuiet();

    player.RemoveActiveQuest(Imposter);
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    dialogue = expectConversation(player, visitor);
    dialogue->Remove();
    map.RemoveAllObjectsInRemoveList();
    player.RemoveActiveQuest(Imposter);
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    player.KilledMonsterCredit(Credit);
    expectQuiet();
    Require(!player.isInCombat() && !speaker->getVictim(), "The story actor initiated a fight with the entrant");
    std::cout << "PASS Arthur 3179, actual speaker, privacy, admission, cancellation and retry for race " << unsigned(race) << '\n';
}

void CheckDalaranArthur()
{
    Map map(1220, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-882.571f, 4562.49f);
    auto* arthur = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1220, Arthur, DalaranArthurGuid));
    Require(arthur, "The original Dalaran spawn is missing from the fixture");
    auto const* addon = arthur->GetCreatureAddon();
    Require(addon && addon == sObjectMgr->GetCreatureTemplateAddon(Arthur) &&
        std::ranges::count(addon->auras, PassedOut) == 1 && arthur->GetNPCAIName() == "AggressorAI",
        "The Dalaran spawn lost its original AI or template aura configuration");
    std::cout << "PASS Dalaran Arthur retains AggressorAI and the Passed Out addon; active aura="
        << arthur->HasAura(PassedOut) << '\n';
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        SetUnhandledExceptionFilter(TraceArthurFailure);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_ARTHUR_MIGRATION");
        Require(released, "The fixture needs the released Stormwind migrations");
        LoadScope(released, {std::filesystem::path(released) / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            candidate ? std::filesystem::path(candidate) : std::filesystem::path{}});
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckArthur(!candidate, RACE_HUMAN);
        if (candidate)
            CheckArthur(false, RACE_ORC);
        CheckDalaranArthur();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
