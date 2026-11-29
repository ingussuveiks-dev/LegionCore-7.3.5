#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "NPCPackets.h"
#include "QuestPackets.h"

void AddSC_desolace();

namespace
{
constexpr uint32 QuestId = 5561;
constexpr uint32 Kombobulator = 13892;
constexpr uint32 WildToTamed = 18153;
constexpr uint32 PlayerAura = 18172;
constexpr uint32 Tamed = 11627;

Quest const* LoadInputs()
{
    auto row = WorldDatabase.Query(
#include "NativeKodoRoundup.inc"
    );
    Require(bool(row), "Kodo Roundup is absent");
    auto quest = new Quest(row->Fetch());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=5561 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Expected both real Kodo Roundup objectives");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_DELIVER);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(173231,173232,173986,173285,175484)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=11596");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    Require(sCreatureTextMgr->TextExist(11596, 0), "The original Smeed inspection lines are unavailable");
    return quest;
}

Creature& ActorAt(Map& map, uint32 entry, uint64 spawn)
{
    auto data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == entry, "An original kodo or Smeed placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, spawn));
    Require(actor && actor->IsAlive() && actor->IsAIEnabled, "An original actor failed to enter the world");
    return *actor;
}

void Move(Player& player, Position const& p)
{
    player.GetMap()->PlayerRelocation(&player, p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), p.GetOrientation());
}

void Tame(LootPlayer& player, Creature& kodo)
{
    Move(player, kodo.GetNearPosition(1.0f, 0.0f));
    Item* item = player.GetItemByEntry(Kombobulator);
    // Each endpoint relocation represents the travel to and from camp.
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(WildToTamed));
    player.RemoveSpellCooldown(WildToTamed);
    auto result = player.CastSpell(&kodo, WildToTamed, false, item);
    Tick(player, 6000);
    std::cout << "CASE wild cast " << unsigned(result) << " resulting entry " << kodo.GetEntry() << '\n';
    Require(item && result == SPELL_CAST_OK && kodo.GetEntry() == Tamed && player.HasAura(PlayerAura),
        "The actual kombobulator did not start a tame");
}

void Present(LootPlayer& owner, LootPlayer& other, Creature& kodo, Creature& smeed)
{
    // Exercise the authored arrival callback at the original receiver. The
    // socketless probe places the actors at the endpoint of the escort.
    Position const p = smeed.GetNearPosition(2.0f, 0.0f);
    Map* map = owner.GetMap();
    map->CreatureRelocation(&kodo, p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), p.GetOrientation());
    map->MoveAllCreaturesInMoveList();
    Move(owner, p);
    Move(other, p);
    kodo.AI()->MoveInLineOfSight_Safe(&smeed);
    Require(kodo.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "Actual arrival did not make this kodo inspectable");
}

void Inspect(LootPlayer& player, Creature& kodo)
{
    WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    packet.Unit = kodo.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(packet);
}

void Check(Quest const* quest, bool baseline)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto& first = ActorAt(map, 4700, 173231);
    auto& second = ActorAt(map, 4700, 173232);
    auto& third = ActorAt(map, 4702, 173986);
    auto& fourth = ActorAt(map, 4701, 175484);
    auto& smeed = ActorAt(map, 11596, 173285);
    auto session = [] { return new WorldSession(0, "Kodo Roundup native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer owner(session(), map, 556101, first.GetPosition()), other(session(), map, 556102, second.GetPosition());
    for (auto player : {&owner, &other})
    {
        player->SetRace(RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->SetLevel(30);
        player->GetReputationMgr().LoadFromDB(nullptr);
        player->AddQuestAndCheckCompletion(quest, &smeed);
    }
    Tame(owner, first);
    Tame(other, second);
    Require(!first.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && !owner.GetQuestObjectiveData(QuestId, Tamed),
        "A tame became inspectable or awarded credit before arrival");
    Present(owner, other, first, smeed);
    Inspect(other, first);
    Require(!other.GetQuestObjectiveData(QuestId, Tamed), "Inspecting another player's kodo produced credit");
    if (baseline)
    {
        Inspect(owner, first);
        Require(!owner.GetQuestObjectiveData(QuestId, Tamed) && !owner.HasAura(PlayerAura) && !other.HasAura(PlayerAura),
            "The pre-fix path must lose both lure auras without crediting the legitimate tamer");
        std::cout << "EXPECTED_BROKEN empty talk GUID lost the original tamer's credit and the foreign click consumed its player's lure\n";
        return;
    }

    Require(other.HasAura(PlayerAura), "A foreign gossip attempt consumed the other player's lure");
    Inspect(owner, first);
    Inspect(owner, first);
    Require(owner.GetQuestObjectiveData(QuestId, Tamed) == 1 && !owner.HasAura(PlayerAura), "Actual tamer must receive exactly one inspection credit");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = other.FindQuestSlot(QuestId);
    other.GetSession()->HandleQuestLogRemoveQuest(abandon);
    other.AddQuestAndCheckCompletion(quest, &smeed);
    second.AI()->UpdateAI(100);
    Require(second.GetEntry() == 4700 && !other.HasAura(PlayerAura) && !other.GetQuestObjectiveData(QuestId, Tamed),
        "An abandoned escort survived reacceptance");

    Tame(owner, third);
    Present(owner, other, third, smeed);
    Inspect(owner, third);
    Tame(owner, fourth);
    Present(owner, other, fourth, smeed);
    Inspect(owner, fourth);
    Require(owner.GetQuestObjectiveData(QuestId, Tamed) == 3 && owner.CanRewardQuest(quest, false), "Three distinct escorts did not unlock Smeed's reward");
    owner.RewardQuest(quest, 0, &smeed, false);
    Require(owner.GetQuestRewardStatus(QuestId) && !owner.GetItemCount(Kombobulator), "Smeed's reward did not consume the kombobulator");
    std::cout << "PASS owner-only inspections for each wild kodo type, reacceptance, exactly three deliveries and native reward\n";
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
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_desolace();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Reward requires private test databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        Check(LoadInputs(), sConfigMgr->GetBoolDefault("NativeKodoRoundup.Baseline", false));
        CharacterDatabase.Close();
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
