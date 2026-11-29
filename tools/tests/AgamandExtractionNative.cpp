#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "AgamandExtraction.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_tirisfal_glades();

namespace
{
using namespace AgamandExtraction;

struct RitualParty : Group
{
    RitualParty()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
        sGroupMgr->AddGroup(this);
    }
    ~RitualParty() { sGroupMgr->RemoveGroup(this); }

    void Join(Player& player)
    {
        MemberSlot slot;
        slot.Guid = player.GetGUID();
        slot.Class = player.getClass();
        const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
        player.SetGroup(this, 0);
    }
};

Quest const* LoadRitual()
{
    auto row = WorldDatabase.Query(
#include "NativeAgamandQuest.inc"
    );
    Require(bool(row), "Missing the original Agamand quest");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    auto* quest = new Quest(row->Fetch());
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE ID=263003 AND QuestID=25006 AND Type=0 AND ObjectID=38981 AND Amount=1");
    Require(bool(objective), "The real Shadow death objective is required");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=135448");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=11156");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=11156");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(15526,15527)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=11156");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=39117");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(39117,38980,38981)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(39117,38980)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    Require(sSmartWaypointMgr->GetPath(Malia) && sSmartWaypointMgr->GetPath(Malia)->size() == 4, "Missing Malia's original stairs route");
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

void ExerciseRitual(Quest const* quest, bool migrated)
{
    auto* placement = sObjectMgr->GetCreatureData(MaliaSpawn);
    Require(placement && placement->id == Malia && placement->mapid == 0, "Missing native scene placement");
    Map map(0, 500, 0, DIFFICULTY_NONE);
    map.LoadGrid(placement->posX, placement->posY);
    auto* malia = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Malia, MaliaSpawn));
    auto* ai = malia ? CAST_AI(SmartAI, malia->AI()) : nullptr;
    Require(ai && malia->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "Native Malia gossip failed to load");
    auto const start = malia->GetNearPosition(1.0f, 0.0f);
    auto session = [] { return new WorldSession(0, "Native Agamand ritual", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    RitualParty party;
    LootPlayer owner(session(), map, 2500601, start), member(session(), map, 2500602, start),
        bystander(session(), map, 2500603, start);
    for (LootPlayer* player : {&owner, &member, &bystander})
    {
        player->SetRace(RACE_UNDEAD_PLAYER);
        player->setFactionForRace(RACE_UNDEAD_PLAYER);
        player->SetLevel(12);
        player->InitDisplayIds();
        MovePlayer(*player, start);
    }
    auto hello = [&](Player& player)
    {
        WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        packet.Unit = malia->GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(packet);
        auto const& menu = player.PlayerTalkClass->GetGossipMenu();
        return menu.GetMenuId() == Menu && menu.GetItem(0);
    };
    auto select = [&](Player& player)
    {
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = malia->GetGUID();
        packet.GossipID = Menu;
        packet.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(packet);
    };
    auto find = [&](uint32 entry) { return owner.FindNearestCreature(entry, 60.0f); };
    auto tick = [&]
    {
        malia->Update(100);
        for (uint32 entry : {Spirit, Shadow})
            if (Creature* actor = find(entry))
                actor->Update(100);
        for (LootPlayer* player : {&owner, &member, &bystander})
            player->Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    };

    Require(!hello(owner), "Malia exposed the actual rite before quest acceptance");
    if (migrated)
    {
        select(owner);
        Require(!ai->HasEscortState(SMART_ESCORT_ESCORTING), "An unaccepted quest started the rite");
    }
    for (LootPlayer* player : {&owner, &member, &bystander})
        player->AddQuestAndCheckCompletion(quest, nullptr);
    party.Join(owner);
    party.Join(member);
    Require(hello(owner), "Native Malia option was not shown to an active quest owner");
    select(owner);
    Require(ai->GetScript()->GetPathId() == Malia && ai->HasEscortState(SMART_ESCORT_ESCORTING),
        "The real gossip selection did not begin Malia's walk");
    select(bystander);

    if (migrated)
    {
        Require(ai->GetGUID(QuestId) == owner.GetGUID(), "Malia did not retain the actual selected participant");
        auto previous = owner.GetQuestCancellationReceipt(QuestId);
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = owner.FindQuestSlot(QuestId);
        owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(previous && previous->load() && owner.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The test must cancel the actual quest attempt");
        owner.AddQuestAndCheckCompletion(quest, nullptr);
        tick();
        Require(!ai->HasEscortState(SMART_ESCORT_ESCORTING) && !ai->GetGUID(QuestId) && !find(Spirit),
            "Abandon/reaccept left the first ritual running");
        for (unsigned i = 0; i < 100 && !malia->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP); ++i)
            tick();
        Require(hello(owner), "The actual quest option did not rearm after cancellation");
        select(owner);
        Require(ai->GetGUID(QuestId) == owner.GetGUID() && ai->HasEscortState(SMART_ESCORT_ESCORTING),
            "The fresh gossip selection did not restart the actual ritual");
    }

    // The unrelated player stands at the materialization point. The owner
    // stays near the upstairs route but outside the legacy 5-yard selector.
    MovePlayer(owner, Position(2238.0f, 228.3f, 41.81f));
    MovePlayer(member, owner.GetPosition());
    MovePlayer(bystander, Position(2247.32f, 226.72f, 44.42f));
    auto credit = [](Player const& player) { return player.GetQuestObjectiveData(QuestId, Shadow); };
    bool sawSpirit = false;
    std::weak_ptr<QuestObjectScope> originalScope;
    for (unsigned i = 0; i < 750 && !find(Shadow); ++i)
    {
        tick();
        if (i % 100 == 0)
            std::cout << "RITUAL " << i << " malia " << malia->GetPosition().ToString() << " path " << ai->GetScript()->GetPathId()
                << " owner " << ai->GetGUID(QuestId).GetCounter() << " alive " << malia->IsAlive() << " spirit " << bool(find(Spirit))
                << " owner status " << owner.GetQuestStatus(QuestId) << '\n';
        if (auto* spirit = find(Spirit); spirit && !sawSpirit)
        {
            sawSpirit = true;
            if (migrated)
            {
                originalScope = spirit->GetQuestObjectScope();
                Require(!originalScope.expired() && spirit->IsInPersonnalVisibilityList(owner.GetGUID()) &&
                    spirit->IsInPersonnalVisibilityList(member.GetGUID()) && !spirit->IsInPersonnalVisibilityList(bystander.GetGUID()),
                    "The real Spirit was published without its eligible viewers");
            }
        }
    }
    auto* shadow = find(Shadow);
    Require(sawSpirit && shadow && shadow->IsAlive() && !credit(owner) && !credit(member) && !credit(bystander),
        "The original walk and dialogue did not reach the uncredited Shadow encounter");
    if (!migrated)
    {
        Require(shadow->getVictim() == &bystander && !shadow->HasQuestObjectScope(),
            "The original public Shadow must choose the character at its spawn");
        std::cout << "EXPECTED_BROKEN the genuine Malia route creates a public Shadow attacking the bystander\n";
        return;
    }

    Require(shadow->GetQuestObjectScope().lock() == originalScope.lock() &&
        shadow->getVictim() == &owner && !bystander.canSeeOrDetect(shadow, true),
        "The actual Shadow did not inherit the scope and target its participant");
    uint32 const health = uint32(shadow->GetHealth());
    Require(health != 0, "The Shadow must spawn with real health");
    bystander.DealDamage(shadow, health);
    Require(shadow->IsAlive() && shadow->GetHealth() == health && !shadow->hasLootRecipient() && !credit(bystander),
        "The bystander damaged or tagged the scoped Shadow");

    LootPet pet(member, map);
    pet.setFaction(member.getFaction());
    // The generic fixture seeds the owner GUID. Register normal minion
    // control as well so Unit::DealDamage records player-controlled damage.
    pet.SetOwnerGUID(ObjectGuid::Empty);
    member.SetMinion(&pet, true);
    pet.SetOwnerGUID(member.GetGUID());
    bool const controlled = pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &member;
    pet.DealDamage(shadow, health);
    member.SetMinion(&pet, false);
    Require(controlled, "Native minion registration did not initialize the player's pet");
    Require(!shadow->IsAlive() && !credit(owner) && !credit(member), "The actual pet death or its delayed credit was bypassed");
    for (unsigned i = 0; i < 6; ++i)
        tick();
    std::cout << "CREDIT owner " << credit(owner) << " member " << credit(member) << " spectator " << credit(bystander) << '\n';
    Require(credit(owner) == 1 && credit(member) == 1 && !credit(bystander) &&
        owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "Actual pet kill must grant exactly one native completion to each eligible party member");
    std::cout << "PASS native gossip and walk, both summons, abandon/reaccept, owner-only staging, group pet kill and delayed quest credit\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const migrated = sObjectMgr->GetScriptId("npc_agamand_extraction_malia") != 0;
        if (migrated)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_tirisfal_glades();
            sScriptMgr->SwapScriptContext(true);
        }
        ExerciseRitual(LoadRitual(), migrated);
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
