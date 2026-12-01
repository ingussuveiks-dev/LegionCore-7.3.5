#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectPackets.h"
#include "QuestItemObjectUse.h"
#include "QuestPackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

struct TowerEventsTag { using Type = void (Map::*)(); friend Type Access(TowerEventsTag); };
template struct FixtureAccess<TowerEventsTag, &Map::ScriptsProcess>;

namespace
{
constexpr uint32 TowerQuest = 28029, Torch = 10515, Light = 12534;
constexpr uint32 Giver = 47393, GiverSpawn = 178167;
struct Tower
{
    uint32 Brazier, Spawn, Event, Fire, FireSpawn, Smoke, SmokeSpawn;
};
constexpr Tower Towers[] = {
    {149025, 56077, 3201, 149020, 55626, 149022, 55623},
    {149030, 56076, 3202, 149017, 55625, 149018, 55622},
    {149031, 56135, 3203, 149019, 55624, 149021, 55621},
    {149032, 56075, 3204, 148996, 55631, 148997, 55630}
};

void LoadTowers(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeSearingGorgeTowers.inc"
    );
    Require(quests && quests->GetRowCount() == 3, "The original tower quest and adjacent offers must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28034);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(bool(addon), "Original Searing Gorge quest requirements must load");
        if (quest->Id == TowerQuest)
            Require(objectives && objectives->GetRowCount() == 4 && quest->SourceItemId == Torch,
                "The original torch and four real brazier objectives are required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->Id == TowerQuest)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST);
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        if (objectives)
            do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=178167");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject "
        "WHERE guid IN(56077,56076,56135,56075,55626,55623,55625,55622,55624,55621,55631,55630)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28028,28029,28033)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=28029");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id BETWEEN 3201 AND 3204");
    if (original)
    {
        WorldDatabase.DirectExecute("DELETE FROM event_scripts WHERE id BETWEEN 3201 AND 3204");
        WorldDatabase.DirectExecute("UPDATE gameobject SET spawntimesecs=600 WHERE guid=55622 AND id=149018");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadEventScripts();
}

void UseTorch(LootPlayer& player, GameObject& brazier)
{
    Item* torch = player.GetItemByEntry(Torch);
    Require(torch && torch->IsInWorld() && player.CanUseItem(torch) == EQUIP_ERR_OK, "The supplied Torch of Retribution must be usable");
    player.RemoveSpellCooldown(Light);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Light));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = torch->GetGUID();
    use.bagIndex = torch->GetBagSlot();
    use.slot = torch->GetSlot();
    use.Cast.SpellID = Light;
    use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    use.Cast.Target.Unit = brazier.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckTowers(Races race, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto initial = sObjectMgr->GetCreatureData(GiverSpawn);
    Require(initial && initial->id == Giver, "The original tower questgiver placement must exist");
    auto session = [] { return new WorldSession(0, "Tower probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), map, 2802901 + race, {initial->posX, initial->posY, initial->posZ, initial->orientation});
    LootPlayer visitor(session(), map, 2802920 + race, player.GetPosition());
    for (LootPlayer* tester : {&player, &visitor})
    {
        tester->SetLevel(50);
        tester->SetRace(race);
        tester->setFactionForRace(race);
        tester->InitDisplayIds();
        tester->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            tester->SetFloatValue(field, 1.0f);
    }
    auto giver = player.FindNearestCreature(Giver, 5.0f);
    Require(giver && giver->hasQuest(TowerQuest) && giver->hasInvolvedQuest(TowerQuest), "The placed tower questgiver must offer and receive the quest");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver->GetGUID();
    accept.QuestID = TowerQuest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(TowerQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Torch, 1), "The original quest must issue a torch");
    auto go = [&](uint32 entry, uint32 spawn)
    {
        auto data = sObjectMgr->GetGOData(spawn);
        Require(data && data->id == entry && data->mapid == 0, "An original tower object placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, entry, spawn));
        Require(bool(object), "A tower object must be present in the authentic grid");
        return object;
    };
    auto move = [&](LootPlayer& tester, WorldObject& where)
    {
        map.PlayerRelocation(&tester, where.GetPositionX() + 1, where.GetPositionY(), where.GetPositionZ(), where.GetOrientation());
    };
    for (auto const& tower : Towers)
    {
        auto brazier = go(tower.Brazier, tower.Spawn);
        auto fire = go(tower.Fire, tower.FireSpawn);
        auto smoke = go(tower.Smoke, tower.SmokeSpawn);
        move(player, *brazier);
        brazier->Update(15000);
        Require(brazier->GetGOInfo()->goober.eventID == tower.Event && brazier->GetGOInfo()->GetLockId() == 559 &&
            brazier->getLootState() == GO_READY && !fire->isSpawned(), "The original tower must start at its exact lock/event and hidden fire");
        Require(smoke->isSpawned() == (original && tower.SmokeSpawn == 55622), "The exact smoke should await native ignition");
        if (original)
        {
            if (!QuestItemObjectUse::ForObject(tower.Brazier))
            {
                player.DestroyItemCount(Torch, 1, true);
                brazier->Use(&player);
                Require(player.GetQuestObjectiveData(TowerQuest, tower.Brazier) == 1, "Original raw brazier use should credit without a torch");
                std::cout << "EXPECTED_BROKEN an active player without a torch gets native GO credit from direct use\n";
            }
            else
            {
                UseTorch(player, *brazier);
                Require(player.GetQuestObjectiveData(TowerQuest, tower.Brazier) == 1, "The native actual torch should still work with original event data");
            }
            (map.*Access(TowerEventsTag{}))();
            Require(!fire->isSpawned() && !smoke->isSpawned(), "The original brazier lacks both fire and smoke commands");
            std::cout << "EXPECTED_BROKEN the original tower never schedules its fire and smoke\n";
            return;
        }
        move(visitor, *brazier);
        brazier->Use(&visitor);
        Require(!fire->isSpawned() && !smoke->isSpawned(), "A bystander published quest effects");
        if (tower.Brazier == Towers[0].Brazier)
        {
            player.DestroyItemCount(Torch, 1, true);
            brazier->Use(&player);
            Require(!player.GetQuestObjectiveData(TowerQuest, tower.Brazier), "Direct use without the actual torch granted credit");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(TowerQuest);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            move(player, *giver);
            player.GetSession()->HandleQuestGiverAcceptQuest(accept);
            Require(player.HasItemCount(Torch, 1), "Re-acceptance must reissue the real torch");
            move(player, *brazier);
        }
        UseTorch(player, *brazier);
        Require(player.GetQuestObjectiveData(TowerQuest, tower.Brazier) == 1 && !fire->isSpawned() && !smoke->isSpawned(),
            "The real torch should credit only its own brazier while the authored effects wait");
        for (unsigned tick = 0; tick < 50 && !fire->isSpawned(); ++tick)
        {
            Sleep(50);
            GameTime::UpdateGameTimers();
            (map.*Access(TowerEventsTag{}))();
        }
        Require(fire->isSpawned() && smoke->isSpawned() && fire->GetRespawnTime() > GameTime::GetGameTime() + 595 &&
            smoke->GetRespawnTime() > GameTime::GetGameTime() + 595, "The exact tower fire and smoke must appear for ten minutes");
        auto const deadline = fire->GetRespawnTime();
        UseTorch(player, *brazier);
        (map.*Access(TowerEventsTag{}))();
        Require(player.GetQuestObjectiveData(TowerQuest, tower.Brazier) == 1 && fire->GetRespawnTime() == deadline,
            "A repeated use extended the effect or credited the same brazier twice");
    }
    move(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = TowerQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(TowerQuest) && !player.HasItemCount(Torch, 1), "The tower quest must reward and remove the native tool");
    Require(giver->hasQuest(28033) && player.GetQuestStatus(28033) == QUEST_STATUS_NONE, "Deceit must retain the separate Siege prerequisite");
    std::cout << "PASS all four real torch locks, eight timed props and the native hand-in for faction " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward must use the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeSearingGorgeTowers.Baseline", false);
        LoadTowers(original);
        CheckTowers(RACE_HUMAN, original);
        if (!original)
            CheckTowers(RACE_ORC, original);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
