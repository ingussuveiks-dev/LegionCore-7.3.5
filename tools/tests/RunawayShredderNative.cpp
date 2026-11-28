#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "RunawayShredder.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 Spawn = 98134;
constexpr uint32 ReplacementSpawn = 98136;

struct GroundShredder : Creature
{
    GroundShredder() : Creature(false) { }

    ~GroundShredder()
    {
        CombatStop(true);
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

void LoadShredder()
{
    auto rows = WorldDatabase.Query(
#include "NativeRunawayShredder.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Missing the capture and lumber quests");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(objective && objective->GetRowCount() == 1, "Missing a native shredder objective");
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (rows->NextRow());

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(98134,98136)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=35111");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35111,35129)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(35111,35129)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=35129");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void CheckShredder()
{
    using RunawayShredder::Driver;
    using RunawayShredder::IsReprogrammed;
    using RunawayShredder::Source;
    using RunawayShredder::Zone;
    constexpr uint32 CaptureQuest = RunawayShredder::Quest;
    auto spawn = sObjectMgr->GetCreatureData(Spawn);
    auto replacementSpawn = sObjectMgr->GetCreatureData(ReplacementSpawn);
    Require(spawn && replacementSpawn, "Missing real Azshara sources");
    sObjectMgr->RemoveCreatureFromGrid(Spawn, spawn);
    sObjectMgr->RemoveCreatureFromGrid(ReplacementSpawn, replacementSpawn);
    ::Map map(RunawayShredder::Map, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    auto source = std::make_unique<GroundShredder>();
    Require(source->LoadCreatureFromDB(Spawn, &map, true) && source->IsInWorld() && source->AI(), "Could not load the original shredder");

    auto session = [] { return new WorldSession(0, "Shredder native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = source->GetNearPosition(2.5f, 0);
    LootPlayer owner(session(), map, 1412901, start), visitor(session(), map, 1412902, start);
    for (auto player : {&owner, &visitor})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->setFactionForRace(RACE_ORC);
        player->InitDisplayIds();
        player->SetLevel(12);
        player->UpdateZone(Zone, 4744);
        player->SetOrientation(player->GetAngle(source.get()));
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    Quest const* capture = sQuestDataStore->GetQuestTemplate(CaptureQuest);
    owner.AddQuestAndCheckCompletion(capture, nullptr);
    auto click = [&](LootPlayer& player, Unit& target)
    {
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = target.GetGUID();
        player.GetSession()->HandleSpellClick(packet);
        Tick(player, 1000);
    };

    click(owner, *source);
    Require(!owner.GetVehicle() && owner.GetSummonList(RunawayShredder::Vehicle)->empty() && !owner.GetQuestObjectiveData(CaptureQuest, Source),
        "Healthy hostile shredder was captured");
    source->AI()->AttackStart(&owner);
    source->SetHealth(source->CountPctFromMaxHealth(9));
    source->Update(250);
    Require(source->IsAlive() && source->getFaction() == 35 && !owner.GetQuestObjectiveData(CaptureQuest, Source),
        "Disabling the shredder gave premature credit or failed to surrender");
    click(visitor, *source);
    Require(!visitor.GetVehicle() && visitor.GetSummonList(RunawayShredder::Vehicle)->empty(), "An unrelated player captured the shredder");

    visitor.AddQuestAndCheckCompletion(capture, nullptr);
    Require(RunawayShredder::CanReprogram(&owner, source.get()), "Eligible owner could not reach the original disabled shredder");
    click(owner, *source);
    for (uint32 elapsed = 0; !owner.GetVehicle() && elapsed < 7000; elapsed += 50)
        Tick(owner, 50);
    Creature* vehicle = owner.GetVehicleBase() ? owner.GetVehicleBase()->ToCreature() : nullptr;
    if (!vehicle || !owner.GetQuestObjectiveData(CaptureQuest, Source))
    {
        std::cerr << "Capture diagnostics: vehicle=" << (vehicle ? vehicle->GetEntry() : 0) << " objective="
                  << owner.GetQuestObjectiveData(CaptureQuest, Source) << " reservation=" << source->GetTargetGUID().GetGUIDLow()
                  << " summons=" << owner.GetSummonList(RunawayShredder::Vehicle)->size() << '\n';
        if (Creature* pending = map.GetCreature(source->GetTargetGUID()))
            std::cerr << "Pending vehicle distance=" << owner.GetDistance(pending) << " timer=" << pending->ToTempSummon()->GetTimer()
                      << " seat=" << RunawayShredder::CanBoard(&owner, pending->ToTempSummon(), Driver) << '\n';
    }
    Require(vehicle && IsReprogrammed(*vehicle) && vehicle->GetVehicleKit()->GetPassenger(Driver) == &owner &&
        owner.GetQuestObjectiveData(CaptureQuest, Source) == 1 && owner.GetQuestStatus(CaptureQuest) == QUEST_STATUS_COMPLETE,
        "Native click did not board the real driver and record exactly one credit");
    click(visitor, *source);
    Require(!visitor.GetVehicle() && visitor.GetSummonList(RunawayShredder::Vehicle)->empty() && !visitor.GetQuestObjectiveData(CaptureQuest, Source),
        "A second player reused the captured source or received capture credit");

    vehicle->Update(6500);
    Require(owner.GetVehicleBase() == vehicle && !vehicle->IsDespawn(), "The old five-second timer still removes an occupied shredder");
    owner.RemoveActiveQuest(CaptureQuest);
    owner.SetRewardedQuest(CaptureQuest);
    owner.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(14134), nullptr);
    Require(owner.GetVehicleBase() == vehicle && owner.GetQuestStatus(14134) == QUEST_STATUS_INCOMPLETE,
        "Entering the lumber quest interrupted the active shredder ride");
    owner.ExitVehicle();
    visitor.CastSpell(vehicle, VEHICLE_SPELL_RIDE_HARDCODED, true);
    Tick(visitor, 250);
    Require(!visitor.GetVehicle() && !visitor.GetQuestObjectiveData(CaptureQuest, Source), "Another player boarded the captured vehicle");
    owner.CastSpell(vehicle, VEHICLE_SPELL_RIDE_HARDCODED, true);
    Tick(owner, 500);
    Require(owner.GetVehicleBase() == vehicle && !owner.GetQuestObjectiveData(CaptureQuest, Source), "Reboarding a captured shredder failed or repeated credit");

    owner.ExitVehicle();
    for (uint32 elapsed = 0; elapsed < 3000 && owner.HasUnitState(UNIT_STATE_MOVE); elapsed += 50)
        Tick(owner, 50);
    Tick(owner, 1500);
    ObjectGuid const parked = vehicle->GetGUID();
    map.LoadGrid(replacementSpawn->posX, replacementSpawn->posY);
    GroundShredder replacement;
    Require(replacement.LoadCreatureFromDB(ReplacementSpawn, &map, true), "Could not load a second real source");
    Position retry = replacement.GetNearPosition(2.5f, 0);
    map.PlayerRelocation(&owner, retry.GetPositionX(), retry.GetPositionY(), retry.GetPositionZ(), retry.GetOrientation());
    owner.SetOrientation(owner.GetAngle(&replacement));
    auto* guardian = owner.SummonCreature(113, owner.GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 15000);
    Require(guardian, "Could not publish the test guardian");
    guardian->SetOwnerGUID(owner.GetGUID());
    guardian->SetCreatorGUID(owner.GetGUID());
    guardian->setFaction(owner.getFaction());
    Require(guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &owner, "Guardian did not resolve the real owner");
    replacement.AI()->AttackStart(guardian);
    guardian->DealDamage(&replacement, replacement.GetMaxHealth() * 2);
    replacement.Update(300);
    if (!replacement.IsAlive() || replacement.getFaction() != 35)
        std::cerr << "Lethal-hit diagnostics: health=" << replacement.GetHealth() << '/' << replacement.GetMaxHealth()
                  << " faction=" << replacement.getFaction() << " combat=" << replacement.isInCombat() << '\n';
    Require(replacement.IsAlive() && replacement.getFaction() == 35 && !owner.GetQuestObjectiveData(CaptureQuest, Source),
        "A guardian's lethal-sized blow killed the replacement or awarded capture");
    auto const* reprogramming = sSpellMgr->GetSpellInfo(RunawayShredder::Reprogram);
    for (uint32 elapsed = 0; elapsed < 5000 && (owner.GetGlobalCooldownMgr().HasGlobalCooldown(reprogramming) ||
         owner.HasSpellCooldown(RunawayShredder::Reprogram)); elapsed += 50)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(owner, 50);
    }
    Require(RunawayShredder::CanReprogram(&owner, &replacement), "The parked vehicle still blocks a valid source");
    click(owner, replacement);
    for (uint32 elapsed = 0; !owner.GetVehicle() && elapsed < 7000; elapsed += 50)
        Tick(owner, 50);
    auto* nextVehicle = owner.GetVehicleBase();
    if (!nextVehicle)
        std::cerr << "Replacement diagnostics: distance=" << owner.GetDistance(&replacement)
                  << " reservation=" << replacement.GetTargetGUID().GetGUIDLow()
                  << " eligible=" << RunawayShredder::CanReprogram(&owner, &replacement) << '\n';
    Require(nextVehicle && nextVehicle->GetGUID() != parked && IsReprogrammed(*nextVehicle),
        "Lumber quest could not replace a parked shredder with the guardian-disabled source");
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(parked), "The replaced vehicle remained published");
    owner.ExitVehicle();
    guardian->UnSummon();
    nextVehicle->ToCreature()->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS real Shredder click, surrender, native driver seat, single owner credit, reboarding and guardian-disabled replacement\n";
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
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadShredder();
        CheckShredder();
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
