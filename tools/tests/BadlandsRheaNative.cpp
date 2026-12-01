#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"

#include "BadlandsRhea.h"
#include "CreatureTextMgr.h"
#include "MovementPackets.h"
#include "PhaseMgr.h"
#include "QuestPackets.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

void AddSC_badlands_rhea();

namespace
{
using namespace BadlandsRhea;
constexpr uint32 SceneRhea = 46955, Mirror = 46956, Dragon = 46957, Egg = 206505, Eggepilogue = 27859;

struct DragonflightPet : LootPet
{
    DragonflightPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        SetEffectiveLevel(owner.GetEffectiveLevel());
        setFaction(owner.getFaction());
    }
};

void LoadRhea(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeBadlandsRhea.inc"
    );
    Require(quests && quests->GetRowCount() == 12, "All faction quests through the Egg Lives On must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Devastation + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = Devastation + 1;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "The original Dragonflight quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
        {
            do
                quest->LoadQuestObjective(objectives->Fetch());
            while (objectives->NextRow());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
    } while (quests->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 AND "
        "(guid IN(260265,250455) OR id IN(46859,46860,46861,46915,46916,46917,46938))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27829,27830,27831,27832,27858,27859,27894,27895,27896,27897,27898,27930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27829,27830,27831,27832,27858,27859,27894,27895,27896,27897,27898,27930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=27930");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(27858,27898,27930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(46955,46957)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=87446");
    if (original)
    {
        const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(Rhea))->ScriptID = 0;
        const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(Camera))->ScriptID = 0;
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    auto& lootTable = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto originalLootTable = lootTable;
    lootTable += " WHERE Entry IN (46859,46860,46861,46915,46916,46917,46938)";
    auto loadedLoot = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootTable = originalLootTable;
    Require(loadedLoot == 100, "The seven original creature loot templates must load with their rows");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sConditionMgr->LoadConditions();
    if (!original)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_badlands_rhea();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void ExamineRhea(bool horde, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto fromSpawn = [&](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == MapId, "The original Badlands spawn data must load");
        map.LoadGrid(data->posX, data->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, data->id, guid));
        Require(actor && actor->GetZoneId() == ZoneId, "The actual Badlands actor could not load");
        return actor;
    };
    auto rhea = fromSpawn(ClutchRhea);
    auto blam = fromSpawn(250455);
    auto makeSession = [] { return new WorldSession(0, "Rhea probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto session = makeSession();
    LootPlayer viewer(session, map, horde ? 2789801 : 2785801, rhea->GetPosition());
    LootPlayer observer(makeSession(), map, horde ? 2789802 : 2785802, rhea->GetPosition());
    for (auto player : {&viewer, &observer})
    {
        auto race = horde ? RACE_ORC : RACE_HUMAN;
        player->SetLevel(46);
        player->SetRace(race);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        player->setFactionForRace(race);
        player->InitDisplayIds();
        player->GetReputationMgr().LoadFromDB({});
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto move = [&](LootPlayer& player, Position const& position)
    {
        map.LoadGrid(position.GetPositionX(), position.GetPositionY());
        map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    };
    auto accept = [&](Creature& giver, uint32 quest)
    {
        move(viewer, giver.GetNearPosition(1.0f, 0.0f));
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = giver.GetGUID();
        request.QuestID = quest;
        session->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [&](ObjectGuid giver, uint32 quest, uint32 item = 0)
    {
        WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        response.QuestGiverGUID = giver;
        response.QuestID = quest;
        response.ItemChoiceID = item;
        session->HandleQuestGiverChooseReward(response);
    };
    auto phase = [&]
    {
        if (viewer.NeedPhaseRecalculate)
            viewer.GetPhaseMgr().Recalculate();
        if (viewer.NeedPhaseUpdate)
            viewer.GetPhaseMgr().Update();
    };
    auto fight = [&](uint32 entry, uint32 count, LootPet& pet, bool viaPet, uint32 quest)
    {
        auto guids = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid LIMIT %u", entry, count);
        Require(guids && guids->GetRowCount() == count, "The actual required Badlands enemies must exist");
        do
        {
            auto enemy = fromSpawn(guids->Fetch()[0].GetUInt32());
            auto position = enemy->GetNearPosition(1.5f, 0.0f);
            move(viewer, position);
            map.CreatureRelocation(&pet, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
            map.MoveAllCreaturesInMoveList();
            Unit* attacker = viaPet ? static_cast<Unit*>(&pet) : &viewer;
            attacker->DealDamage(enemy, std::max(enemy->GetHealth(), enemy->GetHealth(attacker)));
            Require(!enemy->IsAlive(), "The real enemy must die from lawful native damage");
            Tick(viewer, 200);
            viewer.CombatStop(true);
            pet.CombatStop(true);
        } while (guids->NextRow());
        Require(viewer.GetQuestObjectiveData(quest, entry) == int32(count), ("Native deaths of " + std::to_string(entry) +
            " did not count toward quest " + std::to_string(quest) + " after the actual combat credit update").c_str());
    };
    uint32 const wrath = horde ? 27894 : 27829, hunt = wrath + 1, sorrow = hunt + 1, clutch = sorrow + 1;
    uint32 const gift = GiftFor(viewer);
    auto quest = [&](uint32 id) { return sQuestDataStore->GetQuestTemplate(id); };

    // The test starts after the native training probes' actual Wrath acceptance.
    viewer.AddQuestAndCheckCompletion(quest(wrath), nullptr);
    {
        DragonflightPet pet(viewer, map);
        fight(46859, 1, pet, true, wrath);
        fight(46915, 4, pet, false, wrath);
        Require(viewer.GetQuestStatus(wrath) == QUEST_STATUS_COMPLETE, "Wrath must finish after the actual Kalaran and soldiers");
        reward(viewer.GetGUID(), wrath);
        Require(viewer.GetQuestRewardStatus(wrath) && viewer.GetQuestStatus(hunt) == QUEST_STATUS_INCOMPLETE, "Native completion must lead into Their Hunt Continues");
        fight(46860, 1, pet, false, hunt);
        fight(46938, 1, pet, true, hunt);
        fight(46917, 6, pet, true, hunt);
        reward(viewer.GetGUID(), hunt);
        Require(viewer.GetQuestRewardStatus(hunt) && viewer.GetQuestStatus(sorrow) == QUEST_STATUS_INCOMPLETE, "Native completion must lead into Sorrow and Fury");
        fight(46861, 1, pet, true, sorrow);
        fight(46916, 12, pet, false, sorrow);
    }
    reward(viewer.GetGUID(), sorrow);
    Require(viewer.GetQuestRewardStatus(sorrow) && viewer.GetQuestStatus(clutch) == QUEST_STATUS_COMPLETE,
        "Both last native deaths must unlock the Hidden Clutch");
    Require(!viewer.CanTakeQuest(quest(Devastation), false), "The shared follow-up cannot bypass the actual Gift");
    move(viewer, rhea->GetNearPosition(1.0f, 0.0f));
    reward(rhea->GetGUID(), clutch);
    Require(viewer.GetQuestRewardStatus(clutch), "The shared cliff-side Rhea must receive the actual Hidden Clutch quest");
    if (viewer.GetQuestStatus(gift) == QUEST_STATUS_NONE)
        accept(*rhea, gift);
    phase();
    Require(viewer.GetQuestStatus(gift) == QUEST_STATUS_INCOMPLETE, "The original Gift must be in the log");
    auto cameraGuidList = viewer.GetSummonList(Camera);
    if (original)
    {
        Require(cameraGuidList->empty() && !viewer.HasAura(PhaseAura) && !viewer.GetQuestObjectiveData(gift, Rhea),
            "The original accepted Gift must reproduce the missing camera and scene");
        std::cout << "PASS expected-broken Rheastrasza baseline after the actual Dragonflight kills and Hidden Clutch turn-in\n";
        return;
    }
    auto camera = [&]() -> Creature*
    {
        for (auto guid : *cameraGuidList)
            if (auto actual = map.GetCreature(guid); actual && !actual->IsDespawn())
                return actual;
        return nullptr;
    };
    Require(camera() && viewer.GetViewpoint() == camera() && viewer.HasPhaseId(307) && !observer.canSeeOrDetect(camera()),
        "Only the quest owner must receive the actual phase and camera");
    viewer.SetQuestStatus(gift, QUEST_STATUS_COMPLETE);
    reward(viewer.GetGUID(), gift);
    Require(!viewer.GetQuestRewardStatus(gift) && !viewer.GetQuestObjectiveData(gift, Rhea), "A stale complete entry without the genuine cave scene must not reward");
    viewer.IncompleteQuest(gift);
    auto canceledCamera = camera()->ToTempSummon();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = uint8(viewer.FindQuestSlot(gift));
    session->HandleQuestLogRemoveQuest(abandon);
    canceledCamera->Update(200);
    map.RemoveAllObjectsInRemoveList();
    sScriptMgr->OnUpdate(&viewer, 200);
    phase();
    Require(viewer.GetQuestStatus(gift) == QUEST_STATUS_NONE && !viewer.HasPhaseId(307) && !camera() &&
        viewer.GetGuidValue(PLAYER_FIELD_FARSIGHT_OBJECT).IsEmpty(),
        "Abandoning must clear even the camera GUID after the phased actor has already disappeared");
    accept(*rhea, gift);
    phase();
    Require(camera() && viewer.GetViewpoint() == camera(), "A genuinely reaccepted Gift must admit a new viewer");
    sScriptMgr->OnPlayerBeforeLogout(&viewer);
    phase();
    map.RemoveAllObjectsInRemoveList();
    Require(!viewer.GetViewpoint() && !viewer.HasPhaseId(307) && !camera() && viewer.GetQuestStatus(gift) == QUEST_STATUS_INCOMPLETE,
        "Logout must remove the camera and phase without giving unseen credit");
    Require(sScriptMgr->OnGossipHello(&viewer, rhea) && sScriptMgr->OnGossipSelect(&viewer, rhea, GOSSIP_SENDER_MAIN,
        GOSSIP_ACTION_INFO_DEF + 1), "The actual Rhea must provide a retry after the interrupted scene");
    phase();
    auto root = camera();
    Require(root && viewer.GetViewpoint() == root, "The resumed scene must have a fresh original camera");
    auto lookup = [&](uint32 entry) -> Creature*
    {
        for (auto guid : *root->GetSummonList(entry))
            if (auto actor = map.GetCreature(guid); actor && !actor->IsDespawn())
                return actor;
        return nullptr;
    };
    Require(lookup(SceneRhea) && lookup(Mirror) && !lookup(Dragon), "Only the entrance cast may exist before the egg");
    bool sawEgg = false, sawDragon = false;
    for (uint32 elapsed = 0; elapsed < 105000 && viewer.GetQuestStatus(gift) == QUEST_STATUS_INCOMPLETE; elapsed += 200)
    {
        for (auto entry : {SceneRhea, Mirror, Dragon})
            if (auto actor = lookup(entry))
                actor->Unit::Update(200);
        root->Unit::Update(200);
        map.MoveAllCreaturesInMoveList();
        root->AI()->UpdateAI(200);
        Tick(viewer, 200);
        phase();
        if (auto actor = lookup(SceneRhea))
            sawEgg = sawEgg || actor->HasAura(87457);
        if (auto actor = lookup(Dragon))
        {
            sawDragon = true;
            Require(!observer.canSeeOrDetect(actor), "The Deathwing actor must remain private to the viewer");
        }
    }
    Require(sawEgg && sawDragon && viewer.GetQuestObjectiveData(gift, Rhea) == 1 && viewer.GetQuestStatus(gift) == QUEST_STATUS_COMPLETE,
        "The original actors must physically traverse the egg and Deathwing scene before credit");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = viewer.GetGUID();
    session->HandleMoveTeleportAck(ack);
    phase();
    map.RemoveAllObjectsInRemoveList();
    Require(!viewer.GetViewpoint() && !viewer.HasPhaseId(307) && !camera(), "The legitimate finish must restore the ordinary player view");
    reward(viewer.GetGUID(), gift);
    Require(viewer.GetQuestRewardStatus(gift) && viewer.GetQuestStatus(Devastation) == QUEST_STATUS_COMPLETE,
        "Each faction's real Gift must open the original shared Devastation quest");
    sScriptMgr->OnUpdate(&viewer, 200);
    auto note = viewer.GetGameObject(SummonNote);
    Require(note && note->GetEntry() == Note && note->hasInvolvedQuest(Devastation) && note->HasQuestObjectScope(),
        "Devastation must publish the original private Rhea's Final Note");
    Require(note->CanCollideWith(&viewer) && !note->CanCollideWith(&observer),
        "The original note model must use owner-aware collision");
    move(observer, note->GetPosition());
    Require(!observer.GetGameObjectIfCanInteractWith(note->GetGUID(), GAMEOBJECT_TYPE_QUESTGIVER),
        "A foreign player's note GUID must not grant interaction");
    move(viewer, note->GetNearPosition(0.7f, 0.0f));
    Require(viewer.GetGameObjectIfCanInteractWith(note->GetGUID(), GAMEOBJECT_TYPE_QUESTGIVER) == note,
        "The final note must be reachable at its actual cave floor");
    reward(note->GetGUID(), Devastation);
    Require(viewer.GetQuestRewardStatus(Devastation), "The actual note must turn in Devastation");
    map.RemoveAllObjectsInRemoveList();
    Require(!viewer.GetGameObject(SummonNote), "The privately owned quest note must expire after actual turn-in");
    accept(*blam, Eggepilogue);
    uint32 item = 0;
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest(Eggepilogue)->PackageID))
        for (auto entry : *choices)
            if (viewer.CanSelectQuestPackageItem(entry))
            {
                item = entry->ItemID;
                break;
            }
    if (!item)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest(Eggepilogue)->PackageID); fallback && !fallback->empty())
            item = fallback->front()->ItemID;
    Require(item, "The original Blam reward package must be present");
    reward(blam->GetGUID(), Eggepilogue, item);
    Require(viewer.GetQuestRewardStatus(Eggepilogue) && viewer.HasItemCount(item), "The original Dr. Blam must accept and reward The Egg Lives On");
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS actual Dragonflight deaths, both original Rhea arcs, scoped camera replay and movement, private final note and Blam reward\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native scene rewards require an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        HashMapHolder<Pet>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBadlandsRhea.Baseline", false);
        LoadRhea(original);
        ExamineRhea(false, original);
        ExamineRhea(true, original);
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
