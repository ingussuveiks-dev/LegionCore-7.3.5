#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_searing_gorge();

namespace
{
constexpr uint32 FurnaceQuest = 27981, EmptyFlasks = 62826, FilledFlask = 62827, Fill = 88418;
constexpr uint32 Hansel = 14627, HanselSpawn = 178312;
constexpr uint32 Elementals[][2] = {{5852,178196}, {5855,178208}, {5850,178212}, {47553,178791},
    {5852,178213}, {5855,178214}, {5850,178215}, {5852,178223}, {5855,178224}, {5852,178226}};

void LoadFlaskQuest(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeSearingGorgeFlasks.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "The original Furnace Flasks quest must exist");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(FurnaceQuest + 1);
    indexed[FurnaceQuest] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(FurnaceQuest, quest);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=27981");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=27981");
    Require(addon && objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == FilledFlask &&
        objective->Fetch()[5].GetUInt32() == 10 && quest->SourceItemId == EmptyFlasks, "The ten original filled flasks and provided tool are required");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    if (original)
        quest->ItemDrop[0] = 0;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(178312,"
        "178196,178208,178212,178791,178213,178214,178215,178223,178224,178226,178227)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=27981");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27981");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(5850,5852,5855,47553)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(5850,5852,5855,47553) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=88418");
    if (original)
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE ScriptName='spell_searing_gorge_furnace_flasks'");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 4, "All original elemental loot tables must load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_searing_gorge();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseFlasks(LootPlayer& player, Creature& target)
{
    Item* flask = player.GetItemByEntry(EmptyFlasks);
    Require(flask && flask->IsInWorld() && player.CanUseItem(flask) == EQUIP_ERR_OK, "The issued flasks must be carried and usable");
    player.RemoveSpellCooldown(Fill);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Fill));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = flask->GetGUID();
    use.bagIndex = flask->GetBagSlot();
    use.slot = flask->GetSlot();
    use.Cast.SpellID = Fill;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckFlasks(Races race, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 entry, uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->id == entry && data->mapid == 0, "An original Searing Gorge placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
        Require(creature && creature->GetZoneId() == 51, "The original actor must spawn in Searing Gorge");
        return creature;
    };
    auto giver = actor(Hansel, HanselSpawn);
    auto session = [] { return new WorldSession(0, "Flask probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), map, 2798100 + race, giver->GetPosition());
    LootPlayer other(session(), map, 2798120 + race, player.GetPosition());
    for (LootPlayer* tester : {&player, &other})
    {
        tester->SetLevel(50);
        tester->SetRace(race);
        tester->setFactionForRace(race);
        tester->InitDisplayIds();
        tester->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            tester->SetFloatValue(field, 1.0f);
    }
    auto move = [&](LootPlayer& tester, Creature& target)
    {
        map.PlayerRelocation(&tester, target.GetPositionX() + 1, target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
    };
    auto accept = [&](LootPlayer& tester)
    {
        move(tester, *giver);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = giver->GetGUID();
        accept.QuestID = FurnaceQuest;
        tester.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(tester.GetQuestStatus(FurnaceQuest) == QUEST_STATUS_INCOMPLETE && tester.HasItemCount(EmptyFlasks), "Hansel must issue the actual flasks");
    };
    accept(player);
    UseFlasks(player, *giver);
    if (original)
    {
        Require(player.GetItemCount(FilledFlask) == 1 && giver->IsAlive(), "Original native flasks must create an item when pointed at Hansel");
        std::cout << "EXPECTED_BROKEN the original flasks fill while aimed at the living questgiver\n";
        return;
    }
    Require(!player.HasItemCount(FilledFlask), "An unrelated living actor yielded a flask");
    auto dead = actor(5850, 178227);
    move(player, *dead);
    player.DealDamage(dead, std::max(dead->GetHealth(), dead->GetHealth(&player)));
    UseFlasks(player, *dead);
    Require(dead->getDeathState() == CORPSE && !player.HasItemCount(FilledFlask), "A dead elemental yielded a flask");
    accept(other);
    unsigned stored = 0;
    for (auto const& placement : Elementals)
    {
        auto elemental = actor(placement[0], placement[1]);
        move(player, *elemental);
        float const scale = elemental->GetObjectScale();
        if (!stored)
        {
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
            {
                if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    continue;
                ItemPosCountVec destination;
                Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
                    player.StoreNewItem(destination, 25, true), "Could not fill the actual backpack");
            }
            UseFlasks(player, *elemental);
            Require(!player.HasItemCount(FilledFlask) && elemental->GetObjectScale() == scale, "A failed full-bag cast drained the elemental");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }
        auto const health = elemental->GetHealth();
        UseFlasks(player, *elemental);
        Require(player.GetItemCount(FilledFlask) == ++stored && elemental->IsAlive() && elemental->GetHealth() == health && elemental->GetObjectScale() < scale,
            "The native spell must store exactly one flask and shrink the actual elemental without inflicting damage");
        UseFlasks(player, *elemental);
        Require(player.GetItemCount(FilledFlask) == stored, "The same drained elemental supplied another flask");
        if (stored == 1)
        {
            move(other, *elemental);
            UseFlasks(other, *elemental);
            Require(!other.HasItemCount(FilledFlask), "A second player drained the same exhausted elemental");
            elemental->AI()->Reset();
            Require(elemental->GetObjectScale() == scale, "Elemental reset must restore its original model scale");
            UseFlasks(other, *elemental);
            Require(other.GetItemCount(FilledFlask) == 1, "The legitimately reset elemental must be available again");
        }
    }
    move(player, *giver);
    Require(player.GetQuestStatus(FurnaceQuest) == QUEST_STATUS_COMPLETE && giver->hasInvolvedQuest(FurnaceQuest), "Ten real filled flasks must complete the native quest");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = FurnaceQuest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(FurnaceQuest) && !player.HasItemCount(EmptyFlasks) && !player.HasItemCount(FilledFlask), "Hansel must consume both kinds of flasks");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = other.FindQuestSlot(FurnaceQuest);
    other.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(other.GetQuestStatus(FurnaceQuest) == QUEST_STATUS_NONE && !other.HasItemCount(EmptyFlasks) && !other.HasItemCount(FilledFlask),
        "Abandonment must clean the issued and collected flasks");
    std::cout << "PASS Hansel, all four genuine live elemental types, bag retry, drain/reset and ten flasks for " << unsigned(race) << '\n';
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
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeSearingGorgeFlasks.Baseline", false);
        LoadFlaskQuest(original);
        CheckFlasks(RACE_HUMAN, original);
        if (!original)
            CheckFlasks(RACE_ORC, original);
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
