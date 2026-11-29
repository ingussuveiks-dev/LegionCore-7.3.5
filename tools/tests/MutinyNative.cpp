#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 QuestId = 14063;
constexpr uint32 Alicia = 34782;
constexpr uint32 Tony = 34749;
constexpr uint32 Horn = 66204;

struct Officer : Creature
{
    Officer() : Creature(false) { }

    ~Officer()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

struct ShipParty : Group
{
    ShipParty()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
        sGroupMgr->AddGroup(this);
    }

    ~ShipParty() { sGroupMgr->RemoveGroup(this); }

    void Join(Player& player)
    {
        MemberSlot slot;
        slot.Guid = player.GetGUID();
        slot.Class = player.getClass();
        const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
        player.SetGroup(this, 0);
    }
};

Quest const* LoadMutiny()
{
    auto row = WorldDatabase.Query(
#include "NativeMutiny.inc"
    );
    Require(bool(row), "Mutiny quest is unavailable");
    auto* quest = new Quest(row->Fetch());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14063 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Mutiny's native objectives are unavailable");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_DELIVER);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 1);
    quests[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=201141");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE entryorguid IN(34782,34749,3474900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=21888");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=34749");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(34749,34782)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=13 AND SourceEntry=66226");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sScriptDataStore->LoadEventScripts();
    sSmartWaypointMgr->LoadFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    return quest;
}

void CheckMutiny(Quest const* quest, bool baseline)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto spawn = sObjectMgr->GetCreatureData(201141);
    Require(spawn && spawn->id == Alicia, "The original Alicia spawn is unavailable");
    sObjectMgr->RemoveCreatureFromGrid(201141, spawn);
    map.LoadGrid(spawn->posX, spawn->posY);
    Officer officer;
    Require(officer.LoadCreatureFromDB(201141, &map, true) && officer.IsAIEnabled, "The original Alicia actor did not spawn");
    Position const deck(-1677.47f, -4380.87f, 10.768f, 6.218f);
    auto session = [] { return new WorldSession(0, "Mutiny native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    ShipParty crew;
    LootPlayer owner(session(), map, 140631, deck), nearParty(session(), map, 140632, deck),
        stranger(session(), map, 140633, deck), remoteParty(session(), map, 140634, deck);
    for (auto* player : {&owner, &nearParty, &stranger, &remoteParty})
    {
        player->SetRace(RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(15);
        player->AddQuestAndCheckCompletion(quest, nullptr);
        Require(player->HasItemCount(46838), "Quest acceptance must issue the native Pirate Signal Horn");
    }
    crew.Join(owner);
    crew.Join(nearParty);
    crew.Join(remoteParty);
    auto horn = sSpellMgr->GetSpellInfo(Horn);
    auto effect = horn ? horn->GetEffect(0) : nullptr;
    Require(effect && effect->Effect == SPELL_EFFECT_SEND_EVENT && effect->MiscValue == 21888,
        "The original Pirate Signal Horn event is unavailable");
    map.ScriptsStart(sEventScripts, 21888, &owner, nullptr);
    std::list<Creature*> summoned;
    GetCreatureListWithEntryInGrid(summoned, &owner, Tony, 20.0f);
    Require(summoned.size() == 1, "The real horn event must summon exactly one Tony");
    Creature* tony = summoned.front();
    Require(tony->ToTempSummon() && tony->ToTempSummon()->GetSummonerGUID() == owner.GetGUID(), "Tony lost the original horn user");
    auto path = sSmartWaypointMgr->GetPath(Tony);
    Require(path && path->size() == 9, "Tony's original nine-point route changed");

    // Position actors at the final encounter. This probe covers the native
    // horn event, actual death and group attribution without driving the client escort.
    auto pos = officer.GetPosition();
    map.CreatureRelocation(tony, pos.GetPositionX() - 2.0f, pos.GetPositionY(), pos.GetPositionZ(), 0.0f);
    map.MoveAllCreaturesInMoveList();
    for (auto* player : {&owner, &nearParty, &stranger})
        map.PlayerRelocation(player, pos.GetPositionX() - 2.0f, pos.GetPositionY(), pos.GetPositionZ(), 0.0f);
    map.PlayerRelocation(&remoteParty, pos.GetPositionX() - 170.0f, pos.GetPositionY(), pos.GetPositionZ(), 0.0f);

    tony->Kill(&officer);
    Tick(owner, 500);
    Tick(nearParty, 500);
    Require(!officer.IsAlive(), "Alicia's real death was required");
    int32 const ownerCredit = owner.GetQuestObjectiveData(QuestId, Alicia);
    int32 const nearbyCredit = nearParty.GetQuestObjectiveData(QuestId, Alicia);
    std::cout << "CASE victory owner=" << ownerCredit << " group=" << nearbyCredit
              << " stranger=" << stranger.GetQuestObjectiveData(QuestId, Alicia)
              << " remote=" << remoteParty.GetQuestObjectiveData(QuestId, Alicia) << '\n';
    Require(stranger.GetQuestObjectiveData(QuestId, Alicia) == (baseline ? 1 : 0) &&
        remoteParty.GetQuestObjectiveData(QuestId, Alicia) == 0, "Alicia's death produced the wrong credit scope");
    Require(ownerCredit == 1 && nearbyCredit == ownerCredit, "Tony's victory did not credit his summoner and nearby group");
    std::cout << (baseline ? "EXPECTED_BROKEN the original spell credited an unrelated nearby player.\n"
                           : "PASS native horn event, Alicia death, summoner and nearby party credit, and no stranger or distant credit.\n");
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
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto characters = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        GameTime::UpdateGameTimers();
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        HashMapHolder<Player>::SetSize(32);
        CheckMutiny(LoadMutiny(), sConfigMgr->GetBoolDefault("NativeMutiny.Baseline", false));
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
