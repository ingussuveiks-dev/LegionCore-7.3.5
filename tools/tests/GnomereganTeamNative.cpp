#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SpellPackets.h"

namespace
{
constexpr uint32 Exploring = 26944;
constexpr uint32 FalloutQuest = 26939;
constexpr uint32 ElectrocutionerQuest = 26941;
constexpr uint32 ThermapluggQuest = 26942;
constexpr uint32 Parachute = 60680;
constexpr uint32 SlowFall = 12438;
constexpr uint32 Gnomeregan = 90;

void LoadTeam()
{
    auto rows = WorldDatabase.Query(
#include "NativeGnomereganTeam.inc"
    );
    Require(rows && rows->GetRowCount() == 4, "Expected the original Gnomeregan quest links");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(Exploring + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon "
        "WHERE ID IN(26939,26941,26942,26944)");
    Require(addons && addons->GetRowCount() == 4, "Expected the original quest prerequisites and parachute quantity");
    do
    {
        auto fields = addons->Fetch();
        auto quest = quests[fields[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(fields);
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(26939,26941,26942)");
    Require(objective && objective->GetRowCount() == 3, "The three original boss objectives are required");
    do
    {
        auto fields = objective->Fetch();
        auto quest = quests[fields[1].GetUInt32()];
        quest->LoadQuestObjective(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (objective->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=90 "
        "AND guid IN(4976,4980,259952,259953,259954,259955)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(26939,26941,26942,26944)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(26939,26941,26942,26944)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_proc_event AS SELECT * FROM legion_world.spell_proc_event WHERE entry=12438");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_proc_check AS SELECT * FROM legion_world.spell_proc_check WHERE entry=12438");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& table = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto original = table;
    table += " WHERE Entry IN(6235,7079)";
    auto count = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    table = original;
    Require(count, "The original Gnomeregan boss loot must load");
}

Position SpawnPosition(uint32 spawn, uint32 entry)
{
    auto data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == entry && data->mapid == Gnomeregan, "The original Gnomeregan actor is absent");
    return {data->posX, data->posY, data->posZ, data->orientation};
}

void ActivateParachute(LootPlayer& player)
{
    auto item = player.GetItemByEntry(Parachute);
    Require(item && player.GetItemCount(Parachute, false) == 1, "The original G-Team giver must provision one parachute");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = SlowFall;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(Gnomeregan, SlowFall, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 1000);
    Require(player.HasAura(SlowFall) && !player.HasItemCount(Parachute, 1), "The real parachute did not cast Slow Fall and expend its charge");
}

void CheckTeam()
{
    auto entrance = SpawnPosition(259952, 44556);
    InstanceMap dungeon(Gnomeregan, 305, 9999610, DIFFICULTY_NORMAL, nullptr);
    LootPlayer player(SupplySession(), dungeon, 2693901, entrance);
    player.SetRace(RACE_GNOME);
    player.setFactionForRace(RACE_GNOME);
    player.SetLevel(27);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto actor = [&](uint32 entry, uint32 spawn)
    {
        SupplyMove(player, SpawnPosition(spawn, entry));
        auto found = player.FindNearestCreature(entry, INTERACTION_DISTANCE);
        Require(found && found->GetDBTableGUIDLow() == spawn, "The actor is absent from the actual normal dungeon spawn mask");
        return found;
    };
    auto accept = [&](uint32 id, Creature& giver)
    {
        SupplyMove(player, giver);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = id;
        packet.QuestGiverGUID = giver.GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(player.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Parachute, 1),
            "The actual quest acceptance or parachute provision failed");
    };
    auto kill = [&](uint32 id, Creature& boss, bool byPet)
    {
        Require(boss.IsAlive() && player.GetQuestObjectiveData(id, boss.GetEntry()) == 0, "The real boss objective must start at zero");
        boss.LowerPlayerDamageReq(uint32(boss.GetMaxHealth()));
        boss.SetLootRecipient(&player);
        if (byPet)
        {
            LootPet pet(player, dungeon);
            pet.setFaction(player.getFaction());
            Require(pet.IsValidAttackTarget(&boss), "The fixture pet must be eligible to attack the actual boss");
            pet.Kill(&boss, false);
        }
        else
            player.Kill(&boss, false);
        Tick(player, 1000);
        Require(boss.isDead(false) && player.GetQuestObjectiveData(id, boss.GetEntry()) == 1 && player.GetQuestStatus(id) == QUEST_STATUS_COMPLETE,
            "The native boss death did not credit the eligible player exactly once");
    };
    auto reward = [&](uint32 id, Creature& giver, uint32 nextId)
    {
        SupplyMove(player, giver);
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = id;
        packet.QuestGiverGUID = giver.GetGUID();
        player.GetSession()->HandleQuestGiverChooseReward(packet);
        auto next = sQuestDataStore->GetQuestTemplate(nextId);
        Require(player.GetQuestRewardStatus(id) && !player.HasItemCount(Parachute, 1) &&
            player.GetNextQuest(giver.GetGUID(), sQuestDataStore->GetQuestTemplate(id)) == next && player.CanTakeQuest(next, false),
            "The proper receiver, temporary item cleanup or next quest failed");
    };

    auto murd = actor(44556, 259952);
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(FalloutQuest), false), "The first G-Team quest must retain its prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Exploring);
    accept(FalloutQuest, *murd);
    ActivateParachute(player);
    kill(FalloutQuest, *actor(7079, 4980), false);
    auto barechus = actor(44560, 259953);
    reward(FalloutQuest, *barechus, ElectrocutionerQuest);
    accept(ElectrocutionerQuest, *barechus);
    kill(ElectrocutionerQuest, *actor(6235, 4976), true);
    reward(ElectrocutionerQuest, *actor(44561, 259954), ThermapluggQuest);
    std::cout << "PASS normal Gnomeregan boss placements, player and pet credit, native parachute, both turn-ins and next quest\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward needs the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Gnomeregan,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Gnomeregan,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadTeam();
        CheckTeam();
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
