#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "LootPackets.h"
#include "MapInstanced.h"
#include "ScriptsData.h"
#include "StratholmeWeaponPlans.h"

void AddSC_instance_stratholme();

struct StratholmeScriptQueueTag { using Type = void (Map::*)(); friend Type Access(StratholmeScriptQueueTag); };
template struct FixtureAccess<StratholmeScriptQueueTag, &Map::ScriptsProcess>;

namespace
{
using namespace StratholmeWeaponPlans;
constexpr uint32 Craftsman = 45331;
constexpr uint64 CraftsmanSpawn = 253003;
constexpr uint32 Opening = 6477;
constexpr uint32 CorruptionRecipe = 12830;

struct StratholmePet : LootPet
{
    StratholmePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

::Quest const* LoadWeaponPlans(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeStratholmeWeaponPlans.inc"
    );
    Require(bool(quests), "The original Stratholme quest is required");
    auto quest = new ::Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(StratholmeWeaponPlans::Quest + 1);
    indexed[StratholmeWeaponPlans::Quest] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=27230");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Swordsmith,
        "The original objective is one swordsmith death");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=329 AND guid IN(253003,252916)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=329 AND guid=103772");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=27230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id IN(5300,5301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(11120,11121)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=329");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=11121");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=13722");
    if (original)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(176325,176327)");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data6=IF(entry=176327,5301,5300)");
        WorldDatabase.DirectExecute("UPDATE event_scripts SET x=3818.7,y=-3730.37,z=141.88,o=1.86 WHERE id=5300");
        WorldDatabase.DirectExecute("DELETE FROM creature WHERE guid=252916");
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,"
            "position_x,position_y,position_z,orientation,spawntimesecs,spawndist,currentwaypoint,curhealth,curmana,MovementType,"
            "npcflag,npcflag2,unit_flags,dynamicflags,AiID,MovementID,MeleeID,isActive,skipClone,personal_size,isTeemingSpawn,unit_flags3) "
            "VALUES (252916,11121,329,2017,5917,2,1,'',775,0,3820.83,-3703.89,143.514,1.61207,7200,0,0,17720,0,2,0,0,0,0,0,0,0,0,0,0,0,0)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sScriptDataStore->LoadEventScripts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_stratholme();
    sScriptMgr->SwapScriptContext(true);
    if (!original)
    {
        Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original plans recipe loot must load");
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original swordsmith corpse loot must load");
    }
    return quest;
}

void ProcessEvents(::Map& map)
{
    for (unsigned attempt = 0; attempt < 110; ++attempt)
    {
        (map.*Access(StratholmeScriptQueueTag{}))();
        Sleep(50);
        GameTime::UpdateGameTimers();
    }
}

void CheckWeaponPlans(::Quest const* quest, bool original)
{
    MapInstanced parent(StratholmeWeaponPlans::MapId, 300);
    InstanceMap map(StratholmeWeaponPlans::MapId, 300, 9947230, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    Require(map.GetInstanceScript(), "The real Stratholme map must be initialized");
    CreatureData const* start = sObjectMgr->GetCreatureData(CraftsmanSpawn);
    Require(start && start->id == Craftsman, "The original Master Craftsman Wilhelm is required");
    auto sessionFactory = [] { return new WorldSession(0, "Stratholme probe", {}, SEC_PLAYER, 6, 0, "Win",
       LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto session = sessionFactory();
    LootPlayer player(session, map, 2723001, {start->posX, start->posY, start->posZ, start->orientation});
    LootPlayer visitor(sessionFactory(), map, 2723002, player.GetPosition());
    for (LootPlayer* p : {&player, &visitor})
    {
        p->SetRace(RACE_HUMAN);
        p->setFactionForRace(RACE_HUMAN);
        p->SetLevel(46);
        p->InitDisplayIds();
        p->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        p->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            p->SetFloatValue(field, 1.0f);
    }
    Creature* craftsman = player.FindNearestCreature(Craftsman, 5.0f);
    Require(craftsman && craftsman->GetDBTableGUIDLow() == CraftsmanSpawn && craftsman->hasQuest(quest->Id) && craftsman->hasInvolvedQuest(quest->Id),
        "Wilhelm must offer and receive Weapons for War");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = quest->Id;
    accept.QuestGiverGUID = craftsman->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(quest->Id) == QUEST_STATUS_INCOMPLETE, "Wilhelm did not admit the original quest");

    auto placement = sObjectMgr->GetGOData(PlansSpawn);
    Require(placement && placement->id == Plans, "Original plans placement missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto move = [&](LootPlayer& p, Position position)
    {
        map.PlayerRelocation(&p, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    };
    move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto plans = player.FindNearestGameObject(Plans, 5.0f);
    Require(plans && plans->GetDBTableGUIDLow() == PlansSpawn && plans->GetGOInfo()->GetLockId() == 93,
        "The original Opening lock and plans must load");
    plans->Update(15000);
    Require(plans->getLootState() == GO_READY, "The original chest must complete its normal object update before Opening");
    move(player, plans->GetNearPosition(1.0f, 0.0f));
    move(visitor, player.GetPosition());
    if (original)
    {
        Require(plans->GetGOInfo()->chest.triggeredEvent == 5301 && plans->FindNearestCreature(Swordsmith, 20.0f),
            "The original crossed event and idle replacement must both be present");
        map.LoadGrid(3589.51f, -2991.87f);
        map.ScriptsStart(sEventScripts, plans->GetGOInfo()->chest.triggeredEvent, &player, plans);
        ProcessEvents(map);
        move(visitor, {3589.51f, -2991.87f, 125.18f, 3.35f});
        Creature const* wrongSmith = visitor.FindNearestCreature(11120, 20.0f);
        Require(wrongSmith && wrongSmith->ToTempSummon() && player.GetSummonList(Swordsmith)->empty(),
            "The original plans must schedule a Crimson Hammersmith at the other dungeon wing");
        std::cout << "EXPECTED_BROKEN the original plans event summons a Crimson Hammersmith while the quest swordsmith is a static duplicate\n";
        return;
    }
    Require(plans->GetGOInfo()->chest.triggeredEvent == Event && plans->ActivateToQuest(&player) && !plans->ActivateToQuest(&visitor) &&
        !plans->FindNearestCreature(Swordsmith, 30.0f), "Live plans must advertise the accepted quest and await a real opening");

    auto open = [&](LootPlayer& who)
    {
        Require(who.CastSpell(plans, Opening, false) == SPELL_CAST_OK, "The native Opening cast could not target the real plans");
        Tick(who, 3300);
    };
    open(visitor);
    Require(visitor.GetLootGUID().IsEmpty(), "A player without the quest opened the exact plans");
    // The existing recipe flags make it available to trained blacksmiths only.
    player.SetSkill(SKILL_BLACKSMITHING, 4, 300, 300);
    open(player);
    open(player);
    Require(player.GetLootGUID() == plans->GetGUID(), "Native Opening did not reach the original plans loot");
    Loot& plansLoot = plans->IsPersonal() ? player.personalLoot[plans->GetGUID()] : plans->loot;
    WorldPackets::Loot::LootResponse response;
    plansLoot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto recipeTemplate = sObjectMgr->GetItemTemplate(CorruptionRecipe);
    std::cout << "CASE plans personal=" << plans->IsPersonal() << " state=" << plans->getLootState()
        << " item=" << bool(recipeTemplate) << " skill=" << player.HasSkill(SKILL_BLACKSMITHING)
        << " raw items=" << plansLoot.items.size() << " visible items=" << response.Items.size()
        << " chest loot id=" << plans->GetGOInfo()->GetLootId() << std::endl;
    auto recipe = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == CorruptionRecipe; });
    Require(recipe != response.Items.end(), "Original plans did not expose Plans: Corruption");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(plansLoot.GetGUID(), recipe->LootListID);
    session->HandleAutostoreLootItemOpcode(take);
    Require(player.HasItemCount(CorruptionRecipe, 1) && player.GetQuestStatus(quest->Id) == QUEST_STATUS_INCOMPLETE,
        "Native recipe storage must remain independent of the actual death");
    session->DoLootRelease(plans->GetGUID());

    ProcessEvents(map);
    std::list<Creature*> appeared;
    plans->GetAliveCreatureListWithEntryInGrid(appeared, Swordsmith, 40.0f);
    Require(appeared.size() == 1 && appeared.front()->ToTempSummon() && appeared.front()->getVictim() == &player,
        "The real five-second chest event must summon one attacking Black Guard Swordsmith");
    Creature* smith = appeared.front();
    StratholmePet pet(player, map);
    pet.DealDamage(smith, std::max(smith->GetHealth(), smith->GetHealth(&pet)));
    Tick(player, 100);
    Require(!smith->IsAlive() && player.GetQuestObjectiveData(quest->Id, Swordsmith) == 1 &&
        player.GetQuestStatus(quest->Id) == QUEST_STATUS_COMPLETE && visitor.GetQuestStatus(quest->Id) == QUEST_STATUS_NONE,
        "Native pet-owner credit must follow the actual swordsmith's death");
    move(player, craftsman->GetNearPosition(1.0f, 0.0f));
    player.CombatStop(true);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest->Id;
    reward.QuestGiverGUID = craftsman->GetGUID();
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest->Id) && player.HasItemCount(CorruptionRecipe, 1),
        "Wilhelm did not reward the quest or removed the unrelated crafting recipe");
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS Weapons for War native quest offer, plans lock, recipe loot, delayed attack, pet credit and turn-in\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{StratholmeWeaponPlans::MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{StratholmeWeaponPlans::MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeStratholmeWeaponPlans.Baseline", false);
        CheckWeaponPlans(LoadWeaponPlans(original), original);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
