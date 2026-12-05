#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "Group.h"
#include "LootMgr.h"
#include "QuestPackets.h"

void AddSC_warden_prison();

struct ChamberLootTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(ChamberLootTag);
};
template struct FixtureAccess<ChamberLootTag, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Chamber = 7819, Quest = 38723, Next = 39682;
constexpr uint32 Arrival = 99303, Victory = 106241;
Position const Room{4078.06f, -306.701f, -281.452f, 3.3957f};

struct Fighter : NativePlayer
{
    Fighter(WorldSession& session, Map& map, uint32 low, uint8 race) : NativePlayer(&session, map, low, Room)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
        SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
        setFactionForRace(race);
        SetLevel(100);
        SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(getLevel()));
        Require(GetAreaId() == Chamber, "The Kayn approach did not resolve to the actual chamber");
        UpdateZone(Zone, Chamber);
        SetPhaseId({5128, 5158, 5401, 5407, 5976}, false);
        SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        SetQuestSlot(0, Quest);
    }
    ~Fighter() { GetSession()->SetPlayer(nullptr); }
};

struct ChamberPet : DungeonPet
{
    ChamberPet(Player& owner, Map& map) : DungeonPet(owner, map) { m_ControlledByPlayer = true; }
};

void CheckFight(uint8 race, bool baseline, bool ally)
{
    Map map(Prison, 310, 0, DIFFICULTY_NONE);
    WorldSession leaderSession(0, "Betrayer leader", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession memberSession(0, "Betrayer member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Betrayer visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    Fighter leader(leaderSession, map, 101, race), member(memberSession, map, 102, race), visitor(visitorSession, map, 103, race);
    leader.QuestObjectiveSatisfy(Arrival, 1, QUEST_OBJECTIVE_MONSTER);
    member.QuestObjectiveSatisfy(Arrival, 1, QUEST_OBJECTIVE_MONSTER);
    Group group;
    leader.SetGroup(&group, 0);
    member.SetGroup(&group, 0);
    struct Detach
    {
        Fighter& leader;
        Fighter& member;
        ~Detach() { leader.SetGroup(nullptr); member.SetGroup(nullptr); }
    } detach{leader, member};

    auto spawn = [&](uint32 entry, uint32 low)
    {
        return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, entry, low));
    };
    Creature* crusher = spawn(97632, 366536);
    Creature* sledge = spawn(92990, 366539);
    Require(crusher && crusher->IsAlive() && sledge && sledge->IsAlive(), "The real Crusher and Sledge were not loaded together");

    Unit* killer = &leader;
    std::unique_ptr<ChamberPet> pet;
    if (ally)
        killer = spawn(92985, 366538);
    else if (race == RACE_BLOODELF)
    {
        pet = std::make_unique<ChamberPet>(leader, map);
        killer = pet.get();
        Require(killer->GetCharmerOrOwnerPlayerOrPlayerItself() == &leader, "The pet was not controlled by its real owner");
    }
    Require(killer, "The authored fighting Altruis was not present");
    if (!ally)
        visitor.QuestObjectiveSatisfy(Arrival, 1, QUEST_OBJECTIVE_MONSTER);

    auto const initial = sledge->GetHealth();
    killer->DealDamage(crusher, uint32(crusher->GetHealth(killer) / 3));
    Require(crusher->IsAlive() && sledge->IsAlive(), "A nonlethal hit killed one of the linked opponents");
    Require((sledge->GetHealth() < initial) == !baseline, "The hit did not match the baseline or linked partner health");
    if (!baseline)
        Require(std::abs(sledge->GetHealthPct() - crusher->GetHealthPct()) < 1.f, "The pair did not mirror the scaled damage as health percentage");

    killer->DealDamage(crusher, UINT32_MAX);
    Require(!crusher->IsAlive() && sledge->IsAlive() == baseline, "The actual lethal hit did not match the expected linked deaths");
    Require(bool(visitor.GetQuestObjectiveData(Quest, Victory)) == baseline, "The unrelated visitor got credit, or the broad original reward was not reproduced");
    if (!baseline)
    {
        for (auto* fighter : {&leader, &member})
            Require(fighter->GetQuestObjectiveData(Quest, Victory) == 1 && fighter->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
                "The actual player, pet owner or qualifying ally/group member was not credited once");
        Creature* kayn = spawn(96665, 366541);
        Require(kayn && kayn->hasInvolvedQuest(Quest) && kayn->hasQuest(Next), "The real chamber Kayn lacks the expected quest relations");
        if (!ally)
        {
            leader.CombatStopWithPets(true);
            WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            reward.QuestID = Quest;
            reward.QuestGiverGUID = kayn->GetGUID();
            leaderSession.HandleQuestGiverChooseReward(reward);
            Require(leader.GetQuestStatus(Quest) == QUEST_STATUS_REWARDED && leader.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Next), false),
                "The native Kayn turn-in did not reward Stop Guldan and unlock Grand Theft Felbat");
        }
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL missing linked death and broad reward, race " :
        "PASS Crusher and Sledge native linked combat and scoped quest credit, race ") << unsigned(race) << " ally=" << ally << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use the isolated character schema for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366536,366537,366538,366539,366541)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id=96665 AND quest=39682");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id=96665 AND quest=38723");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_warden_prison();
        sScriptMgr->SwapScriptContext(true);
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sQuestDataStore->LoadGameObjectForQuests();
        (LootTemplates_Reference.*Access(ChamberLootTag{}))();
        (LootTemplates_Creature.*Access(ChamberLootTag{}))();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 366542);
        std::unordered_map<uint32, std::vector<uint32>> maps{{Prison, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("CHAMBER_COMBAT_BASELINE") != nullptr;
        CheckFight(RACE_NIGHTELF, baseline, false);
        if (!baseline)
        {
            CheckFight(RACE_BLOODELF, false, false);
            CheckFight(RACE_NIGHTELF, false, true);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
