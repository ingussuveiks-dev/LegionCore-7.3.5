#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "MapInstanced.h"
#include "SpellPackets.h"

void AddSC_instance_blackrock_depths();

namespace
{
constexpr uint32 Depths = 230, Anvil = 172911, AnvilSpawn = 104461;
constexpr uint32 ImbuedWeapon = 64313, BreakWeapon = 90332, WeaponCredit = 48524;

void LoadWeapons()
{
    auto quests = WorldDatabase.Query(
#include "NativeBlackrockWeapons.inc"
    );
    Require(quests && quests->GetRowCount() == 6, "All three Paladin quests and intros must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28474);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original Weapons of Darkness quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (!quest->PrevQuestID)
            continue;
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == WeaponCredit &&
            objective->Fetch()[5].GetUInt32() == 5 && quest->ItemDrop[1] == ImbuedWeapon && quest->ItemDropQuantity[1] == 5,
            "The original five broken weapons and quest loot reference must load");
        quest->prevQuests.push_back(quest->PrevQuestID);
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE weapon_fixture_spawns AS SELECT * FROM legion_world.creature "
        "WHERE map=230 AND id IN(8889,8890,8891,8892,8893,8894,8895,8898,8903)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(266138,264126,264543)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=104461 AND id=172911 AND map=230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28405,28466,28473)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28405,28466,28473)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Item=64313 AND LootMode=1");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 9, "Nine original Anvilrage sources must load");
    // Keep the database probabilities intact. High fixture rates make the original nonzero loot manifest deterministic.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 1000.0f);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_blackrock_depths();
    sScriptMgr->SwapScriptContext(true);
}

void CheckWeapons(Races race, uint32 questId, uint32 trainerSpawn, bool original)
{
    Map city(race == RACE_HUMAN ? 0 : 1, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Depths, 300);
    InstanceMap dungeon(Depths, 300, questId, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript(), "Blackrock Depths must use its native instance");
    auto data = sObjectMgr->GetCreatureData(trainerSpawn);
    Require(data && data->mapid == city.GetId(), "The original Paladin trainer must exist");
    city.LoadGrid(data->posX, data->posY);
    auto trainer = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(city.GetId(), data->id, trainerSpawn));
    Require(trainer, "An original Paladin trainer must publish");
    auto session = new WorldSession(0, "Blackrock weapons probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, city, uint64(questId) * 100 + 1, trainer->GetPosition());
    player.SetLevel(50);
    player.SetRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(!player.CanTakeQuest(quest, false), "Weapons of Darkness must require its original Paladin introduction");
    player.SetRewardedQuest(quest->PrevQuestID);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = trainer->GetGUID();
    accept.QuestID = questId;
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(ImbuedWeapon), "The placed trainer must offer the original quest");

    auto dwarves = WorldDatabase.Query("SELECT id,guid,position_x,position_y,position_z,orientation FROM weapon_fixture_spawns ORDER BY guid LIMIT 16");
    Require(dwarves && dwarves->GetRowCount() == 16, "Original Anvilrage placements are missing");
    auto lootDwarf = [&]
    {
        auto row = dwarves->Fetch();
        Position pos{row[2].GetFloat(),row[3].GetFloat(),row[4].GetFloat(),row[5].GetFloat()};
        PlacePlayer(player, dungeon, pos);
        Actor dwarf(&dungeon, row[0].GetUInt32(), row[1].GetUInt32(), pos);
        Require(dungeon.AddToMap(static_cast<Creature*>(&dwarf)), "An original Anvilrage actor could not publish");
        dwarf.LowerPlayerDamageReq(uint32(dwarf.GetMaxHealth()));
        dwarf.SetLootRecipient(&player);
        player.Kill(&dwarf, false);
        Require(dwarf.isDead(false), "An original Anvilrage actor must die before looting");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = dwarf.GetGUID();
        session->HandleLootUnit(open);
        if (auto personal = player.GetPersonalLoot(dwarf.GetGUID()); personal && !personal->isClear)
            TakeLoot(*session, player, *personal, ImbuedWeapon);
        if (!dwarf.loot.isClear)
            TakeLoot(*session, player, dwarf.loot, ImbuedWeapon);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = dwarf.GetGUID();
        session->HandleLootRelease(close);
        player.RemoveLoot(dwarf.GetGUID());
    };
    do
        lootDwarf();
    while (player.GetItemCount(ImbuedWeapon) < 5 && dwarves->NextRow());
    Require(player.GetItemCount(ImbuedWeapon) == 5, "Five loot packets must collect five genuine weapons");
    auto count = [&] { return player.GetQuestObjectiveData(questId, WeaponCredit); };
    auto startSmash = [&]
    {
        auto item = player.GetItemByEntry(ImbuedWeapon);
        Require(item && item->IsInWorld(), "The real carried weapon must exist");
        player.RemoveSpellCooldown(BreakWeapon);
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(BreakWeapon));
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = item->GetGUID();
        use.bagIndex = item->GetBagSlot();
        use.slot = item->GetSlot();
        use.Cast.SpellID = BreakWeapon;
        session->HandleUseItemOpcode(use);
    };
    auto smash = [&]
    {
        startSmash();
        Tick(player, 7000);
    };
    PlacePlayer(player, city, trainer->GetPosition());
    if (!original)
    {
        smash();
        Require(!count() && player.GetItemCount(ImbuedWeapon) == 5, "The cast away from the original Black Anvil must fail without consuming loot");
    }
    auto object = sObjectMgr->GetGOData(AnvilSpawn);
    Require(object && object->id == Anvil && object->mapid == Depths, "Original Black Anvil placement is missing");
    PlacePlayer(player, dungeon, {object->posX, object->posY, object->posZ, object->orientation});
    auto anvil = player.FindNearestGameObject(Anvil, 5.0f);
    Require(anvil && anvil->GetDBTableGUIDLow() == AnvilSpawn && anvil->GetGOInfo()->spellFocus.spellFocusType == 623,
        "The original anvil must publish its native focus");
    PlacePlayer(player, dungeon, anvil->GetNearPosition(2.0f, 0.0f));
    Require(player.IsWithinLOSInMap(anvil), "The player must stand within LOS of the original anvil");
    if (!original)
    {
        player.CastSpell(&player, BreakWeapon, true);
        Require(!count() && player.GetItemCount(ImbuedWeapon) == 5, "A bare spell invocation must not award or delete a weapon");
        startSmash();
        Require(player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The real weapon use must start its timed cast by the anvil");
        player.InterruptSpell(CURRENT_GENERIC_SPELL, true, true, BreakWeapon);
        Tick(player, 7000);
        Require(!count() && player.GetItemCount(ImbuedWeapon) == 5, "An interrupted break must preserve both the weapon and the objective");
    }
    for (uint32 expected = 1; expected <= 5; ++expected)
    {
        smash();
        if (count() != int32(expected) || player.GetItemCount(ImbuedWeapon) != (original ? 5 : 5 - expected))
            throw std::runtime_error("Unexpected native break for quest " + std::to_string(questId) + ": expected credit " +
                std::to_string(expected) + ", got credit " + std::to_string(count()) + " with " +
                std::to_string(player.GetItemCount(ImbuedWeapon)) + " weapons in inventory");
    }
    if (original)
    {
        std::cout << "PASS expected-broken baseline: " << questId << " grants five breaks and leaves all five weapons intact\n";
        return;
    }
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Five consumed weapons must complete the original quest");
    PlacePlayer(player, city, trainer->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = trainer->GetGUID();
    reward.QuestID = questId;
    auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(choices && !choices->empty(), "Original Paladin head armor rewards must exist");
    for (auto item : *choices)
        if (player.CanSelectQuestPackageItem(item))
        {
            reward.ItemChoiceID = item->ItemID;
            break;
        }
    Require(reward.ItemChoiceID && trainer->hasInvolvedQuest(questId), "An eligible reward choice and the original trainer are required");
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(questId) && player.HasItemCount(reward.ItemChoiceID), "The actual Paladin reward must publish");
    if (questId == 28473)
        Require(player.HasItemCount(25549), "The Blood Knight Tabard must remain an additional reward");
    std::cout << "PASS " << questId << " five original looted weapons consumed individually at the real Black Anvil and trainer reward\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{Depths,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{Depths,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(150000);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBlackrockWeapons.Baseline", false);
        LoadWeapons();
        CheckWeapons(RACE_HUMAN, 28405, 266138, original);
        CheckWeapons(RACE_TAUREN, 28466, 264126, original);
        CheckWeapons(RACE_BLOODELF, 28473, 264543, original);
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
