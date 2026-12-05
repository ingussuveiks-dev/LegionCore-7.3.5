#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "MovementPackets.h"

namespace
{
constexpr uint32 TombMap = 1539, TombZone = 85, FinalRoom = 7978;
constexpr uint32 QuestId = 42120, ExitSpell = 211867;
constexpr uint32 DalaranCredit = 105892;
Position const Chamber{1962.94f, 2336.66f, 80.2798f, 0.0f};

void CheckWrongMap(SpellInfo const& exit)
{
    Map outside(0, 306, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Silver Hand outside fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer paladin(&session, outside, 102, {-8913.23f, 554.63f, 93.79f, 0.0f});
    paladin.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
    paladin.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    Require(exit.CheckLocation(outside.GetId(), paladin.GetCurrentZoneID(), paladin.GetCurrentAreaID(), &paladin) ==
        SPELL_FAILED_INCORRECT_AREA, "The exit spell became usable outside map 1539");
    session.SetPlayer(nullptr);
}

void CheckExit(uint8 race, QuestStatus status, bool baseline, SpellTargetPosition const& destination)
{
    Map map(TombMap, 306, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Silver Hand exit fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer paladin(&session, map, 101, Chamber);
    paladin.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    paladin.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
    paladin.setFactionForRace(race);
    paladin.SetLevel(100);
    paladin.SetMovedUnit(&paladin);
    paladin.SetQuestStatus(QuestId, status);
    paladin.SetQuestSlot(0, QuestId);
    paladin.UpdateZone(TombZone, FinalRoom);
    Require(!paladin.IsBeingTeleported(), "The collapse spell fired automatically on an area update");

    SpellInfo const* exit = sSpellMgr->GetSpellInfo(ExitSpell);
    paladin.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    Require(exit->CheckLocation(TombMap, TombZone, FinalRoom, &paladin) == SPELL_FAILED_INCORRECT_AREA,
        "An unrelated class passed the exit spell check");
    paladin.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);

    // The existing scene callback has its own scene, scenario and weapon guards.
    // Exercise the real spell endpoint it calls and the normal movement receipt.
    Require(exit->CheckLocation(TombMap, TombZone, FinalRoom, &paladin) ==
        (baseline ? SPELL_FAILED_INCORRECT_AREA : SPELL_CAST_OK), "Unexpected native location check for the Paladin");
    SpellCastResult result = paladin.CastSpell(&paladin, ExitSpell, true);
    Require(result == (baseline ? SPELL_FAILED_DONT_REPORT : SPELL_CAST_OK), "Unexpected triggered collapse spell result");
    for (unsigned tick = 0; tick < 4 && !paladin.IsBeingTeleported(); ++tick)
        paladin.Unit::Update(25);
    Require(paladin.IsBeingTeleportedNear() == !baseline, "The native spell did not initiate the expected same-map transfer");

    if (!baseline)
    {
        Position const landing{destination.target_X, destination.target_Y, destination.target_Z, destination.target_Orientation};
        Require(paladin.GetTeleportDest().GetExactDist(landing) < 0.01f, "The collapse exit did not select the original database pose");
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = ObjectGuid::Create<HighGuid::Player>(102);
        session.HandleMoveTeleportAck(ack);
        Require(paladin.IsBeingTeleportedNear(), "A different mover acknowledged the test player's exit");
        ack.MoverGUID = paladin.GetGUID();
        session.HandleMoveTeleportAck(ack);
        Require(!paladin.IsBeingTeleported() && paladin.GetMapId() == TombMap && paladin.GetExactDist(landing) < 0.01f,
            "Native acknowledgement did not land at the Tomb entrance");
        session.HandleMoveTeleportAck(ack);
        Require(!paladin.GetQuestObjectiveData(QuestId, DalaranCredit), "The Tomb exit awarded a Dalaran arrival");
    }

    paladin.RemoveActiveQuest(QuestId);
    paladin.SetQuestSlot(0, 0);
    Require(exit->CheckLocation(TombMap, TombZone, FinalRoom, &paladin) == SPELL_FAILED_INCORRECT_AREA,
        "A player without the quest passed the exit check");
    paladin.SetRewardedQuest(QuestId);
    Require(exit->CheckLocation(TombMap, TombZone, FinalRoom, &paladin) == SPELL_FAILED_INCORRECT_AREA,
        "A rewarded quest passed the exit check");
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ")
              << "Tomb collapse exit quest-state and acknowledged destination, race " << unsigned(race)
              << ", quest status " << unsigned(status) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sQuestDataStore->LoadQuests();
        sSpellMgr->LoadSpellAreas();
        auto exit = sSpellMgr->GetSpellInfo(ExitSpell);
        auto destination = sSpellMgr->GetSpellTargetPosition(ExitSpell);
        Require(exit && exit->GetEffect(EFFECT_1)->Effect == SPELL_EFFECT_TELEPORT_L &&
            exit->GetEffect(EFFECT_2)->Effect == SPELL_EFFECT_SEND_EVENT && exit->GetEffect(EFFECT_2)->MiscValue == 50974 &&
            destination && destination->target_mapId == TombMap, "The original collapse spell or destination is missing");
        std::unordered_map<uint32, std::vector<uint32>> maps{{TombMap, {}}, {0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("SILVER_HAND_EXIT_BASELINE") != nullptr;
        CheckWrongMap(*exit);
        for (uint8 race : {uint8(RACE_HUMAN), uint8(RACE_BLOODELF)})
            for (QuestStatus status : {QUEST_STATUS_INCOMPLETE, QUEST_STATUS_COMPLETE})
                CheckExit(race, status, baseline, *destination);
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
