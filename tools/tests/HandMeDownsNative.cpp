#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_azshara();

namespace
{
constexpr uint32 SupplyQuest = 14469;
constexpr uint32 Pack = 49599;
constexpr uint32 Cover = 69262;
constexpr uint32 CreatePack = 69261;
constexpr uint32 Spawns[] = {99034, 99064, 99078};

struct SupplyActor : Creature
{
    SupplyActor() : Creature(false) { }
    ~SupplyActor()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

Quest const* LoadSupplies()
{
    auto row = WorldDatabase.Query(
#include "NativeHandMeDowns.inc"
    );
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14469");
    Require(row && objective && objective->GetRowCount() == 1, "The native supply quest or objective is missing");
    auto* quest = new Quest(row->Fetch());
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    Require(quest->GetObjectives().front().ObjectID == Pack && quest->GetObjectives().front().Amount == 12,
        "The twelve Military Supply Packs objective changed");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[SupplyQuest] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(SupplyQuest, quest);

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(99034,99064,99078)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE spell_id=69262");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36756,36987)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36756");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    if (WorldDatabase.Query("SELECT 1 FROM smart_scripts LIMIT 1"))
        sSmartScriptMgr->LoadSmartAIFromDB();
    return quest;
}

void CheckSupplies(Quest const* quest, bool migrated)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    for (uint32 guid : Spawns)
    {
        auto* spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "The verified soldier or shared spell spawn is missing");
        sObjectMgr->RemoveCreatureFromGrid(guid, spawn);
    }
    for (uint32 guid : Spawns)
    {
        auto* spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
    }
    SupplyActor first, second, dynamo;
    Require(first.LoadCreatureFromDB(Spawns[0], &map, true) && second.LoadCreatureFromDB(Spawns[1], &map, true) &&
        dynamo.LoadCreatureFromDB(Spawns[2], &map, true), "Could not load the actual minefield actors");
    Require(first.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && second.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "The native click flag was not published");
    auto cover = sSpellMgr->GetSpellInfo(Cover)->GetEffect(EFFECT_0);
    auto create = sSpellMgr->GetSpellInfo(CreatePack)->GetEffect(EFFECT_0);
    Require(cover && cover->Effect == SPELL_EFFECT_DUMMY && create && create->Effect == SPELL_EFFECT_CREATE_ITEM && create->ItemType == Pack,
        "The Legion cover and create-item effects changed");

    auto session = [] { return new WorldSession(0, "Hand-me-downs native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto const nearFirst = first.GetNearPosition(2.0f, 0.0f);
    LootPlayer owner(session(), map, 1446901, nearFirst), other(session(), map, 1446902, nearFirst);
    for (auto player : {&owner, &other})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto click = [&](LootPlayer& player, Creature& actor)
    {
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = actor.GetGUID();
        player.GetSession()->HandleSpellClick(packet);
        Tick(player, 500);
    };
    auto move = [&](LootPlayer& player, Position const& pos)
    {
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    };

    owner.AddQuestAndCheckCompletion(quest, nullptr);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < owner.GetInventoryEndSlot(); ++slot)
    {
        ItemPosCountVec destination;
        Require(owner.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
            owner.StoreNewItem(destination, 25, true), "Could not fill the actual backpack slots");
    }
    ItemPosCountVec destination;
    Require(owner.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Pack, 1) == EQUIP_ERR_INV_FULL,
        "Expected the real supply pack to fail storage in the full bag");
    click(owner, first);
    if (!migrated)
    {
        for (uint32 i = 0; i < 120 && !first.IsDespawn(); ++i)
            first.Update(50);
        Require(first.IsDespawn() && !owner.GetItemCount(Pack), "The old click did not consume the source without storing the pack");
        throw std::runtime_error("COUNTERFACTUAL: full bags consumed the Dead Soldier without a supply pack");
    }

    Require(!first.IsDespawn() && !owner.GetItemCount(Pack), "Full bags consumed the source or completed an item grant");
    click(other, first);
    Require(!first.IsDespawn() && !other.GetItemCount(Pack), "A player without the quest could use the source");
    other.AddQuestAndCheckCompletion(quest, nullptr);
    move(other, Position(nearFirst.GetPositionX() - 40.0f, nearFirst.GetPositionY(), nearFirst.GetPositionZ(), 0.0f));
    Require(!other.IsWithinDistInMap(&first, INTERACTION_DISTANCE), "The remote fixture remained within interaction distance");
    click(other, first);
    move(other, nearFirst);
    other.SetPhaseMask(2, true);
    click(other, first);
    other.SetPhaseMask(1, true);
    Require(!first.IsDespawn() && !other.GetItemCount(Pack), "A distant or out-of-phase packet reached the supply source");

    owner.DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    click(owner, first);
    Require(first.IsDespawn() && owner.GetItemCount(Pack) == 1 && !other.GetItemCount(Pack),
        "The successful retry did not store one native pack for the actual clicker");
    click(owner, first);
    click(other, first);
    Require(owner.GetItemCount(Pack) == 1 && !other.GetItemCount(Pack), "A consumed source granted another pack");

    Require(owner.AddItem(Pack, 10) && owner.GetItemCount(Pack) == 11 && owner.GetQuestStatus(SupplyQuest) == QUEST_STATUS_INCOMPLETE,
        "Could not prepare the player's native 11/12 objective");
    move(owner, second.GetNearPosition(2.0f, 0.0f));
    click(owner, second);
    Require(second.IsDespawn() && owner.GetItemCount(Pack) == 12 && owner.CanRewardQuest(quest, false),
        "The twelfth real pack did not enable the native quest reward");

    move(owner, dynamo.GetNearPosition(2.0f, 0.0f));
    Require(owner.CastSpell(&dynamo, Cover, true) == SPELL_CAST_OK && !dynamo.IsDespawn() && owner.GetItemCount(Pack) == 12,
        "The shared cover spell changed Sergeant Dynamo's behavior");
    std::cout << "PASS real SpellClick, full-bag retry, quest and location admission, exactly one pack, native reward and shared cover spell.\n";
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
        bool const migrated = sObjectMgr->GetScriptId("spell_hand_me_downs_supplies") != 0;
        if (migrated)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckSupplies(LoadSupplies(), migrated);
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
