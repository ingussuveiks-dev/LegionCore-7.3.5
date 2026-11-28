#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "QuestPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SurrenderOrElse.h"

void AddSC_lost_isle();

struct SurrenderTextsTag
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(SurrenderTextsTag);
};
template struct FixtureAccess<SurrenderTextsTag, &CreatureTextMgr::GetRepeatGroup>;

namespace
{
namespace Story = SurrenderOrElse;
constexpr uint32 MegsSpawn = 240915;
constexpr uint32 FacelessSpawn = 241144;

struct QuestGiver : Creature
{
    QuestGiver() : Creature(false) { }
    ~QuestGiver()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

void LoadStory()
{
    auto row = WorldDatabase.Query(
#include "NativeSurrenderOrElse.inc"
    );
    Require(row && row->GetRowCount() == 1, "Missing Surrender or Else");
    auto* quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[Story::Quest] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(Story::Quest, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24868");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == 38448 &&
        objective->Fetch()[5].GetUInt32() == 1, "The original Faceless objective changed");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(240915,241144)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=38432");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(38448,38455)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=38441");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=24868");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=24868");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require(sSmartWaypointMgr->GetPath(Story::Path) && sSmartWaypointMgr->GetPath(Story::Path)->size() == 20,
        "The actual escort path did not load");
}

std::vector<Creature*> Owned(Player& owner, uint32 entry, uint32 spell)
{
    std::vector<Creature*> result;
    for (ObjectGuid const& guid : *owner.GetSummonList(entry))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && !actor->IsDespawn())
        {
            auto scope = actor->GetQuestObjectScope().lock();
            Require(scope && !scope->Cancelled && scope->Owner == owner.GetGUID() && actor->ToTempSummon() &&
                actor->ToTempSummon()->GetSummonerGUID() == owner.GetGUID() && actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell,
                "Escort actor was not published with the real spell and owner scope");
            result.push_back(actor);
        }
    return result;
}

bool Spoke(Creature& ace, uint8 group)
{
    return !(sCreatureTextMgr->*Access(SurrenderTextsTag{}))(&ace, group).empty();
}

void CheckStory()
{
    auto spawn = sObjectMgr->GetCreatureData(MegsSpawn);
    auto facelessSpawn = sObjectMgr->GetCreatureData(FacelessSpawn);
    Require(spawn && facelessSpawn, "Missing the actual Megs and Faceless placements");
    sObjectMgr->RemoveCreatureFromGrid(MegsSpawn, spawn);
    sObjectMgr->RemoveCreatureFromGrid(FacelessSpawn, facelessSpawn);
    Map map(Story::MapId, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    QuestGiver megs;
    Require(megs.LoadCreatureFromDB(MegsSpawn, &map, true) && megs.AI(), "Could not load original Megs");
    auto session = [] { return new WorldSession(0, "Surrender native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const position = megs.GetNearPosition(3.0f, 0.0f);
    LootPlayer owner(session(), map, 2486801, position), other(session(), map, 2486802, position), rider(session(), map, 2486803, position);
    for (auto* player : {&owner, &other, &rider})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_GOBLIN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        player->setFactionForRace(RACE_GOBLIN);
        player->InitDisplayIds();
        player->SetLevel(10);
        player->SetPhaseMask(2048, false);
        player->UpdateZone(4720, 4876);
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }

    auto accept = [&](LootPlayer& player)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestGiverGUID = megs.GetGUID();
        packet.QuestID = Story::Quest;
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Tick(player, 2000);
        Require(player.GetQuestStatus(Story::Quest) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(Story::Quest, 38448), "Acceptance did not preserve the original kill objective");
    };

    owner.CastSpell(&owner, 72001, true);
    Tick(owner, 100);
    Require(Owned(owner, Story::Ace, Story::SummonAce).empty(), "Native accept spell spawned an escort without the quest");
    rider.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    accept(rider);
    Require(Owned(rider, Story::Ace, Story::SummonAce).empty(), "The mounted direct route unexpectedly started an escort");
    rider.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);

    accept(owner);
    auto ownedAce = Owned(owner, Story::Ace, Story::SummonAce);
    auto hatchlings = Owned(owner, Story::Hatchling, Story::SummonHatchlings);
    if (ownedAce.size() != 1 || hatchlings.size() != Story::HatchlingCount)
        std::cerr << "Escort diagnostics: Ace=" << ownedAce.size() << " hatchlings=" << hatchlings.size() << '\n';
    Require(ownedAce.size() == 1 && hatchlings.size() == Story::HatchlingCount, "The native summon chain did not publish the full private escort");
    for (Creature* hatchling : hatchlings)
        Require(hatchling->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
            "A native hatchling did not follow Ace");
    owner.CastSpell(&owner, 72001, true);
    Tick(owner, 500);
    Require(Owned(owner, Story::Ace, Story::SummonAce) == ownedAce &&
        Owned(owner, Story::Hatchling, Story::SummonHatchlings) == hatchlings, "Replaying the native spell changed the already-active escort");

    accept(other);
    auto otherAce = Owned(other, Story::Ace, Story::SummonAce);
    Require(otherAce.size() == 1 && otherAce.front() != ownedAce.front() &&
        Owned(other, Story::Hatchling, Story::SummonHatchlings).size() == Story::HatchlingCount,
        "A second accepted player did not get an independent escort");

    Creature* ace = ownedAce.front();
    ace->AI()->UpdateAI(1000);
    Require(Spoke(*ace, 0) && !Spoke(*ace, 1), "The opening line did not precede the departure line");
    ace->AI()->UpdateAI(8000);
    Require(Spoke(*ace, 1), "The departure line did not fire");
    ace->AI()->UpdateAI(6000);
    auto* smart = CAST_AI(SmartAI, ace->AI());
    Require(smart && smart->GetScript()->GetPathId() == Story::Path &&
        ace->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE, "Ace did not start the actual waypoint route");

    map.LoadGrid(facelessSpawn->posX, facelessSpawn->posY);
    QuestGiver faceless;
    Require(faceless.LoadCreatureFromDB(FacelessSpawn, &map, true) && faceless.AI(), "Could not load the actual Faceless encounter");
    Position approach = faceless.GetNearPosition(8.0f, 0.0f);
    auto approachFaceless = [&](LootPlayer& player)
    {
        map.PlayerRelocation(&player, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
        faceless.AI()->MoveInLineOfSight_Safe(&player);
        faceless.AI()->MovementInform(POINT_MOTION_TYPE, 1);
        for (uint32 elapsed : {1100u, 3000u, 6000u})
            faceless.AI()->UpdateAI(elapsed);
    };
    approachFaceless(rider);
    Require(Spoke(faceless, 2) && !Spoke(*ace, 5), "Direct encounter did not open independently of another player's escort");
    faceless.AI()->UpdateAI(6000);
    Require(!faceless.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) &&
        !rider.GetQuestObjectiveData(Story::Quest, 38448), "Direct encounter did not become attackable or credited without a kill");
    faceless.AI()->Reset();

    map.CreatureRelocation(ace, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    approachFaceless(owner);
    Require(!Spoke(*ace, 5), "Ace left before reaching the confrontation waypoint");
    for (uint32 point : {5u, 8u, 11u, 17u, 19u})
        ace->AI()->MovementInform(POINT_MOTION_TYPE, point);
    for (uint8 group = 0; group < 8; ++group)
        Require(Spoke(*ace, group), "A dialogue milestone did not use its native text group");
    Require(!owner.GetQuestObjectiveData(Story::Quest, 38448) && !Spoke(*otherAce.front(), 5),
        "The escort invented combat credit or signalled another player's Ace");

    owner.RemoveActiveQuest(Story::Quest);
    map.RemoveAllObjectsInRemoveList();
    Require(Owned(owner, Story::Ace, Story::SummonAce).empty() && Owned(owner, Story::Hatchling, Story::SummonHatchlings).empty() &&
        Owned(other, Story::Ace, Story::SummonAce).size() == 1, "Abandoning did not cancel only the accepting player's actors");

    ObjectGuid const oldAce = otherAce.front()->GetGUID();
    ObjectGuid const oldHatchling = Owned(other, Story::Hatchling, Story::SummonHatchlings).front()->GetGUID();
    otherAce.front()->ToTempSummon()->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    other.CastSpell(&other, 72001, true);
    Tick(other, 500);
    map.RemoveAllObjectsInRemoveList();
    auto const replacement = Owned(other, Story::Ace, Story::SummonAce);
    Require(replacement.size() == 1 && replacement.front()->GetGUID() != oldAce && !map.GetCreature(oldHatchling) &&
        Owned(other, Story::Hatchling, Story::SummonHatchlings).size() == Story::HatchlingCount,
        "Retry after losing Ace did not replace the stale escort");
    other.RemoveActiveQuest(Story::Quest);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS native accept, two private escorts, no duplicate, route and waypoint speech, real Faceless intro, direct path and scoped cancellation\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{648, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{648, {}}});
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_lost_isle();
        sScriptMgr->SwapScriptContext(true);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadStory();
        CheckStory();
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
