#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "ScriptsData.h"

void AddSC_ritual_ruination();

struct RitualGuiseQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(RitualGuiseQueueTag);
};
template struct FixtureAccess<RitualGuiseQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 BrokenIsles = 1220, BrokenShore = 7543, Wrynnfall = 8553;
constexpr uint32 Quest = 43254, Guise = 218545, Overload = 219923, Scepter = 128941;
constexpr uint32 LandingCredit = 110523, OverloadCredit = 110606;
Position const Landing{-666.047f, 2613.08f, 81.0715f, 5.32719f};
Position const Altar{-656.67f, 2600.33f, 82.5702f, 0};
Position const Dalaran{-835.26f, 4277.1f, 746.25f, 5.52292f};

void CheckGuise(uint8 race, bool baseline)
{
    Map map(BrokenIsles, 310, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Ritual Ruination disguise", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Landing);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
    player.setFactionForRace(race);
    player.SetLevel(100);
    auto const nativeDisplay = sChrRacesStore.LookupEntry(race)->MaleDisplayID;
    player.SetNativeDisplayId(nativeDisplay);
    player.SetDisplayId(nativeDisplay);
    auto enter = [&](Position const& position, uint32 expected)
    {
        map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        uint32 zone = 0, area = 0;
        player.GetZoneAndAreaId(zone, area);
        std::cout << "Ritual location: " << zone << '/' << area << '\n';
        Require(expected ? zone == BrokenShore && area == expected : area && area != Wrynnfall,
            "The position did not resolve to its real native area");
        player.UpdateZone(zone, area);
    };

    enter(Landing, Wrynnfall);
    enter(Altar, Wrynnfall);
    Require(!player.HasAura(Guise), "A Warlock without Ritual Ruination was disguised");
    player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Quest);
    enter(Dalaran, 0);
    Require(!player.HasAura(Guise), "Dalaran incorrectly started the ritual disguise");
    enter(Landing, Wrynnfall);
    Require(player.HasAura(Guise) == !baseline, "The actual ritual landing did not match the baseline or repaired aura");
    if (!baseline)
    {
        Require(player.getTransForm() == Guise && player.GetDisplayId() != nativeDisplay, "The aura did not use the real Jergosh disguise");
        Require(!player.GetQuestObjectiveData(Quest, LandingCredit) && !player.GetQuestObjectiveData(Quest, OverloadCredit),
            "The disguise awarded flight or altar progress");
        enter(Dalaran, 0);
        Require(!player.HasAura(Guise) && player.GetDisplayId() == nativeDisplay, "Leaving the ritual area retained the disguise");
        enter(Altar, Wrynnfall);
        Require(player.HasAura(Guise), "Returning before Portal Overload did not recover the disguise");
        for (auto credit : {LandingCredit, 110581u, 110556u, 110603u})
            player.QuestObjectiveSatisfy(credit, 1, QUEST_OBJECTIVE_MONSTER);
        Require(player.CastSpell(&player, Overload, true) != SPELL_CAST_OK && player.HasAura(Guise) &&
            !player.GetQuestObjectiveData(Quest, OverloadCredit), "The altar advanced without the artifact");
        Require(player.AddItem(Scepter, 1) && player.HasItemCount(Scepter, 1), "The isolated fixture could not retain the real Scepter for the altar cast");
        auto const cast = player.CastSpell(&player, Overload, true);
        (player.*Access(RitualGuiseQueueTag{})).Update(20);
        player.DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
        Require(cast == SPELL_CAST_OK, "The real Portal Overload rejected the existing artifact and ritual steps");
        Require(player.GetQuestObjectiveData(Quest, OverloadCredit) == 1 && !player.HasAura(Guise),
            "Portal Overload did not remove the disguise after its acknowledged effect");
        enter(Landing, Wrynnfall);
        Require(!player.HasAura(Guise) && player.GetDisplayId() == nativeDisplay,
            "The disguise could restart after the real Portal Overload receipt");
        Require(!player.GetQuestObjectiveData(Quest, 110607), "Portal Overload bypassed the separate escape receipt");
        player.RemoveActiveQuest(Quest);
        player.SetQuestSlot(0, 0);
        player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, Quest);
        enter(Landing, Wrynnfall);
        Require(player.HasAura(Guise), "A newly accepted attempt lost the ritual disguise");
    }
    player.RemoveActiveQuest(Quest);
    Require(!player.HasAura(Guise), "Abandoning the quest retained its disguise");
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the real ritual landing has no disguise, race " :
        "PASS native ritual landing disguise and exact Portal Overload removal, race ") << unsigned(race) << '\n';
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
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(218545,219923)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
            "WHERE spell_id=219923 AND ScriptName='spell_ritual_altar'");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ritual_ruination();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sSpellMgr->LoadSpellAreas();
        sConditionMgr->LoadConditions();
        std::unordered_map<uint32, std::vector<uint32>> maps{{BrokenIsles, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("RITUAL_GUISE_BASELINE") != nullptr;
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
