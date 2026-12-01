#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_winterspring();

namespace
{
constexpr uint32 TurningEarth = 28615, TanrirTotem = 64637, EarthTotem = 49177, Overcharge = 91647, Earthsurge = 91633;
constexpr uint32 Tanrir = 48723, TanrirSpawn = 105112, Shaman = 7439;
constexpr uint32 TotemSpawns[] = {105249, 105253, 105318, 105322, 105329, 105333};
constexpr uint32 ShamanSpawns[] = {105250, 105252, 105319, 105320};

void LoadTotemQuest(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeWinterspringEarthTotems.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "The original Turning the Earth quest must exist");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(TurningEarth + 1);
    indexed[TurningEarth] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(TurningEarth, quest);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=28615");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=28615");
    Require(addon && objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == EarthTotem &&
        objective->Fetch()[5].GetUInt32() == 4 && quest->SourceItemId == TanrirTotem, "The original totem and four overloads are required");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(105112,"
        "105249,105253,105318,105322,105329,105333,105250,105252,105319,105320,105332)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=28615");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=28615");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=7439");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(49177,7439) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(91633,91647)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    if (original)
    {
        // A private shadow re-establishes the original SmartAI and unbound spells.
        auto* totem = const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(EarthTotem));
        Require(totem && totem->AIName == "SmartAI", "Original Winterfall Earth Totem was SmartAI");
        totem->ScriptID = 0;
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id IN(91633,91647)");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    }
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Winterfall Shaman ordinary loot must load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_winterspring();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseTotem(LootPlayer& player, Creature& target)
{
    Item* item = player.GetItemByEntry(TanrirTotem);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "Tanrir's original carried totem is required");
    player.RemoveSpellCooldown(Overcharge);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Overcharge));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Overcharge;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 500);
}

void CheckTotems(bool original)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 entry, uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->id == entry && data->mapid == 1, "An original Winterspring placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
        Require(creature && creature->GetZoneId() == 618, "The native actor must be placed in Winterspring");
        return creature;
    };
    auto giver = actor(Tanrir, TanrirSpawn);
    auto session = [] { return new WorldSession(0, "Earth Totem probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Group party;
    LootPlayer player(session(), map, 2861500, giver->GetPosition());
    LootPlayer partner(session(), map, 2861501, player.GetPosition());
    LootPlayer visitor(session(), map, 2861502, player.GetPosition());
    for (LootPlayer* tester : {&player, &partner, &visitor})
    {
        tester->SetLevel(50);
        tester->SetRace(tester == &player ? RACE_HUMAN : RACE_ORC);
        tester->setFactionForRace(Races(tester->getRace()));
        tester->InitDisplayIds();
        tester->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            tester->SetFloatValue(field, 1.0f);
    }
    auto move = [&](LootPlayer& tester, Creature& target, float distance = 1.0f)
    {
        float const x = target.GetPositionX() + distance;
        map.LoadGrid(x, target.GetPositionY());
        map.PlayerRelocation(&tester, x, target.GetPositionY(), target.GetPositionZ(), float(M_PI));
    };
    auto accept = [&](LootPlayer& tester)
    {
        move(tester, *giver);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = giver->GetGUID();
        accept.QuestID = TurningEarth;
        tester.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(tester.GetQuestStatus(TurningEarth) == QUEST_STATUS_INCOMPLETE && tester.HasItemCount(TanrirTotem), "Tanrir must grant the real totem with the quest");
    };
    auto count = [](LootPlayer const& who) { return who.GetQuestObjectiveData(TurningEarth, EarthTotem); };
    auto advance = [&](Creature& totem, uint32 duration)
    {
        for (uint32 t = 0; t < duration; t += 20)
        {
            totem.Unit::Update(20);
            if (totem.IsInWorld() && totem.AI())
                totem.AI()->UpdateAI(20);
        }
        map.RemoveAllObjectsInRemoveList();
    };
    auto first = actor(EarthTotem, TotemSpawns[0]);
    auto firstShaman = actor(Shaman, ShamanSpawns[0]);
    accept(player);
    move(player, *first, 7.0f);
    if (original)
    {
        UseTotem(player, *first);
        std::cout << "COUNTERFACTUAL player count=" << count(player) << " totem state=" << first->getDeathState()
            << " distance=" << player.GetExactDist(first) << " LOS=" << player.IsWithinLOSInMap(first)
            << " shaman-alive=" << firstShaman->IsAlive() << std::endl;
        Require(count(player) == 1 && !first->FindCurrentSpellBySpellId(Earthsurge) && firstShaman->IsAlive(),
            "Original SmartAI must grant immediate credit without a real explosion");
        std::cout << "EXPECTED_BROKEN the original Earth Totem awards credit immediately and leaves the nearby Shaman untouched\n";
        return;
    }
    UseTotem(player, *firstShaman);
    Require(count(player) == 0 && firstShaman->IsAlive(), "Using Tanrir's item on the wrong live actor changed the quest");
    Require(visitor.AddItem(TanrirTotem, 1), "Need a carried original item for the unaccepted control");
    move(visitor, *first, 7.0f);
    UseTotem(visitor, *first);
    Require(!first->FindCurrentSpellBySpellId(Earthsurge), "An unaccepted bystander armed a totem");
    UseTotem(player, *first);
    Require(count(player) == 0 && first->FindCurrentSpellBySpellId(Earthsurge), "The genuine overload must arm before giving credit");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(TurningEarth);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    advance(*first, 1800);
    Require(first->IsInWorld() && firstShaman->IsAlive() && !count(player), "Abandonment let the previous charge explode or award progress");
    accept(player);
    accept(partner);
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(28615, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        member->SetGroup(&party, 0);
    }
    sGroupMgr->AddGroup(&party);
    for (unsigned index = 0; index < 4; ++index)
    {
        auto totem = actor(EarthTotem, TotemSpawns[index]);
        auto shaman = actor(Shaman, ShamanSpawns[index]);
        auto distantShaman = actor(Shaman, 105332);
        move(player, *totem, 7.0f);
        move(partner, *totem, 8.0f);
        auto const playerHealth = player.GetHealth();
        auto const shamanHealth = shaman->GetHealth();
        UseTotem(player, *totem);
        UseTotem(partner, *totem);
        Require(count(player) == int(index) && count(partner) == int(index) && shaman->GetHealth() == shamanHealth,
            "An armed totem granted credit or damaged its Shaman prematurely");
        advance(*totem, 2000);
        Require(count(player) == int(index + 1) && count(partner) == int(index + 1) && count(visitor) == 0 &&
            shaman->GetHealth() < shamanHealth && player.GetHealth() == playerHealth && !shaman->hasLootRecipient() && distantShaman->IsAlive(),
            "The real overload must hit the nearby Shaman, credit each eligible member once and leave the player safe");
    }
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&party);
    for (auto tester : {&player, &partner})
    {
        move(*tester, *giver);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = giver->GetGUID();
        reward.QuestID = TurningEarth;
        tester->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(tester->GetQuestRewardStatus(TurningEarth) && !tester->HasItemCount(TanrirTotem), "Tanrir must reward both real completions and remove the item");
    }

    // The tenth-yard circle of this separate placed totem is empty in this fixture.
    accept(visitor);
    auto emptyTotem = actor(EarthTotem, TotemSpawns[4]);
    Require(!emptyTotem->FindNearestCreature(Shaman, 10.0f), "The no-Shaman overload requires an empty blast radius");
    move(visitor, *emptyTotem, 7.0f);
    UseTotem(visitor, *emptyTotem);
    advance(*emptyTotem, 2000);
    Require(count(visitor) == 1, "A genuine overload must still count after nearby Shamans are gone");
    std::cout << "PASS Tanrir, real Earthsurges with and without Shamans, native damage and independent group credit, cancellation and both rewards\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeWinterspringEarthTotems.Baseline", false);
        LoadTotemQuest(original);
        CheckTotems(original);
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
