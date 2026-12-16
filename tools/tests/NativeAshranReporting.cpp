#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AshranMgr.hpp"
#include "Corpse.h"
#include "CreatureTextMgr.h"
#include "LootPackets.h"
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

void CollectFragments(OutdoorPvPAshran& ashran, LootPlayer& player, Creature& receiver, uint8 opposingRace,
    uint32 low, uint32 amount)
{
    Map& map = *player.GetMap();
    LootPlayer victim(KeepSession(map, "Ashran fragment source"), map, low, receiver.GetPosition());
    PrepareVisitor(victim, opposingRace);
    victim.SetLevel(100);
    victim.SetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT, amount * 2 + 1, false);
    victim.setDeathState(DEAD);
    ashran.HandlePlayerKilled(&victim);
    ashran.HandlePlayerKilled(&victim);
    Require(victim.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT) == amount + 1, "The original death did not deduct one fragment share");

    auto* body = new Corpse(CORPSE_RESURRECTABLE_PVP);
    Require(body->Create(low, &victim), "The Ashran fragment corpse did not initialize");
    sObjectAccessor->AddCorpse(body);
    Require(map.AddToMap(body), "The Ashran fragment corpse did not enter the battlefield");
    victim.RemovedInsignia(&player);
    auto const guid = ObjectGuid::Create<HighGuid::Corpse>(map.GetId(), 0, low);
    auto* bones = ObjectAccessor::GetCorpse(player, guid);
    auto* loot = player.GetPersonalLoot(guid);
    Require(bones && loot && loot->isOpen && loot->GetLootOwner() == &player, "The native corpse did not publish owned fragment loot");
    auto fragment = std::find_if(loot->items.begin(), loot->items.end(), [](LootItem const& item)
        { return item.item.CurrencyID == CURRENCY_TYPE_ARTIFACT_FRAGMENT; });
    Require(fragment != loot->items.end() && fragment->count == amount, "The native corpse published the wrong fragment share");
    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
    request.Loot.emplace_back();
    request.Loot.back().Object = loot->GetGUID();
    request.Loot.back().LootListID = uint32(std::distance(loot->items.begin(), fragment) + 1);
    auto const before = player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    Require(player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT) == before + amount, "The native loot packet did not pay the fragment share exactly once");
    player.GetSession()->DoLootRelease(guid);
    player.RemoveLoot(guid);
    map.RemoveFromMap(bones, true);
    ashran.HandlePlayerResurrects(&victim, AshranZoneID);
}

void CheckBriefing(Map& map, OutdoorPvPAshran& ashran, Briefing const& route, bool baseline)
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
    Move(player, receiver->GetPosition());
    uint8 const opposingRace = route.Race == RACE_ORC ? RACE_HUMAN : RACE_ORC;
    CollectFragments(ashran, player, *receiver, opposingRace, route.FollowUp * 10, 499);
    Require(player.GetQuestStatus(route.FollowUp) == QUEST_STATUS_INCOMPLETE &&
        !player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(route.FollowUp), false),
        "499 fragments incorrectly qualified for turn-in");
    CollectFragments(ashran, player, *receiver, opposingRace, route.FollowUp * 10 + 1, 1);
    Require(player.GetQuestStatus(route.FollowUp) == QUEST_STATUS_COMPLETE, "500 looted fragments did not complete the quest");
    Reward(player, *receiver, route.FollowUp);
    Require(player.GetQuestRewardStatus(route.FollowUp) && !player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT),
        "The original receiver did not reward the quest and consume 500 fragments");
    std::cout << "PASS Ashran fragment quest " << route.FollowUp << " original PvP corpse loot, exact threshold and reward\n";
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
    ObjectAccessor::SetGuidSize(HighGuid::Corpse, 362000);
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
        OutdoorPvPAshran ashran;
        CheckBriefing(legacy, ashran, Alliance, true);
        CheckBriefing(legacy, ashran, Horde, true);
        return;
    }
    OutdoorPvPAshran ashran;
    ashran.SetMap(&map);
    std::set<OutdoorPvP*> controllers{&ashran};
    map.OutdoorPvPList = &controllers;
    CheckBriefing(map, ashran, Alliance, baseline);
    CheckBriefing(map, ashran, Horde, baseline);
    map.OutdoorPvPList = nullptr;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAshran, false); }
