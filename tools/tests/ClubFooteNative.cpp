#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 QuestId = 14034;
constexpr uint32 EngineeringQuest = 40880;
constexpr uint32 FooteSpawn = 87316;
constexpr uint32 SashyaSpawn = 87318;
constexpr uint32 Menu = 10556;
constexpr uint32 Schematics = 46827;
constexpr uint32 Knockout = 58951;
constexpr uint32 DefenderEntry = 34707;

struct LocalActor : Creature
{
    LocalActor() : Creature(false) { }
    ~LocalActor()
    {
        CombatStop(true);
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

Quest const* LoadFoote()
{
    auto rows = WorldDatabase.Query(
#include "NativeClubFoote.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Missing either of Foote's quests");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto* quest = new Quest(rows->Fetch());
        quests[quest->GetQuestId()] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->GetQuestId(), quest);
    } while (rows->NextRow());
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14034");
    Require(objective && objective->GetRowCount() == 1, "Missing the single item objective");
    Quest* clubFoote = quests[QuestId];
    clubFoote->LoadQuestObjective(objective->Fetch());
    clubFoote->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    Require(clubFoote->GetObjectives().front().Type == QUEST_OBJECTIVE_ITEM &&
        clubFoote->GetObjectives().front().ObjectID == Schematics && clubFoote->GetObjectives().front().Amount == 1,
        "The real item objective changed");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(87316,87318)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=10556");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10556");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(34651,34754,34707)) OR (source_type=9 AND entryorguid=3465100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=34651");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    return clubFoote;
}

void CheckFoote(Quest const* quest)
{
    auto* spawn = sObjectMgr->GetCreatureData(FooteSpawn);
    auto* contact = sObjectMgr->GetCreatureData(SashyaSpawn);
    Require(spawn && contact, "The existing Foote and Sashya placements did not load");
    sObjectMgr->RemoveCreatureFromGrid(FooteSpawn, spawn);
    sObjectMgr->RemoveCreatureFromGrid(SashyaSpawn, contact);
    Map map(1, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    LocalActor foote, sashya;
    Require(foote.LoadCreatureFromDB(FooteSpawn, &map, true) && sashya.LoadCreatureFromDB(SashyaSpawn, &map, true) &&
        foote.AI() && sashya.AI(), "Could not initialize the actual tavern actors");
    foote.SetStandState(UNIT_STAND_STATE_SIT_MEDIUM_CHAIR);
    auto const session = [] { return new WorldSession(0, "Club Foote native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const nearFoote = foote.GetNearPosition(2.0f, 0.0f);
    LootPlayer owner(session(), map, 1403401, nearFoote), engineer(session(), map, 1403402, nearFoote),
        other(session(), map, 1403403, nearFoote);
    for (auto* player : {&owner, &engineer, &other})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(18);
        player->InitDisplayIds();
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto const hello = [&](Player& player)
    {
        WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        packet.Unit = foote.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(packet);
    };
    auto const select = [&](Player& player, uint32 option)
    {
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = foote.GetGUID();
        packet.GossipID = Menu;
        packet.GossipIndex = option;
        player.GetSession()->HandleGossipSelectOption(packet);
    };
    auto const shown = [&](Player& player, uint32 option)
    {
        GossipMenu const& menu = player.PlayerTalkClass->GetGossipMenu();
        return menu.GetMenuId() == Menu && menu.GetItem(option);
    };
    auto const wave = [&]
    {
        std::list<Creature*> actors;
        sashya.GetCreatureListWithEntryInGrid(actors, DefenderEntry, 30.0f);
        size_t count = 0;
        for (Creature* actor : actors)
            if (auto* summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == sashya.GetGUID())
                ++count;
        return count;
    };
    auto const updateSashya = [&]
    {
        sashya.AI()->UpdateAI(50);
        sashya.AI()->UpdateAI(50);
    };

    engineer.SetQuestStatus(EngineeringQuest, QUEST_STATUS_INCOMPLETE);
    engineer.SetQuestSlot(0, EngineeringQuest);
    hello(engineer);
    Require(shown(engineer, 2) && !shown(engineer, 0) && !shown(engineer, 1),
        "The separate engineering menu did not keep its native visibility");
    select(engineer, 2);
    Require(foote.IsAlive() && !foote.HasAura(Knockout) && !engineer.HasItemCount(Schematics, 1),
        "The engineering option produced Club Foote progress");
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < owner.GetInventoryEndSlot(); ++slot)
    {
        ItemPosCountVec position;
        Require(owner.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 25, 1) == EQUIP_ERR_OK &&
            owner.StoreNewItem(position, 25, true), "Failed to fill a native backpack slot");
    }
    ItemPosCountVec full;
    Require(owner.CanStoreNewItem(NULL_BAG, NULL_SLOT, full, Schematics, 1) == EQUIP_ERR_INV_FULL,
        "The native backpack was not full");

    hello(owner);
    Require(shown(owner, 0) && !shown(owner, 1), "Foote did not present his original first option");
    select(owner, 1);
    Require(foote.IsAlive() && !foote.HasAura(Knockout) && !owner.HasItemCount(Schematics, 1),
        "The second option bypassed the live first stage");

    select(owner, 0);
    Require(foote.IsAlive(), "Foote died on the first choice while the backpack was full");
    Require(foote.HasAura(Knockout) && foote.getStandState() == UNIT_STAND_STATE_DEAD && !owner.HasItemCount(Schematics, 1),
        "First choice did not acknowledge the actual knockout alone");
    updateSashya();
    Require(wave() == 2, "The original Sashya action did not summon its two defenders");
    select(owner, 0);
    updateSashya();
    Require(wave() == 2, "Repeating the first action started another Sashya event");

    hello(other);
    Require(!shown(other, 1), "Unaccepted player received the search option");
    select(other, 1);
    Require(!other.HasItemCount(Schematics, 1), "Unaccepted player received the schematics");
    hello(owner);
    Require(shown(owner, 1) && !shown(owner, 0), "The real knockout did not expose the separate search");
    select(owner, 1);
    Require(foote.IsAlive() && foote.HasAura(Knockout) && wave() == 2 &&
        !owner.HasItemCount(Schematics, 1) && owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "The failed storage consumed the source or advanced the quest");

    owner.DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    hello(owner);
    select(owner, 1);
    Require(foote.IsAlive() && owner.GetItemCount(Schematics) == 1 && owner.CanRewardQuest(quest, false),
        "Free-space retry did not give the actual quest item and reward eligibility");
    select(owner, 1);
    Require(owner.GetItemCount(Schematics) == 1 && !other.HasItemCount(Schematics, 1) && wave() == 2,
        "Replayed search duplicated the item, shared the credit or replayed Sashya");

    foote.Unit::Update(60001);
    foote.Unit::Update(1); // The next native spell update removes the now-expired aura.
    foote.AI()->UpdateAI(1);
    Require(foote.IsAlive() && !foote.HasAura(Knockout) && foote.getStandState() == UNIT_STAND_STATE_SIT_MEDIUM_CHAIR,
        "The authentic aura timeout did not restore Foote's previous stance");
    other.AddQuestAndCheckCompletion(quest, nullptr);
    hello(other);
    Require(shown(other, 0) && !shown(other, 1), "Foote did not become available again after the timed knockout");
    foote.ApplySpellImmune(0, IMMUNITY_ID, Knockout, true);
    select(other, 0);
    updateSashya();
    Require(foote.IsAlive() && !foote.HasAura(Knockout) && foote.getStandState() == UNIT_STAND_STATE_SIT_MEDIUM_CHAIR && wave() == 2,
        "A rejected aura changed Foote's stance or triggered another Sashya scene");
    foote.ApplySpellImmune(0, IMMUNITY_ID, Knockout, false);
    std::cout << "PASS native gossip packets, inert out-of-order/replayed choices, two Sashya summons, full bags, retry, objective and stance recovery.\n";
    std::cout << "PASS separate engineering option, ineligible player and failed-aura refusals.\n";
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
        if (sObjectMgr->GetScriptId("npc_club_foote"))
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_the_barrens();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckFoote(LoadFoote());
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
