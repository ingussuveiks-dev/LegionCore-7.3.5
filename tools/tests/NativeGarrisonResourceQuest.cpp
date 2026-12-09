#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "GameTime.h"

void AddSC_garrison_general();

struct ResourceGarrisonTag { using Type = Garrison* Player::*; friend Type Access(ResourceGarrisonTag); };
template struct FixtureAccess<ResourceGarrisonTag, &Player::_garrison>;

namespace
{
constexpr uint32 QuestId = 34844, Establishment = 34378, Receiver = 78466, CacheSpell = 173847;
constexpr uint32 Resource = CURRENCY_TYPE_GARRISON_RESOURCES;
constexpr uint64 GazloweSpawn = 344918;

class ResourceGarrison final : public Garrison
{
public:
    explicit ResourceGarrison(Player& owner) : Garrison(&owner) { }

    void SetCacheQuantity(uint32 count)
    {
        _lastResTaken = GameTime::GetGameTime() - count * 10 * MINUTE;
    }
};

void LoadResourceQuest()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34378,34822,34823,34824,34844,34461)");
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=344918");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34378,34844,34461)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34844");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=173847");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=34844");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    if (!std::getenv("GARRISON_RESOURCES_BASELINE"))
        sConditionMgr->LoadConditions();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1152, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TakeCacheResources(LootPlayer& player, ResourceGarrison& estate, uint32 count)
{
    estate.SetCacheQuantity(count);
    auto const previous = player.GetCurrency(Resource);
    Require(estate.GetResNumber() == count && player.CastSpell(&player, CacheSpell, true) == SPELL_CAST_OK,
        "The original cache reward spell did not cast");
    Tick(player, 200);
    Require(player.GetCurrency(Resource) == previous + count && !estate.GetResNumber(),
        "The original garrison cache did not store its resources or did not reset");
}

void CheckResourceQuest()
{
    LoadResourceQuest();
    bool const baseline = std::getenv("GARRISON_RESOURCES_BASELINE");
    uint32 const playerId = 348441;
    MapInstanced parent(1152, 0);
    GarrisonMap home(1152, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Garrison resource owner"), home, playerId, SpawnPoint(GazloweSpawn));
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(91);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};

    auto& gazlowe = FindActor(player, Receiver, GazloweSpawn);
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* objective = sQuestObjectiveStore.LookupEntry(273093);
    std::cout << "DATA 26972 objective " << bool(objective) << ' ' << (objective ? objective->QuestID : 0) << ' '
              << (objective ? +objective->Type : 0) << ' ' << (objective ? objective->ObjectID : 0) << ' '
              << (objective ? objective->Amount : 0) << '\n';
    Require(quest->GetObjectives().size() == 1 && quest->NextQuestIdChain == 34461, "The original Build Your Barracks link changed");
    auto const& stored = quest->GetObjectives().front();
    Require(stored.ID == 273093 && stored.Type == QUEST_OBJECTIVE_OBTAIN_CURRENCY && stored.ObjectID == Resource && stored.Amount == 50,
        "The original resource objective changed");
    TakeCacheResources(player, estate, 50);
    Accept(player, gazlowe, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Gazlowe accepted the quest before the garrison was established");
    player.SetRewardedQuest(Establishment);
    if (baseline)
    {
        Require(!gazlowe.hasQuest(QuestId), "Gazlowe unexpectedly offered the original broken quest");
        player.AddQuestAndCheckCompletion(quest, &gazlowe);
    }
    else
    {
        for (auto const milestone : {34822u, 34824u, 34823u})
        {
            Accept(player, gazlowe, QuestId);
            Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Gazlowe accepted the quest before all three introductory rewards");
            player.SetRewardedQuest(milestone);
        }
        Accept(player, gazlowe, QuestId);
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Resource),
        "Existing garrison resources counted at quest acceptance");

    TakeCacheResources(player, estate, 49);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(QuestId, Resource), "The original cache unexpectedly counted for the quest");
        std::cout << "EXPECTED COUNTERFACTUAL: the real Gazlowe lacked the offer and the cache did not advance an accepted quest\n";
        return;
    }
    Require(player.GetQuestObjectiveData(QuestId, Resource) == 49 && !player.CanRewardQuest(quest, false),
        "49 new resources should be short of the reward");
    player.ModifyCurrency(Resource, -80);
    player.ModifyCurrency(Resource, 3, false, false, true, true, false, true);
    Require(player.GetQuestObjectiveData(QuestId, Resource) == 49, "Spending or refunding resources changed credit for new resources");
    TakeCacheResources(player, estate, 1);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Resource) == 50,
        "The 50th actual resource did not complete the quest");
    uint32 const before = player.GetCurrency(Resource);
    Reward(player, gazlowe, QuestId);
    Reward(player, gazlowe, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetCurrency(Resource) == before + quest->RewardCurrencyCount[0],
        "Gazlowe did not reward exactly once without spending the actual resources");
    std::cout << "PASS Gazlowe offer and admission, original cache, exactly 50 new resources, native turn-in and Barracks successor\n";
}
}

#ifndef GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckResourceQuest, false); }
#endif
