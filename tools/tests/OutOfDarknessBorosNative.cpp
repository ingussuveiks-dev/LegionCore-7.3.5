#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "CreatureTextMgr.h"
#include "DisableMgr.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 BrokenIsles = 1220, BrokenShore = 7543, Island = 8143;
constexpr uint32 Quest = 41967, Lightfeather = 105697, Boros = 105875;
constexpr uint32 Controller = 210010, Summon = 209845;
constexpr uint32 Executioner = 105641, ExecutionerSpawn = 375273;
Position const Cove{-866.078f, 3604.5f, 2.48106f, 3.28428f};

void Accept(Player& player, bool flew)
{
    player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Quest);
    if (flew)
        player.QuestObjectiveSatisfy(Lightfeather, 1, QUEST_OBJECTIVE_MONSTER);
}

Creature* Companion(Player& player)
{
    Creature* result = nullptr;
    for (auto guid : *player.GetSummonList(Boros))
        if (Creature* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() &&
            !actor->IsDespawn() && !actor->IsQuestObjectExpired())
        {
            Require(!result, "One owner published two live Boros companions");
            result = actor;
        }
    return result;
}

void CheckBoros(bool baseline)
{
    Map map(BrokenIsles, 310, 0, DIFFICULTY_NONE);
    WorldSession allianceSession(0, "Boros Alliance fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Boros Horde fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer alliance(&allianceSession, map, 101, Cove);
    NativePlayer horde(&hordeSession, map, 102, Cove);
    alliance.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    horde.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_UNDEAD_PLAYER);
    horde.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    horde.setFactionForRace(RACE_UNDEAD_PLAYER);
    for (auto* player : {&alliance, &horde})
    {
        player->SetLevel(100);
        player->SetPhaseId({6267}, false);
        Require(player->GetAreaId() == Island, "The native island position did not resolve to area 8143");
        player->UpdateZone(BrokenShore, Island);
        Require(!player->HasAura(Controller) && !Companion(*player), "An inactive quest summoned Boros");
    }
    map.LoadGrid(Cove.GetPositionX(), Cove.GetPositionY());
    Creature* enemy = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Executioner, ExecutionerSpawn));
    Require(enemy && enemy->IsAlive(), "The placed Niskaran Executioner is missing");

    Accept(alliance, true);
    alliance.UpdateArea(Island);
    Require(alliance.HasAura(Controller) == !baseline, "The native area controller did not match the expected quest state");
    alliance.m_Events.Update(20);
    Creature* allianceBoros = Companion(alliance);
    Require((allianceBoros != nullptr) == !baseline, "The maintain aura did not publish its native summon");
    if (!baseline)
    {
        Require(allianceBoros->ToTempSummon() && allianceBoros->ToTempSummon()->GetSummonerGUID() == alliance.GetGUID() &&
            allianceBoros->HasQuestObjectScope() && allianceBoros->GetQuestObjectScope().lock()->Owner == alliance.GetGUID() &&
            alliance.canSeeOrDetect(allianceBoros) && !horde.canSeeOrDetect(allianceBoros), "Alliance Boros leaked outside the quest owner");
        Require(allianceBoros->CanTargetQuestObject(enemy), "The private companion was blocked from the shared Executioner");
        alliance.CastSpell(&alliance, Summon, true);
        Require(Companion(alliance) == allianceBoros, "Repeated summon replaced the live Alliance actor");
    }

    Accept(horde, false);
    horde.UpdateArea(Island);
    Require(!horde.HasAura(Controller) && !Companion(horde), "A Priest bypassed the recorded flight objective");
    horde.QuestObjectiveSatisfy(Lightfeather, 1, QUEST_OBJECTIVE_MONSTER);
    horde.AddUnitState(UNIT_STATE_IN_FLIGHT);
    horde.UpdateArea(Island);
    Require(!horde.HasAura(Controller) && !Companion(horde), "Boros appeared before the actual landing");
    horde.CleanupAfterTaxiFlight();
    horde.m_Events.Update(20);
    Creature* hordeBoros = Companion(horde);
    Require((hordeBoros != nullptr) == !baseline, "A second valid owner was blocked by the first owner nearby");
    if (!baseline)
    {
        Require(hordeBoros != allianceBoros && hordeBoros->GetQuestObjectScope().lock()->Owner == horde.GetGUID() &&
            horde.canSeeOrDetect(hordeBoros) && !alliance.canSeeOrDetect(hordeBoros), "Horde Boros leaked outside the quest owner");
        ObjectGuid const earlier = allianceBoros->GetGUID();
        alliance.RemoveActiveQuest(Quest);
        alliance.SetQuestSlot(0, 0);
        alliance.UpdateArea(Island);
        map.RemoveAllObjectsInRemoveList();
        Require(!alliance.HasAura(Controller) && !Companion(alliance) && Companion(horde) == hordeBoros,
            "Cancellation affected an unrelated owner's actor");
        Accept(alliance, true);
        alliance.UpdateArea(Island);
        alliance.m_Events.Update(20);
        Require(Companion(alliance) && Companion(alliance)->GetGUID() != earlier, "A new attempt could not get a fresh Boros");
        horde.SetQuestStatus(Quest, QUEST_STATUS_COMPLETE);
        horde.UpdateArea(Island);
        map.RemoveAllObjectsInRemoveList();
        Require(!Companion(horde) && !horde.HasAura(Controller) && Companion(alliance), "Completion did not remove only its own companion");
    }

    for (auto* player : {&alliance, &horde})
    {
        Require(!player->GetQuestObjectiveData(Quest, 105641) && !player->GetQuestObjectiveData(Quest, 105649),
            "The controller awarded combat or rescue credit");
        player->RemoveActiveQuest(Quest);
        player->RemoveAurasDueToSpell(Controller);
        player->GetSession()->SetPlayer(nullptr);
    }
    map.RemoveAllObjectsInRemoveList();
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ")
              << "Native Boros controller, two owners, flight receipt, repeated summon, cancellation and re-entry\n";
}
}

#ifndef OUT_OF_DARKNESS_NATIVE_SUPPORT_ONLY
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
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=375273");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
            "WHERE source_type=0 AND entryorguid IN(105641,105875)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text "
            "WHERE CreatureID IN(105641,105875)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(209845,210010)) "
            "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(105641,105875))");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, ExecutionerSpawn + 1);
        sSpellMgr->LoadSpellAreas();
        bool const baseline = std::getenv("BOROS_BASELINE") != nullptr;
        auto conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions");
        Require(conditions && conditions->Fetch()[0].GetUInt32() == unsigned(baseline), "Unexpected conditions in the scoped dataset");
        if (baseline)
            sConditionMgr->LoadConditions();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sCreatureTextMgr->LoadCreatureTexts();
        std::unordered_map<uint32, std::vector<uint32>> maps{{BrokenIsles, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckBoros(baseline);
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
#endif
