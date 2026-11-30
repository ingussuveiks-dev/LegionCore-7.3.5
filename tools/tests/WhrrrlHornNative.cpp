#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_thousand_needles();

namespace
{
constexpr uint32 Horn = 203248;
constexpr uint32 HornSpawn = 40937;
constexpr uint32 Spirit = 41334;

void LoadHorn()
{
    auto quests = WorldDatabase.Query(
#include "NativeWhrrrlHorn.inc"
    );
    Require(quests && quests->GetRowCount() == 6, "Both faction quests, predecessors and follow-ups are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(25827);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        if (quest->Id < 25813)
            continue;
        auto previous = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(previous && previous->Fetch()[0].GetInt32(), "The original faction prerequisite is required");
        quest->prevQuests.push_back(previous->Fetch()[0].GetInt32());
        if (quest->Id > 25814)
            continue;
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(objectives && objectives->GetRowCount() == 2, "Both original Horn objectives are required");
        Require(objectives->Fetch()[4].GetUInt32() == Horn && objectives->Fetch()[5].GetUInt32() == 1, "The original horn use objective changed");
        quest->LoadQuestObjective(objectives->Fetch());
        objectives->NextRow();
        Require(objectives->Fetch()[4].GetUInt32() == Spirit && objectives->Fetch()[5].GetUInt32() == 1, "The original Whrrrl death objective changed");
        quest->LoadQuestObjective(objectives->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(140904,141045,152299)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=40937");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(41334,203248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=41334");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=77435");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25813,25814,25825,25826)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25813,25814)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto behavior = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=41334 AND source_type=0 "
        "AND ((id=0 AND event_type=54 AND link=1 AND action_type=1) OR (id=1 AND event_type=61 AND action_type=49 AND target_type=7))");
    Require(behavior && behavior->Fetch()[0].GetUInt32() == 2, "The original SmartAI speech and attack are required");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require(!sObjectMgr->GetCreatureData(152299), "The unrelated roaming copy can supply early kill credit");
}

void SetUp(LootPlayer& player, uint8 race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void Move(Map& map, LootPlayer& player, Position const& position)
{
    map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

Creature* FindSpirit(LootPlayer& owner)
{
    std::list<Creature*> spirits;
    owner.GetCreatureListWithEntryInGrid(spirits, Spirit, 80.0f);
    Creature* result = nullptr;
    for (Creature* spirit : spirits)
        if (auto summon = spirit->ToTempSummon(); summon && summon->GetSummonerGUID() == owner.GetGUID() &&
            summon->IsAlive() && !summon->IsQuestObjectExpired())
        {
            Require(!result, "One horn use published multiple living Whrrrls");
            result = summon;
        }
    return result;
}

void CheckFaction(uint32 questId, uint32 before, uint32 after, uint32 giverGuid, uint8 race)
{
    auto spawn = sObjectMgr->GetCreatureData(giverGuid);
    auto placedHorn = sObjectMgr->GetGOData(HornSpawn);
    Require(spawn && placedHorn && placedHorn->id == Horn, "The original giver and horn placements are required");
    auto lightning = sSpellMgr->GetSpellTargetPosition(77435);
    Require(lightning && lightning->target_mapId == 1 && std::abs(lightning->target_X - placedHorn->posX) < 0.01f &&
        std::abs(lightning->target_Y - placedHorn->posY) < 0.01f && std::abs(lightning->target_Z - placedHorn->posZ) < 0.01f,
        "The native lightning must target the original horn");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Whrrrl native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto visitorSession = new WorldSession(0, "Whrrrl visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, questId, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    LootPlayer visitor(visitorSession, map, questId + 10, player.GetPosition());
    SetUp(player, race);
    SetUp(visitor, race);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, spawn->id, giverGuid));
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(giver && giver->hasQuest(questId) && giver->hasInvolvedQuest(questId), "Wrong faction questgiver");
    Require(!player.CanTakeQuest(quest, false), "The faction prerequisite was bypassed");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(before);
    Require(player.CanTakeQuest(quest, false), "The original previous reward should admit the player");
    auto accept = [&]
    {
        Move(map, player, giver->GetPosition());
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestID = questId;
        request.QuestGiverGUID = giver->GetGUID();
        session->HandleQuestGiverAcceptQuest(request);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "The original giver did not start the Horn quest");
    };
    accept();
    Move(map, player, {placedHorn->posX, placedHorn->posY, placedHorn->posZ, placedHorn->orientation});
    auto horn = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Horn, HornSpawn));
    Require(horn && horn->GetGOInfo()->GetLockId() == 1690 && horn->GetAreaId() == 5027, "Wrong horn instance or native lock");
    horn->Update(10000);
    WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
    click.Guid = horn->GetGUID();
    Move(map, visitor, horn->GetPosition());
    visitorSession->HandleGameObjectUse(click);
    Require(!FindSpirit(visitor) && horn->getLootState() == GO_READY, "An unrelated visitor activated the horn");
    Move(map, player, horn->GetNearPosition(25.0f, 0.0f));
    session->HandleGameObjectUse(click);
    Require(!FindSpirit(player) && horn->getLootState() == GO_READY, "Out-of-range use activated the horn");
    Move(map, player, horn->GetPosition());
    session->HandleGameObjectUse(click);
    auto canceled = FindSpirit(player);
    Require(canceled && canceled->IsFlying() && canceled->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
        player.GetQuestObjectiveData(questId, Horn) == 1 && player.GetQuestObjectiveData(questId, Spirit) == 0,
        "The native use must record the horn and start an airborne Whrrrl before kill credit");
    Require(!visitor.canSeeOrDetect(canceled), "A visitor saw the private Whrrrl");
    session->HandleGameObjectUse(click);
    Require(FindSpirit(player) == canceled, "Repeated use replaced a pending Whrrrl");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(questId);
    session->HandleQuestLogRemoveQuest(abandon);
    horn->Update(10000);
    Require(canceled->IsQuestObjectExpired() && horn->getLootState() == GO_READY, "Abandonment retained the flight or locked horn");
    canceled->Update(50);
    map.RemoveAllObjectsInRemoveList();
    accept();
    Move(map, player, horn->GetPosition());
    if (questId == 25813)
    {
        Require(player.CastSpell(horn, 3365, false) == SPELL_CAST_OK, "Native Opening did not admit the original horn");
        Tick(player, 5500);
    }
    else
        session->HandleGameObjectUse(click);
    auto spirit = FindSpirit(player);
    Require(spirit && spirit->HasQuestObjectScope(), "Retry did not start a scoped experience");
    auto initialZ = spirit->GetPositionZ();
    for (uint32 elapsed = 0; elapsed < 9000 && spirit->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE); elapsed += 50)
    {
        spirit->Update(50);
        map.MoveAllCreaturesInMoveList();
        player.Unit::Update(50);
    }
    std::cout << "CASE Horn quest=" << questId << " startZ=" << initialZ << " finalZ=" << spirit->GetPositionZ()
        << " flying=" << spirit->IsFlying() << " victim=" << (spirit->getVictim() == &player) << std::endl;
    Require(!spirit->IsFlying() && !spirit->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
        initialZ - spirit->GetPositionZ() > 19.0f && spirit->getVictim() == &player,
        "Whrrrl did not land and naturally attack the horn blower");
    Require(!player.CanRewardQuest(quest, false), "Reward unlocked without a real death");
    Move(map, player, spirit->GetPosition());
    spirit->LowerPlayerDamageReq(uint32(spirit->GetMaxHealth()));
    spirit->SetLootRecipient(&player);
    if (questId == 25814)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.Kill(spirit, false);
    }
    else
        player.Kill(spirit, false);
    Tick(player, 1000);
    Require(!spirit->IsAlive() && player.GetQuestObjectiveData(questId, Spirit) != 0 && player.CanRewardQuest(quest, false),
        "A real Whrrrl death did not complete this faction's quest");
    horn->Update(10000);
    Require(horn->getLootState() == GO_READY, "A complete fight left the horn blocked");
    Move(map, player, giver->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = giver->GetGUID();
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(questId) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(after), false),
        "Native reward or Deliver the Goods follow-up failed");
    std::cout << "PASS Horn " << questId << " admission, retry, real landing and aggro, death, reward and follow-up\n";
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
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_thousand_needles();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Thousand Needles fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadHorn();
        CheckFaction(25813, 25798, 25825, 141045, RACE_HUMAN);
        CheckFaction(25814, 25799, 25826, 140904, RACE_ORC);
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
