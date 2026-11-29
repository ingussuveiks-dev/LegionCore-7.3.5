#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "TargetedMovementGenerator.h"

namespace
{
constexpr uint32 Entry = 39069;
constexpr uint32 Shoot = 6660;
constexpr uint32 HoldFlags = UNIT_FLAG_REMOVE_CLIENT_CONTROL | UNIT_FLAG_UNK_15;
constexpr uint64 Spawns[] = {242469, 146735681};

struct Paratrooper : Creature
{
    Paratrooper() : Creature(false) { }
    ~Paratrooper()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

bool LoadCombat()
{
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(242469,146735681)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=39069 AND source_type=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto events = sSmartScriptMgr->GetScript(Entry, SMART_SCRIPT_TYPE_CREATURE);
    auto const shoot = std::find_if(events.begin(), events.end(), [](SmartScriptHolder const& row)
    {
        return row.event_id == 0 && row.GetEventType() == SMART_EVENT_RANGE &&
            row.event.minMaxRepeat.min == 0 && row.event.minMaxRepeat.max == 30 &&
            row.GetActionType() == SMART_ACTION_CAST && row.action.cast.spell == Shoot && row.GetTargetType() == SMART_TARGET_VICTIM;
    });
    Require(shoot != events.end() && sSpellMgr->GetSpellInfo(Shoot), "Native Shoot must remain loaded for the current victim");
    for (uint64 spawn : Spawns)
    {
        auto* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->id == Entry && placement->mapid == 648, "Missing the original Lost Isles paratrooper placement");
        sObjectMgr->RemoveCreatureFromGrid(spawn, placement);
    }
    auto row = WorldDatabase.Query("SELECT action_type,target_type FROM smart_scripts WHERE entryorguid=39069 AND source_type=0 AND id=2");
    Require(bool(row), "Missing the original paratrooper link");
    auto fields = row->Fetch();
    bool const migrated = fields[0].GetUInt16() == SMART_ACTION_SET_RANGED_MOVEMENT && fields[1].GetUInt16() == SMART_TARGET_SELF;
    Require(migrated || (fields[0].GetUInt16() == SMART_ACTION_FOLLOW && fields[1].GetUInt16() == SMART_TARGET_PLAYER_RANGE),
        "Expected the baseline follow or the native ranged combat replacement");
    return migrated;
}

void MovePlayer(LootPlayer& player, Position const& position)
{
    auto* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    player.RemoveFromGrid();
    player.Relocate(position);
    map->AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

void CheckSpawn(uint64 guid, bool migrated)
{
    auto* data = sObjectMgr->GetCreatureData(guid);
    Map map(648, 500, 0, DIFFICULTY_NONE);
    map.LoadGrid(data->posX, data->posY);
    Paratrooper paratrooper;
    auto* actor = &paratrooper;
    Require(actor->LoadCreatureFromDB(guid, &map, true) && actor->IsAlive(), "Original paratrooper did not appear");
    auto* ai = CAST_AI(SmartAI, actor->AI());
    Require(ai && (actor->GetUInt32Value(UNIT_FIELD_FLAGS) & HoldFlags) == HoldFlags,
        "Native SmartAI and original hold flags are required");

    auto session = [] { return new WorldSession(0, "Paratrooper native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto const start = actor->GetNearPosition(40.0f, 0.0f);
    LootPlayer owner(session(), map, guid + 10, start), bystander(session(), map, guid + 11, start);
    uint32 const phase = data->phaseMask == 65535 ? 1 : data->phaseMask;
    for (LootPlayer* player : {&owner, &bystander})
    {
        player->SetRace(RACE_GOBLIN);
        player->setFactionForRace(RACE_GOBLIN);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->SetPhaseMask(phase, true);
        MovePlayer(*player, start);
    }
    LootPet pet(owner, map);
    pet.setFaction(owner.getFaction());
    pet.SetPhaseMask(phase, true);
    pet.SetLevel(actor->getLevel());
    Require(pet.GetOwnerGUID() == owner.GetGUID() && actor->IsInRange(&pet, 30.0f, 50.0f) &&
        actor->IsInRange(&bystander, 30.0f, 50.0f), "An actual pet and nearby player must share the chase band");

    auto pulse = [&](uint32 time)
    {
        for (uint32 elapsed = 0; elapsed < time; elapsed += 50)
        {
            actor->Update(50);
            pet.Unit::Update(50);
            owner.Unit::Update(50);
            bystander.Unit::Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto engage = [&](Unit& victim)
    {
        ai->AttackStart(&victim);
        actor->SetInCombatWith(&victim);
        actor->AddThreat(&victim, 1000.0f);
        Require(actor->isInCombat() && actor->getVictim() == &victim, "The native paratrooper did not engage the selected victim");
    };
    auto chaseTarget = [&]() -> Unit*
    {
        auto* movement = actor->GetMotionMaster()->GetMotionSlot(MOTION_SLOT_ACTIVE);
        auto* chase = dynamic_cast<ChaseMovementGenerator<Creature>*>(movement);
        return chase ? chase->GetTarget() : nullptr;
    };

    engage(pet);
    pulse(100);
    Require(!(actor->GetUInt32Value(UNIT_FIELD_FLAGS) & HoldFlags), "The 30–50 yard link did not remove the hold flags");
    if (!migrated)
    {
        Require(actor->getVictim() == &pet && (ai->GetFollowGuid() == owner.GetGUID() || ai->GetFollowGuid() == bystander.GetGUID()),
            "The original script must follow a nearby player while fighting the pet");
        ai->EnterEvadeMode();
        bool const followingAfterEvade = !actor->isInCombat() && !ai->GetFollowGuid().IsEmpty() &&
            actor->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;
        if (guid == Spawns[0])
            Require(followingAfterEvade, "The first baseline follow must persist through the native evade");
        std::cout << "EXPECTED_BROKEN spawn " << guid << " follows a nearby player while fighting a pet"
            << (followingAfterEvade ? " and after evade" : "") << '\n';
        return;
    }

    Require(chaseTarget() == &pet && ai->GetFollowGuid().IsEmpty(), "The ranged chase did not use the actual pet victim");
    auto canShoot = [&] { return actor->IsInRange(&pet, 20.0f, 30.0f) && actor->IsWithinLOSInMap(&pet); };
    for (unsigned bearing = 0; bearing < 16 && !canShoot(); ++bearing)
    {
        Position const position = actor->GetNearPosition(25.0f, float(bearing) * float(M_PI) / 8.0f);
        map.CreatureRelocation(&pet, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), 0.0f);
        map.MoveAllCreaturesInMoveList();
    }
    Require(canShoot(), "The actual pet must be visible and in the original hold band");
    uint64 const initialHealth = pet.GetHealth();
    for (unsigned volley = 0; volley < 6 && pet.GetHealth() == initialHealth; ++volley)
        pulse(6000);
    Require((actor->GetUInt32Value(UNIT_FIELD_FLAGS) & HoldFlags) == HoldFlags, "Original hold flags were not restored at close range");
    std::cout << "SHOOT spawn " << guid << " pet damage " << (initialHealth - pet.GetHealth())
        << " visible in band " << canShoot() << " victim " << (actor->getVictim() == &pet) << '\n';
    Require(bystander.GetHealth() == bystander.GetMaxHealth() && actor->getVictim() == &pet,
        "The original close-range sequence crossed to the nearby player");
    if (guid == Spawns[0])
        Require(pet.GetHealth() < initialHealth, "The primary placement must damage its actual victim");

    MovePlayer(owner, start);
    for (unsigned bearing = 0; bearing < 16 && !actor->IsInRange(&owner, 30.0f, 50.0f); ++bearing)
        MovePlayer(owner, actor->GetNearPosition(40.0f, float(bearing) * float(M_PI) / 8.0f));
    Require(actor->IsInRange(&owner, 30.0f, 50.0f), "The new player victim must be in the actual chase band");
    actor->SetInCombatWith(&owner);
    actor->AddThreat(&owner, 100000.0f);
    pulse(500);
    std::cout << "SWITCH spawn " << guid << " victim "
        << (actor->getVictim() ? actor->getVictim()->GetGUID().GetCounter() : 0)
        << " chase " << (chaseTarget() ? chaseTarget()->GetGUID().GetCounter() : 0)
        << " owner " << owner.GetGUID().GetCounter() << " range " << actor->GetDistance(&owner)
        << " valid " << actor->IsValidAttackTarget(&owner) << " combat " << actor->isInCombat() << '\n';
    Require(actor->getVictim() == &owner && chaseTarget() == &owner && ai->GetFollowGuid().IsEmpty(),
        "Ranged chase did not follow the native threat switch from pet to player");
    ai->EnterEvadeMode();
    Require(!actor->isInCombat() && ai->GetFollowGuid().IsEmpty() &&
        actor->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE) == HOME_MOTION_TYPE,
        "Combat movement did not return to the native home route on evade");
    std::cout << "PASS spawn " << guid << " actual pet chase, hold band, threat switch to player, and ordinary evade\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{648,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{648,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const migrated = LoadCombat();
        for (uint64 spawn : Spawns)
            CheckSpawn(spawn, migrated);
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
