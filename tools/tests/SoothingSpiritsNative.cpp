#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_duskwood();

namespace
{
constexpr uint32 SoothingQuest = 26777;
constexpr uint32 Censer = 60225;
constexpr uint32 SummonCloud = 82194;
constexpr uint32 Spirit = 43923;
constexpr uint32 SpiritCredit = 43930;
constexpr uint32 SisterSpawn = 124595;
constexpr uint32 SpiritSpawns[] = {124521, 124569, 124577, 124579, 124580};

void LoadSoothingQuest()
{
    auto row = WorldDatabase.Query(
#include "NativeSoothingSpirits.inc"
    );
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=26777");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26777 AND ID=266610");
    Require(row && addon && objective, "The original quest, censer and soothing objective are missing");
    auto quest = new Quest(row->Fetch());
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(SoothingQuest + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = SoothingQuest + 1;
    quests[SoothingQuest] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(SoothingQuest, quest);
    Require(quest->SourceItemId == Censer && quest->GetObjectives().front().ObjectID == SpiritCredit &&
        quest->GetObjectives().front().Amount == 5, "Wrong censer or five-spirit objective");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(124595,124521,124569,124577,124579,124580)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=26777");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=26777");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(43923,43925)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=82194");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_duskwood();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();

    auto spell = sSpellMgr->GetSpellInfo(SummonCloud);
    auto original = spell ? spell->GetEffect(EFFECT_0) : nullptr;
    Require(original && original->Effect == SPELL_EFFECT_SUMMON && original->MiscValue == 43925 && original->MiscValueB == 64,
        "The original censer summon/properties are required");
}

Position SoothingPosition(uint32 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->mapid == 0, "An original Duskwood placement is missing");
    return {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
}

void UseCenser(LootPlayer& player)
{
    auto item = player.GetItemByEntry(Censer);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "The actual carried Holy Censer is required");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = SummonCloud;
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 1000);
}

void CheckSoothing(bool baseline)
{
    Map duskwood(0, 300, 0, DIFFICULTY_NONE);
    auto session = [] { return new WorldSession(0, "Soothing Spirits probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer owner(session(), duskwood, 2677701, SoothingPosition(SisterSpawn));
    LootPlayer other(session(), duskwood, 2677702, SoothingPosition(SisterSpawn));
    for (LootPlayer* player : {&owner, &other})
    {
        player->SetRace(RACE_HUMAN);
        player->setFactionForRace(RACE_HUMAN);
        player->SetLevel(25);
        player->InitDisplayIds();
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto sister = duskwood.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 43731, SisterSpawn));
    Require(sister && sister->hasQuest(SoothingQuest) && sister->hasInvolvedQuest(SoothingQuest), "Missing the placed Sister Elsington");
    for (LootPlayer* player : {&owner, &other})
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = SoothingQuest;
        packet.QuestGiverGUID = sister->GetGUID();
        player->GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(player->GetQuestStatus(SoothingQuest) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(Censer, 1),
            "Original quest acceptance must provision the Holy Censer");
        PlacePlayer(*player, duskwood, SoothingPosition(SpiritSpawns[0]));
    }

    auto count = [](Player& player) { return player.GetQuestObjectiveData(SoothingQuest, SpiritCredit); };
    auto first = duskwood.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Spirit, SpiritSpawns[0]));
    Require(first && first->IsAlive(), "The first placed Forlorn Spirit is missing");
    if (!baseline)
    {
        Require(owner.CastSpell(&owner, SummonCloud, false) != SPELL_CAST_OK && first->IsAlive() && !count(owner) && !count(other),
            "The spell without the actual censer may not take a spirit");
    }
    UseCenser(owner);
    std::cout << "CASE first native censer: owner=" << count(owner) << " nearby=" << count(other) << " spiritAlive=" << first->IsAlive() << std::endl;
    if (baseline)
    {
        Require(count(owner) != 1 || count(other) != 0, "The original cloud must reproduce missing or foreign-player credit");
        std::cout << "EXPECTED_BROKEN original incense does not resolve exclusively to its caster\n";
        return;
    }
    Require(count(owner) == 1 && count(other) == 0 && first->IsDespawn(), "The first cloud must soothe one spirit for the censer user exclusively");
    std::list<Creature*> clouds;
    owner.GetCreatureListWithEntryInGrid(clouds, 43925, 10.0f);
    auto cloud = clouds.size() == 1 ? clouds.front()->ToTempSummon() : nullptr;
    Require(cloud && cloud->GetSummonerGUID() == owner.GetGUID() && cloud->HasAura(82199),
        "The actual owner cloud must start its original periodic visual aura");
    UseCenser(other);
    Require(count(owner) == 1 && !count(other), "The same spirit was counted twice across competing casts");

    for (unsigned i = 1; i < std::size(SpiritSpawns); ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5100));
        GameTime::UpdateGameTimers();
        PlacePlayer(owner, duskwood, SoothingPosition(SpiritSpawns[i]));
        UseCenser(owner);
        Require(count(owner) == i + 1 && count(other) == 0, "One real use must soothe exactly one original spirit");
    }
    Require(owner.GetQuestStatus(SoothingQuest) == QUEST_STATUS_COMPLETE, "Five native incense uses did not complete the quest");
    PlacePlayer(owner, duskwood, SoothingPosition(SisterSpawn));
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = SoothingQuest;
    packet.QuestGiverGUID = sister->GetGUID();
    owner.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(owner.GetQuestRewardStatus(SoothingQuest) && other.GetQuestStatus(SoothingQuest) == QUEST_STATUS_INCOMPLETE,
        "Quest reward at Sister Elsington or nearby player isolation failed");
    std::cout << "PASS five native censer summons, one original spirit per cast, nearby-player isolation and Sister Elsington reward\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadSoothingQuest();
        CheckSoothing(sConfigMgr->GetBoolDefault("NativeSoothingSpirits.Baseline", false));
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
