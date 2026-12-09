#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#undef DataHeader
#include "../../src/server/scripts/Draenor/Auchindoun/auchindoun.hpp"
#include "GameObjectPackets.h"
#include "DisableMgr.h"
#include "LootMgr.h"

void AddSC_instance_auchindoun();
void AddSC_boss_azzakel();
void AddSC_boss_teronogor();

struct SoulTransportLootTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(SoulTransportLootTag);
};
template struct FixtureAccess<SoulTransportLootTag, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 MapId = 1182;
constexpr std::array<uint32, 4> TransportSpawns{25680017, 25680019, 25680020, 25680004};
constexpr std::array<uint32, 3> WarlockSpawns{146900166, 146900169, 146900170};
constexpr std::array<uint32, 3> WarlockData{DataDurag, DataGulkosh, DataGromtash};

class SoulTransportPlayer : public NativePlayer
{
public:
    SoulTransportPlayer(WorldSession& session, InstanceMap& map, uint64 guid) :
        NativePlayer(&session, map, guid, Position{1911.50f, 2722.52f, 30.799f, 4.42822f})
    {
        SetLevel(100);
        SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(getLevel()));
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            SetFloatValue(field, 1.f);
        session.SetMap(&map);
    }

    ~SoulTransportPlayer()
    {
        DestroyItemCount(118620, GetItemCount(118620), true);
        UnbindInstance(MapId, GetMap()->GetDifficultyID(), true);
        GetMapRef().unlink();
        GetSession()->SetPlayer(nullptr);
    }
};

void At(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

Creature& LoadCreature(InstanceMap& map, uint32 spawn, uint32 data)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "Expected an actual Auchindoun creature placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(map.GetInstanceScript()->GetGuidData(data));
    Require(actor && actor->GetDBTableGUIDLow() == spawn, "Auchindoun creature did not publish from its DB spawn");
    return *actor;
}

GameObject& LoadTransport(SoulTransportPlayer& player, uint32 index)
{
    auto const* placement = sObjectMgr->GetGOData(TransportSpawns[index]);
    Require(placement && placement->mapid == player.GetMapId(), "Expected an actual Soul Transport placement");
    At(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    std::list<GameObject*> objects;
    player.GetGameObjectListWithEntryInGrid(objects, placement->id, 3.f);
    Require(objects.size() == 1 && objects.front()->GetDBTableGUIDLow() == TransportSpawns[index], "Soul Transport did not publish");
    return *objects.front();
}

void CheckLock(GameObject const& object, bool unlocked)
{
    Require(object.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) != unlocked,
        unlocked ? "Azzakel or the platform kill did not make its transporter selectable" : "A transporter could be selected before its prerequisite");
}

void Kill(Player& player, Creature& enemy)
{
    At(player, enemy.GetPosition());
    Require(enemy.IsAlive() && player.InSamePhase(&enemy) && enemy.IsAIEnabled, "An actual combat actor is unavailable");
    player.DealDamage(&enemy, enemy.GetHealth());
    Require(!enemy.IsAlive(), "The real final blow did not kill the actor");
}

void Click(Player& player, GameObject& source)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = source.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckChain(Difficulty difficulty)
{
    uint32 const instanceId = 9905120 + 2 * uint32(difficulty);
    uint32 const questId = difficulty == DIFFICULTY_HEROIC ? 37154 : 37233;
    std::string checkpoint;
    {
        MapInstanced parent(MapId, 300);
        InstanceMap map(MapId, 300, instanceId, difficulty, &parent);
        auto* save = sInstanceSaveMgr->AddInstanceSave(MapId, instanceId, difficulty, 0, "", 0, true, true);
        Require(save, "Could not start isolated Auchindoun save");
        map.CreateInstanceData(save);
        auto* instance = map.GetInstanceScript();
        Require(instance, "Auchindoun instance script is missing");
        WorldSession session(0, "Auchindoun native transport", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        SoulTransportPlayer player(session, map, 2456130 + uint32(difficulty));
        auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
        Require(quest, "The active Leonid quest is missing");
        player.AddQuest(quest, nullptr);
        Require(player.AddItem(118620, 1), "Could not load the objective item from the earlier dungeon checkpoint");

        GameObject& first = LoadTransport(player, 0);
        CheckLock(first, false);
        Click(player, first);
        Require(!player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL), "The transporter accepted a packet before Azzakel");
        Creature& controller = LoadCreature(map, 146900157, DataTriggerAzzakelController);
        auto* azzakel = controller.SummonCreature(BossAzaakel, controller.GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
        Require(azzakel && azzakel->GetGUID() == instance->GetGuidData(DataBossAzzakael), "Azzakel did not publish through the encounter controller");
        Kill(player, *azzakel);
        Require(instance->GetBossState(DataBossAzzakael) == DONE, "Azzakel's real death did not update the encounter");
        CheckLock(first, true);
        Require(sObjectMgr->GetScriptName(first.GetScriptId()) == "auchindoun_teronogor_gameobject_soul_transporter_01",
            "The outbound GO does not use its native script binding");

        for (uint32 index = 0; index < WarlockSpawns.size(); ++index)
        {
            GameObject& gate = LoadTransport(player, index + 1);
            CheckLock(gate, false);
            Click(player, gate);
            Require(!player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL), "A later transporter accepted an early packet");
            Kill(player, LoadCreature(map, WarlockSpawns[index], WarlockData[index]));
            CheckLock(gate, true);
            Require(!player.GetQuestObjectiveData(questId, BossTeronogor), "A platform kill awarded the final boss objective");
        }

        checkpoint = save->GetData();
        if (std::getenv("AUCHINDOUN_CHECK_CREDIT"))
        {
            Kill(player, LoadCreature(map, 146900174, DataBossTeronogor));
            for (unsigned tick = 0; tick < 5; ++tick)
                player.Unit::Update(50);
            Require(instance->GetBossState(DataBossTeronogor) == DONE && player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE &&
                player.GetQuestObjectiveData(questId, BossTeronogor) == 1, "The real Teron'gor death failed to award the objective exactly once");
            std::cout << "PASS real Teron'gor death credited quest " << questId << " exactly once\n";
        }
    }

    MapInstanced parent(MapId, 300);
    InstanceMap reloaded(MapId, 300, instanceId + 1, difficulty, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(MapId, instanceId + 1, difficulty, 0, checkpoint, 0, true, true);
    Require(save, "Could not reload the isolated Auchindoun checkpoint");
    reloaded.CreateInstanceData(save);
    WorldSession session(0, "Auchindoun native reload", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    SoulTransportPlayer player(session, reloaded, 2456160 + uint32(difficulty));
    for (uint32 index = 0; index < TransportSpawns.size(); ++index)
        CheckLock(LoadTransport(player, index), true);

    std::cout << "PASS real Azzakel and platform deaths unlock all four gates and retain the saved checkpoint, mode "
        << uint32(difficulty) << '\n';
}

void LoadFixture()
{
    auto const schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Expected an isolated character schema");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_auchindoun();
    AddSC_boss_azzakel();
    AddSC_boss_teronogor();
    sScriptMgr->SwapScriptContext(true);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=146900157 OR guid BETWEEN 146900165 AND 146900174");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1182 AND (id BETWEEN 231736 AND 231741 OR id=230400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(75927,77734,77889,77890,78437)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    DisableMgr::LoadDisables();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    Require((LootTemplates_Creature.*Access(SoulTransportLootTag{}))() > 0, "The original encounter loot did not load");
    sCreatureTextMgr->LoadCreatureTexts();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        LoadFixture();
        for (auto difficulty : {DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC_DUNGEON})
            CheckChain(difficulty);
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
