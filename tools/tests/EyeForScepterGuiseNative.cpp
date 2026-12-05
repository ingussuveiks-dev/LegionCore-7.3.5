#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
constexpr uint32 TolBarad = 1630, Area = 8309, Quest = 43153, Guise = 218545;
constexpr uint32 Ritual = 43254, Overload = 110606, Jergosh = 109608;
Position const Route{-1038.55f, 1151.64f, 99.6015f, 3.86611f};

void CheckGuise(uint8 race, bool baseline)
{
    Map map(TolBarad, 311, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Tol Barad Guise fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Route);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.setFactionForRace(race);
    player.SetLevel(100);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(area == Area, "The Tol Barad route position did not resolve to native area 8309");
    auto apply = [&] { player.UpdateZone(zone, area); };
    auto transformed = [&] { return player.HasAura(Guise) && player.getTransForm() == Guise; };

    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
    auto const nativeDisplay = sChrRacesStore.LookupEntry(race)->MaleDisplayID;
    player.SetNativeDisplayId(nativeDisplay);
    player.SetDisplayId(nativeDisplay);
    apply();
    Require(!player.HasAura(Guise), "The guise was granted to a player without the quest");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Quest);
    apply();
    Require(!player.HasAura(Guise), "A different class received the Warlock's guise");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
    apply();
    Require(transformed() == !baseline, "The actual aura disagrees with the expected Tol Barad mask");
    if (!baseline)
    {
        auto models = sObjectMgr->GetCreatureTemplate(Jergosh);
        Require(models && player.GetDisplayId() != nativeDisplay, "The aura did not use the disguise display");
        player.UpdateZone(0, 0);
        Require(!player.HasAura(Guise) && player.GetDisplayId() == nativeDisplay, "Leaving the Tol Barad area kept the disguise");
        apply();
        Require(transformed(), "The same Warlock could not recover the guise on return");
        player.RemoveActiveQuest(Quest);
        player.SetQuestSlot(0, 0);
        Require(!player.HasAura(Guise), "Abandoning the quest kept the disguise");
        player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, Quest);
        apply();
        Require(transformed(), "A new attempt could not recover the guise");
        player.SetQuestStatus(Quest, QUEST_STATUS_COMPLETE);
        Require(!player.HasAura(Guise) && player.GetDisplayId() == nativeDisplay, "Completing the quest kept the disguise");
    }
    Require(!player.GetQuestObjectiveData(Quest, 109835) && !player.GetQuestObjectiveData(Quest, 109836) &&
        !player.GetQuestObjectiveData(Quest, 109837) && !player.GetQuestObjectiveData(Ritual, Overload),
        "The disguise incorrectly awarded a progression objective");
    player.RemoveActiveQuest(Quest);
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL Tol Barad's guise is blocked by its original masks, race " :
        "PASS native Jergosh transformation and removal in Tol Barad, race ") << unsigned(race) << '\n';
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
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId IN(13,17) AND SourceEntry=218545");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sSpellMgr->LoadSpellAreas();
        sConditionMgr->LoadConditions();
        std::unordered_map<uint32, std::vector<uint32>> maps{{TolBarad, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("JERGOSH_BASELINE") != nullptr;
        CheckGuise(RACE_HUMAN, baseline);
        CheckGuise(RACE_ORC, baseline);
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
