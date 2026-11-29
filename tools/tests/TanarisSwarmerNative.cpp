#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_tanaris();

namespace
{
constexpr uint32 QuestId = 24953;
constexpr uint32 HiveCredit = 38996;
constexpr uint32 NarainSpawn = 109616;
constexpr uint32 Control = 72976;
constexpr uint32 Detonate = 73211;
constexpr uint32 Swarmer = 38748;
constexpr uint32 Bunny = 37522;
constexpr uint32 Explosion = 89826;
Position const Chamber{-9230.0f, -4004.0f, -35.0f, 0.0f};
Position const Outpost{-8666.0f, -4052.0f, 44.0f, 1.9f};

struct NarainActor : Creature
{
    NarainActor() : Creature(false) { }
    ~NarainActor()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

Quest const* LoadHiveData(bool migrated)
{
    auto row = WorldDatabase.Query(
#include "NativeTanarisSwarmerQuest.inc"
    );
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE ID=266437 AND QuestID=24953");
    Require(row && objective, "Missing the authentic quest and hive objective");
    auto* quest = new Quest(row->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    Require(sSpellMgr->GetSpellInfo(Control)->GetEffect(EFFECT_0)->MiscValue == Swarmer &&
        sSpellMgr->GetSpellInfo(Detonate)->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_SEND_EVENT &&
        sSpellMgr->GetSpellInfo(Detonate)->GetEffect(EFFECT_0)->MiscValue == 23829,
        "The active control or event spell differs from the 7.3.5 data");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=109616");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(11811,37522)) OR (source_type=9 AND entryorguid=3752200)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=6646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=6646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextId FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=11811");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(14,15) AND SourceGroup=6646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=23829");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=73211");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadEventScripts();
    if (migrated)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_tanaris();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    return quest;
}

void MovePlayer(LootPlayer& player, Position const& position)
{
    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    player.RemoveFromGrid();
    player.Relocate(position);
    map->AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

void ControlSwarmer(LootPlayer& player, Creature& narain)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = narain.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    GossipMenu const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 6646 && menu.GetItem(0), "Narain's actual Swarmer gossip failed");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = narain.GetGUID();
    select.GossipID = 6646;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    narain.Unit::Update(100);
    for (unsigned i = 0; i < 100 && !player.GetVehicle(); ++i)
        Tick(player, 10);
    Creature* vehicle = player.GetVehicleCreatureBase();
    Require(vehicle && vehicle->GetEntry() == Swarmer && player.HasAura(Control) &&
        vehicle->GetVehicleKit()->GetPassenger(0) == &player && player.GetUnitBeingMoved() == vehicle,
        "Narain's summon did not put the player in the native mover seat");
}

void MoveSwarmer(LootPlayer& pilot, Position const& position)
{
    Creature* vehicle = pilot.GetVehicleCreatureBase();
    Map* map = pilot.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    map->CreatureRelocation(vehicle, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    map->MoveAllCreaturesInMoveList();
    vehicle->GetVehicleKit()->RelocatePassengers();
    Require(pilot.GetExactDist(&position) < 5.0f, "Swarmer relocation lost its actual passenger");
}

void PressDetonate(LootPlayer& pilot)
{
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Detonate;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(pilot.GetMapId(), Detonate,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    pilot.GetSession()->HandleCastSpellOpcode(packet);
    if (Creature* vehicle = pilot.GetVehicleCreatureBase())
        for (unsigned i = 0; i < 30; ++i)
            vehicle->Unit::Update(10);
}

void ExerciseHive(Quest const* quest, bool migrated)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    auto* data = sObjectMgr->GetCreatureData(NarainSpawn);
    Require(data && data->id == 11811, "Authentic Narain spawn is missing");
    sObjectMgr->RemoveCreatureFromGrid(NarainSpawn, data);
    map.LoadGrid(data->posX, data->posY);
    NarainActor narain;
    Require(narain.LoadCreatureFromDB(NarainSpawn, &map, true), "Native Narain failed to load");

    auto session = [] { return new WorldSession(0, "Swarmer native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const camp = narain.GetNearPosition(2.0f, 0.0f);
    LootPlayer pilot(session(), map, 2495301, camp), other(session(), map, 2495302, camp), visitor(session(), map, 2495303, Chamber);
    for (LootPlayer* player : {&pilot, &other, &visitor})
    {
        player->SetLevel(50);
        player->SetRace(player == &pilot ? RACE_ORC : RACE_HUMAN);
        player->setFactionForRace(player->getRace());
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    Require(visitor.GetAreaId() == 981, "The actual map does not locate the hive chamber in Gaping Chasm");
    pilot.AddQuestAndCheckCompletion(quest, nullptr);
    other.AddQuestAndCheckCompletion(quest, nullptr);
    ControlSwarmer(pilot, narain);
    if (migrated)
    {
        PressDetonate(pilot);
        Require(pilot.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && pilot.GetVehicle(),
            "A cast at Narain's camp detonated the Swarmer");

        // A different acceptance must not inherit the previous vehicle.
        pilot.SetQuestSlot(pilot.FindQuestSlot(QuestId), 0);
        pilot.RemoveActiveQuest(QuestId);
        pilot.AddQuestAndCheckCompletion(quest, nullptr);
        MoveSwarmer(pilot, Chamber);
        PressDetonate(pilot);
        Require(pilot.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "A stale ride completed the next acceptance");
        pilot.ExitVehicle();
        MovePlayer(pilot, camp);
        ControlSwarmer(pilot, narain);

        ControlSwarmer(other, narain);
        MoveSwarmer(other, Chamber);
    }
    else
        MovePlayer(other, Chamber);

    MoveSwarmer(pilot, Chamber);
    PressDetonate(pilot);
    Require(pilot.GetQuestObjectiveData(QuestId, HiveCredit) == 1 && pilot.CanRewardQuest(quest, false),
        "The actual Detonate button did not grant the pilot native turn-in eligibility");
    for (unsigned i = 0; i < 15; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        GameTime::UpdateGameTimers();
        map.Update(100);
        std::list<Creature*> actors;
        visitor.GetCreatureListWithEntryInGrid(actors, Bunny, 50.0f);
        for (Creature* actor : actors)
            actor->Update(100);
        Tick(pilot, 100);
    }
    std::list<Creature*> actors;
    visitor.GetCreatureListWithEntryInGrid(actors, Bunny, 50.0f);
    Require(std::count_if(actors.begin(), actors.end(), [](Creature* actor) { return actor->HasAura(Explosion); }) == 4,
        "A native event 23829 explosion is missing");
    if (!migrated)
    {
        Require(visitor.HasPendingTeleport() && other.GetQuestObjectiveData(QuestId, HiveCredit) == 1,
            "Expected the original range actions to displace a visitor and credit the idle quest holder");
        std::cout << "EXPECTED_BROKEN native Detonate teleported a visitor and credited an idle quest holder\n";
        return;
    }

    Require(pilot.IsBeingTeleportedNear() && !pilot.GetVehicle() && !pilot.HasAura(Control),
        "The real pilot did not start the near return with restored mover and aura");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = pilot.GetGUID();
    pilot.GetSession()->HandleMoveTeleportAck(ack);
    Require(!pilot.HasPendingTeleport() && pilot.GetExactDist(&Outpost) < 0.1f && pilot.GetUnitBeingMoved() == &pilot,
        "The pilot's actual near-teleport acknowledgement did not land at the outpost");
    Require(other.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && other.GetVehicle() && other.HasAura(Control) &&
        !other.HasPendingTeleport() && !visitor.HasPendingTeleport() && visitor.GetExactDist(&Chamber) < 0.1f,
        "The detonation changed a bystander or a different quest pilot");
    PressDetonate(other);
    Require(other.GetQuestObjectiveData(QuestId, HiveCredit) == 1 && other.CanRewardQuest(quest, false),
        "The second pilot could not independently detonate");
    other.ExitVehicle();
    Tick(other, 1100);
    Require(!other.HasPendingTeleport() && !other.HasAura(Control), "Leaving the original seat did not cancel the deferred return");
    std::cout << "PASS native Narain gossip, seat and button, outside-hive denial, stale-ride cancellation, four visuals, pilot-only credit/return and independent retry\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int result = 0;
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
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const migrated = sObjectMgr->GetScriptId("spell_tanaris_detonate_silithid") != 0;
        ExerciseHive(LoadHiveData(migrated), migrated);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return result;
}
