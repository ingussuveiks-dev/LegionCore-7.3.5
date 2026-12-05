#define OUT_OF_DARKNESS_NATIVE_SUPPORT_ONLY
#include "OutOfDarknessBorosNative.cpp"
#include "LootMgr.h"
#include "QuestPackets.h"
#include <thread>

struct AloraKillQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(AloraKillQueueTag);
};
template struct FixtureAccess<AloraKillQueueTag, &Unit::m_Functions>;

struct AloraLootTableTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(AloraLootTableTag);
};
template struct FixtureAccess<AloraLootTableTag, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 Resurrection = 2006, Alora = 105649, AloraSpawn = 375274;
constexpr uint32 LivingAlora = 105684, LivingAloraSpawn = 375276, Followup = 41993;
Position const NearAlora{-873.53f, 3607.11f, 3.34321f, 2.45f};

struct AloraPet : DungeonPet
{
    AloraPet(Player& owner, Map& map) : DungeonPet(owner, map) { m_ControlledByPlayer = true; }
};

void CheckResurrection(uint8 race, bool baseline)
{
    Map map(BrokenIsles, 310, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Alora fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer priest(&session, map, 101, NearAlora);
    priest.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    priest.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    priest.setFactionForRace(race);
    priest.SetPhaseId({6267}, false);
    priest.SetLevel(100);
    priest.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(priest.getLevel()));
    priest.UpdateZone(BrokenShore, Island);
    Creature* alora = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Alora, AloraSpawn));
    Creature* enemy = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Executioner, ExecutionerSpawn));
    Require(alora && alora->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH) && priest.InSamePhase(alora),
        "The real Darkstone Isle corpse was not published with its DB feign-death state");
    Require(enemy && enemy->IsAlive(), "The real Niskaran Executioner is missing");
    auto const* spell = sSpellMgr->GetSpellInfo(Resurrection);
    Require(spell && spell->HasEffect(SPELL_EFFECT_RESURRECT), "The Priest's native Resurrection effect is missing");
    if (!baseline)
    {
        Require(priest.CastSpell(alora, Resurrection, false) != SPELL_CAST_OK, "A Priest without the quest can resurrect Alora");
        Accept(priest, false);
        Require(priest.CastSpell(alora, Resurrection, false) != SPELL_CAST_OK, "A Priest without flight credit can resurrect Alora");
        priest.QuestObjectiveSatisfy(Lightfeather, 1, QUEST_OBJECTIVE_MONSTER);
        Require(priest.CastSpell(alora, Resurrection, false) != SPELL_CAST_OK, "A Priest can resurrect Alora before the Executioner kill");
    }
    else
        Accept(priest, true);

    if (race == RACE_UNDEAD_PLAYER)
    {
        AloraPet pet(priest, map);
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &priest, "The pet must have its actual player owner");
        pet.DealDamage(enemy, uint32(std::max(enemy->GetHealth(), enemy->GetHealth(&pet))));
    }
    else
        priest.DealDamage(enemy, uint32(std::max(enemy->GetHealth(), enemy->GetHealth(&priest))));
    (priest.*Access(AloraKillQueueTag{})).Update(100);
    priest.CombatStop(true);
    Require(!enemy->IsAlive() && priest.GetQuestObjectiveData(Quest, Executioner) == 1, "The death did not credit the eligible Priest");
    if (baseline)
        Require(priest.GetQuestObjectiveData(Quest, Alora), "The original death handler did not reproduce the shortcut");
    else
    {
        auto waitForRecovery = [&]
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(spell->Cooldowns.StartRecoveryTime + 100));
            GameTime::UpdateGameTimers();
        };
        Require(!priest.GetQuestObjectiveData(Quest, Alora), "The Executioner death awarded Alora's separate objective");
        Require(priest.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The quest completed before an actual resurrection");
        Require(priest.CastSpell(alora, Resurrection, false) == SPELL_CAST_OK, "The real Resurrection cast could not start");
        priest.CastStop();
        priest.m_Events.Update(12000);
        Require(!priest.GetQuestObjectiveData(Quest, Alora), "An interrupted cast revived Alora");
        waitForRecovery();
        Require(priest.CastSpell(alora, Resurrection, false) == SPELL_CAST_OK, "Resurrection did not start before cancellation");
        priest.RemoveActiveQuest(Quest);
        priest.SetQuestSlot(0, 0);
        Accept(priest, true);
        priest.QuestObjectiveSatisfy(Executioner, 1, QUEST_OBJECTIVE_MONSTER);
        priest.m_Events.Update(12000);
        Require(!priest.GetQuestObjectiveData(Quest, Alora), "An old cast survived into a different quest attempt");
        waitForRecovery();
        Require(priest.CastSpell(alora, Resurrection, false) == SPELL_CAST_OK, "Resurrection could not retry after an interruption");
        priest.m_Events.Update(12000);
        Require(priest.GetQuestObjectiveData(Quest, Alora) == 1 && priest.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
            "The completed Resurrection did not acknowledge Alora exactly once");
        waitForRecovery();
        Require(priest.CastSpell(alora, Resurrection, false) != SPELL_CAST_OK &&
            priest.GetQuestObjectiveData(Quest, Alora) == 1, "A completed quest admitted a repeated resurrection");
        Require(alora->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH), "A personal resurrection changed the shared corpse");
        priest.GetPhaseMgr().Recalculate();
        Creature* receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, LivingAlora, LivingAloraSpawn));
        Require(receiver && priest.InSamePhase(receiver) && receiver->hasInvolvedQuest(Quest) && receiver->hasQuest(Followup),
            "The completed quest did not expose the real living Alora with the native relations");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = Quest;
        reward.QuestGiverGUID = receiver->GetGUID();
        session.HandleQuestGiverChooseReward(reward);
        Require(priest.GetQuestStatus(Quest) == QUEST_STATUS_REWARDED &&
            priest.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Followup), false),
            "The living Alora could not give the reward or unlock 41993");
    }
    priest.RemoveActiveQuest(Quest);
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the old Executioner death bypasses Resurrection, race " :
        "PASS native Executioner kill, Resurrection, living Alora reward and the next quest, race ") << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(375273,375274,375276)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
            "WHERE source_type=0 AND entryorguid IN(105641,105649)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text "
            "WHERE CreatureID IN(105641,105649,105684)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions "
            "WHERE zoneId=7543 AND entry IN(4,5)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId=23 AND SourceGroup=7543 AND SourceEntry IN(4,5)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
            "WHERE id=105684 AND quest=41993");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
            "WHERE id=105684 AND quest=41967");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        sObjectMgr->LoadPhaseDefinitions();
        sConditionMgr->LoadConditions();
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sQuestDataStore->LoadGameObjectForQuests();
        (LootTemplates_Reference.*Access(AloraLootTableTag{}))();
        (LootTemplates_Creature.*Access(AloraLootTableTag{}))();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sCreatureTextMgr->LoadCreatureTexts();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, LivingAloraSpawn + 1);
        std::unordered_map<uint32, std::vector<uint32>> maps{{BrokenIsles, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("BOROS_BASELINE") != nullptr;
        CheckResurrection(RACE_HUMAN, baseline);
        CheckResurrection(RACE_UNDEAD_PLAYER, baseline);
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
