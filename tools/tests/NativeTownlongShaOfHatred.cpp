#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"
#include <fstream>

void AddSC_townlong_sha_of_hatred();

namespace
{
constexpr uint32 MapId = 870, QuestId = 30968, Taran = 62275, Sha = 62541, Taoshi = 62802, Door = 212322;
constexpr uint64 TaranSpawn = 11718811, ShaSpawn = 256928, DoorSpawn = 82257;
Position const TurnIn{1402.58f, 4423.08f, 86.52f, 1.4f};

bool LoadSha()
{
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11718811,256928)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(62275,62541,62802)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=82257",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=212322",
        "CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(62275,62541)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30968,30981,31656)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30968,30981,31656)"})
        WorldDatabase.DirectExecute(statement);

    auto* updatePath = std::getenv("LEGION_TOWNLONG_SHA_UPDATE");
    if (updatePath)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream update(updatePath);
            Require(bool(update), "Unreadable staged Sha update");
            for (std::string statement; std::getline(update, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30968,30981,31656)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    if (updatePath)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_townlong_sha_of_hatred();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadGameObjectTemplate();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    LoadLootTemplates_Creature();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 202612185);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    return updatePath != nullptr;
}

void PrepareFighter(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetRewardedQuest(30981);
}

Creature* FindTaoshi(LootPlayer& player)
{
    std::list<Creature*> receivers;
    player.GetCreatureListWithEntryInGrid(receivers, Taoshi, 35.f);
    for (auto* receiver : receivers)
        if (receiver->IsAlive() && player.canSeeOrDetect(receiver))
            return receiver;
    return nullptr;
}

void Route(uint8 race, bool migrated, bool recovery)
{
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto* taran = Spawn(map, Taran, TaranSpawn);
    auto* sha = Spawn(map, Sha, ShaSpawn);
    Require(taran && sha, "Taran and the native Sha spawn are required");
    LootPlayer fighter(KeepSession(map, "Sha fighter"), map, 3096800 + race, taran->GetPosition());
    LootPlayer visitor(KeepSession(map, "Sha visitor"), map, 3096810 + race, TurnIn);
    PrepareFighter(fighter, race);
    std::list<GameObject*> doors;
    fighter.GetGameObjectListWithEntryInGrid(doors, Door, 60.f);
    auto door = std::find_if(doors.begin(), doors.end(), [](GameObject* object) { return object->GetDBTableGUIDLow() == DoorSpawn; });
    Require(door != doors.end() && (*door)->GetGoState() == GO_STATE_READY, "The native Sik'vess Door must begin closed");
    Accept(fighter, *taran, QuestId);
    Require(fighter.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && (*door)->GetGoState() == GO_STATE_ACTIVE,
        "Taran's actual quest acceptance did not open the Sik'vess door");

    auto const nearSha = sha->GetNearPosition(4.f, 0.f);
    Move(fighter, nearSha);
    fighter.UpdateZone(fighter.GetZoneId(), fighter.GetAreaId());
    Require(!FindTaoshi(fighter), "Reward Taoshi was exposed before the encounter");
    sha->LowerPlayerDamageReq(uint32(sha->GetMaxHealth()));
    sha->SetLootRecipient(&fighter);
    if (recovery)
    {
        auto* guardian = fighter.SummonCreature(59915, nearSha, TEMPSUMMON_TIMED_DESPAWN, 5000);
        Require(guardian, "The controlled unit could not be created for the native kill dispatch");
        guardian->SetOwnerGUID(fighter.GetGUID());
        guardian->Kill(sha, false);
        guardian->DespawnOrUnsummon();
    }
    else
        fighter.Kill(sha, false);
    fighter.Unit::Update(100);
    Require(!sha->IsAlive() && fighter.GetQuestObjectiveData(QuestId, Sha) == 1, "The original Sha death did not award native quest credit");
    Move(fighter, TurnIn);
    auto* receiver = FindTaoshi(fighter);
    Require(receiver && receiver->hasInvolvedQuest(QuestId) && receiver->ToTempSummon(), "The defeated Sha did not make actual Taoshi available");
    if (migrated)
    {
        Require(!FindTaoshi(visitor), "An unrelated visitor saw the reward actor");
        auto* fallback = Spawn(map, Taoshi, 202612184);
        Require(fallback && !fallback->AI()->CanBeVisibleFor(&fighter), "Taoshi's recovery actor duplicated the death scene");
    }
    if (recovery)
    {
        receiver->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
        receiver = FindTaoshi(fighter);
        if (!migrated)
        {
            Require(!receiver, "The unmodified quest unexpectedly recovered Taoshi after the death summon left");
            fighter.GetSession()->SetPlayer(nullptr);
            visitor.GetSession()->SetPlayer(nullptr);
            std::cout << "SITE baseline: real Sha victory persisted but no Taoshi after the death summon left\n";
            return;
        }
        Require(receiver && receiver->GetDBTableGUIDLow() == 202612184, "The completed attempt did not recover Taoshi");
    }
    Move(fighter, receiver->GetPosition());
    auto const money = fighter.GetMoney();
    Reward(fighter, *receiver, QuestId);
    Require(fighter.GetQuestRewardStatus(QuestId) && fighter.GetMoney() > money, "Taoshi did not award The Sha of Hatred");
    auto const paid = fighter.GetMoney();
    Reward(fighter, *receiver, QuestId);
    Require(fighter.GetMoney() == paid, "Taoshi paid twice");
    Accept(fighter, *receiver, 31656);
    Require(fighter.IsActiveQuest(31656), "Taoshi did not offer the original follow-up");
    fighter.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " Taran opened the real door, native Sha kill, Taoshi reward and follow-up\n";
}

void TestSha()
{
    bool const migrated = LoadSha();
    Route(RACE_HUMAN, migrated, false);
    Route(RACE_ORC, migrated, true);
    std::cout << "PASS shared Sik'vess door, Sha death and Taoshi reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestSha, false); }
