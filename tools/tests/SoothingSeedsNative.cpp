#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 SowQuest = 24566;
constexpr uint32 AdderQuest = 24570;
constexpr uint32 LashvineQuest = 24571;
constexpr uint32 Seeds = 49882;
constexpr uint32 SowSpell = 70458;
constexpr uint32 Observation = 37726;
constexpr uint32 MuyohSpawn = 90263;
constexpr uint32 Plainstrider = 37091;
constexpr uint32 Terrortooth = 37090;
constexpr uint32 BeastSpawns[] = {89724, 89682, 89725, 89710, 89726, 89714};

void LoadSowing(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeSoothingSeeds.inc"
    );
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=24566");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24566 AND ID=265847");
    Require(rows && rows->GetRowCount() == 3 && addon && objective, "Original Sowing quests and objectives are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(LashvineQuest + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = LashvineQuest + 1;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto quest = quests[SowQuest];
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    Require(quest->SourceItemId == Seeds && quest->GetObjectives().front().ObjectID == Observation &&
        quest->GetObjectives().front().Amount == 6, "Wrong seeds or six-observation objective");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(90263,89724,89682,89725,89710,89726,89714)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24566,24570,24571)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24566,24570,24571)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(37090,37091)) OR (source_type=9 AND entryorguid BETWEEN 3709000 AND 3709002)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=70458");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=19 AND SourceEntry=24566) OR (SourceTypeOrReferenceId=17 AND SourceEntry=70458) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(37090,37091))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_barrens();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    std::cout << "CATALOG 70458=" << bool(sSpellMgr->GetSpellInfo(SowSpell)) << " 71428=" << bool(sSpellMgr->GetSpellInfo(71428))
        << " 72942=" << bool(sSpellMgr->GetSpellInfo(72942)) << '\n';
}

Position SowPosition(uint32 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->mapid == 1, "Original Southern Barrens actor missing");
    return {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
}

void UseSeeds(LootPlayer& player, Creature& target)
{
    Item* item = player.GetItemByEntry(Seeds);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "The actual carried Soothing Seeds are required");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = SowSpell;
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = target.GetGUID();
    player.SetOrientation(player.GetAngle(&target));
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 1800);
}

void SeedCooldown()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(3100));
    GameTime::UpdateGameTimers();
}

void AcceptSowing(LootPlayer& player, Creature const& muyoh)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = SowQuest;
    accept.QuestGiverGUID = muyoh.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void CheckSowing(Races race, bool baseline)
{
    Map southernBarrens(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Sowing a Solution probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer owner(session, southernBarrens, 2456600 + race, SowPosition(MuyohSpawn));
    owner.SetRace(race);
    owner.setFactionForRace(race);
    owner.SetLevel(30);
    owner.InitDisplayIds();
    owner.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    owner.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        owner.SetFloatValue(field, 1.0f);
    auto muyoh = southernBarrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 38314, MuyohSpawn));
    Require(muyoh && muyoh->hasQuest(SowQuest) && muyoh->hasInvolvedQuest(SowQuest), "Muyoh's original quest endpoints are required");
    AcceptSowing(owner, *muyoh);
    if (baseline)
        Require(owner.IsActiveQuest(SowQuest), "Original admission must reproduce missing quest prerequisites");
    else
    {
        Require(!owner.IsActiveQuest(SowQuest), "Quest could start before both native tasks were rewarded");
        auto& rewarded = const_cast<RewardedQuestSet&>(owner.getRewardedQuests());
        rewarded.insert(AdderQuest);
        AcceptSowing(owner, *muyoh);
        Require(!owner.IsActiveQuest(SowQuest), "Completing only Adder Subtraction admitted Sowing");
        rewarded.insert(LashvineQuest);
        AcceptSowing(owner, *muyoh);
    }
    Require(owner.GetQuestStatus(SowQuest) == QUEST_STATUS_INCOMPLETE && owner.HasItemCount(Seeds, 1),
        "The native quest did not give the real seeds");

    auto count = [&owner] { return owner.GetQuestObjectiveData(SowQuest, Observation); };
    auto targetAt = [&](unsigned i) {
        PlacePlayer(owner, southernBarrens, SowPosition(BeastSpawns[i]));
        return southernBarrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, (i % 2 == 0 ? Plainstrider : Terrortooth), BeastSpawns[i]));
    };
    auto first = targetAt(0);
    Require(first && first->IsAlive(), "Original Deviate Plainstrider missing");
    UseSeeds(owner, *first);
    Require(count() == 1, "A real seed hit on a Plainstrider must grant one original objective");
    if (!baseline)
        first->AI()->Reset();
    SeedCooldown();
    UseSeeds(owner, *first);
    std::cout << "CASE faction=" << unsigned(race) << " second native seed on original Plainstrider total=" << count() << std::endl;
    if (baseline)
    {
        Require(count() == 2, "The original Plainstrider event should repeat on one creature without a new spawn");
        std::cout << "EXPECTED_BROKEN missing prerequisites and same Plainstrider counted twice\n";
        return;
    }
    Require(count() == 1, "Repeated treatment of the same Plainstrider granted extra credit");
    for (unsigned i = 1; i < std::size(BeastSpawns); ++i)
    {
        SeedCooldown();
        auto target = targetAt(i);
        Require(target && target->IsAlive(), "Original Deviate actor missing");
        UseSeeds(owner, *target);
        Require(count() == i + 1, "One successful cast must observe exactly one of the original targets");
    }
    Require(owner.GetQuestStatus(SowQuest) == QUEST_STATUS_COMPLETE, "Six observations did not complete the quest");
    PlacePlayer(owner, southernBarrens, SowPosition(MuyohSpawn));
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = SowQuest;
    reward.QuestGiverGUID = muyoh->GetGUID();
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(owner.GetQuestRewardStatus(SowQuest), "Muyoh did not accept all six unique observations");
    std::cout << "PASS prerequisites, six actual seed hits on both Deviate types and Muyoh reward for race " << unsigned(race) << '\n';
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool baseline = sConfigMgr->GetBoolDefault("NativeSoothingSeeds.Baseline", false);
        LoadSowing(baseline);
        CheckSowing(RACE_HUMAN, baseline);
        CheckSowing(RACE_ORC, baseline);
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
