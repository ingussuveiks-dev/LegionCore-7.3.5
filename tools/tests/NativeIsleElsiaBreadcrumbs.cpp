#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "IsleElsiaBreadcrumbs.h"
#include <array>
#include <fstream>

void AddSC_isle_elsia_breadcrumbs();

struct ElsiaPartyGuidTag
{
    using Type = ObjectGuid Group::*;
    friend Type Access(ElsiaPartyGuidTag);
};
template struct FixtureAccess<ElsiaPartyGuidTag, &Group::m_guid>;

namespace
{
using namespace IsleElsiaBreadcrumbs;
constexpr uint32 Wall = 32276;
constexpr uint32 CompyStomp = 32282;
constexpr uint32 ThisJustWontDo = 32206;
constexpr uint32 NativeCredit = 137728;

struct Hub
{
    uint32 Entry;
    uint64 Spawn;
};

struct Party
{
    explicit Party(std::array<LootPlayer*, 3> players) : Members(players)
    {
        GroupState.*Access(ElsiaPartyGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(32523, 0);
        for (auto* player : Members)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(GroupState.GetMemberSlots()).push_back(slot);
            player->SetGroup(&GroupState, 0);
        }
        sGroupMgr->AddGroup(&GroupState);
    }

    ~Party()
    {
        for (auto* player : Members)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&GroupState);
    }

    std::array<LootPlayer*, 3> Members;
    Group GroupState;
};

void LoadElsia()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(146725970,216780,216822,216823)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(32276,32523,32524,32282,32206)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32523,32524,32282,32206)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(32523,32524,32282,32206)"})
        WorldDatabase.DirectExecute(statement);
    auto* path = std::getenv("LEGION_ELSIA_BREADCRUMBS_UPDATE");
    Require(path, "Missing staged Elsia update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Elsia update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32276,32523,32524,32282,32206)");
    LoadBarrensQuests(query.c_str(), 5);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_isle_elsia_breadcrumbs();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto* native = sSpellMgr->GetSpellInfo(NativeCredit);
    auto const* effect = native ? native->GetEffect(EFFECT_0, DIFFICULTY_NONE) : nullptr;
    Require(effect && effect->Effect == SPELL_EFFECT_KILL_CREDIT2 && effect->MiscValue == Elsia,
        "The original Elsia discovery spell is missing");
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146725971);
    sObjectMgr->LoadCreatures();
}

Creature& FindIsleActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "The original Isle actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor && actor->IsAlive(), "The real Isle actor did not load");
    return *actor;
}

void PrepareIsleVisitor(LootPlayer& player, uint8 race, Creature const& hub)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetPhaseId(hub.GetPhases(), true);
}

void TalkToElsia(Player& player, Creature const& elsia)
{
    WorldPackets::Quest::QuestGiverHello request{WorldPacket(CMSG_QUEST_GIVER_HELLO)};
    request.QuestGiverGUID = elsia.GetGUID();
    player.GetSession()->HandleQuestGiverHello(request);
    player.Unit::Update(100);
}

void CheckElsia(Hub hub, uint32 questId, bool groupCheck, uint64 seed)
{
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto& officer = FindIsleActor(map, hub.Entry, hub.Spawn);
    auto& beast = FindIsleActor(map, Elsia, BeastPensSpawn);
    auto& terrace = FindIsleActor(map, Elsia, TrollDrumsSpawn);
    auto& destination = questId == BeastPens ? beast : terrace;
    auto& other = questId == BeastPens ? terrace : beast;
    uint32 const follow = questId == BeastPens ? CompyStomp : ThisJustWontDo;
    LootPlayer traveler(KeepSession(map, "Isle traveler"), map, seed, officer.GetPosition());
    LootPlayer ally(KeepSession(map, "Isle party member"), map, seed + 1, officer.GetPosition());
    LootPlayer distant(KeepSession(map, "Distant Isle party member"), map, seed + 2, officer.GetPosition());
    LootPlayer alliance(KeepSession(map, "Alliance Isle visitor"), map, seed + 3, officer.GetPosition());
    for (auto* player : {&traveler, &ally, &distant})
        PrepareIsleVisitor(*player, RACE_ORC, officer);
    PrepareIsleVisitor(alliance, RACE_HUMAN, officer);

    Require(officer.hasQuest(questId) && !destination.AI()->CanBeVisibleFor(&traveler), "Wrong original source or inactive Elsia audience");
    Accept(traveler, officer, questId);
    Require(traveler.GetQuestStatus(questId) == QUEST_STATUS_NONE, "The breadcrumb opened before breaking the wall");
    alliance.SetRewardedQuest(Wall);
    Accept(alliance, officer, questId);
    Require(alliance.GetQuestStatus(questId) == QUEST_STATUS_NONE && !destination.AI()->CanBeVisibleFor(&alliance),
        "The Horde breadcrumb opened for the Alliance");
    for (auto* player : {&traveler, &ally, &distant})
    {
        player->SetRewardedQuest(Wall);
        Accept(*player, officer, questId);
        auto const expected = questId == BeastPens ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_COMPLETE;
        Require(player->GetQuestStatus(questId) == expected, "The qualified Horde traveler could not start the original route");
    }
    Require(destination.AI()->CanBeVisibleFor(&traveler) && !other.AI()->CanBeVisibleFor(&traveler) &&
        destination.hasInvolvedQuest(questId) && !other.hasInvolvedQuest(questId), "Elsia accepted the wrong daily at one location");

    Move(traveler, other.GetPosition());
    TalkToElsia(traveler, other);
    Reward(traveler, other, questId);
    Require(traveler.GetDailyQuestStatus(questId) == QUEST_STATUS_NONE, "The wrong dialogue paid the breadcrumb reward");
    if (questId == BeastPens)
        Require(!traveler.GetQuestObjectiveData(BeastPens, Elsia), "The terrace Elsia credited the Beast Pens");

    Move(traveler, destination.GetPosition());
    Move(ally, destination.GetPosition().GetPositionWithOffset(Position(2.f, 1.f, 0.f)));
    traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
    ally.UpdateZone(ally.GetZoneId(), ally.GetAreaId());
    if (groupCheck)
    {
        Party party({&traveler, &ally, &distant});
        TalkToElsia(traveler, destination);
        Require(ally.GetQuestObjectiveData(BeastPens, Elsia) == 1 && !distant.GetQuestObjectiveData(BeastPens, Elsia),
            "The original group-credit effect used the wrong audience");
    }
    TalkToElsia(traveler, destination);
    Require(traveler.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE &&
        (questId != BeastPens || traveler.GetQuestObjectiveData(BeastPens, Elsia) == 1), "The right Elsia did not complete the breadcrumb once");
    auto const before = traveler.GetMoney();
    Reward(traveler, destination, questId);
    Require(traveler.GetDailyQuestStatus(questId) == QUEST_STATUS_REWARDED && traveler.GetMoney() > before,
        "The real Elsia did not pay the breadcrumb");
    auto const paid = traveler.GetMoney();
    Reward(traveler, destination, questId);
    Require(traveler.GetMoney() == paid, "The daily reward repeated");
    Accept(traveler, destination, follow);
    Require(traveler.IsActiveQuest(follow), "The local Elsia did not offer the original follow-up");

    Move(traveler, officer.GetPosition());
    Accept(traveler, officer, questId);
    Require(!traveler.IsActiveQuest(questId), "The completed route reopened before the daily reset");
    traveler.DailyReset();
    Accept(traveler, officer, questId);
    Require(traveler.IsActiveQuest(questId), "The normal daily reset did not reopen the route");
    for (auto* player : {&traveler, &ally, &distant, &alliance})
        player->GetSession()->SetPlayer(nullptr);
    std::cout << "SITE source=" << hub.Entry << " quest=" << questId << " scoped turn-in, reward and daily reset\n";
}

void TestElsia()
{
    LoadElsia();
    CheckElsia({67660, 146725970}, BeastPens, true, 3252301);
    CheckElsia({67989, 216780}, TrollDrums, false, 3252401);
    CheckElsia({67990, 216822}, BeastPens, true, 3252305);
    CheckElsia({70520, 216823}, TrollDrums, false, 3252405);
    std::cout << "PASS the real Isle starters, both Elsia sites, native nearby group discovery, reward, local offers and reset\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestElsia, false); }
