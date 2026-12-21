#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "AchievementMgr.h"
#include "GameObjectPackets.h"
#include "SmartScriptMgr.h"
#include "SpellAuras.h"
#include <chrono>
#include <thread>

void AddSC_azshara();

namespace
{
constexpr uint32 FrostArea = 5333, Trial = 24478, Credit = 35076;
constexpr uint32 Achievement = 5546, CriterionTree = 18395;
constexpr uint32 Orb = 195651, Rune = 195345, Essence = 68189, Frostburn = 66731;
constexpr uint32 FrostburnAura = 66748, SummonBurst = 66746;
constexpr uint32 FrostEye = 35064, FirstEye = 770420, Xylem = 36336, ReceiverSpawn = 6770414;
constexpr uint32 Orbs[] = {663034,663035,663036,663037,663038,663039,663040,663041,663042,663043,663044,
    663045,663046,663047,663048,663049,663050,663051,663052,25663045,25663046,25663047};

Quest const* LoadFrost(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(770420,770421,770422,6770414)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND areaId=5333 AND id IN(195345,195651,196406)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195345,195651,196406)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(35064,35076,36336)) OR (source_type=9 AND entryorguid=3506400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=68189");
    if (migration)
    {
        for (auto const* name : {"creature_template", "gameobject", "gameobject_template", "spell_area", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Frost migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Frost migration must load");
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
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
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
    WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id NOT IN(66731,66743,68189,69888)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 6770500);
    HashMapHolder<GameObject>::SetSize(25663049);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Trial);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ID == 267612 &&
        quest->GetObjectives()[0].ObjectID == Credit && quest->GetObjectives()[0].Amount == 20,
        "The original twenty-orb quest objective must load");
    return quest;
}

GameObject* SpawnFrostObject(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original Frost placement must exist in the active data");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object, "The original Frost gameobject must publish");
    return object;
}

uint64 CleanEssences(Player& player)
{
    auto const* progress = player.GetAchievementMgr()->GetCriteriaProgressMap();
    auto const found = progress->find(CriterionTree);
    return found == progress->end() ? 0 : found->second.Counter;
}

uint8 EssenceStacks(Player& player)
{
    auto const* aura = player.GetAura(Essence, player.GetGUID());
    return aura ? aura->GetStackAmount() : 0;
}

bool HasMedal(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(Achievement, player.GetGUIDLow());
}

void CheckFrost()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_FROST_BASELINE");
    auto const* quest = LoadFrost(std::getenv("LEGION_AZSHARA_FROST_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* receiver = Spawn(map, Xylem, ReceiverSpawn);
    auto* eye = Spawn(map, FrostEye, FirstEye);
    Require(receiver && eye, "The original Frost receiver and Eye must publish");
    auto* firstOrb = SpawnFrostObject(map, Orb, Orbs[0]);
    auto* rune = SpawnFrostObject(map, Rune, 663053);
    LootPlayer quester(KeepSession(map, "Frost quest participant"), map, 361447, receiver->GetPosition());
    PrepareVisitor(quester, RACE_GOBLIN);
    quester.SetLevel(22);
    quester.SetClass(CLASS_HUNTER);
    quester.SetMaxHealth(100000);
    quester.SetHealth(100000);
    quester.GetSession()->SetServerControlledPlayer();
    quester.GetAchievementMgr()->CheckAllAchievementCriteria(&quester);
    quester.AddQuestAndCheckCompletion(quest, nullptr);
    if (!baseline)
        quester.SetQuestObjectiveData(quest, &quest->GetObjectives()[0], 9);
    auto approach = [&](LootPlayer& player, GameObject& object)
    {
        VisitMulgore(player, object);
        Require(player.GetAreaId() == FrostArea, "The participant must be in the actual Frost area");
        object.Update(6000);
        object.Update(6000);
    };

    approach(quester, *firstOrb);
    if (baseline)
    {
        Require(firstOrb->GetGOInfo()->trap.spell != Essence && rune->GetGOInfo()->trap.spell != SummonBurst &&
            !EssenceStacks(quester) && !quester.GetQuestObjectiveData(Trial, Credit) && !CleanEssences(quester) &&
            !eye->HasAura(FrostburnAura), "Expected baseline: proximity does not award the missing native essence and Frostburn is absent");
        std::cout << "EXPECTED COUNTERFACTUAL: the Ice Essence and Rune templates use foreign spells and the Eye lacks Frostburn" << std::endl;
        return;
    }

    if (EssenceStacks(quester) != 1 || quester.GetQuestObjectiveData(Trial, Credit) != 1 || CleanEssences(quester) != 1)
    {
        std::list<Player*> nearby;
        firstOrb->GetPlayerListInGrid(nearby, 2.0f);
        std::cerr << "Orb " << firstOrb->GetGOInfo()->ScriptId << " state=" << uint32(firstOrb->getLootState())
            << " distance=" << firstOrb->GetExactDist(&quester) << " LOS=" << firstOrb->IsWithinLOSInMap(&quester)
            << " visible=" << quester.canSeeOrDetect(firstOrb) << " contact=" << quester.CanContact()
            << " players=" << nearby.size() << " aura=" << uint32(EssenceStacks(quester))
            << " objective=" << quester.GetQuestObjectiveData(Trial, Credit) << " medal=" << CleanEssences(quester) << std::endl;
    }
    Require(EssenceStacks(quester) == 1 && quester.GetQuestObjectiveData(Trial, Credit) == 1 && CleanEssences(quester) == 1,
        "The actual first orb must grant an aura, native quest credit and a clean achievement hit");
    LootPlayer medalist(KeepSession(map, "Alliance Frost medal participant"), map, 361448, receiver->GetPosition());
    PrepareVisitor(medalist, RACE_HUMAN);
    medalist.SetLevel(22);
    medalist.SetMaxHealth(100000);
    medalist.SetHealth(100000);
    medalist.GetSession()->SetServerControlledPlayer();
    medalist.GetAchievementMgr()->CheckAllAchievementCriteria(&medalist);
    VisitMulgore(quester, *receiver);
    approach(medalist, *firstOrb);
    Require(!firstOrb->isSpawned() && !EssenceStacks(medalist), "The shared orb must be absent between actual pickups");
    auto const due = firstOrb->GetRespawnTime();
    Require(due > GameTime::GetGameTime() && due <= GameTime::GetGameTime() + 8, "The original orb must schedule its eight-second return");
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(11);
    while (!EssenceStacks(medalist) && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        firstOrb->Update(6000);
    }
    Require(EssenceStacks(medalist) == 1 && CleanEssences(medalist) == 1 && medalist.GetQuestStatus(Trial) == QUEST_STATUS_NONE,
        "The same orb must naturally respawn for the independent Alliance participant");

    auto* secondOrb = SpawnFrostObject(map, Orb, Orbs[1]);
    Abandon(quester, Trial);
    quester.AddQuestAndCheckCompletion(quest, nullptr);
    approach(quester, *secondOrb);
    Require(EssenceStacks(quester) == 1 && quester.GetQuestObjectiveData(Trial, Credit) == 1 && CleanEssences(quester) == 1,
        "A previous aura stack must not carry a quest attempt through abandonment and reacceptance");
    secondOrb->Respawn();
    approach(quester, *secondOrb);
    Require(EssenceStacks(quester) == 2 && quester.GetQuestObjectiveData(Trial, Credit) == 2 && CleanEssences(quester) == 2,
        "The second native orb must add exactly one stack and both applicable counters");
    eye->SetOrientation(0.0f);
    Move(quester, eye->GetNearPosition(7.0f, 0.0f));
    Move(medalist, eye->GetNearPosition(7.0f, 3.141593f));
    uint64 const healthBefore = quester.GetHealth();
    uint64 const allyHealth = medalist.GetHealth();
    eye->AI()->UpdateAI(100);
    Require(eye->HasAura(FrostburnAura), "The real Eye must start the native Frostburn periodic aura");
    eye->Unit::Update(500);
    if (quester.GetHealth() >= healthBefore || EssenceStacks(quester) != 1)
        std::cerr << "Eye health=" << quester.GetHealth() << "/" << healthBefore << " quest stacks=" << uint32(EssenceStacks(quester))
            << " quest=" << quester.GetQuestObjectiveData(Trial, Credit) << " medal=" << CleanEssences(quester)
            << " target distance=" << eye->GetExactDist(&quester) << " LOS=" << eye->IsWithinLOSInMap(&quester) << std::endl;
    Require(quester.GetHealth() < healthBefore && EssenceStacks(quester) == 1 &&
        quester.GetQuestObjectiveData(Trial, Credit) == 1 && !CleanEssences(quester),
        "Actual Frostburn must hurt, remove one quest stack and reset the unfinished clean achievement");
    Require(medalist.GetHealth() == allyHealth && EssenceStacks(medalist) == 1 && CleanEssences(medalist) == 1,
        "The nearby independent player behind the Eye must remain outside its cone");
    for (uint32 spawn : {770421u, 770422u})
    {
        auto* otherEye = Spawn(map, FrostEye, spawn);
        Require(otherEye, "All three placed Eyes must load");
        float const heading = otherEye->GetOrientation();
        otherEye->AI()->UpdateAI(200);
        Require(otherEye->HasAura(FrostburnAura) && otherEye->GetOrientation() != heading,
            "Each original Eye must activate and rotate its own cone");
    }
    medalist.UpdateZone(16, 4801);
    Require(!EssenceStacks(medalist) && !CleanEssences(medalist), "Leaving Frost must clear the unfinished orb streak");
    VisitMulgore(medalist, *receiver);

    approach(quester, *rune);
    Require(quester.GetKnockBackTime() && !medalist.GetKnockBackTime() && EssenceStacks(quester) == 1,
        "The original rune must launch only its user through the native Frost Burst without granting an orb");

    for (uint32 step = 0; step < 20; ++step)
    {
        auto* orb = SpawnFrostObject(map, Orb, Orbs[step + 2]);
        approach(quester, *orb);
        Require(EssenceStacks(quester) == std::min(step + 2, 20u) && CleanEssences(quester) == step + 1,
            "Each remaining placement must add exactly one clean native hit, even at the aura cap");
        Require(quester.GetQuestStatus(Trial) == (step >= 18 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE) &&
            HasMedal(quester) == (step == 19), "Quest stacks and the clean achievement must reach their own milestones");
    }

    VisitMulgore(quester, *receiver);
    Reward(quester, *receiver, Trial);
    Require(quester.GetQuestRewardStatus(Trial) && HasMedal(quester), "The original Frost receiver must grant the real reward and preserve the medal");

    for (uint32 step = 0; step < 20; ++step)
    {
        auto* orb = SpawnFrostObject(map, Orb, Orbs[step]);
        orb->Respawn();
        approach(medalist, *orb);
        Require(CleanEssences(medalist) == step + 1 && medalist.GetQuestStatus(Trial) == QUEST_STATUS_NONE,
            "A second faction must be able to complete a separate clean challenge without quest admission");
    }
    Require(HasMedal(medalist), "The Alliance participant must earn the native achievement");
    std::cout << "PASS Frost orb proximity, native streak, hazards and quest reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFrost, false); }
