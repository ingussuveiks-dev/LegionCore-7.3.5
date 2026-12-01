#define main ClassWeaponOfferProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "LootPackets.h"
#include "ScriptsData.h"

struct BoreanQueueTag { using Type = void (Map::*)(); friend Type Access(BoreanQueueTag); };
template struct FixtureAccess<BoreanQueueTag, &Map::ScriptsProcess>;

namespace
{
constexpr uint32 BoreanMap = 571;
constexpr uint32 Research = 27995, Head = 35486, Mechazod = 25834;

struct ResearchRoute
{
    uint32 Quest, Previous, Manual, ManualSpawn, Giver, GiverSpawn, Receiver, ReceiverSpawn;
    Races Race;
};

constexpr ResearchRoute Alliance{11798, 11788, 190334, 30142, 25747, 54433, 25590, 62807, RACE_HUMAN};
constexpr ResearchRoute Horde{11909, 11899, 190335, 30143, 25602, 42107, 25602, 42107, RACE_ORC};

struct ResearchPet : LootPet
{
    ResearchPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadBorean()
{
    auto quests = WorldDatabase.Query(
#include "NativeBoreanResearchQuests.inc"
    );
    Require(quests && quests->GetRowCount() == 4, "Missing original Borean quest templates");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Horde.Quest + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (addon)
        {
            quest->LoadQuestTemplateAddon(addon->Fetch());
            if (quest->PrevQuestID)
                quest->prevQuests.push_back(quest->PrevQuestID);
        }
        if (quest->Id != Alliance.Quest && quest->Id != Horde.Quest)
            continue;
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(objectives && objectives->GetRowCount() == 2, "Missing original objectives");
        do
        {
            auto fields = objectives->Fetch();
            quest->LoadQuestObjective(fields);
            quest->SetSpecialFlag(fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM ? QUEST_SPECIAL_FLAGS_DELIVER : QUEST_SPECIAL_FLAGS_KILL);
        } while (objectives->NextRow());
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(54433,62807,42107,74703)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND "
        "guid IN(30142,30143)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11798,11909)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(11798,11909)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=17209");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=25834");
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
    sScriptDataStore->LoadEventScripts();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 4, "The original Gearmaster loot must load");
}

Creature& PlacedCreature(Map& map, uint32 entry, uint32 spawn)
{
    auto data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == entry && data->mapid == map.GetId(), "Wrong Borean creature placement");
    map.LoadGrid(data->posX, data->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor != nullptr, "The original Borean creature did not enter the grid");
    return *actor;
}

GameObject& PlacedObject(Map& map, uint32 spawn)
{
    auto data = sObjectMgr->GetGOData(spawn);
    Require(data && data->mapid == map.GetId(), "Wrong Borean object placement");
    map.LoadGrid(data->posX, data->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), data->id, spawn));
    Require(object != nullptr, "The original Borean object did not enter the grid");
    object->Update(100);
    return *object;
}

WorldSession* Session()
{
    return new WorldSession(0, "Borean research probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
}

void InitializePlayer(LootPlayer& player, Races race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(60);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void MovePlayer(LootPlayer& player, WorldObject& object)
{
    Position pos = object.GetNearPosition(1.0f, 0.0f);
    player.GetMap()->PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

void Accept(LootPlayer& player, Creature& giver, uint32 quest)
{
    MovePlayer(player, giver);
    Require(giver.hasQuest(quest), "Missing original quest offer");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = quest;
    accept.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void Reward(LootPlayer& player, Creature& receiver, uint32 questId)
{
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    MovePlayer(player, receiver);
    player.CombatStop(true);
    Require(receiver.hasInvolvedQuest(questId), "Missing original quest receiver");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                reward.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(questId), "Native quest turn-in did not reward the quest");
}

void Abandon(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Could not abandon the actual quest log slot");
}

void OpenManual(LootPlayer& player, GameObject& manual)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = manual.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ProcessEvents(Map& map)
{
    for (unsigned elapsed = 0; elapsed < 4200; elapsed += 40)
    {
        Sleep(40);
        GameTime::UpdateGameTimers();
        (map.*Access(BoreanQueueTag{}))();
    }
}

void RespawnManual(GameObject& manual)
{
    for (uint32 update = 0; update < 3 && manual.getLootState() != GO_READY; ++update)
        manual.Update(15000);
    Require(manual.getLootState() == GO_READY, "The used manual must return to its original ready pose");
    // Advance only the three-minute spawn wait in the fixture.
    if (!manual.isSpawned())
    {
        manual.Respawn();
        manual.Update(15000);
    }
    Require(manual.isSpawned() && manual.GetGoState() == GO_STATE_READY, "The original manual could not respawn");
}

void CheckResearch(ResearchRoute const& route, bool original)
{
    Map map(BoreanMap, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    auto& receiver = PlacedCreature(map, route.Receiver, route.ReceiverSpawn);
    auto& manual = PlacedObject(map, route.ManualSpawn);
    Require(manual.GetEntry() == route.Manual && manual.GetGOInfo()->goober.eventID == 17209 &&
        uint32(manual.GetGOInfo()->goober.questID) == route.Quest && manual.GetGOInfo()->GetLockId() == 1690,
        "The original manual, lock and research event must load");
    Group group;
    LootPlayer player(Session(), map, route.Quest, giver.GetPosition());
    InitializePlayer(player, route.Race);
    MovePlayer(player, manual);
    OpenManual(player, manual);
    ProcessEvents(map);
    auto unexpected = manual.FindNearestCreature(Mechazod, 20.0f);
    if (original)
    {
        Require(unexpected && unexpected->ToTempSummon(), "The original manual must reproduce a boss summon without an accepted quest");
        std::cout << "EXPECTED_BROKEN " << route.Quest << " summoned Mechazod without an accepted quest\n";
        unexpected->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
        return;
    }
    Require(!unexpected, "A player without the quest summoned Mechazod");
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The preceding research quest must gate admission");
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original quest must be admitted");
    auto& foreign = PlacedObject(map, route.Quest == Alliance.Quest ? Horde.ManualSpawn : Alliance.ManualSpawn);
    MovePlayer(player, foreign);
    OpenManual(player, foreign);
    ProcessEvents(map);
    Require(!player.GetQuestObjectiveData(route.Quest, Research) && !foreign.FindNearestCreature(Mechazod, 20.0f),
        "The other faction's manual must not start this route");
    MovePlayer(player, manual);
    OpenManual(player, manual);
    Require(manual.getLootState() == GO_ACTIVATED, "The native manual click must start the reading event");
    MovePlayer(player, giver);
    ProcessEvents(map);
    Require(!player.GetQuestObjectiveData(route.Quest, Research) && !manual.FindNearestCreature(Mechazod, 20.0f),
        "Leaving before the delayed event must not credit research or summon a boss");
    RespawnManual(manual);
    MovePlayer(player, manual);
    OpenManual(player, manual);
    Abandon(player, route.Quest);
    Accept(player, giver, route.Quest);
    MovePlayer(player, manual);
    ProcessEvents(map);
    Require(!player.GetQuestObjectiveData(route.Quest, Research) && !manual.FindNearestCreature(Mechazod, 20.0f),
        "A canceled manual read must not transfer to a newly accepted attempt");
    RespawnManual(manual);

    LootPlayer member(Session(), map, route.Quest + 20000, giver.GetPosition());
    InitializePlayer(member, route.Race);
    member.SetRewardedQuest(route.Previous);
    Accept(member, giver, route.Quest);
    Require(member.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The same-faction group member must accept the quest");
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, route.Quest);
    for (auto participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
        MovePlayer(*participant, manual);
    }

    OpenManual(player, manual);
    OpenManual(player, manual);
    ProcessEvents(map);
    std::list<Creature*> appeared;
    manual.GetAliveCreatureListWithEntryInGrid(appeared, Mechazod, 40.0f);
    std::cout << "CASE " << route.Quest << " spawned=" << appeared.size()
        << " research=" << player.GetQuestObjectiveData(route.Quest, Research)
        << " status=" << player.GetQuestStatus(route.Quest) << " spawnedManual=" << manual.isSpawned()
        << " manualState=" << manual.GetGoState() << " lootState=" << manual.getLootState()
        << " distance=" << player.GetDistance(&manual) << " interaction=" << manual.GetInteractionDistance() << std::endl;
    Require(appeared.size() == 1 && appeared.front()->ToTempSummon() &&
        player.GetQuestObjectiveData(route.Quest, Research) == 1 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
        member.GetQuestObjectiveData(route.Quest, Research) == 1 && member.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
        "Repeated reads must yield one boss and native nearby group research credit while still requiring the head");
    member.SetGroup(nullptr);
    player.SetGroup(nullptr);
    auto& boss = *appeared.front();
    MovePlayer(player, boss);
    if (route.Race == RACE_ORC)
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&pet)));
        Tick(player, 150);
    }
    else
    {
        player.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&player)));
        Tick(player, 150);
    }
    Require(!boss.IsAlive() && !player.HasItemCount(Head), "The head must still require native corpse loot");
    player.SendLoot(boss.GetGUID(), LOOT_CORPSE);
    Loot& loot = boss.IsPersonal() ? player.personalLoot[boss.GetGUID()] : boss.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto head = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Head; });
    Require(head != response.Items.end(), "Mechazod must expose the required head to a qualified player");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), head->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.HasItemCount(Head) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Native head storage must complete the original objectives");
    player.GetSession()->DoLootRelease(boss.GetGUID());
    Reward(player, receiver, route.Quest);
    Require(!player.HasItemCount(Head), "Turn-in must consume the head");
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS " << route.Quest << " original admission, delayed group research, one Mechazod, native head loot and turn-in\n";
}

}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Borean fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{BoreanMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{BoreanMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadBorean();
        bool original = sConfigMgr->GetBoolDefault("NativeBoreanResearchQuests.Original", false);
        CheckResearch(Alliance, original);
        CheckResearch(Horde, original);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
