#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "HonoringDead.h"
#include "MoveSpline.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 Winnoa = 37717;
constexpr uint32 WinnoaSpawn = 90538;
constexpr uint32 ToTheWalls = 24568;
constexpr uint32 TotemObject = 201795;

void LoadFuneral(bool baseline)
{
    using namespace HonoringDead;
    auto rows = WorldDatabase.Query(
#include "NativeHonoringDead.inc"
    );
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=24573");
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24573 ORDER BY StorageIndex");
    Require(rows && rows->GetRowCount() == 2 && addon && objectives && objectives->GetRowCount() == 5,
        "Original predecessor and five Honoring the Dead objectives are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = QuestId + 1;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto quest = quests[QuestId];
    quest->LoadQuestTemplateAddon(addon->Fetch());
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    Require(quest->SourceItemId == TotemItem && quest->GetObjectives().back().ObjectID == TotemItem,
        "Wrong provided Funerary Totem or required item objective");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(90538,90499,90454,90502,90484)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(3703,6387,5944,10378,37759)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=24573");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=24573");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=201795");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=70476");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=70476");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(37747,37756,37758,37759)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
    {
        sConditionMgr->LoadConditions();
        sCreatureTextMgr->LoadCreatureTexts();
        for (Rite const& rite : Rites)
        {
            uint8 slot = 0;
            Require(sCreatureTextMgr->HasBroadCastText(rite.Spirit, rite.BroadcastText, slot) && slot == 0,
                "An original spirit broadcast is missing");
        }
    }
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_barrens();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();

    auto rites = sSpellMgr->GetSpellInfo(RitesSpell);
    Require(rites && rites->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_DUMMY &&
        rites->GetEffect(EFFECT_0)->TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY && rites->GetEffect(EFFECT_1)->MiscValue == TotemObject,
        "Native corpse target or ten-second totem object changed");
    for (Rite const& rite : Rites)
    {
        auto spell = sSpellMgr->GetSpellInfo(rite.SummonSpell);
        Require(spell && spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_SUMMON &&
            spell->GetEffect(EFFECT_0)->MiscValue == rite.Spirit && spell->GetEffect(EFFECT_0)->MiscValueB == 64,
            "Original corpse-to-spirit summon metadata is missing");
    }
}

Position FuneralPosition(uint32 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->mapid == 1, "Original Taurajo actor is missing");
    return {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
}

void UseTotem(LootPlayer& player, bool interrupt = false)
{
    Item* item = player.GetItemByEntry(HonoringDead::TotemItem);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "The real Funerary Totem is required");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = HonoringDead::RitesSpell;
    player.GetSession()->HandleUseItemOpcode(packet);
    if (interrupt)
        player.InterruptSpell(CURRENT_GENERIC_SPELL, true);
    Tick(player, 2300);
}

void CheckFuneral(bool baseline)
{
    using namespace HonoringDead;
    Map barrens(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Taurajo funeral probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer owner(session, barrens, 2457301, FuneralPosition(WinnoaSpawn));
    owner.SetRace(RACE_TAUREN);
    owner.setFactionForRace(RACE_TAUREN);
    owner.SetLevel(30);
    owner.InitDisplayIds();
    owner.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    owner.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        owner.SetFloatValue(field, 1.0f);
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(ToTheWalls);
    auto winnoa = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Winnoa, WinnoaSpawn));
    Require(winnoa && winnoa->hasQuest(QuestId) && winnoa->hasInvolvedQuest(QuestId), "Original Winnoa quest endpoints are required");
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestID = QuestId;
    packet.QuestGiverGUID = winnoa->GetGUID();
    session->HandleQuestGiverAcceptQuest(packet);
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && owner.HasItemCount(TotemItem, 1),
        "Winnoa did not provide the original Funerary Totem");

    for (Rite const& rite : Rites)
    {
        PlacePlayer(owner, barrens, FuneralPosition(rite.Spawn));
        auto corpse = barrens.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, rite.Corpse, rite.Spawn));
        Require(corpse && corpse->HasAura(CorpseAura), "The real permanent funeral corpse is required");
        if (!baseline && &rite == &Rites[0])
        {
            UseTotem(owner, true);
            Require(!owner.GetQuestObjectiveData(QuestId, rite.Spirit), "An interrupted cast completed a rite");
        }
        UseTotem(owner);
        int32 credit = owner.GetQuestObjectiveData(QuestId, rite.Spirit);
        std::cout << "CASE corpse=" << rite.Corpse << " original spirit credit=" << credit << std::endl;
        if (baseline)
        {
            Require(credit == 0, "The original unbound totem must reproduce missing spirit credit");
            std::cout << "EXPECTED_BROKEN the native totem has no corpse-to-spirit dispatch\n";
            return;
        }
        Require(credit == 1, "A completed real totem item cast did not eulogize the selected corpse");
        auto const* summons = owner.GetSummonList(rite.Spirit);
        Creature* summoned = summons->size() == 1 ? barrens.GetCreature(summons->front()) : nullptr;
        TempSummon* spirit = summoned ? summoned->ToTempSummon() : nullptr;
        Require(spirit && spirit->GetSummonerGUID() == owner.GetGUID() && spirit->GetTargetGUID() == corpse->GetGUID() &&
            spirit->HasQuestObjectScope() && !spirit->IsQuestObjectExpired() && spirit->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == rite.SummonSpell,
            "The authentic spirit must belong only to this accepted quest and retain the actual corpse");
        Require(spirit->HasAura(SpiritAura), "The native spirit appearance aura is missing");
        if (rite.Spirit == OmusaSpirit)
        {
            for (unsigned tick = 0; tick < 48; ++tick)
                spirit->Unit::Update(100);
            Require(spirit->GetUInt32Value(UNIT_FIELD_MOUNT_DISPLAY_ID) == OmusaMountDisplay && !spirit->movespline->Finalized(),
                "Omusa did not mount the original wyvern and start his departure");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10100));
        GameTime::UpdateGameTimers();
    }
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "All four rites did not make the quest ready for Winnoa");
    PlacePlayer(owner, barrens, FuneralPosition(WinnoaSpawn));
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = winnoa->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(owner.GetQuestRewardStatus(QuestId), "Winnoa did not accept all four real funeral rites");
    std::cout << "PASS four authentic corpse-to-spirit casts, private spirit and Winnoa reward\n";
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
        bool baseline = sConfigMgr->GetBoolDefault("NativeHonoringDead.Baseline", false);
        LoadFuneral(baseline);
        CheckFuneral(baseline);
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
