#define main SharedQuestChestProbeMain
#include "SharedQuestChestNative.cpp"
#undef main

namespace
{
void LoadSupplyCollections(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeUnGoroBadlandsCollections.inc"
    );
    Require(quests && quests->GetRowCount() == 4, "The original Un'Goro and Badlands quests are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(27880);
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
        Require(addon && objectives, "Native supply requirements must load");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (original && quest->Id != 24865)
        {
            quest->ItemDrop[0] = 0;
            quest->ItemDrop[1] = 0;
        }
    } while (quests->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(176513,123982,124008,177174)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24701,27825,27879)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24701,24865,27825,27879)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=24865");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(27848,35466,35470)");
    if (original)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template "
            "WHERE entry IN(161526,202158,202159,202160,206420,206498,206499)");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data8=0 WHERE entry IN(202158,202159,202160)");
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET QuestRequired=0 WHERE Entry=27848 AND Item=50443");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 3, "All three native supply loot tables must load");
    sQuestDataStore->LoadGameObjectForQuests();
}

QueryResult Placements(std::vector<uint32> const& entries, uint32 map)
{
    return WorldDatabase.PQuery("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM (SELECT g.*,ROW_NUMBER() OVER(PARTITION BY position_x,position_y,position_z ORDER BY guid) AS location "
        "FROM gameobject g WHERE id IN(%s) AND map=%u AND phaseMask=1) placements "
        "WHERE location=1 ORDER BY ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid),id", Ids(entries).c_str(), map);
}

unsigned OpenSupply(LootPlayer& player, PlacedObject& object, uint32 item)
{
    Relocate(player, object);
    uint32 const open = object.GetGOInfo()->GetLockId() == 93 ? 6477 : OpenSpell(object.GetGOInfo()->GetLockId());
    Require(player.CastSpell(&object, open, false) == SPELL_CAST_OK, "Original normal Opening cast failed");
    Tick(player, 6000);
    if (player.GetLootGUID() != object.GetGUID())
        return 0;
    Loot& loot = object.IsPersonal() ? player.personalLoot[object.GetGUID()] : object.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    unsigned taken = 0;
    for (auto const& slot : response.Items)
        if (slot.Loot.ItemID == item)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(loot.GetGUID(), slot.LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            taken += slot.Quantity;
        }
    player.GetSession()->DoLootRelease(object.GetGUID());
    return taken;
}

void CheckCollection(uint32 questId, uint32 giverId, uint32 giverSpawn, Races race, bool original)
{
    auto spawn = sObjectMgr->GetCreatureData(giverSpawn);
    Require(spawn && spawn->id == giverId, "A native supply quest giver is missing");
    Map map(spawn->mapid, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Supply collection probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 4254230 + questId, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetLevel(50);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = player.FindNearestCreature(giverId, 5.0f);
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(giver && giver->hasInvolvedQuest(questId), "Native supply receiver is missing");
    auto accept = [&](WorldObject const& actor)
    {
        Relocate(player, actor);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = questId;
        packet.QuestGiverGUID = actor.GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto abandon = [&]
    {
        WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        packet.Entry = player.FindQuestSlot(questId);
        session->HandleQuestLogRemoveQuest(packet);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "Could not abandon a native supply quest");
    };
    if (questId == 24865)
    {
        auto rows = Placements({161526}, 1);
        Require(rows && rows->GetRowCount() == 1, "The original Crate of Foodstuffs is required");
        PlacedObject crate(map, rows->Fetch());
        Require(crate.hasQuest(questId), "The original crate must offer the delivery");
        accept(crate);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player.GetItemCount(11113) == 1,
            "The original crate must provide one actual delivery item with acceptance");
        abandon();
        Require(!player.HasItemCount(11113, 1), "Abandonment retained the food crate");
        accept(crate);
    }
    else
    {
        bool const discarded = questId == 24701;
        auto collection = Placements(discarded ? std::vector<uint32>{202158,202159,202160} : std::vector<uint32>{206420,206498}, map.GetId());
        Require(bool(collection), "The original supply collection placements are required");
        uint32 const item = discarded ? 50443 : 62544;
        {
            PlacedObject first(map, collection->Fetch());
            Require(!first.ActivateToQuest(&player), "Unaccepted supply collection advertised the quest marker");
            auto gathered = OpenSupply(player, first, item);
            if (original && discarded && gathered)
            {
                std::cout << "EXPECTED_BROKEN Marshal's Refuse lets a character without the quest store the discarded supplies\n";
                return;
            }
            Require(!gathered, "Unaccepted supplies entered the character's inventory");
        }
        accept(*giver);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "Original supply giver did not admit its quest");
        auto gatherTo = [&](QueryResult& rows, uint32 wanted, uint32 count, bool checkAbandon)
        {
            bool didAbandon = false;
            do
            {
                PlacedObject object(map, rows->Fetch());
                Require(object.ActivateToQuest(&player), "The original chest must activate for an eligible collector");
                unsigned const gathered = OpenSupply(player, object, wanted);
                if (gathered && checkAbandon && !didAbandon)
                {
                    abandon();
                    if (original)
                    {
                        Require(player.HasItemCount(wanted, 1), "The original missing drop metadata should retain the quest-only meat");
                        std::cout << "EXPECTED_BROKEN " << questId << " retains the actual Dustbelcher Meat on abandon\n";
                        return;
                    }
                    Require(!player.HasItemCount(wanted, 1), "Abandoning left quest-only gathering items");
                    accept(*giver);
                    didAbandon = true;
                }
            } while (player.GetItemCount(wanted) < count && rows->NextRow());
            Require(player.GetItemCount(wanted) >= count, "The original physical supplies did not provide the objective quantity");
        };
        gatherTo(collection, item, discarded ? 10 : 6, true);
        if (original)
        {
            Require(!discarded, "The original Discarded Supplies must expose their unguarded loot");
            return;
        }
        if (!discarded)
        {
            auto silk = Placements({206499}, map.GetId());
            Require(bool(silk), "Original Dustbelcher silk chests are required");
            gatherTo(silk, 62547, 2, false);
            abandon();
            Require(!player.HasItemCount(62544, 1) && !player.HasItemCount(62547, 1),
                "Abandoning either faction's quest must remove the actual meat and silk together");
            accept(*giver);
            auto freshMeat = Placements({206420,206498}, map.GetId());
            gatherTo(freshMeat, 62544, 6, false);
            silk = Placements({206499}, map.GetId());
            gatherTo(silk, 62547, 10, false);
        }
    }
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Native collection did not complete");
    Relocate(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = giver->GetGUID();
    if (quest->PackageID)
    {
        if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto choice : *choices)
                if (player.CanSelectQuestPackageItem(choice))
                {
                    reward.ItemChoiceID = choice->ItemID;
                    break;
                }
        Require(reward.ItemChoiceID != 0, "The original packaged reward needs a valid choice");
    }
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(questId), "The original receiver did not reward the finished collection");
    for (QuestObjective const& objective : quest->GetObjectives())
        Require(!player.HasItemCount(objective.ObjectID, 1), "The reward left unused quest inventory");
    std::cout << "PASS " << questId << " native object use, inventory, abandonment or reward at original receiver\n";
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
        LoadGameObjectModelList(argv[2]);
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeUnGoroBadlandsCollections.Baseline", false);
        LoadSupplyCollections(original);
        CheckCollection(24701, 38277, 176513, RACE_HUMAN, original);
        CheckCollection(27825, 46930, 123982, RACE_HUMAN, original);
        CheckCollection(27879, 46660, 124008, RACE_ORC, original);
        if (!original)
            CheckCollection(24865, 9270, 177174, RACE_HUMAN, false);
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
