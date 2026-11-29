#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "SpellAuraEffects.h"
#include "Vehicle.h"

void AddSC_azshara();

namespace
{
constexpr uint32 QuestId = 14310;
constexpr uint32 DeliveryCredit = 36096;
constexpr uint32 Console = 195683;
constexpr uint32 Worker = 36958;
constexpr uint32 Cart = 393410;
constexpr uint32 Payload = 36105;
constexpr uint32 Tool = 49132;
constexpr uint32 Overheating = 68380;
constexpr uint32 Extinguish = 68283;
constexpr uint32 ConsoleSpawn = 34713;
constexpr uint32 WorkerSpawn = 98279;

struct EscortParty : Group
{
    EscortParty()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
        sGroupMgr->AddGroup(this);
    }

    ~EscortParty() { sGroupMgr->RemoveGroup(this); }

    void Join(Player& player)
    {
        MemberSlot slot;
        slot.Guid = player.GetGUID();
        slot.Class = player.getClass();
        const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
        player.SetGroup(this, 0);
    }
};

Quest const* LoadInputs()
{
    auto row = WorldDatabase.Query(
#include "NativeAzshariteCore.inc"
    );
    Require(bool(row), "Missing the original core quest");
    auto* quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14310 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "The two original core objectives are required");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=98279");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=34713");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=195683");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(36105,393410)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=393410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=393410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=393410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(36958,3695800,393410)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(36958,393410)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36958,393410)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* heat = sSpellMgr->GetSpellInfo(Overheating);
    Require(heat && heat->GetMaxRange(true) == 0.0f && heat->GetMaxRange(false) == 0.0f &&
        heat->GetEffect(EFFECT_1)->TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY,
        "Overheating must retain its native self-range and secondary worker selection");
    return quest;
}

void Move(LootPlayer& player, Position const& position)
{
    auto* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    player.RemoveFromGrid();
    player.Relocate(position);
    map->AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Use(LootPlayer& player, GameObject& object)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

void CheckCoreDelivery(Quest const* quest, bool migrated)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    auto* spawn = sObjectMgr->GetGOData(ConsoleSpawn);
    Require(spawn && spawn->id == Console, "Original reactor console placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* console = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Console, ConsoleSpawn));
    auto* workerSpawn = sObjectMgr->GetCreatureData(WorkerSpawn);
    Require(workerSpawn && workerSpawn->id == Worker, "Original worker placement is missing");
    map.LoadGrid(workerSpawn->posX, workerSpawn->posY);
    auto* worker = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Worker, WorkerSpawn));
    Require(console && worker && console->isSpawned() && worker->IsAlive(), "Original console/worker failed native publication");
    console->Update(100);
    auto* ai = CAST_AI(SmartAI, worker->AI());
    Require(ai && console->GetGOInfo()->goober.eventID == 22314, "Native console event and worker AI are required");

    auto session = [] { return new WorldSession(0, "Native core escort", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto const start = console->GetNearPosition(2.0f, 0.0f);
    EscortParty party;
    LootPlayer owner(session(), map, 143101, start), outsider(session(), map, 143102, start),
        member(session(), map, 143103, start);
    auto accept = [&](LootPlayer& player)
    {
        player.SetRace(RACE_GOBLIN);
        player.setFactionForRace(RACE_GOBLIN);
        player.SetLevel(16);
        player.InitDisplayIds();
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player.SetFloatValue(field, 1.0f);
        player.AddQuestAndCheckCompletion(quest, console);
        if (!player.HasItemCount(Tool))
        {
            ItemPosCountVec destination;
            Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Tool, 1) == EQUIP_ERR_OK &&
                player.StoreNewItem(destination, Tool, true), "Could not retain the actual Fireliminator item");
        }
    };
    auto findCart = [&] { return worker->FindNearestCreature(Cart, 35.0f, true); };
    ObjectGuid trackedCart;
    auto tick = [&]
    {
        if (auto* cart = trackedCart ? map.GetCreature(trackedCart) : findCart())
        {
            auto* vehicle = cart->GetVehicleKit();
            Unit* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
            Creature* core = passenger ? passenger->ToCreature() : cart->FindNearestCreature(Payload, 10.0f);
            if (core)
                core->Update(100);
            if (!cart->IsDespawn())
                cart->Update(100);
        }
        worker->Update(100);
        owner.Unit::Update(100);
        outsider.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    };
    if (migrated)
    {
        Use(owner, *console);
        Require(!findCart() && !console->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE), "An inactive quest started the lever");
    }
    accept(owner);
    accept(outsider);
    accept(member);
    auto credit = [](Player const& player) { return player.GetQuestObjectiveData(QuestId, DeliveryCredit); };
    if (migrated)
    {
        Move(owner, console->GetNearPosition(40.0f, 0.0f));
        Use(owner, *console);
        Require(!findCart() && !console->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE), "A remote use started the lever");
        Move(owner, start);
        party.Join(owner);
        party.Join(member);
    }
    std::cout << "CONSOLE script " << console->GetScriptId() << " ready " << console->GetGoState()
        << " owner status " << owner.GetQuestStatus(QuestId) << " credit " << credit(owner)
        << " item " << owner.HasItemCount(Tool) << " contact " << owner.CanContact()
        << " distance " << console->GetDistance(&owner) << " LOS " << console->IsWithinLOSInMap(&owner)
        << " worker " << (console->FindNearestCreature(Worker, 30.0f) == worker)
        << " cancel receipt " << bool(owner.GetQuestCancellationReceipt(QuestId)) << '\n';
    Use(owner, *console);
    if (!migrated)
    {
        Require(console->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && !findCart() && !credit(owner),
            "Expected the original console animation with no summoned cart");
        std::cout << "EXPECTED_BROKEN reactor event 22314 activated the console without summoning a cart\n";
        return;
    }

    auto* cart = findCart();
    std::cout << "START flag " << console->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE)
        << " cart " << bool(cart) << " worker AI " << typeid(*worker->AI()).name() << '\n';
    Require(cart && cart->ToTempSummon() && cart->ToTempSummon()->GetSummonerGUID() == worker->GetGUID() &&
        console->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && !credit(owner), "Native lever did not publish the paired cart");
    auto const cartGuid = cart->GetGUID();
    trackedCart = cartGuid;
    Use(outsider, *console);
    Require(findCart() == cart, "A second click replaced the active cart");
    Require(!cart->HandleSpellClick(&outsider), "An unrelated player can take the core's actual seat");
    for (unsigned i = 0; i < 20; ++i)
        tick();
    auto* passenger = cart->GetVehicleKit()->GetPassenger(0);
    std::cout << "PAYLOAD seat " << bool(passenger) << " periodic " << (passenger && passenger->HasAura(68389))
        << " overheat " << (passenger && passenger->HasAura(Overheating)) << " worker path " << ai->GetScript()->GetPathId() << '\n';
    Require(passenger && passenger->GetEntry() == Payload && passenger->HasAura(Overheating), "Actual seated core and overheating aura are required");
    Require(passenger->GetVehicleBase() == cart, "Native seat did not attach the actual payload");
    auto spray = [](LootPlayer& player)
    {
        return player.CastSpell(&player, Extinguish,
            TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DONT_REPORT_CAST_ERROR), player.GetItemByEntry(Tool));
    };
    auto moveToSpray = [&](LootPlayer& player)
    {
        Position position = cart->GetNearPosition(2.0f, 0.0f);
        position.SetOrientation(position.GetAngle(cart));
        Move(player, position);
    };
    moveToSpray(outsider);
    auto outsiderCast = spray(outsider);
    std::cout << "OUTSIDER cast " << unsigned(outsiderCast) << " aura " << passenger->HasAura(Overheating) << '\n';
    Require(outsiderCast == SPELL_CAST_OK && passenger->HasAura(Overheating),
        "Unrelated player cooled someone else's core");
    moveToSpray(owner);
    auto* tool = owner.GetItemByEntry(Tool);
    Require(tool && tool->IsInWorld() && owner.CanUseItem(tool) == EQUIP_ERR_OK, "The quest owner cannot use the actual Fireliminator");
    WorldPackets::Spells::ItemUse useTool{WorldPacket(CMSG_USE_ITEM)};
    useTool.itemGUID = tool->GetGUID();
    useTool.bagIndex = tool->GetBagSlot();
    useTool.slot = tool->GetSlot();
    useTool.Cast.SpellID = Extinguish;
    useTool.Cast.Target.Flags = TARGET_FLAG_UNIT;
    useTool.Cast.Target.Unit = owner.GetGUID();
    owner.GetSession()->HandleUseItemOpcode(useTool);
    Tick(owner, 3000);
    Require(!passenger->HasAura(Overheating), "The real Fireliminator item packet did not cool the paired payload");
    Require(!credit(owner) && !credit(outsider) && !credit(member), "Cooling gave premature delivery credit");

    unsigned cooldowns = 1;
    for (unsigned i = 0; i < 2400 && map.GetCreature(cartGuid) && !credit(owner); ++i)
    {
        if (i % 200 == 0)
        {
            auto* driver = passenger->GetAuraEffect(68389, EFFECT_0);
            std::cout << "ROUTE " << i << " worker " << worker->GetPosition().ToString() << " cart " << cart->GetPosition().ToString()
                << " path " << ai->GetScript()->GetPathId() << " core heat " << passenger->HasAura(Overheating)
                << " periodic " << (driver ? driver->GetPeriod() : -1) << " ticks " << (driver ? driver->GetTickNumber() : 0)
                << " timer " << (driver ? driver->GetPeriodicTimer() : 0) << " health " << passenger->GetHealth() << '\n';
        }
        if (i % 10 == 0)
        {
            moveToSpray(owner);
            Move(outsider, owner.GetPosition());
            Move(member, owner.GetPosition());
            if (passenger->HasAura(Overheating) && owner.IsWithinDistInMap(cart, 20.0f))
            {
                Require(spray(owner) == SPELL_CAST_OK,
                    "Repeated native spray did not cast");
                ++cooldowns;
            }
        }
        tick();
    }
    std::cout << "RESULT worker " << worker->GetPosition().ToString() << " live cart " << bool(map.GetCreature(cartGuid))
        << " owner credit " << credit(owner) << " member credit " << credit(member)
        << " outsider credit " << credit(outsider) << " sprays " << cooldowns << '\n';
    Require(credit(owner) == 1 && credit(member) == 1 && !credit(outsider) && cooldowns > 1,
        "Both actual paths must finish after recurrent overheating and credit only eligible group members");
    tick();
    Require(!map.GetCreature(cartGuid) && credit(owner) == 1, "Delivery did not clean up the owned cart exactly once");

    worker->Respawn(false);
    tick();
    console->ResetDoorOrButton();
    console->Update(100);
    Move(outsider, start);
    Use(outsider, *console);
    auto* nextCart = findCart();
    Require(nextCart && nextCart->GetGUID() != cartGuid, "The worker did not admit a fresh attempt after delivery");
    trackedCart = nextCart->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = outsider.FindQuestSlot(QuestId);
    outsider.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(outsider.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The original attempt must actually be abandoned");
    accept(outsider);
    tick();
    Require(!map.GetCreature(trackedCart) && !credit(outsider), "A canceled cart survived rapid abandon/reaccept");
    std::cout << "PASS reactor packet, actual seat and paths, Fireliminator packet and recurrent heat, group-only credit, repeat and abandon/reaccept\n";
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
        HashMapHolder<GameObject>::SetSize(200);
        GameTime::UpdateGameTimers();
        LoadGameObjectModelList(sWorld->GetDataPath());
        bool const migrated = sObjectMgr->GetScriptId("go_azsharite_reactor_console") != 0;
        if (migrated)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
        CheckCoreDelivery(LoadInputs(), migrated);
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
