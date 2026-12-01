#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 QuestId = 25027;
constexpr uint32 Staff = 52073;
constexpr uint32 StaffSpell = 73141;
constexpr uint32 Matriarch = 38941;
constexpr uint32 Crone = 38940;
constexpr uint32 Vine = 38942;

struct BramblestaffPet : LootPet
{
    BramblestaffPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadBramblestaff(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeBramblestaff.inc"
    );
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,"
        "RequiredMaxRepFaction,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=25027");
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=25027 ORDER BY StorageIndex");
    Require(rows && addons && objectives && objectives->GetRowCount() == 3, "Missing native Bramblestaff quest data");
    auto quest = new Quest(rows->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = QuestId + 1;
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    quest->LoadQuestTemplateAddon(addons->Fetch());
    do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(90229,90292,90293,90295)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=25027");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=25027");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(38940,38941,38942) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=73141");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=38940");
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
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The crones' existing loot rows did not load");
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!baseline)
        AddSC_the_barrens();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Position SpawnPosition(uint32 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->mapid == 1, "Original Southern Barrens spawn missing");
    return {data->posX, data->posY, data->posZ, data->orientation};
}

void CastStaff(LootPlayer& player, Creature& target)
{
    Item* item = player.GetItemByEntry(Staff);
    Require(item && item->IsInWorld(), "Native item use needs a carried staff");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = StaffSpell;
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = target.GetGUID();
    player.SetOrientation(player.GetAngle(&target));
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 1500);
}

void CheckBramblestaff(bool baseline)
{
    Map barrens(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Bramblestaff probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, barrens, 2502701, SpawnPosition(90229));
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);

    auto teegan = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 38871, 90229));
    Require(teegan && teegan->hasQuest(QuestId) && teegan->hasInvolvedQuest(QuestId), "Teegan's live offer and reward required");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = teegan->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Staff, 1), "Teegan did not provision the staff");

    Position approach = SpawnPosition(90293);
    approach.m_positionX += 6.0f;
    PlacePlayer(player, barrens, approach);
    auto matriarch = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Matriarch, 90293));
    auto first = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Crone, 90292));
    auto second = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Crone, 90295));
    Require(matriarch && first && second && matriarch->IsAlive(), "Original Three-Tooth and her two crones required");
    auto progress = [&](uint32 entry) { return player.GetQuestObjectiveData(QuestId, entry); };

    auto findVine = [&] { return matriarch->FindNearestCreature(Vine, 20.0f, true); };
    if (!baseline)
    {
        CastStaff(player, *first);
        Require(!findVine() && first->IsAlive(), "A different target accepted the staff");
    }
    CastStaff(player, *matriarch);
    Creature* vine = findVine();
    Require(!progress(Matriarch) && !progress(Crone), "The item granted credit before death");
    if (baseline)
    {
        Require(!vine && matriarch->IsAlive(), "The original dummy unexpectedly started a vine");
        std::cout << "EXPECTED_BROKEN the original item cast creates no vine and leaves Three-Tooth alive\n";
        return;
    }

    auto board = [&](Creature* carrier)
    {
        Require(carrier && carrier->GetVehicleKit(), "The native spell did not summon the real vine carrier");
        for (uint32 step = 0; step < 15 && matriarch->GetVehicleBase() != carrier; ++step)
            matriarch->Unit::Update(100);
        Require(matriarch->GetVehicleBase() == carrier && carrier->GetVehicleKit()->GetPassenger(0) == matriarch,
            "Three-Tooth did not enter the real vine seat");
    };
    board(vine);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    session->HandleQuestLogRemoveQuest(abandon);
    matriarch->AI()->UpdateAI(100);
    barrens.RemoveAllObjectsInRemoveList();
    Require(matriarch->IsAlive() && !matriarch->GetVehicleBase() && !findVine() && !player.HasItemCount(Staff, 1),
        "Abandoning left a passenger, a vine, or an active staff item");

    PlacePlayer(player, barrens, SpawnPosition(90229));
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Staff, 1), "Teegan did not replace the staff on retry");
    PlacePlayer(player, barrens, approach);
    auto spell = sSpellMgr->GetSpellInfo(StaffSpell);
    auto delay = std::max<double>(player.GetSpellCooldownDelay(StaffSpell) * 1000.0, spell->Cooldowns.StartRecoveryTime);
    std::cout << "CASE native staff retry cooldown " << delay << " ms" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(uint32(delay) + 100));
    GameTime::UpdateGameTimers();
    CastStaff(player, *matriarch);
    board(findVine());
    matriarch->AI()->UpdateAI(1);
    Require(first->HasAura(65918) && second->HasAura(65918) && matriarch->IsAlive(), "The carried matriarch did not stun both crones");
    matriarch->AI()->UpdateAI(8000);
    Tick(player, 100);
    std::cout << "CASE Three-Tooth health=" << matriarch->GetHealth() << " seated=" << bool(matriarch->GetVehicleBase())
        << " objective=" << progress(Matriarch) << " crones=" << progress(Crone) << std::endl;
    Require(!matriarch->IsAlive() && !matriarch->GetVehicleBase() && progress(Matriarch) == 1 && !progress(Crone),
        "The real matriarch death did not grant just her native objective exactly once");
    barrens.RemoveAllObjectsInRemoveList();
    Require(!findVine(), "The completed vine remained in the world");

    player.DealDamage(first, std::max(first->GetHealth(), first->GetHealth(&player)));
    BramblestaffPet pet(player, barrens);
    pet.DealDamage(second, std::max(second->GetHealth(), second->GetHealth(&pet)));
    Tick(player, 100);
    Require(progress(Crone) == 2 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The crones must supply two actual deaths, including the pet final blow");
    PlacePlayer(player, barrens, SpawnPosition(90229));
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = teegan->GetGUID();
    reward.ItemChoiceID = sQuestDataStore->GetQuestTemplate(QuestId)->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Staff, 1), "Native reward did not consume the quest staff");
    std::cout << "PASS staff item packet, vine seat, crone control, actual matriarch/player/pet death credit, and Teegan reward\n";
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
        bool const baseline = sConfigMgr->GetBoolDefault("NativeBramblestaff.Baseline", false);
        LoadBramblestaff(baseline);
        CheckBramblestaff(baseline);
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
