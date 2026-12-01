#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_burning_steppes();

namespace
{
constexpr uint32 Worg = 9697, Saw = 63427, Meat = 63424, Harvest = 89776;
constexpr uint32 WorgSpawns[] = {95278, 95280, 95289, 95290, 95305, 95385, 95406, 95407,
    95408, 95409, 95410, 95412, 95413, 95414, 95449, 95471};

struct WorgProbePet : LootPet
{
    WorgProbePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadWorgQuests(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeBurningSteppesWorgs.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both original faction offers must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28446);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(addon && objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Meat &&
            objective->Fetch()[5].GetUInt32() == 40 && quest->SourceItemId == Saw, "The real forty-meat objective and issued saw are required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (original)
            quest->ItemDrop[0] = 0;
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(95629,257114,95431,"
        "95278,95280,95289,95290,95305,95385,95406,95407,95408,95409,95410,95412,95413,95414,95449,95471)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28313,28445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28313,28445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(9697,7040)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(9697,7040) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=89776");
    if (original)
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE ScriptName='spell_burning_steppes_worgsaw'");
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
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 2, "Both original native creature loot tables must load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_burning_steppes();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseSaw(LootPlayer& player, Creature& target)
{
    Item* saw = player.GetItemByEntry(Saw);
    Require(saw && saw->IsInWorld() && player.CanUseItem(saw) == EQUIP_ERR_OK, "The issued Worgsaw must be carried and usable");
    player.RemoveSpellCooldown(Harvest);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Harvest));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = saw->GetGUID();
    use.bagIndex = saw->GetBagSlot();
    use.slot = saw->GetSlot();
    use.Cast.SpellID = Harvest;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckWorgQuest(Races race, uint32 quest, uint32 giverId, uint32 giverSpawn, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 guid, uint32 entry)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->id == entry && data->mapid == 0, "An original Burning Steppes placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
        Require(creature && creature->GetZoneId() == 46, "The actual actor must spawn in Burning Steppes");
        return creature;
    };
    auto giver = actor(giverSpawn, giverId);
    auto session = [] { return new WorldSession(0, "Worg probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), map, 2831301 + race, giver->GetPosition());
    LootPlayer bystander(session(), map, 2831320 + race, giver->GetPosition());
    for (LootPlayer* tester : {&player, &bystander})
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
        accept.QuestID = quest;
        tester.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(tester.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && tester.HasItemCount(Saw, 1), "The proper faction giver must issue the real saw");
    };
    accept(player);
    UseSaw(player, *giver);
    if (original)
    {
        Require(player.GetItemCount(Meat) >= 3 && player.GetItemCount(Meat) <= 5 && giver->IsAlive(), "Original native saw must create meat from a living giver");
        std::cout << "EXPECTED_BROKEN the original saw creates native Worg meat while aimed at a living questgiver\n";
        return;
    }
    Require(!player.HasItemCount(Meat), "An unrelated living actor yielded native Worg meat");
    auto wrong = actor(95431, 7040);
    move(player, *wrong);
    player.DealDamage(wrong, std::max(wrong->GetHealth(), wrong->GetHealth(&player)));
    UseSaw(player, *wrong);
    Require(wrong->getDeathState() == CORPSE && !player.HasItemCount(Meat), "An unrelated genuine corpse yielded Worg meat");
    auto first = actor(WorgSpawns[0], Worg);
    move(player, *first);
    UseSaw(player, *first);
    Require(!player.HasItemCount(Meat), "A living Worg yielded quest meat");
    accept(bystander);
    for (unsigned index = 0; index < std::size(WorgSpawns) && player.GetItemCount(Meat) < 40; ++index)
    {
        auto worg = actor(WorgSpawns[index], Worg);
        move(player, *worg);
        if (index == 0)
        {
            WorgProbePet pet(player, map);
            pet.DealDamage(worg, std::max(worg->GetHealth(), worg->GetHealth(&pet)));
            move(bystander, *worg);
            UseSaw(bystander, *worg);
            Require(!bystander.HasItemCount(Meat), "An unrelated tap obtained meat from the pet's corpse");
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
            {
                if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    continue;
                ItemPosCountVec destination;
                Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
                    player.StoreNewItem(destination, 25, true), "Could not fill the actual backpack");
            }
            UseSaw(player, *worg);
            Require(!player.HasItemCount(Meat) && worg->getDeathState() == CORPSE, "Full-bag use consumed the corpse or awarded an item");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }
        else
            player.DealDamage(worg, std::max(worg->GetHealth(), worg->GetHealth(&player)));
        Require(worg->getDeathState() == CORPSE && worg->isTappedBy(&player), "Native combat did not leave the owner an eligible corpse");
        uint32 const before = player.GetItemCount(Meat);
        UseSaw(player, *worg);
        uint32 const after = player.GetItemCount(Meat);
        Require(after - before >= 3 && after - before <= 5, "The actual saw must preserve its native 3–5 item roll");
        UseSaw(player, *worg);
        Require(player.GetItemCount(Meat) == after, "The same corpse was harvested twice by one player");
        if (index == 0)
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(quest);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE && !player.HasItemCount(Meat) && !player.HasItemCount(Saw),
                "Abandon must clean its real saw and gathered meat");
            accept(player);
            move(player, *worg);
            UseSaw(player, *worg);
            Require(!player.HasItemCount(Meat), "Re-accepting alone must not make a previously collected corpse fresh");
        }
    }
    move(player, *giver);
    Require(player.GetItemCount(Meat) >= 40 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && giver->hasInvolvedQuest(quest),
        "The original route must produce forty carried meat through fresh corpses");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Saw) && !player.HasItemCount(Meat),
        "The original receiver must clean up the saw and any excess meat");
    std::cout << "PASS Worg quest " << quest << " real faction giver, pet corpse, native item quantities, full-bag retry, abandonment and reward\n";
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
        bool const original = sConfigMgr->GetBoolDefault("NativeBurningSteppesWorgs.Baseline", false);
        LoadWorgQuests(original);
        CheckWorgQuest(RACE_HUMAN, 28313, 48307, 95629, original);
        CheckWorgQuest(RACE_ORC, 28445, 48569, 257114, original);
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
