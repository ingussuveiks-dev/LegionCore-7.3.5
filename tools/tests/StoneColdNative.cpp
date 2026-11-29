#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_azshara();

namespace
{
constexpr uint32 Stone = 14165;
constexpr uint32 Reflesh = 14194;
constexpr uint32 Stun = 67023;
constexpr uint32 Lugging = 67032;
constexpr uint32 Ride = 46598;
constexpr uint32 RestoreFlesh = 67362;
constexpr uint32 HorzakA = 201881;
constexpr uint32 HorzakB = 250493;
constexpr uint32 MinerA = 98141;
constexpr uint32 MinerB = 98409;
constexpr uint32 MinerC = 98410;

struct LocalActor : Creature
{
    LocalActor() : Creature(false) { }
    ~LocalActor()
    {
        if (IsInWorld())
        {
            ExitVehicle();
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

void LoadStoneCold()
{
    auto rows = WorldDatabase.Query(
#include "NativeStoneCold.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Missing the two native quest templates");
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
        "FROM quest_objectives WHERE QuestID IN(14165,14194) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 3, "Native Stone Cold and Refleshification objectives changed");
    do
    {
        Field* fields = objectives->Fetch();
        Quest* quest = quests[fields[1].GetUInt32()];
        quest->LoadQuestObjective(fields);
        if (fields[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        if (fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (fields[2].GetUInt8() == QUEST_OBJECTIVE_AREATRIGGER)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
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
        "WHERE guid IN(98141,98409,98410,201881,250493)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=35257");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=35257");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(35091,35257)) OR (source_type=9 AND entryorguid=3525700)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=13 AND SourceEntry=67362");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void CheckStoneCold()
{
    uint32 const spawns[] = {HorzakA, HorzakB, MinerA, MinerB, MinerC};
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
    LocalActor horzak, secondHorzak, first, second, research;
    LocalActor* actors[] = {&horzak, &secondHorzak, &first, &second, &research};
    for (uint32 index = 0; index < 5; ++index)
    {
        Require(actors[index]->LoadCreatureFromDB(spawns[index], &map, true) && actors[index]->AI(), "Native actor admission failed");
        actors[index]->Unit::Update(50);
    }
    Require(first.GetZoneId() == 16 && first.HasAura(Stun) && second.HasAura(Stun) && research.HasAura(Stun),
        "Native Azshara placements or stone aura did not load");

    auto const session = [] { return new WorldSession(0, "Stone Cold native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = first.GetPosition();
    Position const camp = horzak.GetPosition();
    LootPlayer owner(session(), map, 1416501, camp), other(session(), map, 1416502, camp),
        bystander(session(), map, 1416503, camp), reflesher(session(), map, 1416504, research.GetPosition());
    for (auto* player : {&owner, &other, &bystander, &reflesher})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto const movePlayer = [&](Player& player, Position const& pos)
    {
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
        if (Vehicle* vehicle = player.GetVehicleKit())
            vehicle->RelocatePassengers();
        map.MoveAllCreaturesInMoveList();
    };
    auto const moveMiner = [&](Creature& miner, Position const& pos)
    {
        map.CreatureRelocation(&miner, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        map.MoveAllCreaturesInMoveList();
    };
    auto const click = [&](Player& player, Creature const& miner)
    {
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = miner.GetGUID();
        player.GetSession()->HandleSpellClick(packet);
    };
    auto const update = [](Player& player, Creature& miner, uint32 milliseconds)
    {
        for (uint32 elapsed = 0; elapsed < milliseconds; elapsed += 50)
        {
            player.Unit::Update(50);
            miner.Unit::Update(50);
            miner.AI()->UpdateAI(50);
        }
    };
    auto const aboard = [](Player& player, Creature const& miner)
    {
        Vehicle* seat = player.GetVehicleKit();
        return seat && seat->GetVehicleInfo()->ID == 464 && seat->GetPassenger(0) == &miner &&
            miner.GetVehicle() == seat && player.HasAura(Lugging);
    };
    Quest const* quest = sQuestDataStore->GetQuestTemplate(Stone);
    auto const incomplete = [quest](Player& player)
    {
        return player.GetQuestStatus(Stone) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, 0) &&
            !player.CanRewardQuest(quest, false);
    };
    for (auto* player : {&owner, &other})
        player->AddQuestAndCheckCompletion(quest, nullptr);
    moveMiner(first, camp);
    horzak.AI()->UpdateAI(1001);
    Require(incomplete(owner) && incomplete(other) && first.IsAlive() && !first.IsDespawn(),
        "Horzak completed Stone Cold or consumed an uncarried miner");
    moveMiner(first, start);

    owner.CompleteQuest(Stone);
    Require(!owner.CanRewardQuest(quest, false), "Legacy COMPLETE without a delivery was rewardable");
    sScriptMgr->OnPlayerLogin(&owner);
    Require(incomplete(owner), "The legacy unchecked completion did not reopen on login");

    movePlayer(bystander, first.GetNearPosition(1.0f, 0.0f));
    click(bystander, first);
    update(bystander, first, 200);
    Require(!bystander.HasAura(Lugging) && !bystander.GetVehicleKit() && first.HasAura(Stun),
        "The rejected click changed the statue or created a carrier");

    movePlayer(owner, first.GetNearPosition(1.0f, 0.0f));
    Require(owner.GetCurrentAreaID() == 4744, "The fixture did not enter the native pickup spell area");
    owner.ApplySpellImmune(0, IMMUNITY_ID, Ride, true);
    click(owner, first);
    update(owner, first, 2500);
    Require(!owner.HasAura(Lugging) && !owner.GetVehicleKit() && first.HasAura(Stun) && incomplete(owner),
        "Failed boarding did not release the carry aura and preserve the statue");
    owner.ApplySpellImmune(0, IMMUNITY_ID, Ride, false);

    click(owner, first);
    update(owner, first, 300);
    if (!aboard(owner, first))
    {
        auto* vehicle = owner.GetVehicleKit();
        std::cout << "CASE board aura=" << owner.HasAura(Lugging) << " kit=" << (vehicle ? vehicle->GetVehicleInfo()->ID : 0)
            << " control=" << owner.HasAura(Ride, first.GetGUID()) << " statue=" << first.HasAura(Stun)
            << " distance=" << first.GetDistance(&owner) << " los=" << first.IsWithinLOSInMap(&owner)
            << " area=" << owner.GetCurrentAreaID() << " quest=" << owner.GetQuestStatus(Stone) << std::endl;
    }
    Require(aboard(owner, first) && !first.HasAura(Stun) && incomplete(owner),
        "The real click did not place the exact miner in the player's vehicle seat");
    first.AI()->SetData(0, 1);
    Require(aboard(owner, first) && incomplete(owner), "A delivery signal outside the camp consumed the miner");
    movePlayer(other, second.GetNearPosition(1.0f, 0.0f));
    click(other, second);
    update(other, second, 300);
    Require(aboard(other, second) && incomplete(other), "The second player did not board their own miner");

    movePlayer(owner, camp);
    movePlayer(other, camp);
    movePlayer(bystander, camp);
    bystander.AddQuestAndCheckCompletion(quest, nullptr);
    first.AI()->SetData(0, 1);
    Require(owner.GetQuestObjectiveData(quest, 0) == 1 && owner.CanRewardQuest(quest, false) && !owner.HasAura(Lugging) &&
        !owner.GetVehicleKit() && first.IsDespawn(), "The real first arrival did not complete and unload its delivery");
    first.AI()->SetData(0, 1);
    Require(incomplete(other) && aboard(other, second) && incomplete(bystander),
        "One miner's delivery advanced another carrier or removed their aura");
    movePlayer(other, secondHorzak.GetPosition());
    secondHorzak.AI()->UpdateAI(1001);
    Require(other.GetQuestObjectiveData(quest, 0) == 1 && other.CanRewardQuest(quest, false) && !other.GetVehicleKit() &&
        second.IsDespawn() && incomplete(bystander), "The second real Horzak placement did not handle an independent delivery");

    reflesher.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(Reflesh), nullptr);
    reflesher.CastSpell(&research, RestoreFlesh, true);
    update(reflesher, research, 200);
    Require(reflesher.GetQuestObjectiveData(Reflesh, 35375) == 1 && !research.HasAura(Stun) && !reflesher.HasAura(Lugging) &&
        reflesher.GetQuestStatus(Stone) == QUEST_STATUS_NONE, "The native Refleshification branch lost its own single credit");

    auto const restartCarry = [&]
    {
        first.Respawn();
        first.Update(50);
        for (uint32 tick = 0; tick < 5 && !first.HasAura(Stun); ++tick)
            first.Unit::Update(50);
        Require(first.IsAlive() && first.HasAura(Stun) && !first.IsDespawn(), "The original miner did not recover as a statue");
        movePlayer(bystander, first.GetNearPosition(1.0f, 0.0f));
        click(bystander, first);
        update(bystander, first, 300);
        Require(aboard(bystander, first) && incomplete(bystander), "The original miner could not be carried again");
    };
    restartCarry();
    bystander.SetQuestSlot(bystander.FindQuestSlot(Stone), 0);
    bystander.RemoveActiveQuest(Stone);
    bystander.AddQuestAndCheckCompletion(quest, nullptr);
    first.AI()->UpdateAI(50);
    Require(first.IsDespawn() && !bystander.GetVehicleKit() && !bystander.HasAura(Lugging) && incomplete(bystander),
        "A pre-abandonment carrier survived acceptance of a new attempt");

    restartCarry();
    sScriptMgr->OnPlayerBeforeLogout(&bystander);
    first.AI()->UpdateAI(50);
    Require(first.IsDespawn() && !bystander.GetVehicleKit() && !bystander.HasAura(Lugging) && incomplete(bystander),
        "Native pre-logout left a passenger, vehicle kit or delivery credit");
    Require(bystander.AddAura(Lugging, &bystander) && bystander.GetVehicleKit(), "Could not seed a legacy persisted carry aura");
    sScriptMgr->OnPlayerLogin(&bystander);
    Require(!bystander.GetVehicleKit() && !bystander.HasAura(Lugging) && incomplete(bystander),
        "Login recovery left a legacy vehicle kit or quest progress");
    std::cout << "PASS both real Horzak placements, exact seat ownership, two simultaneous carriers, old save, failed board retry and Refleshification.\n";
    std::cout << "PASS native abandonment, fresh retry, pre-logout and stale carry-aura recovery.\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
        if (sObjectMgr->GetScriptId("npc_stone_cold_miner"))
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadStoneCold();
        CheckStoneCold();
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
