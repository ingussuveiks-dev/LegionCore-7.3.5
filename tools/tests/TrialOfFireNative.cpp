#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "AchievementMgr.h"
#include "SpellAuras.h"

void AddSC_azshara();

namespace
{
constexpr uint32 QuestId = 14300, TrialArea = 4799, Credit = 34773;
constexpr uint32 Achievement = 5448, CriterionTree = 15063;
constexpr uint32 Controller = 146770988, Warning = 66189, Dancing = 66212;
constexpr uint32 Spawns[] = {146770976, 146770977, 146770984, 146770985, 146770986, 146770987, Controller,
    146770989, 146770990, 146770991, 146770992, 146770993, 146770994};

Quest const* LoadTrial(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE (id=34774 AND areaId=4799) OR guid=146770413");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25663251");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=196410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(66190,71233)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data SELECT * FROM legion_world.achievement_criteria_data WHERE criteria_id=15641");
    if (migration)
    {
        auto result = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Fire migration requires a shadow table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Fire migration must load");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14);
    LoadMulgoreActors();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadRewardLocales();
    sAchievementMgr->LoadCompletedAchievements();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara();
    sScriptMgr->SwapScriptContext(true);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id NOT IN(66190,66212,66222)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146770995);
    HashMapHolder<GameObject>::SetSize(25663255);
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ID == 266688 &&
        quest->GetObjectives()[0].ObjectID == Credit && quest->GetObjectives()[0].Amount == 10, "The original ten-burst objective must load");
    return quest;
}

uint64 ConsecutiveWaves(Player& player)
{
    auto const* progress = player.GetAchievementMgr()->GetCriteriaProgressMap();
    auto const found = progress->find(CriterionTree);
    return found == progress->end() ? 0 : found->second.Counter;
}

bool HasMedal(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(Achievement, player.GetGUIDLow());
}

void CheckTrial()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_FIRE_BASELINE");
    auto const* quest = LoadTrial(std::getenv("LEGION_AZSHARA_FIRE_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* receiver = Spawn(map, 36335, 146770413);
    Require(receiver, "The original Fire receiver must publish");
    std::vector<Creature*> runes;
    for (uint32 guid : Spawns)
    {
        auto* rune = Spawn(map, 34774, guid);
        Require(rune && rune->IsAIEnabled, "Each original rune must load with its actual AI");
        runes.push_back(rune);
    }
    auto const controllerIt = std::ranges::find_if(runes, [](Creature const* rune)
    {
        return rune->GetDBTableGUIDLow() == Controller;
    });
    Require(controllerIt != runes.end(), "The original Fire controller must publish");
    Creature* controller = *controllerIt;

    LootPlayer quester(KeepSession(map, "Fire quest participant"), map, 361447, receiver->GetPosition());
    LootPlayer medalist(KeepSession(map, "Alliance Fire medal participant"), map, 361448, receiver->GetPosition());
    LootPlayer observer(KeepSession(map, "Fire observer"), map, 361449, receiver->GetPosition());
    auto prepare = [&](LootPlayer& player, uint8 race)
    {
        PrepareVisitor(player, race);
        player.SetLevel(22);
        player.SetMaxHealth(100000);
        player.SetHealth(100000);
        player.GetSession()->SetServerControlledPlayer();
        player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
        VisitMulgore(player, *receiver);
        Require(player.GetAreaId() == TrialArea, "The visitor must be in the actual Fire area");
    };
    prepare(quester, RACE_GOBLIN);
    quester.SetClass(CLASS_HUNTER);
    prepare(medalist, RACE_HUMAN);
    prepare(observer, RACE_GOBLIN);
    Position const arrival = observer.GetPosition();
    for (Creature* rune : runes)
        Require(observer.GetExactDist(rune) > 5.0f, "The observer must remain near the receiver outside the rune field");
    Require(observer.GetExactDist(controller) < 55.0f, "The observer must remain in the controller's actual search radius");

    quester.AddQuestAndCheckCompletion(quest, nullptr);
    quester.SetQuestObjectiveData(quest, &quest->GetObjectives()[0], 9);

    auto burst = [&](bool hitQuester = false, bool hitMedalist = false, bool medalistOutside = false)
    {
        controller->AI()->UpdateAI(2000);
        std::vector<Creature*> safe, flame;
        for (Creature* rune : runes)
            (rune->HasAura(Warning) ? flame : safe).push_back(rune);
        Require(safe.size() == 5 && flame.size() == 8, "Each wave must warn on eight original runes and leave five safe");
        auto const safeRune = std::ranges::find_if(safe, [&](Creature* rune)
        {
            return std::ranges::none_of(flame, [rune](Creature* warning) { return rune->GetExactDist(warning) <= 5.0f; });
        });
        Require(safeRune != safe.end(), "The wave must have an unambiguous safe position");
        Move(quester, (hitQuester ? flame.front() : *safeRune)->GetPosition());
        Move(medalist, medalistOutside ? arrival : (hitMedalist ? flame.front() : *safeRune)->GetPosition());
        uint64 const before = quester.GetHealth();
        controller->AI()->UpdateAI(4000);
        for (Creature* rune : runes)
        {
            rune->Unit::Update(100);
            rune->RemoveAurasDueToSpell(Warning);
        }
        Tick(quester, 100);
        Tick(medalist, 100);
        Require(!observer.HasAura(Dancing) && !ConsecutiveWaves(observer), "The nearby observer must receive no streak progress");
        if (hitQuester)
            Require(quester.GetHealth() < before || quester.HasAura(66190) || quester.HasAura(71233),
                "The actual Flame Strike must reach the dancer");
    };

    burst();
    Require(quester.GetQuestObjectiveData(QuestId, Credit) == 1, "The stale saved quest counter must restart from one");
    if (baseline)
    {
        Require(!medalist.HasAura(Dancing) && !ConsecutiveWaves(medalist) && !ConsecutiveWaves(quester),
            "Expected broken baseline: the quest-only wave misses both players' actual achievement criteria");
        std::cout << "EXPECTED COUNTERFACTUAL: manual Fire Dancing stacks advance only the active quest" << std::endl;
        return;
    }
    Require(ConsecutiveWaves(quester) == 1 && ConsecutiveWaves(medalist) == 1 && medalist.HasAura(Dancing),
        "The first native safe wave must count once for both the quest participant and the Alliance medalist");
    burst();
    Require(quester.GetQuestObjectiveData(QuestId, Credit) == 2 && ConsecutiveWaves(medalist) == 2,
        "Expected two consecutive native safe waves");
    burst(true);
    Require(!quester.HasAura(Dancing) && !quester.GetQuestObjectiveData(QuestId, Credit) && !ConsecutiveWaves(quester) &&
        ConsecutiveWaves(medalist) == 3, "The actual flame must reset only the struck player's unfinished counters");
    burst(false, true);
    Require(!medalist.HasAura(Dancing) && !ConsecutiveWaves(medalist), "A Flame Strike must interrupt the Alliance achievement too");
    Tick(quester, 12500);
    Require(!quester.GetQuestObjectiveData(QuestId, Credit) && !ConsecutiveWaves(quester), "Aura expiry must reset both unfinished streaks");

    burst();
    Abandon(quester, QuestId);
    quester.AddQuestAndCheckCompletion(quest, nullptr);
    burst(false, false, true);
    Require(quester.GetQuestObjectiveData(QuestId, Credit) == 1 && ConsecutiveWaves(quester) == 1 &&
        !medalist.HasAura(Dancing) && !ConsecutiveWaves(medalist),
        "Reaccepting must reset a stale attempt and leaving the rune field must interrupt an unfinished medal");
    burst(true, true);

    for (uint32 count = 1; count <= 10; ++count)
    {
        burst();
        auto* aura = quester.GetAura(Dancing, quester.GetGUID());
        Require(aura && aura->GetStackAmount() == count && quester.GetQuestObjectiveData(QuestId, Credit) == count,
            "Each safe wave must grant one original aura stack and quest credit");
        Require(ConsecutiveWaves(quester) == count && ConsecutiveWaves(medalist) == count &&
            HasMedal(quester) == (count == 10) && HasMedal(medalist) == (count == 10),
            "Only ten consecutive native spell hits may earn either player's achievement");
        Require(quester.GetQuestStatus(QuestId) == (count == 10 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE) &&
            medalist.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Achievement access must not grant the faction quest");
    }
    burst(true, true);
    Require(HasMedal(quester) && HasMedal(medalist) && quester.CanRewardQuest(quest, false) &&
        quester.GetQuestObjectiveData(QuestId, Credit) == 10, "A later flame must preserve the completed achievement and quest turn-in");
    VisitMulgore(quester, *receiver);
    Reward(quester, *receiver, QuestId);
    Require(quester.GetQuestRewardStatus(QuestId) && HasMedal(quester),
        "The original Fire receiver must grant the normal reward and preserve the medal");
    std::cout << "PASS Trial of Fire native quest and consecutive achievement" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTrial, false); }
