#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_azshara();

namespace
{
constexpr uint32 Befriending = 14377;
constexpr uint32 FirstExperiment = 14385;
constexpr uint32 RatExperiment = 14388;
constexpr uint32 LabFires = 14308;
constexpr uint32 CoreDelivery = 14310;
constexpr uint32 Fireliminator = 49132;
constexpr uint32 GreelySpawn = 98680;
constexpr uint32 GormunganSpawn = 250495;
constexpr uint32 Shrunkified = 68710;
constexpr uint32 ScareStun = 68749;
constexpr uint32 ScaredCredit = 36438;

struct LocalActor : Creature
{
    LocalActor() : Creature(false) { }
    ~LocalActor()
    {
        if (IsInWorld())
        {
            if (auto* vehicle = GetVehicleKit())
                vehicle->RemoveAllPassengers();
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

struct RatParty : Group
{
    RatParty()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(14388, 0);
        sGroupMgr->AddGroup(this);
    }

    ~RatParty() { sGroupMgr->RemoveGroup(this); }
};

void LoadRatExperiment()
{
    auto rows = WorldDatabase.Query(
#include "NativeAzshariteRat.inc"
    );
    Require(rows && rows->GetRowCount() == 5, "Missing the native experiment and laboratory quest templates");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto* quest = new Quest(rows->Fetch());
        quests[quest->GetQuestId()] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->GetQuestId(), quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(14308,14310,14377,14385,14388) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 9, "Native experiment and laboratory objectives changed");
    do
    {
        Field* fields = objectives->Fetch();
        Quest* quest = quests[fields[1].GetUInt32()];
        quest->LoadQuestObjective(fields);
        if (fields[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        if (fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (objectives->NextRow());

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(98680,250495,98676,98678,98679)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option "
        "WHERE MenuId BETWEEN 10780 AND 10786 OR MenuId=10797");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu "
        "WHERE MenuId BETWEEN 10780 AND 10786 OR MenuId=10797");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextId FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=36437");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(36077,36297,36437)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=15 AND (SourceGroup BETWEEN 10780 AND 10786 OR SourceGroup=10797)) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup=36437) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36077)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36077,36297)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckRatExperiment()
{
    uint32 const spawns[] = {GreelySpawn, GormunganSpawn, 98676, 98678, 98679};
    Map map(1, 300, 0, DIFFICULTY_NONE);
    for (uint32 guid : spawns)
    {
        auto const* spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "Missing an authentic fixture spawn");
        sObjectMgr->RemoveCreatureFromGrid(guid, spawn);
    }
    for (uint32 guid : spawns)
    {
        auto const* spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
    }
    LocalActor greely, gormungan, first, second, idle;
    LocalActor* actors[] = {&greely, &gormungan, &first, &second, &idle};
    for (uint32 index = 0; index < 5; ++index)
        Require(actors[index]->LoadCreatureFromDB(spawns[index], &map, true) && actors[index]->AI(), "Native actor admission failed");
    Require(first.GetVehicleKit() && first.GetVehicleKit()->GetVehicleInfo()->ID == 519 &&
        first.GetVehicleKit()->GetVehicleInfo()->SeatID[0], "Missing the actual Rocketway Rat seat");

    auto const session = [] { return new WorldSession(0, "Azsharite Rat native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const lab = greely.GetNearPosition(2.0f, 0.0f);
    Position const giant = gormungan.GetNearPosition(2.0f, 0.0f);
    RatParty party;
    LootPlayer owner(session(), map, 1438801, lab), other(session(), map, 1438802, lab),
        visitor(session(), map, 1438803, giant);
    for (auto* player : {&owner, &other, &visitor})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto const move = [&](WorldObject& object, Position const& pos)
    {
        float x = pos.GetPositionX(), y = pos.GetPositionY(), z = pos.GetPositionZ(), o = pos.GetOrientation();
        if (auto* player = object.ToPlayer())
        {
            map.PlayerRelocation(player, x, y, z, o);
            player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        }
        else
            map.CreatureRelocation(object.ToCreature(), x, y, z, o);
        map.MoveAllCreaturesInMoveList();
    };
    auto const hello = [](Player& player, Creature const& npc)
    {
        WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        packet.Unit = npc.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(packet);
    };
    auto const select = [](Player& player, Creature const& npc, uint32 menu, uint32 option)
    {
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = npc.GetGUID();
        packet.GossipID = menu;
        packet.GossipIndex = option;
        player.GetSession()->HandleGossipSelectOption(packet);
    };
    auto const shown = [](Player& player, uint32 menu, uint32 option)
    {
        GossipMenu const& gossip = player.PlayerTalkClass->GetGossipMenu();
        return gossip.GetMenuId() == menu && gossip.GetItem(option);
    };
    auto const shrink = [&](LootPlayer& player)
    {
        move(player, lab);
        hello(player, greely);
        Require(shown(player, 10797, 0) && !shown(player, 10797, 1), "An experiment participant should receive only the native shrinking choice");
        select(player, greely, 10797, 0);
        greely.Unit::Update(100);
        Tick(player, 100);
        Require(player.HasAura(Shrunkified), "The authentic Greely option did not apply Shrunkified");
    };
    auto const click = [&](LootPlayer& player, Creature& rat)
    {
        move(player, rat.GetNearPosition(1.0f, 0.0f));
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = rat.GetGUID();
        player.GetSession()->HandleSpellClick(packet);
        for (uint32 tick = 0; tick < 8; ++tick)
        {
            player.Unit::Update(50);
            rat.Update(50);
        }
    };
    auto const aboard = [](Player& player, Creature& rat)
    {
        return player.GetVehicleBase() == &rat && rat.GetVehicleKit()->GetPassenger(0) == &player;
    };
    Quest const* quest = sQuestDataStore->GetQuestTemplate(RatExperiment);
    auto const pending = [quest](Player& player)
    {
        return player.GetQuestStatus(RatExperiment) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(RatExperiment, ScaredCredit) && !player.CanRewardQuest(quest, false);
    };
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    other.AddQuestAndCheckCompletion(quest, nullptr);
    shrink(owner);
    shrink(other);
    move(owner, giant);
    move(idle, giant);
    hello(owner, gormungan);
    select(owner, gormungan, 10780, 2);
    Require(pending(owner) && idle.IsAlive(), "The unmounted Squeak gave credit or killed a nearby rat");
    Require(!shown(owner, 10780, 2) && owner.HasAura(Shrunkified), "An unmounted player retained the Squeak choice or lost Shrunkified");

    visitor.AddAura(Shrunkified, &visitor);
    click(visitor, first);
    Require(!visitor.GetVehicle(), "A player without the quest could board the rat");
    owner.RemoveAurasDueToSpell(Shrunkified);
    click(owner, first);
    Require(!owner.GetVehicle(), "An unshrunk player could board the rat");

    shrink(owner);
    click(owner, first);
    Require(aboard(owner, first), "The normal spell click did not land the rider in the native seat");
    owner.SetQuestSlot(owner.FindQuestSlot(RatExperiment), 0);
    owner.RemoveActiveQuest(RatExperiment);
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    first.Update(50);
    first.Update(50);
    Require(!owner.GetVehicle() && first.IsAlive() && pending(owner), "A previous acceptance still owned the current ride");
    click(owner, first);
    Require(aboard(owner, first), "The same player could not board again for a new acceptance");
    owner.RemoveAurasDueToSpell(Shrunkified);
    first.Update(50);
    first.Update(50);
    Require(!owner.GetVehicle() && first.IsAlive() && pending(owner), "The expired shrink left a usable ride or awarded progress");
    shrink(owner);
    click(owner, first);
    click(other, second);
    Require(aboard(owner, first) && aboard(other, second), "The two independent native rides did not board");

    move(first, giant);
    move(second, giant);
    first.GetVehicleKit()->RelocatePassengers();
    second.GetVehicleKit()->RelocatePassengers();
    hello(owner, gormungan);
    Require(shown(owner, 10780, 2), "The actual shrunken rider did not get Squeak");
    owner.ApplySpellImmune(0, IMMUNITY_ID, ScareStun, true);
    select(owner, gormungan, 10780, 2);
    Require(pending(owner) && first.IsAlive() && aboard(owner, first) && second.IsAlive() && idle.IsAlive(),
        "Failed stun consumed a rat or credited the experiment");
    owner.ApplySpellImmune(0, IMMUNITY_ID, ScareStun, false);

    hello(owner, gormungan);
    select(owner, gormungan, 10780, 2);
    Require(!first.IsAlive() && !owner.GetVehicle() && !owner.HasAura(Shrunkified) &&
        owner.HasAura(ScareStun, first.GetGUID()) && owner.GetQuestObjectiveData(RatExperiment, ScaredCredit) == 1 &&
        owner.CanRewardQuest(quest, false), "The actual seated rider did not receive stun, ejection and native credit in order");
    Require(aboard(other, second) && pending(other) && idle.IsAlive(), "The first delivery affected an unrelated rat or rider");
    select(owner, gormungan, 10780, 2);
    Require(owner.GetQuestObjectiveData(RatExperiment, ScaredCredit) == 1 && second.IsAlive() && idle.IsAlive(),
        "A repeated packet consumed another rat or duplicated credit");
    hello(other, gormungan);
    select(other, gormungan, 10780, 2);
    Require(!second.IsAlive() && !other.GetVehicle() && !other.HasAura(Shrunkified) &&
        other.GetQuestObjectiveData(RatExperiment, ScaredCredit) == 1 && other.CanRewardQuest(quest, false) && idle.IsAlive(),
        "An independent rider could not finish after the first rat was removed");

    move(visitor, giant);
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(Befriending), nullptr);
    hello(visitor, gormungan);
    for (uint32 menu = 10780; menu <= 10786; ++menu)
    {
        Require(shown(visitor, menu, 0), "An earlier Gormungan menu link was lost");
        select(visitor, gormungan, menu, 0);
    }
    Require(visitor.GetQuestObjectiveData(Befriending, 36333) == 1, "Befriending Giants lost its native credit");
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(FirstExperiment), nullptr);
    Require(visitor.AddItem(49230, 1), "Could not store the native quest item");
    hello(visitor, gormungan);
    Require(shown(visitor, 10780, 1), "The laxative dialogue option was lost");
    select(visitor, gormungan, 10780, 1);
    Require(visitor.GetQuestObjectiveData(FirstExperiment, 36420) == 1 && idle.IsAlive(),
        "Experiment Number One lost its native credit or reached the rat action");

    owner.SetQuestSlot(owner.FindQuestSlot(RatExperiment), 0);
    owner.RemoveActiveQuest(RatExperiment);
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    visitor.AddQuestAndCheckCompletion(quest, nullptr);
    for (auto* player : {&owner, &visitor})
    {
        Group::MemberSlot member;
        member.Guid = player->GetGUID();
        member.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(member);
        player->SetGroup(&party, 0);
    }
    Tick(owner, 5200);
    shrink(owner);
    click(owner, idle);
    Require(aboard(owner, idle) && pending(visitor), "The group member received credit before the native scare");
    hello(owner, gormungan);
    select(owner, gormungan, 10780, 2);
    Require(owner.CanRewardQuest(quest, false) && visitor.CanRewardQuest(quest, false) && !idle.IsAlive(),
        "An eligible nearby party member lost the native credit after an authentic mounted scare");

    visitor.SetQuestSlot(visitor.FindQuestSlot(RatExperiment), 0);
    visitor.RemoveActiveQuest(RatExperiment);
    visitor.RemoveAurasDueToSpell(Shrunkified);
    move(visitor, lab);
    for (auto labQuest : {LabFires, CoreDelivery})
    {
        visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(labQuest), nullptr);
        visitor.DestroyItemCount(Fireliminator, 1, true);
        hello(visitor, greely);
        Require(!shown(visitor, 10797, 0) && shown(visitor, 10797, 1), "A lab participant without the tool must receive only the replacement choice");
        select(visitor, greely, 10797, 1);
        Require(visitor.GetItemCount(Fireliminator, false) == 1 && !visitor.HasAura(Shrunkified), "Replacing the tool must keep the original shrinking interaction separate");
        visitor.SetQuestSlot(visitor.FindQuestSlot(labQuest), 0);
        visitor.RemoveActiveQuest(labQuest);
        visitor.DestroyItemCount(Fireliminator, 1, true);
    }
    visitor.AddQuestAndCheckCompletion(quest, nullptr);
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(LabFires), nullptr);
    visitor.DestroyItemCount(Fireliminator, 1, true);
    hello(visitor, greely);
    Require(shown(visitor, 10797, 0) && shown(visitor, 10797, 1), "A player with both quests must see both choices");

    std::cout << "PASS Greely shrink, real native spell clicks, active attempt, mounted Squeak, native stun and exactly the selected rat.\n";
    std::cout << "PASS two independent riders, out-of-order click, rejected stun, abandonment, lost aura, replay and prior Gormungan choices.\n";
    std::cout << "PASS original eligible-group credit after a real rider scares Gormungan.\n";
    std::cout << "PASS independent Greely shrinking and Fireliminator replacement choices.\n";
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
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto characters = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        if (sObjectMgr->GetScriptId("npc_azsharite_gormungan"))
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadRatExperiment();
        CheckRatExperiment();
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 1;
    }
}
