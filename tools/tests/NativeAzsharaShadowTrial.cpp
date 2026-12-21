#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "AchievementMgr.h"
#include "GameObjectPackets.h"
#include "SmartScriptMgr.h"
#include "SpellAuras.h"
#include "MotionMaster.h"
#include "TemporarySummon.h"

void AddSC_azshara();

namespace
{
constexpr uint32 ShadowArea = 4800, Trial = 24479, Credit = 36345;
constexpr uint32 Achievement = 5547, CriterionTree = 18642;
constexpr uint32 Crystal = 201597, CrystalSpawn = 25663459, Rune = 195661, FirstRune = 25663664;
constexpr uint32 Soul = 35913, Pursuit = 69863, Bait = 69862, SummonSoul = 68233;
constexpr uint32 Xylem = 36337, ReceiverSpawn = 146771179;

class ShadowPet : public LootPet
{
public:
    ShadowPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

uint8 BaitStacks(Player& player)
{
    auto const* aura = player.GetAura(Bait, player.GetGUID());
    return aura ? aura->GetStackAmount() : 0;
}

uint64 CleanCaptures(Player& player)
{
    auto const* progress = player.GetAchievementMgr()->GetCriteriaProgressMap();
    auto const found = progress->find(CriterionTree);
    return found == progress->end() ? 0 : found->second.Counter;
}

bool HasShadowMedal(Player& player)
{
    return player.GetAchievementMgr()->HasAchieved(Achievement, player.GetGUIDLow());
}

Creature* FindSoul(LootPlayer& player)
{
    auto const* souls = player.GetSummonList(Soul);
    if (souls)
        for (auto const& guid : *souls)
            if (auto* soul = player.GetMap()->GetCreature(guid); soul && soul->IsAlive() && !soul->IsDespawn())
                return soul;
    return nullptr;
}

Creature* LaunchSoul(LootPlayer& player)
{
    for (uint32 step = 0; step < 100; ++step)
    {
        player.Unit::Update(100);
        if (auto* soul = FindSoul(player))
            return soul;
    }
    throw std::runtime_error("The periodic pursuit must launch the actual missile and publish a scoped soul after impact");
}

void PlaceSoul(Creature& soul, WorldObject const& target)
{
    auto* map = soul.GetMap();
    auto const& pos = target.GetPosition();
    map->LoadGrid(pos.GetPositionX(), pos.GetPositionY());
    map->CreatureRelocation(&soul, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 0.0f);
    map->MoveAllCreaturesInMoveList();
    soul.AI()->UpdateAI(100);
}

Quest const* LoadShadow(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=146771179 OR (map=1 AND areaId=4800 AND id=734363)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND areaId=4800 AND id IN(195661,201597,196409)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195661,201597,196409)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(35913,36337,734363)) OR (source_type=9 AND entryorguid=3633700) OR (source_type=1 AND entryorguid=201597)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(69862,69863)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)");
    if (migration)
    {
        for (auto const* name : {"creature", "creature_template", "gameobject_template", "quest_objectives", "smart_scripts", "spell_area", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Shadow migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Shadow migration must load");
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
    WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id NOT IN(68233,68242,68651,69862,69863,69872,69881,69883)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146771375);
    HashMapHolder<GameObject>::SetSize(25663702);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Trial);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ID == 267457 &&
        quest->GetObjectives()[0].ObjectID == Credit,
        "The original Shadow quest objective must load");
    return quest;
}

GameObject* SpawnShadowObject(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original Shadow placement must exist in the active data");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object, "The original Shadow gameobject must publish");
    return object;
}

void UseShadowObject(Player& player, GameObject const& object)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

void CheckShadow()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_SHADOW_BASELINE");
    auto const* quest = LoadShadow(std::getenv("LEGION_AZSHARA_SHADOW_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* receiver = Spawn(map, Xylem, ReceiverSpawn);
    Require(receiver, "The original Shadow receiver must publish");
    auto* crystal = SpawnShadowObject(map, Crystal, CrystalSpawn);
    auto* rune = SpawnShadowObject(map, Rune, FirstRune);
    LootPlayer quester(KeepSession(map, "Shadow quest participant"), map, 361447, receiver->GetPosition());
    PrepareVisitor(quester, RACE_GOBLIN);
    quester.SetLevel(22);
    quester.SetClass(CLASS_HUNTER);
    quester.GetSession()->SetServerControlledPlayer();
    quester.GetAchievementMgr()->CheckAllAchievementCriteria(&quester);
    quester.AddQuestAndCheckCompletion(quest, nullptr);
    if (!baseline)
    {
        quester.SetQuestObjectiveData(quest, &quest->GetObjectives()[0], 9);
        sScriptMgr->OnPlayerLogin(&quester);
        Require(quester.GetQuestStatus(Trial) == QUEST_STATUS_INCOMPLETE && !quester.GetQuestObjectiveData(Trial, Credit),
            "Login must discard the unfinished legacy wide-area kill count");
    }
    VisitMulgore(quester, *crystal);
    Require(quester.GetAreaId() == ShadowArea, "The original crystal must be in the actual Shadow trial");
    UseShadowObject(quester, *crystal);

    if (baseline)
    {
        Require(!rune->GetGOInfo()->trap.spell &&
            !quester.HasAura(Pursuit) && quest->GetObjectives()[0].Amount == 20,
            "Expected baseline: the legacy crystal starts no native pursuit and the actual traps have no consumption spell");
        std::cout << "EXPECTED COUNTERFACTUAL: the Shadow crystal starts no native pursuit and the rune has no spell" << std::endl;
        return;
    }
    if (quest->GetObjectives()[0].Amount != 1 || !quester.HasAura(Pursuit, quester.GetGUID()))
        std::cerr << "Crystal type=" << uint32(crystal->GetGoType()) << " script=" << crystal->GetGOInfo()->ScriptId
            << " distance=" << crystal->GetExactDist(&quester) << " LOS=" << crystal->IsWithinLOSInMap(&quester)
            << " visible=" << quester.canSeeOrDetect(crystal) << " contact=" << quester.CanContact()
            << " self mover=" << (quester.GetUnitBeingMoved() == &quester) << " flags=" << crystal->GetUInt32Value(GAMEOBJECT_FIELD_FLAGS)
            << " quest objective=" << quest->GetObjectives()[0].Amount << std::endl;
    Require(quest->GetObjectives()[0].Amount == 1 && quester.HasAura(Pursuit, quester.GetGUID()),
        "The original crystal must begin the actual pursuit and the quest must require one genuine trial completion");
    LootPlayer medalist(KeepSession(map, "Alliance Shadow medal participant"), map, 361448, receiver->GetPosition());
    PrepareVisitor(medalist, RACE_HUMAN);
    medalist.SetLevel(22);
    medalist.GetSession()->SetServerControlledPlayer();
    medalist.GetAchievementMgr()->CheckAllAchievementCriteria(&medalist);
    VisitMulgore(medalist, *crystal);
    UseShadowObject(medalist, *crystal);
    Require(medalist.HasAura(Pursuit), "The Alliance visitor can start the achievement without the Horde quest");
    Creature* soul = LaunchSoul(quester);
    Creature* otherSoul = LaunchSoul(medalist);
    Require(soul != otherSoul && soul->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSoul &&
        quester.canSeeOrDetect(soul) && !medalist.canSeeOrDetect(soul) &&
        medalist.canSeeOrDetect(otherSoul) && !quester.canSeeOrDetect(otherSoul),
        "The authored summons must be personal to their respective starters");
    Position const origin = soul->GetPosition();
    for (uint32 step = 0; step < 20 && soul->GetExactDist(&origin) < 1.0f; ++step)
    {
        soul->Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(soul->GetExactDist(&origin) >= 1.0f && soul->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE &&
        !soul->getVictim(), "The soul must move toward its owner through the native movement generator without attacking");
    auto* lureRune = SpawnShadowObject(map, Rune, 25663694);
    Position beyondRune = lureRune->GetPosition();
    float const heading = origin.GetAngle(beyondRune);
    beyondRune.m_positionX += 3.5f * std::cos(heading);
    beyondRune.m_positionY += 3.5f * std::sin(heading);
    Move(quester, beyondRune);
    for (uint32 step = 0; step < 100 && soul->IsAlive(); ++step)
    {
        soul->Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(!soul->IsAlive() && BaitStacks(quester) == 1 && CleanCaptures(quester) == 1 && !BaitStacks(medalist) &&
        !quester.GetQuestObjectiveData(Trial, Credit), "Luring a soul across an original rune must award only its owner one bait stack");
    VisitMulgore(quester, *crystal);
    soul->AI()->UpdateAI(100);
    Require(BaitStacks(quester) == 1 && CleanCaptures(quester) == 1, "A used soul must never give a second capture");

    ShadowPet pet(quester, map);
    auto* guardian = map.SummonCreature(299, quester.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 60000, &quester);
    Require(guardian && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &quester,
        "The test guardian must resolve the actual player owner");
    for (Unit* finisher : std::array<Unit*, 3>{&quester, &pet, guardian})
    {
        auto* victim = LaunchSoul(quester);
        finisher->Kill(victim, false);
        Require(!victim->IsAlive() && BaitStacks(quester) == 1 && CleanCaptures(quester) == 1 && !BaitStacks(medalist),
            "Normal player, pet and guardian deaths must give no rune credit");
    }
    uint64 const healthBefore = quester.GetHealth();
    rune->CastSpell(&quester, 68242);
    Require(quester.IsAlive() && quester.GetHealth() == healthBefore, "A rune cannot consume the player or a nearby bystander");

    PlaceSoul(*LaunchSoul(quester), *rune);
    Require(BaitStacks(quester) == 2 && CleanCaptures(quester) == 2, "Two captures must establish two bait charges");
    auto* contact = LaunchSoul(quester);
    PlaceSoul(*contact, quester);
    Require(contact->IsDespawn(), "A soul that reaches its owner must withdraw");
    contact->AI()->UpdateAI(100);
    Require(BaitStacks(quester) == 1 && !CleanCaptures(quester) && !BaitStacks(medalist),
        "Owner contact away from a rune must consume one stack and clear the owner's clean streak");

    auto* cancelled = LaunchSoul(quester);
    Abandon(quester, Trial);
    PlaceSoul(*cancelled, *rune);
    quester.Unit::Update(5000);
    Require(!quester.HasAura(Pursuit) && !FindSoul(quester) && !BaitStacks(quester) && FindSoul(medalist) == otherSoul,
        "Abandonment must cancel the private attempt and leave the other player's soul active");
    medalist.UpdateZone(16, 4801);
    Require(!medalist.HasAura(Pursuit) && !FindSoul(medalist), "Leaving Shadow must stop the independent pursuit and remove its soul");
    VisitMulgore(medalist, *crystal);
    UseShadowObject(medalist, *crystal);
    quester.AddQuestAndCheckCompletion(quest, nullptr);
    UseShadowObject(quester, *crystal);
    Require(quester.HasAura(Pursuit), "The same crystal must admit the reaccepted quest");

    for (uint32 capture = 1; capture <= 20; ++capture)
    {
        PlaceSoul(*LaunchSoul(quester), *rune);
        Require(BaitStacks(quester) == capture && CleanCaptures(quester) == capture &&
            quester.GetQuestObjectiveData(Trial, Credit) == (capture == 20 ? 1 : 0),
            "Twenty real rune captures must deliver the native quest credit exactly once");
        PlaceSoul(*LaunchSoul(medalist), *rune);
        Require(BaitStacks(medalist) == capture && CleanCaptures(medalist) == capture && medalist.GetQuestStatus(Trial) == QUEST_STATUS_NONE,
            "The Alliance visitor must advance only their own streak and remain outside the Horde quest");
    }
    Require(HasShadowMedal(quester) && HasShadowMedal(medalist) && quester.GetQuestStatus(Trial) == QUEST_STATUS_COMPLETE &&
        !quester.HasAura(Pursuit) && !medalist.HasAura(Pursuit), "Finishing must award each medal and end both completed pursuits");
    sScriptMgr->OnPlayerLogin(&quester);
    Require(quester.GetQuestStatus(Trial) == QUEST_STATUS_COMPLETE && quester.GetQuestObjectiveData(Trial, Credit) == 1,
        "Login must preserve a completed trial and its objective");
    VisitMulgore(quester, *receiver);
    Reward(quester, *receiver, Trial);
    Require(quester.GetQuestRewardStatus(Trial) && HasShadowMedal(quester), "Xylem must grant the native quest reward");
    std::cout << "PASS Shadow crystal, scoped Weeping Souls, native rune, streak and quest reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShadow, false); }
