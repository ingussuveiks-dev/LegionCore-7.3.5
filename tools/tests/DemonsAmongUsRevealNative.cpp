#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "SmartScriptMgr.h"

void AddSC_brokenIslands();

struct JaceInvokerQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(JaceInvokerQueueTag);
};
template struct FixtureAccess<JaceInvokerQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 EasternKingdoms = 0, Stormwind = 1519, Keep = 6292;
constexpr uint32 Quest = 40593, Jace = 100675, JaceSpawn = 344579, Clue = 111585;
constexpr uint32 Assassin = 100449, AssassinSpawn = 344595;
constexpr uint32 SceneSpell = 225500, Scene = 1445, Detection = 100616, Invisibility = 89302;
Position const Route{-8369.1f, 239.8f, 157.979f, 5.39821f};

void CheckScene(bool baseline)
{
    Map map(EasternKingdoms, 311, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Demons Among Us scene fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Route);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_NIGHTELF);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    player.setFactionForRace(RACE_NIGHTELF);
    player.SetLevel(100);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(zone == Stormwind && area == Keep, "The Jace position is not in Stormwind Keep");
    player.UpdateZone(zone, area);
    player.SetPhaseId({1139, 5552}, false);
    Creature* jace = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Jace, JaceSpawn));
    Creature* assassin = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Assassin, AssassinSpawn));
    Require(jace && jace->AI() && assassin && assassin->HasAura(Invisibility) && player.InSamePhase(assassin),
        "The actual Jace and invisible Keep actor could not load");
    Require(!player.HasAura(Detection) && !player.canSeeOrDetect(assassin), "The actor was already revealed before the quest");
    player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Quest);
    player.UpdateArea(Keep);
    Require(!player.HasAura(Detection) && !player.canSeeOrDetect(assassin), "Quest acceptance bypassed Jace's scene");
    jace->AI()->sGossipSelect(&player, 19134, 0);
    Require(player.GetQuestObjectiveData(Quest, Clue) == 1, "The real Jace option did not record its objective");
    (player.*Access(JaceInvokerQueueTag{})).Update(250);
    player.m_Events.Update(20);
    Require(player.HasAura(SceneSpell), "The real Jace option did not start its native scene");
    Require(!player.HasAura(Detection), "Starting the presentation bypassed its trigger");
    player.CompleteActiveSpellScene(Scene);
    Require(!player.HasAura(SceneSpell) && player.HasAura(Detection) == !baseline,
        "Native scene completion did not match the expected invisibility detector");
    player.SetPhaseId({1139, 5552}, false);
    Require(player.canSeeOrDetect(assassin) == !baseline, "The actual Stormwind Keep actor visibility was not updated");
    Require(!player.GetQuestObjectiveData(Quest, 100993) && !player.GetQuestObjectiveData(Quest, 246706) &&
        !player.GetQuestObjectiveData(Quest, 246707), "The reveal granted unearned combat or portal credit");
    player.SetQuestStatus(Quest, QUEST_STATUS_COMPLETE);
    Require(!player.HasAura(Detection), "The finished quest kept its detection aura");
    player.RemoveActiveQuest(Quest);
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the real Jace scene cannot apply detection" :
        "PASS native Jace gossip and scene reveal the actual Stormwind Keep actor") << '\n';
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
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344579,344595)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(100675,100449)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=100675 AND source_type=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=1445");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_brokenIslands();
        sScriptMgr->SwapScriptContext(true);
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatureTemplateAddons();
        sObjectMgr->LoadCreatures();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sSpellMgr->LoadSpellAreas();
        sSpellMgr->LoadSpellScene();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, AssassinSpawn + 1);
        std::unordered_map<uint32, std::vector<uint32>> maps{{EasternKingdoms, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckScene(std::getenv("DEMONS_REVEAL_BASELINE") != nullptr);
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
