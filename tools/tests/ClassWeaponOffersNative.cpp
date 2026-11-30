#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "GameObjectModel.h"

namespace
{
struct Route
{
    uint32 Intro;
    uint32 Weapon;
    uint32 Starter;
    ObjectGuid::LowType StarterSpawn;
    uint32 Trainer;
    ObjectGuid::LowType TrainerSpawn;
    uint32 OldTrainer;
    Classes RequiredClass;
    uint32 Item;
    uint32 Boss;
    ObjectGuid::LowType BossSpawn;
    uint32 Receiver;
    ObjectGuid::LowType ReceiverSpawn;
    uint32 AllianceQuest;
};

constexpr Route Routes[] = {
    {27280, 27397, 51639, 94454, 72939, 264799, 3344, CLASS_SHAMAN, 60881, 46963, 194602, 3355, 264972, 27353},
    {27282, 27402, 43881, 94456, 88705, 264108, 3326, CLASS_WARLOCK, 60882, 46964, 194603, 3345, 264730, 27355}
};

constexpr uint32 BookId = 60873;
constexpr uint32 EssenceId = 60875;

void LoadRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeClassWeaponOffers.inc"
    );
    Require(rows && rows->GetRowCount() == 6, "The class weapon quests or introductions are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(27404);
    sQuestDataStore->*Access(QuestMaxTag{}) = 27403;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(27280,27282,27397,27402)");
    Require(addons && addons->GetRowCount() == 4, "The original class masks and prerequisite metadata are missing");
    do
    {
        auto fields = addons->Fetch();
        auto quest = quests[fields[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(fields);
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto collect = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(27353,27355,27397,27402) ORDER BY QuestID,StorageIndex");
    Require(collect && collect->GetRowCount() == 12, "The original Shadowfang Keep objectives are missing");
    do
    {
        auto fields = collect->Fetch();
        auto quest = quests[fields[1].GetUInt32()];
        Require(fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM, "The weapon quest objective type changed");
        quest->LoadQuestObjective(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (collect->NextRow());

    for (auto route : Routes)
    {
        auto mask = 1u << (route.RequiredClass - 1);
        Require(quests[route.Intro]->AllowableClasses == mask && quests[route.Weapon]->AllowableClasses == mask &&
            quests[route.Weapon]->PrevQuestID == int32(route.Intro) && quests[route.Intro]->NextQuestID == int32(route.Weapon) &&
            quests[route.Intro]->NextQuestIdChain == route.Weapon,
            "The native class and rewarded introduction gates changed");
        auto prior = WorldDatabase.PQuery("SELECT (SELECT COUNT(*) FROM creature WHERE id=%u),"
            "(SELECT COUNT(*) FROM creature_queststarter WHERE id=%u AND quest=%u)",
            route.OldTrainer, route.OldTrainer, route.Weapon);
        Require(prior && !prior->Fetch()[0].GetUInt32() && prior->Fetch()[1].GetUInt32() == 1,
            "The old offer must continue referencing the original unplaced trainer");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE shadowfang_fixture_spawns AS SELECT * FROM legion_world.creature "
        "WHERE map=33 AND (spawnMask & 2) AND phaseMask=1 AND id IN(3872,3873,3875,3877,47231,47232,46963,46964)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(94454,94456,264799,264108,264972,264730)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27280,27282,27397,27402)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27280,27282,27397,27402)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void PlacePlayer(LootPlayer& player, Map& map, Position const& position)
{
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.GetMapRef().unlink();
    player.ResetMap();
    player.Relocate(position);
    player.SetMap(&map);
    map.LoadGrid(position.GetPositionX(), position.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    if (map.IsDungeon())
        player.GetMapRef().link(&map, &player);
    player.Unit::AddToWorld();
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

class PlacedBook : public GameObject
{
public:
    PlacedBook(Map& map, Field* row)
    {
        m_DBTableGuid = row[0].GetUInt32();
        Position position{row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat()};
        G3D::Quat rotation{row[5].GetFloat(), row[6].GetFloat(), row[7].GetFloat(), row[8].GetFloat()};
        map.LoadGrid(position.GetPositionX(), position.GetPositionY());
        Require(Create(m_DBTableGuid, 205476, &map, 1, position, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "The original Book of Lost Souls could not be published");
        Update(10000);
    }

    ~PlacedBook() override
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void TakeLoot(WorldSession& session, LootPlayer& player, Loot& loot, uint32 itemId, bool expected = true)
{
    WorldPackets::Loot::LootResponse visible;
    loot.BuildLootResponse(visible, &player, ALL_PERMISSION);
    for (auto const& item : visible.Items)
    {
        if (item.Loot.ItemID != itemId)
            continue;
        Require(expected, "Quest-only loot was visible outside its accepted objective");
        WorldPackets::Loot::AutoStoreLootItem packet{WorldPacket(CMSG_LOOT_ITEM)};
        packet.Loot.push_back({loot.GetGUID(), item.LootListID});
        session.HandleAutostoreLootItemOpcode(packet);
    }
}

void LoadDungeonLoot(bool baseline)
{
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sWorld->setRate(RATE_DROP_ITEM_POOR, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Poor", 1));
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Normal", 1));
    sWorld->setBoolConfig(CONFIG_DROP_DUNGEON_ONLY_X1, sConfigMgr->GetBoolDefault("Rate.Drop.Dungeon", false));
    auto load = [](LootStore& store, std::string const& filter, uint32 count)
    {
        auto& table = store.*Access(LootTableNameTag{});
        auto original = table;
        table += filter;
        auto loaded = (store.*Access(LoadLootTableTag{}))();
        table = original;
        Require(loaded == count, "The original Shadowfang quest loot rows did not load");
    };
    load(LootTemplates_Creature, " WHERE (Entry IN(3872,3873,3875,3877,47231,47232) AND Item=60875) OR "
        "(Entry=46963 AND Item=60881) OR (Entry=46964 AND Item=60882)", 8);
    load(LootTemplates_Gameobject, " WHERE Entry=34671 AND Item=60873", 1);
    sQuestDataStore->LoadGameObjectForQuests();
    auto source = WorldDatabase.Query("SELECT Item,Chance,QuestRequired,LootMode,GroupId,MinCount,MaxCount FROM creature_loot_template "
        "WHERE (Entry=46963 AND Item=60881) OR (Entry=46964 AND Item=60882) UNION ALL "
        "SELECT Item,Chance,QuestRequired,LootMode,GroupId,MinCount,MaxCount FROM gameobject_loot_template WHERE Entry=34671 AND Item=60873");
    Require(source && source->GetRowCount() == 3, "The original unique quest sources are missing");
    do
    {
        auto row = source->Fetch();
        auto item = row[0].GetUInt32();
        float chance = row[1].GetFloat();
        Require(row[2].GetBool() && row[3].GetUInt16() == 1 && !row[4].GetUInt8() && row[5].GetUInt32() == 1 && row[6].GetUInt32() == 1,
            "The unique quest item became ordinary, grouped or multi-count loot");
        Require(baseline ? (item == BookId ? chance < 100.0f : chance < 3.0f) : chance == (item == 60881 ? 10.0f : 100.0f),
            "The expected unique quest loot rates did not load");
        LootStoreItem entry(item, 0, 0, chance, true, 1, 0, 1, 1);
        unsigned hits = 0;
        for (unsigned attempt = 0; attempt < 256; ++attempt)
            hits += entry.Roll(false, true);
        Require((!baseline && item != 60881) ? hits == 256 : hits < 256, "Native rolls did not match guaranteed or chance-based loot");
        std::cout << (baseline ? "EXPECTED_BROKEN" : "PASS") << " quest loot " << item << " configured " << chance
            << "% and rolled " << hits << " of 256\n";
    } while (source->NextRow());
}

void CheckDungeon(Route const& route, WorldSession& session, LootPlayer& player, Map& dungeon, Map& city, Creature const& receiver)
{
    auto book = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE guid=65880 AND id=205476 AND map=33 AND (spawnMask & 2) AND phaseMask=1");
    Require(book && book->GetRowCount() == 1, "The real normal-mode library book is missing");
    {
        PlacedBook source(dungeon, book->Fetch());
        PlacePlayer(player, dungeon, source.GetPosition());
        Require(source.GetGOInfo()->GetLootId() == 34671 && source.GetGOInfo()->GetLockId() == 1691 && source.ActivateToQuest(&player),
            "The original book loot, lock or quest marker changed");
        auto open = sSpellMgr->GetSpellInfo(3365);
        Require(open && open->GetEffect(EFFECT_0, DIFFICULTY_NONE)->Effect == SPELL_EFFECT_OPEN_LOCK,
            "Original opening spell 3365 is missing");
        Require(dungeon.GetGameObject(source.GetGUID()) == &source && player.IsInMap(&source) && player.IsWithinDistInMap(&source, INTERACTION_DISTANCE),
            "The native object and player did not share a reachable dungeon grid");
        Require(player.CastSpell(&source, 3365, false) == SPELL_CAST_OK, "The library book did not accept its native opening spell");
        Tick(player, 6000);
        Require(player.GetLootGUID() == source.GetGUID(), "The native book loot window was not recorded");
        TakeLoot(session, player, source.loot, BookId);
        Require(player.GetItemCount(BookId, false) == 1, "The opening and take packets did not award the book");
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = source.GetGUID();
        session.HandleLootRelease(close);
    }

    auto weapon = sQuestDataStore->GetQuestTemplate(route.Weapon);
    auto ghosts = WorldDatabase.Query("SELECT id,guid,position_x,position_y,position_z,orientation FROM shadowfang_fixture_spawns "
        "WHERE id IN(3872,3873,3875,3877,47231,47232) "
        "ORDER BY POW(position_x+233,2)+POW(position_y-2100,2)");
    Require(ghosts && ghosts->GetRowCount() == 41, "The original normal Shadowfang ghost population changed");
    auto kill = [&](uint32 entry, ObjectGuid::LowType guid, Position const& position, uint32 itemId, bool usePet, bool eligible)
    {
        dungeon.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        Actor victim(&dungeon, entry, guid, position);
        Require(dungeon.AddToMap(static_cast<Creature*>(&victim)), "The original quest-loot actor could not enter the map");
        victim.LowerPlayerDamageReq(uint32(victim.GetMaxHealth()));
        victim.SetLootRecipient(&player);
        if (usePet)
        {
            LootPet pet(player, dungeon);
            pet.Kill(&victim, false);
        }
        else
            player.Kill(&victim, false);
        Require(victim.isDead(false), "Native kill did not produce the corpse");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = victim.GetGUID();
        session.HandleLootUnit(open);
        if (auto personal = player.GetPersonalLoot(victim.GetGUID()); personal && !personal->isClear)
            TakeLoot(session, player, *personal, itemId, eligible);
        if (!victim.loot.isClear)
            TakeLoot(session, player, victim.loot, itemId, eligible);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = victim.GetGUID();
        session.HandleLootRelease(close);
        player.RemoveLoot(victim.GetGUID());
    };
    do
    {
        auto row = ghosts->Fetch();
        kill(row[0].GetUInt32(), row[1].GetUInt32(), {row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat(), row[5].GetFloat()},
            EssenceId, false, true);
    } while (player.GetItemCount(EssenceId, false) < 5 && ghosts->NextRow());
    Require(player.GetItemCount(EssenceId, false) == 5 && !player.CanRewardQuest(weapon, false),
        "Exactly five pieces of essence must come from the ghosts, and they cannot replace the boss item");

    auto boss = WorldDatabase.PQuery("SELECT position_x,position_y,position_z,orientation FROM shadowfang_fixture_spawns "
        "WHERE guid=%u AND id=%u", route.BossSpawn, route.Boss);
    Require(boss && boss->GetRowCount() == 1, "The original normal dungeon boss is missing");
    auto row = boss->Fetch();
    Position bossPosition{row[0].GetFloat(), row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat()};
    unsigned attempts = route.Item == 60881 ? 160 : 1;
    for (unsigned trial = 0; trial < attempts && !player.GetItemCount(route.Item, false); ++trial)
        kill(route.Boss, route.BossSpawn, bossPosition, route.Item, route.RequiredClass == CLASS_WARLOCK, true);
    Require(player.GetItemCount(route.Item, false) == 1 && player.CanRewardQuest(weapon, false),
        "The boss corpse did not supply the needed final objective");

    PlacePlayer(player, city, receiver.GetPosition());
    uint32 rewardItem = weapon->RewardItemId[0];
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    if (weapon->PackageID)
    {
        auto items = sDB2Manager.GetQuestPackageItems(weapon->PackageID);
        Require(items && items->size() == 2, "The original choice of shaman axes is missing");
        for (auto item : *items)
            if (player.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = rewardItem = item->ItemID;
                break;
            }
    }
    Require(rewardItem && receiver.hasInvolvedQuest(route.Weapon), "The actual reward item or end NPC is missing");
    reward.QuestID = route.Weapon;
    reward.QuestGiverGUID = receiver.GetGUID();
    session.HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Weapon) && player.GetItemCount(rewardItem, false) == 1 &&
        !player.HasItemCount(BookId, 1) && !player.HasItemCount(EssenceId, 1) && !player.HasItemCount(route.Item, 1),
        "The actual smith or trainer did not exchange all three objectives for the original class weapon");
    std::cout << "PASS actual loot packets for quest " << route.Weapon << " and reward " << rewardItem << " at " << route.Receiver << '\n';

    PlacePlayer(player, dungeon, bossPosition);
    if (route.Item == 60882)
        kill(route.Boss, route.BossSpawn, bossPosition, route.Item, true, false);
    auto alliedRace = route.RequiredClass == CLASS_SHAMAN ? RACE_DRAENEI : RACE_HUMAN;
    player.SetRace(alliedRace);
    player.setFactionForRace(alliedRace);
    auto ally = sQuestDataStore->GetQuestTemplate(route.AllianceQuest);
    Require(ally && player.CanTakeQuest(ally, false), "The corresponding Alliance quest is not eligible for the same class");
    player.AddQuest(ally, nullptr);
    for (unsigned trial = 0; trial < attempts && !player.GetItemCount(route.Item, false); ++trial)
        kill(route.Boss, route.BossSpawn, bossPosition, route.Item, false, true);
    Require(player.GetItemCount(route.Item, false) == 1, "The matching Alliance quest lost access to the shared boss item");
    PlacePlayer(player, city, receiver.GetPosition());
}

void Check(Route route, bool baseline)
{
    auto start = sObjectMgr->GetCreatureData(route.StarterSpawn);
    auto finish = sObjectMgr->GetCreatureData(route.TrainerSpawn);
    Require(start && finish && start->mapid == 1 && finish->mapid == 1 && start->id == route.Starter && finish->id == route.Trainer,
        "The real Thunder Bluff and Orgrimmar trainers are not present");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    InstanceMap dungeon(33, 300, 9999994, DIFFICULTY_NORMAL, nullptr);
    auto session = new WorldSession(0, "Class weapon offer probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, route.Intro, {start->posX, start->posY, start->posZ, start->orientation});
    player.SetLevel(30);
    player.SetRace(RACE_ORC);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.RequiredClass);
    player.setFactionForRace(RACE_ORC);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto starter = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Starter, route.StarterSpawn));
    Require(starter && starter->hasQuest(route.Intro), "The original starter did not offer this introduction");
    map.LoadGrid(finish->posX, finish->posY);
    auto trainer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Trainer, route.TrainerSpawn));
    Require(trainer && trainer->hasInvolvedQuest(route.Intro), "The new trainer cannot receive the original introduction");
    auto accept = [&](Creature const& actor, uint32 quest)
    {
        map.PlayerRelocation(&player, actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ(), actor.GetOrientation());
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = actor.GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto weapon = sQuestDataStore->GetQuestTemplate(route.Weapon);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "The follow-up bypassed the rewarded introduction");
    accept(*starter, route.Intro);
    Require(player.GetQuestStatus(route.Intro) == QUEST_STATUS_COMPLETE, "The original travel introduction did not enter the log");
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "Completion without turn-in admitted the weapon quest");
    WorldPackets::Quest::QuestGiverChooseReward turnIn{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    turnIn.QuestID = route.Intro;
    turnIn.QuestGiverGUID = trainer->GetGUID();
    session->HandleQuestGiverChooseReward(turnIn);
    Require(player.GetQuestRewardStatus(route.Intro) && player.CanTakeQuest(weapon, false), "The actual Orgrimmar trainer could not turn in the introduction");
    if (baseline)
    {
        Require(!trainer->hasQuest(route.Weapon) && !player.GetNextQuest(trainer->GetGUID(), sQuestDataStore->GetQuestTemplate(route.Intro)),
            "The baseline must lack the class weapon offer");
        std::cout << "EXPECTED_BROKEN completed " << route.Intro << " at " << route.Trainer << " with no offer for " << route.Weapon << '\n';
        return;
    }
    Require(trainer->hasQuest(route.Weapon) && player.GetNextQuest(trainer->GetGUID(), sQuestDataStore->GetQuestTemplate(route.Intro)) == weapon,
        "Returning the introduction did not admit the original next-quest window");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_NONE, "A wrong class accepted the original weapon quest");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.RequiredClass);
    player.SetRace(RACE_HUMAN);
    Require(!player.CanTakeQuest(weapon, false), "A wrong faction could take the original Horde weapon quest");
    player.SetRace(RACE_ORC);
    accept(*trainer, route.Weapon);
    Require(player.GetQuestStatus(route.Weapon) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(weapon, false),
        "The required class could not accept the next quest or bypassed the Shadowfang Keep supplies");
    std::cout << "PASS native " << route.Intro << " hand-in, " << route.Trainer << " follow-up " << route.Weapon
        << " offer and acceptance, class and predecessor gates, and real objective requirements\n";
    if (sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.Dungeon", false))
    {
        auto placement = sObjectMgr->GetCreatureData(route.ReceiverSpawn);
        Require(placement && placement->id == route.Receiver, "The original final reward NPC is missing");
        map.LoadGrid(placement->posX, placement->posY);
        auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Receiver, route.ReceiverSpawn));
        Require(receiver, "The final reward actor was not published");
        CheckDungeon(route, *session, player, dungeon, map, *receiver);
    }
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private trainer fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}},{33,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}},{33,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadRoutes();
        if (sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.Dungeon", false))
            LoadDungeonLoot(sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.LootBaseline", false));
        for (auto route : Routes)
            if (!sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.LootBaseline", false))
                Check(route, sConfigMgr->GetBoolDefault("NativeClassWeaponOffers.Baseline", false));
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
