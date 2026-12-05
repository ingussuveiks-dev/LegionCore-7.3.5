#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
constexpr uint32 BrokenIsles = 1220, Stormheim = 7541, Vault = 7736;
constexpr uint32 Quest = 39092, Followup = 39122, HordeQuest = 39155;
constexpr uint32 Detection = 100044, Invisibility = 89319;
constexpr uint32 Genn = 95804, GennSpawn = 338653;
Position const Route{2542.8f, 1422.17f, 32.59f, 4.63681f};

void CheckReceiver(bool baseline)
{
    Map map(BrokenIsles, 311, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Ascendant receiver fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Route);
    player.SetLevel(100);
    player.setFactionForRace(RACE_HUMAN);
    Require(player.GetAreaId() == Vault, "The receiver approach did not resolve to the Vault of Eyir");
    player.UpdateZone(Stormheim, Vault);
    Creature* genn = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Genn, GennSpawn));
    Require(genn && genn->HasAura(Invisibility) && genn->hasInvolvedQuest(Quest) && genn->hasQuest(Followup),
        "The real Genn spawn did not load his invisibility and quest links");
    Require(!player.HasAura(Detection) && !player.canSeeOrDetect(genn), "The receiver is visible without the Alliance quest");

    player.SetQuestStatus(HordeQuest, QUEST_STATUS_INCOMPLETE);
    player.UpdateArea(Vault);
    Require(!player.HasAura(Detection), "Starting the Horde variant admitted the Alliance detector");
    player.RemoveActiveQuest(HordeQuest);

    player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Quest);
    player.UpdateArea(Vault);
    Require(player.HasAura(Detection) == !baseline && player.canSeeOrDetect(genn) == !baseline,
        "The accepted Alliance quest did not match the expected receiver visibility");
    player.SetQuestStatus(Quest, QUEST_STATUS_COMPLETE);
    Require(player.canSeeOrDetect(genn) == !baseline && !player.GetQuestObjectiveData(Quest, 94477),
        "The detector changed the communion receipt or the actual receiver disappeared at turn-in");
    if (!baseline)
    {
        player.UpdateArea(7694);
        Require(!player.HasAura(Detection), "Leaving the vault did not remove the detector");
        player.UpdateArea(Vault);
        Require(player.HasAura(Detection) && player.canSeeOrDetect(genn), "Returning to the vault did not recover the detector");
        player.SetQuestStatus(Quest, QUEST_STATUS_REWARDED);
        Require(player.HasAura(Detection) && player.canSeeOrDetect(genn), "Rewarding the first quest hid its follow-up giver");
        player.SetQuestStatus(Followup, QUEST_STATUS_INCOMPLETE);
        player.UpdateArea(Vault);
        Require(player.HasAura(Detection), "Starting the follow-up hid its original questgiver");
        player.SetQuestStatus(Followup, QUEST_STATUS_REWARDED);
        Require(!player.HasAura(Detection) && !player.canSeeOrDetect(genn), "Rewarding the follow-up kept the detector active");
        player.RemoveActiveQuest(Followup);
        player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        Require(player.HasAura(Detection), "A fresh attempt did not restore the detector before the abandonment check");
        player.RemoveActiveQuest(Quest);
        player.SetQuestSlot(0, 0);
        Require(!player.HasAura(Detection), "Removing the quest kept the detector active");
    }
    player.RemoveActiveQuest(Quest);
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the real Ascendant receiver stays invisible" :
        "PASS native Ascendant receiver visibility, complete status, re-entry and cleanup") << '\n';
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
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=338653");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=95804");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId=17 AND SourceEntry=100044");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
            "WHERE id=95804 AND quest=39122");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
            "WHERE id=95804 AND quest=39092");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatureTemplateAddons();
        sObjectMgr->LoadCreatures();
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sSpellMgr->LoadSpellAreas();
        sConditionMgr->LoadConditions();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, GennSpawn + 1);
        std::unordered_map<uint32, std::vector<uint32>> maps{{BrokenIsles, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckReceiver(std::getenv("ASCENDANT_BASELINE") != nullptr);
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
