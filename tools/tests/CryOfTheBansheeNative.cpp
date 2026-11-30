#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "MoveSpline.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_silverpine_forest();

namespace
{
constexpr uint32 CryQuest = 28538;
constexpr uint32 Decimation = 28566;
constexpr uint32 AidOfTheFrostwolf = 28587;
constexpr uint32 Mirror = 64445;
constexpr uint32 UseMirrorSpell = 90976;
constexpr uint32 Banshee = 48752;
constexpr uint32 Melisara = 2278;
constexpr uint32 MelisaraSpawn = 130248;
constexpr uint32 AgentSpawns[] = {130423, 130422, 130424, 130426, 130425, 130523, 130427, 130525, 130428, 130659};

void LoadCryQuests(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeCryOfTheBanshee.inc"
    );
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(28538,28566)");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(28538,28566) ORDER BY QuestID,StorageIndex");
    Require(rows && rows->GetRowCount() == 3 && addons && objective && objective->GetRowCount() == 3,
        "Missing original Cry of the Banshee quest, chain, or objective");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(AidOfTheFrostwolf + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = AidOfTheFrostwolf + 1;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    do
    {
        auto fields = addons->Fetch();
        quests[fields[0].GetUInt32()]->LoadQuestTemplateAddon(fields);
    } while (addons->NextRow());
    auto quest = quests[CryQuest];
    do
    {
        auto fields = objective->Fetch();
        quests[fields[1].GetUInt32()]->LoadQuestObjective(fields);
    } while (objective->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    quests[Decimation]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    Require(quest->SourceItemId == Mirror && quest->GetObjectives().front().ObjectID == Banshee &&
        quest->GetObjectives().front().Amount == 10 && quest->HasFlag(QUEST_FLAGS_AUTOCOMPLETE),
        "Expected the native mirror, ten captures, and quest log hand-in");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(130248,130423,130422,130424,130426,130425,130523,130427,130525,130428,130659)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28538,28566)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=28538");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=48752 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(90976,90874)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=19 AND SourceEntry=28538) OR (SourceTypeOrReferenceId=13 AND SourceEntry=90874)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=48752");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
    {
        sConditionMgr->LoadConditions();
        sCreatureTextMgr->LoadCreatureTexts();
        auto vehicle = sVehicleStore.LookupEntry(1126);
        auto seat = vehicle ? sVehicleSeatStore.LookupEntry(vehicle->SeatID[0]) : nullptr;
        Require(seat && seat->ID == 8576 && seat->CanEnterOrExit() && !(seat->Flags & VEHICLE_SEAT_FLAG_CAN_CONTROL) &&
            std::none_of(std::begin(vehicle->SeatID) + 1, std::end(vehicle->SeatID), [](uint16 seatId) { return seatId != 0; }),
            "The carrier must have exactly one compatible passive NPC seat");
    }
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_silverpine_forest();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();

    auto use = sSpellMgr->GetSpellInfo(UseMirrorSpell);
    auto summon = sSpellMgr->GetSpellInfo(90871);
    auto board = sSpellMgr->GetSpellInfo(90873);
    Require(use && use->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_TRIGGER_SPELL && use->GetEffect(EFFECT_0)->TriggerSpell == 90871 &&
        use->AuraRestrictions.TargetAuraState == AURA_STATE_HEALTHLESS_35_PERCENT &&
        summon && summon->AuraRestrictions.TargetAuraState == AURA_STATE_HEALTHLESS_35_PERCENT &&
        summon->GetEffect(EFFECT_0)->MiscValue == Banshee && summon->GetEffect(EFFECT_0)->MiscValueB == 3083 &&
        board && board->GetEffect(EFFECT_0)->ApplyAuraName == SPELL_AURA_CONTROL_VEHICLE, "Wrong native capture spell sequence");
}

CreatureData const& CaptureSpawn(uint32 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->mapid == 0 && data->zoneId == 267, "Original Hillsbrad actor missing");
    return *data;
}

Position CapturePosition(uint32 guid)
{
    auto const& data = CaptureSpawn(guid);
    return {data.posX, data.posY, data.posZ, data.orientation};
}

void MirrorAgent(LootPlayer& player, Creature& agent)
{
    Item* item = player.GetItemByEntry(Mirror);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "Actual Banshee Mirror required");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = UseMirrorSpell;
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = agent.GetGUID();
    player.SetOrientation(player.GetAngle(&agent));
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 650);
}

TempSummon* LookForCarrier(LootPlayer& player, Creature const& agent)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Banshee))
        if (Creature* actor = player.GetMap()->GetCreature(guid); actor && actor->GetTargetGUID() == agent.GetGUID())
            return actor->ToTempSummon();
    return nullptr;
}

void CheckCapture(bool baseline)
{
    Map hillsbrad(0, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Banshee Mirror probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer owner(session, hillsbrad, 2853801, CapturePosition(MelisaraSpawn));
    owner.SetRace(RACE_UNDEAD_PLAYER);
    owner.setFactionForRace(RACE_UNDEAD_PLAYER);
    owner.SetLevel(25);
    owner.InitDisplayIds();
    owner.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    owner.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        owner.SetFloatValue(field, 1.0f);
    auto melisara = hillsbrad.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Melisara, MelisaraSpawn));
    Require(melisara && melisara->hasQuest(CryQuest) && melisara->hasQuest(Decimation), "Actual Melisara and her two offers are required");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = CryQuest;
    accept.QuestGiverGUID = melisara->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    if (baseline)
        Require(owner.IsActiveQuest(CryQuest), "Missing Aid of the Frostwolf prerequisite did not reproduce");
    else
    {
        Require(!owner.IsActiveQuest(CryQuest), "Melisara offered the quest before Aid of the Frostwolf was rewarded");
        const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(AidOfTheFrostwolf);
        session->HandleQuestGiverAcceptQuest(accept);
    }
    Require(owner.GetQuestStatus(CryQuest) == QUEST_STATUS_INCOMPLETE && owner.HasItemCount(Mirror, 1),
        "The original offer did not provision the real Banshee Mirror");
    TempSummon* firstCarrier = nullptr;
    Creature* firstAgent = nullptr;
    auto finishDeparture = [&](TempSummon& carrier, Creature& agent)
    {
        carrier.Unit::Update(6600);
        hillsbrad.RemoveAllObjectsInRemoveList();
        agent.Unit::Update(50);
        Require(!agent.GetVehicle() && agent.IsDespawn() && !LookForCarrier(owner, agent),
            "The completed taking-away did not release and remove its actual captive");
    };
    for (unsigned index = 0; index < std::size(AgentSpawns); ++index)
    {
        auto guid = AgentSpawns[index];
        PlacePlayer(owner, hillsbrad, CapturePosition(guid));
        auto agent = hillsbrad.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, CaptureSpawn(guid).id, guid));
        Require(agent && agent->IsAlive(), "An original Sofera's Naze operative or assassin is absent");
        if (!baseline && index == 0)
        {
            agent->SetMaxHealth(100);
            agent->SetHealth(36);
            MirrorAgent(owner, *agent);
            Require(!LookForCarrier(owner, *agent) && !owner.GetQuestObjectiveData(CryQuest, Banshee),
                "An agent over the exact 35% threshold accepted the mirror");
            if (owner.HasSpellCooldown(UseMirrorSpell))
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(5100));
                GameTime::UpdateGameTimers();
            }
        }
        agent->SetHealth(agent->GetMaxHealth() * 35 / 100);
        MirrorAgent(owner, *agent);
        auto count = owner.GetQuestObjectiveData(CryQuest, Banshee);
        std::cout << "CASE original agent " << guid << " health=" << agent->GetHealthPct() << " pre-board credit=" << count << std::endl;
        if (baseline)
        {
            Require(count == 0 && !agent->GetVehicle(), "Original native mirror unexpectedly boarded and credited a wounded agent");
            std::cout << "EXPECTED_BROKEN the original trigger does not board or credit the target agent\n";
            return;
        }
        Require(count == int32(index), "The mirror cast granted credit before boarding");
        auto carrier = LookForCarrier(owner, *agent);
        std::cout << "CASE native carrier hydrated=" << bool(carrier) << " owned=" << owner.GetSummonList(Banshee)->size() << std::endl;
        Require(carrier && carrier->HasQuestObjectScope() && carrier->GetSummonerGUID() == owner.GetGUID() && carrier->GetVehicleKit(),
            "The native triggered spell did not publish a private carrier with the original agent");
        for (unsigned tick = 0; tick < 46 && carrier->GetVehicleKit() && carrier->GetVehicleKit()->GetPassenger(0) != agent; ++tick)
        {
            carrier->Unit::Update(100);
            if (!agent->IsInWorld() || agent->IsPreDelete() || !agent->IsAlive())
                break;
            agent->Unit::Update(100);
        }
        bool boarded = carrier->GetVehicleKit() && carrier->GetVehicleKit()->GetPassenger(0) == agent;
        std::cout << "CASE seat0=" << boarded << " credit="
            << owner.GetQuestObjectiveData(CryQuest, Banshee) << " flying=" << !carrier->movespline->Finalized() << std::endl;
        Require(boarded && owner.GetQuestObjectiveData(CryQuest, Banshee) == int32(index + 1) &&
            agent->GetVehicleBase() == carrier && !carrier->movespline->Finalized(),
            "The chosen agent was not actually placed in the passive seat, counted, and carried away");
        if (index == 0)
        {
            firstCarrier = carrier;
            firstAgent = agent;
            // The item can be reused before the preceding carrier has finished leaving.
            firstCarrier->Unit::Update(5100);
        }
        else
        {
            if (index == 1)
            {
                auto precedingSeat = firstCarrier->GetVehicleKit();
                Require(precedingSeat && firstAgent->GetVehicleBase() == firstCarrier && precedingSeat->GetPassenger(0) == firstAgent,
                    "The second mirror cast displaced the first legitimate captive");
                finishDeparture(*firstCarrier, *firstAgent);
            }
            finishDeparture(*carrier, *agent);
        }
        if (index + 1 != std::size(AgentSpawns))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5100));
            GameTime::UpdateGameTimers();
        }
    }
    Require(owner.GetQuestStatus(CryQuest) == QUEST_STATUS_COMPLETE, "Ten real boardings did not complete Cry of the Banshee");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = CryQuest;
    reward.QuestGiverGUID = owner.GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(owner.GetQuestRewardStatus(CryQuest), "The real quest-log hand-in failed after ten captures");
    auto next = sQuestDataStore->GetQuestTemplate(Decimation);
    std::cout << "CASE original Decimation auto-accept=" << (next && next->IsAutoAccept())
        << " status=" << owner.GetQuestStatus(Decimation) << '\n';
    Require(next && next->IsAutoAccept() && owner.GetQuestStatus(Decimation) == QUEST_STATUS_INCOMPLETE,
        "Decimation was not automatically accepted through the original continuation");
    std::cout << "PASS original 35-percent threshold, both wounded actor types, ten actual boardings and remote reward\n";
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
        bool baseline = sConfigMgr->GetBoolDefault("NativeCryOfTheBanshee.Baseline", false);
        LoadCryQuests(baseline);
        CheckCapture(baseline);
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
