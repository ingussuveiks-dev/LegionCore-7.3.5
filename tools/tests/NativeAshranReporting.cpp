#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AshranMgr.hpp"
#include "CreatureTextMgr.h"
#include "MapInstanced.h"
#include "MapManager.h"

void AddSC_AshranQuest();
void AddSC_AshranNPCAlliance();
void AddSC_instance_ashran();

namespace
{
struct Contact
{
    uint32 Entry, Spawn, Credit;
};

struct Briefing
{
    uint8 Race;
    uint32 Welcome, Quest, FollowUp;
    Contact Giver, Receiver;
    std::array<Contact, 3> Contacts;
};

constexpr Briefing Alliance{ RACE_HUMAN, 36119, 36130, 36133, {84173, 257545, 0}, {82966, 257531, 0},
    {{{88682, 257489, 84226}, {82909, 257475, 84257}, {82901, 257527, 84256}}} };
constexpr Briefing Horde{ RACE_ORC, 36196, 36197, 36198, {84473, 257897, 0}, {83995, 257880, 0},
    {{{94864, 14770344, 84474}, {83869, 257915, 84659}, {84660, 257912, 84661}}} };

Creature* FindContact(Map& map, Contact contact)
{
    auto spawn = sObjectMgr->GetCreatureData(contact.Spawn);
    if (!spawn || spawn->id != contact.Entry || spawn->mapid != map.GetId())
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), contact.Entry, contact.Spawn));
}

void TalkTo(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    player.Unit::Update(300);
}

void CheckBriefing(Map& map, Briefing const& route, bool baseline)
{
    auto giver = FindContact(map, route.Giver);
    Require(giver && giver->IsAlive(), "The original Reporting For Duty giver did not publish");
    LootPlayer player(KeepSession(map, "Ashran briefing"), map, route.Quest, giver->GetPosition());
    PrepareVisitor(player, route.Race);
    if (!baseline)
        Require(player.GetDifficultyID(map.GetEntry()) == map.GetDifficultyID() && map.IsCanScale(),
            "The player's admission difficulty or Ashran scaling differs from the native map");
    player.SetLevel(100);
    player.SetRewardedQuest(route.Welcome);
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original quest packet did not start Reporting For Duty");
    std::array<Creature*, 3> actors{};
    for (size_t i = 0; i < actors.size(); ++i)
    {
        auto const& contact = route.Contacts[i];
        actors[i] = FindContact(map, contact);
        if (i == 0 && baseline)
        {
            if (actors[i])
            {
                Move(player, actors[i]->GetPosition());
                TalkTo(player, *actors[i]);
            }
            Require(!player.GetQuestObjectiveData(route.Quest, contact.Credit), "The old missing replacement credit did not reproduce");
            continue;
        }
        Require(actors[i] && actors[i]->IsAlive(), "An actual briefing NPC did not publish");
        if (contact.Entry == 94864)
        {
            auto const* actor = actors[i];
            float const ground = map.GetHeight(actor->GetPhases(), actor->GetPositionX(), actor->GetPositionY(),
                actor->GetPositionZ() + 2.0f, true, 5.0f);
            Require(ground > INVALID_HEIGHT && std::abs(ground - actor->GetPositionZ()) < 1.0f,
                "Cymre's placement has no nearby walkable support");
        }
        Position distant = actors[i]->GetPosition();
        distant.m_positionX += 40.0f;
        Move(player, distant);
        TalkTo(player, *actors[i]);
        Require(!player.GetQuestObjectiveData(route.Quest, contact.Credit), "An out-of-range greeting granted briefing credit");
        Move(player, actors[i]->GetPosition());
        TalkTo(player, *actors[i]);
        TalkTo(player, *actors[i]);
        Require(player.GetQuestObjectiveData(route.Quest, contact.Credit) == 1, "The actual greeting did not give one briefing credit");
    }
    if (baseline)
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The old briefing route unexpectedly completed");
        std::cout << "EXPECTED COUNTERFACTUAL missing replacement briefing " << route.Quest << '\n';
        return;
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "All three native gossip credits did not complete the quest");
    Move(player, giver->GetPosition());
    Reward(player, *giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original questgiver did not reward the quest");
    Move(player, actors[0]->GetPosition());
    Accept(player, *actors[0], route.FollowUp);
    Require(player.IsActiveQuest(route.FollowUp), "The replacement contact did not offer Uncovering the Artifact Fragments");
    auto receiver = FindContact(map, route.Receiver);
    Require(receiver && receiver->IsAlive(), "The original fragment receiver did not publish");
    std::cout << "PASS Ashran quest " << route.Quest << " three original gossip packets and reward; fragment offer " << route.FollowUp << '\n';
}

void CheckAshran()
{
    auto database = WorldDatabase.Query("SELECT @@port, DATABASE()");
    Require(database && database->Fetch()[0].GetUInt32() != 3306 && database->Fetch()[1].GetString() == "legion_world",
        "Use the private Ashran world schema");
    LoadBarrensQuests(
#include "NativeAshranReportingQuests.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(257545,257489,257475,257527,257897,14770344,257915,257912,257531,257880)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36119,36130,36133,36196,36197,36198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36119,36130,36133,36196,36197,36198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1191");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_AshranQuest();
    AddSC_AshranNPCAlliance();
    AddSC_instance_ashran();
    sScriptMgr->SwapScriptContext(true);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{AshranMapID, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{AshranMapID, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14770345);
    bool const baseline = std::getenv("ASHRAN_REPORTING_BASELINE") != nullptr;
    Difficulty const difficulty = baseline ? DIFFICULTY_PVEVP_SCENARIO : DIFFICULTY_WORLD_PVP_SCENARIO;
    Require(sDB2Manager.GetMapDifficultyData(AshranMapID, DIFFICULTY_WORLD_PVP_SCENARIO) != nullptr &&
        sDB2Manager.GetMapDifficultyData(AshranMapID, DIFFICULTY_PVEVP_SCENARIO) == nullptr,
        "The 26972 catalogue did not identify mode 25 as the Ashran layout");
    InstanceMap map(AshranMapID, 300, 0, difficulty, nullptr);
    {
        sMapMgr->InitInstanceIds();
        MapInstanced shared(AshranMapID, 300);
        Position const entrance{4038.59f, -4066.07f, 59.0f, 0.0f};
        LootPlayer visitor(KeepSession(map, "Ashran instance selection"), map, 36128, entrance);
        PrepareVisitor(visitor, RACE_HUMAN);
        Map* selected = shared.CreateInstanceForPlayer(AshranMapID, &visitor);
        bool const correct = selected && selected->GetDifficultyID() == difficulty && selected->ToInstanceMap()->GetInstanceScript();
        bool const reusesSameMap = selected && shared.CreateInstanceForPlayer(AshranMapID, &visitor) == selected;
        shared.UnloadAll();
        Require(correct && reusesSameMap, "The native map entry did not use the expected shared Ashran instance");
    }
    if (baseline)
    {
        Require(!FindContact(map, Alliance.Giver) && !FindContact(map, Horde.Giver),
            "The old briefing spawn mask mismatch did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL both givers absent in Ashran difficulty " << uint32(difficulty) << '\n';
        InstanceMap legacy(AshranMapID, 300, 0, DIFFICULTY_WORLD_PVP_SCENARIO, nullptr);
        CheckBriefing(legacy, Alliance, true);
        CheckBriefing(legacy, Horde, true);
        return;
    }
    CheckBriefing(map, Alliance, baseline);
    CheckBriefing(map, Horde, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAshran, false); }
