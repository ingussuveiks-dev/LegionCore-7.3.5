#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_ungoro_crater();

namespace
{
constexpr uint32 QuestId = 24686;
constexpr uint32 Net = 50441;
constexpr uint32 UseNet = 71349;
constexpr uint32 CreateSeed = 71353;
constexpr uint32 Seed = 50253;
constexpr uint32 SeedCreature = 38202;
constexpr uint64 Spawns[] = {201947, 177913, 177945};

struct SeedSource : Creature
{
    SeedSource() : Creature(false) { }
    ~SeedSource()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

Quest const* LoadSeedData(bool migrated)
{
    auto row = WorldDatabase.Query(
#include "NativeBloodpetalSeedQuest.inc"
    );
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE ID=267217 AND QuestID=24686");
    Require(row && objective, "Missing original quest and seed objective");
    auto* quest = new Quest(row->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    Require(quest->SourceItemId == Net && quest->GetObjectives().front().ObjectID == Seed &&
        quest->GetObjectives().front().Amount == 4, "The native net and four-seed objective are required");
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
    auto* tool = sObjectMgr->GetItemTemplate(Net);
    auto* net = sSpellMgr->GetSpellInfo(UseNet);
    auto* create = sSpellMgr->GetSpellInfo(CreateSeed);
    Require(tool && std::any_of(tool->Effects.begin(), tool->Effects.end(), [](ItemEffectEntry const* effect) {
        return effect->SpellID == UseNet && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE;
    }) && net && net->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_DUMMY &&
        net->GetEffect(EFFECT_0)->TargetB.GetTarget() == TARGET_UNIT_DEST_AREA_ENTRY &&
        net->GetEffect(EFFECT_1)->Effect == SPELL_EFFECT_APPLY_AURA &&
        create && create->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_CREATE_ITEM && create->GetEffect(EFFECT_0)->ItemType == Seed,
        "Native item-use binding, area capture, self aura or create-item effect changed");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(201947,177913,177945)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=38202 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=71349");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=71349");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sConditionMgr->LoadConditions();
    if (!migrated)
        sSmartScriptMgr->LoadSmartAIFromDB();
    else
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ungoro_crater();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    return quest;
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

void CastNet(LootPlayer& player)
{
    auto const* info = sSpellMgr->GetSpellInfo(UseNet);
    auto ready = [&] { return !player.GetGlobalCooldownMgr().HasGlobalCooldown(info) && !player.HasSpellCooldown(UseNet); };
    for (unsigned pulse = 0; pulse < 120 && !ready(); ++pulse)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Require(ready(), "The original net cooldown did not finish");
    Item* net = player.GetItemByEntry(Net);
    Require(net && net->IsInWorld() && player.CanUseItem(net) == EQUIP_ERR_OK, "Missing an actual carried usable Garl's Net");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = net->GetGUID();
    packet.bagIndex = net->GetBagSlot();
    packet.slot = net->GetSlot();
    packet.Cast.SpellID = UseNet;
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 750);
}

void ExerciseSeeds(Quest const* quest, bool migrated)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    for (uint64 spawn : Spawns)
    {
        auto* data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->id == SeedCreature && data->mapid == 1, "Original river seed placement is missing");
        sObjectMgr->RemoveCreatureFromGrid(spawn, data);
    }
    for (uint64 spawn : Spawns)
    {
        auto* data = sObjectMgr->GetCreatureData(spawn);
        map.LoadGrid(data->posX, data->posY);
    }
    SeedSource first, second, third;
    Require(first.LoadCreatureFromDB(Spawns[0], &map, true) && second.LoadCreatureFromDB(Spawns[1], &map, true) &&
        third.LoadCreatureFromDB(Spawns[2], &map, true), "Native seed placements failed to load");

    auto session = [] { return new WorldSession(0, "Bloodpetal native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer owner(session(), map, 2468601, first.GetPosition()), other(session(), map, 2468602, first.GetPosition());
    owner.SetRace(RACE_ORC);
    owner.setFactionForRace(RACE_ORC);
    for (LootPlayer* player : {&owner, &other})
    {
        player->SetLevel(51);
        player->InitDisplayIds();
        MovePlayer(*player, first.GetPosition());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    Require(owner.HasItemCount(Net) || owner.AddItem(Net, 1), "Could not obtain the native quest tool");
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < owner.GetInventoryEndSlot(); ++slot)
    {
        if (owner.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            continue;
        ItemPosCountVec destination;
        Require(owner.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
            owner.StoreNewItem(destination, 25, true), "Could not fill the actual backpack");
    }
    ItemPosCountVec destination;
    Require(owner.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Seed, 1) == EQUIP_ERR_INV_FULL,
        "The actual seed must fail storage in the full backpack");
    CastNet(owner);
    if (!migrated)
    {
        for (unsigned i = 0; i < 150 && !first.IsDespawn(); ++i)
            first.Update(50);
        Require(first.IsDespawn() && !owner.GetItemCount(Seed),
            "Expected the original item cast to consume the source while the full bag stays empty");
        std::cout << "EXPECTED_BROKEN full backpack consumes its actual Bloodpetal Seed source without storing an item\n";
        return;
    }

    Require(first.IsAlive() && !first.IsDespawn() && !owner.GetItemCount(Seed), "Full backpack consumed the source or created an item");
    Require(other.AddItem(Net, 1), "Could not give the test bystander the actual tool");
    CastNet(other);
    Require(!first.IsDespawn() && !other.GetItemCount(Seed), "A character without the quest could collect a seed");
    other.AddQuestAndCheckCompletion(quest, nullptr);
    other.SetPhaseMask(2, true);
    CastNet(other);
    other.SetPhaseMask(1, true);
    Require(!first.IsDespawn() && !other.GetItemCount(Seed), "A character in another phase consumed the source");

    auto filler = owner.GetItemByEntry(25);
    Require(filler, "Missing the backpack filler needed for the retry");
    owner.DestroyItem(filler->GetBagSlot(), filler->GetSlot(), true);
    CastNet(owner);
    Require(first.IsDespawn() && owner.GetItemCount(Seed) == 1 && !other.GetItemCount(Seed),
        "The same source did not deliver one actual seed to its net user on retry");
    CastNet(other);
    Require(!other.GetItemCount(Seed), "The consumed source gave a second player another seed");

    // The two other placements overlap. At three of four seeds, one net
    // cast can finish the quest while leaving the spare source for others.
    Require(owner.AddItem(Seed, 2) && owner.GetItemCount(Seed) == 3, "Could not prepare the genuine three-seed objective");
    MovePlayer(owner, second.GetPosition());
    MovePlayer(other, second.GetPosition());
    CastNet(owner);
    Require(owner.GetItemCount(Seed) == 4 && owner.CanRewardQuest(quest, false) &&
        second.IsDespawn() != third.IsDespawn() && !other.GetItemCount(Seed), "The net did not stop at the fourth native seed");
    CastNet(other);
    Require(second.IsDespawn() && third.IsDespawn() && other.GetItemCount(Seed) == 1 && owner.GetItemCount(Seed) == 4,
        "The other eligible player could not collect the remaining seed");
    std::cout << "PASS native item packets, full-bag retry, quest and phase gating, exactly-once storage, four-seed turn-in eligibility, independent second user\n";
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
        bool const migrated = sObjectMgr->GetScriptId("spell_garls_net") != 0;
        ExerciseSeeds(LoadSeedData(migrated), migrated);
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
