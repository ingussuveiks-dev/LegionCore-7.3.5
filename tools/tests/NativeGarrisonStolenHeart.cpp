#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"

void AddSC_garrison_stolen_heart();
void AddSC_frostwall_missing_grunt();

namespace
{
constexpr uint32 ThornForReward = 84268;
constexpr uint32 GorgorekHeart = 88646;

void LoadStolenHeart()
{
    LoadBarrensQuests(
#include "NativeGarrisonSmoke.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394018 AND 25394050 OR guid IN(261244,347859)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36161,36242,36162,36248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36161,36242,36162,36248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(36161,36162,36242,36248)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_frostwall_missing_grunt();
    AddSC_garrison_where_there_is_smoke();
    if (!std::getenv("STOLEN_HEART_BASELINE"))
        AddSC_garrison_stolen_heart();
    sScriptMgr->SwapScriptContext(true);
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1158, {}}, {1159, {}}, {1331, {}}, {1152, {}}, {1153, {}}, {1330, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckHeartRoute(Route const& route, uint64 azukaSpawn, uint64 thornSpawn, bool cancelFirst)
{
    MapInstanced parent(route.map, 0);
    InstanceMap map(route.map, 0, route.player, DIFFICULTY_NORMAL, &parent);
    Position const town = SpawnPoint(route.receiverSpawn);
    LootPlayer owner(KeepSession(map, "Garrison owner"), map, route.player, town);
    LootPlayer visitor(KeepSession(map, "Garrison visitor"), map, route.player + 20, town);
    struct DetachSessions
    {
        LootPlayer& owner;
        LootPlayer& visitor;
        ~DetachSessions()
        {
            owner.GetSession()->SetPlayer(nullptr);
            visitor.GetSession()->SetPlayer(nullptr);
        }
    } detach{owner, visitor};
    for (auto* player : {&owner, &visitor})
    {
        PrepareVisitor(*player, route.race);
        player->SetLevel(100);
    }
    bool const alliance = route.quest == LunarfallSmoke;
    uint32 const questId = alliance ? LunarfallHeart : FrostwallHeart;
    uint32 const azukaEntry = alliance ? 84356 : 84757;
    Quest const* quest = sQuestDataStore->GetQuestTemplate(questId);
    auto& starter = FindActor(owner, route.receiver, route.receiverSpawn);
    Require(!owner.CanTakeQuest(quest, false), "A Stolen Heart offered before the three guards");
    owner.SetRewardedQuest(route.quest);
    visitor.SetRewardedQuest(route.quest);
    Accept(owner, starter, questId);
    Require(owner.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "The original finale offer was unavailable");
    if (std::getenv("STOLEN_HEART_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(azukaSpawn), "The original finale unexpectedly spawned Azuka");
        std::cout << "EXPECTED COUNTERFACTUAL: A Stolen Heart offers but has no Azuka encounter\n";
        return;
    }

    Accept(visitor, starter, questId);
    Require(visitor.GetQuestStatus(questId) == QUEST_STATUS_NONE, "A visitor accepted another owner's finale");
    visitor.AddQuestAndCheckCompletion(quest, &starter);
    Position const battlefield = SpawnPoint(azukaSpawn);
    Move(owner, battlefield);
    Move(visitor, battlefield);
    auto& azuka = FindActor(owner, azukaEntry, azukaSpawn);
    Require(azuka.getLevel() == 100 && azuka.GetMaxHealth() > 5 && owner.canSeeOrDetect(&azuka) &&
        !visitor.canSeeOrDetect(&azuka), "Azuka was unscaled or visible to an active visitor");
    uint64 const fullHealth = azuka.GetHealth();
    visitor.DealDamage(&azuka, uint32(fullHealth));
    Require(azuka.GetHealth() == fullHealth && !azuka.IsValidAttackTarget(&visitor), "The visitor could influence Azuka's fight");
    azuka.AI()->MoveInLineOfSight_Safe(&owner);
    Require(azuka.getVictim() == &owner, "Azuka did not engage the owner");
    std::list<Creature*> hearts;
    owner.GetCreatureListWithEntryInGrid(hearts, GorgorekHeart, 10.f);
    Require(hearts.size() == 1 && owner.canSeeOrDetect(hearts.front()) && !visitor.canSeeOrDetect(hearts.front()),
        "Azuka's Heart spawned without private ownership");

    auto triggerRetreat = [&]
    {
        LootPet pet(owner, map);
        auto const hit = uint32(std::ceil((azuka.GetMaxHealth() + 1) * azuka.GetHealthMultiplierForTarget(&pet)));
        pet.DealDamage(&azuka, hit, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(azuka.IsAlive() && azuka.GetHealth() == azuka.CountPctFromMaxHealth(70) &&
            !owner.GetQuestObjectiveData(questId, azukaEntry), "The pet's burst killed Azuka or granted credit before escape");
        azuka.Unit::Update(20);
        Require(azuka.IsMounted() && !azuka.isInCombat(), "Azuka failed to mount and leave combat");
        azuka.AI()->MovementInform(POINT_MOTION_TYPE, 1);
        Require(!owner.GetQuestObjectiveData(questId, azukaEntry), "An interrupted movement was mistaken for a completed escape");
    };
    triggerRetreat();
    if (cancelFirst)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = owner.FindQuestSlot(questId);
        owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        azuka.AI()->UpdateAI(20);
        Require(!azuka.IsMounted() && !owner.GetQuestObjectiveData(questId, azukaEntry), "Abandoning left a mounted or rewarded attempt");
        Move(owner, town);
        Accept(owner, starter, questId);
        Require(owner.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "The owner could not retry the abandoned finale");
        azuka.GetMotionMaster()->Clear();
        map.CreatureRelocation(&azuka, battlefield.GetPositionX(), battlefield.GetPositionY(), battlefield.GetPositionZ(), battlefield.GetOrientation());
        Move(owner, battlefield);
        azuka.AI()->MoveInLineOfSight_Safe(&owner);
        triggerRetreat();
    }

    for (unsigned step = 0; step < 450 && owner.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE; ++step)
    {
        azuka.Unit::Update(20);
        azuka.AI()->UpdateAI(20);
    }
    Require(azuka.IsAlive() && owner.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE &&
        owner.GetQuestObjectiveData(questId, azukaEntry) == 1 && !visitor.GetQuestObjectiveData(questId, azukaEntry),
        "Azuka did not award her one real escape exclusively to the owner");
    Move(owner, town);
    auto& receiver = alliance ? FindActor(owner, ThornForReward, thornSpawn) : starter;
    if (alliance)
        Require(owner.canSeeOrDetect(&receiver) && !owner.canSeeOrDetect(&starter), "Thorn did not transition to the finale turn-in");
    Reward(owner, receiver, questId);
    Require(owner.GetQuestRewardStatus(questId), "Azuka's escaped outcome did not unlock the original reward");
}

void CheckStolenHeart()
{
    LoadStolenHeart();
    CheckHeartRoute(Routes[0], 25394042, 25394048, true);
    if (std::getenv("STOLEN_HEART_BASELINE"))
        return;
    CheckHeartRoute(Routes[1], 25394043, 25394049, false);
    CheckHeartRoute(Routes[2], 25394045, 0, false);
    CheckHeartRoute(Routes[3], 25394046, 0, false);
    std::cout << "PASS two faction finales with real scaled pet damage, interruption and retry, mounted departure, and original reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckStolenHeart, false);
}
