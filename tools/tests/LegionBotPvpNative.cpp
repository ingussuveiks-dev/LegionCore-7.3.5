#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "LFG.h"
#include "../../src/server/scripts/Custom/LegionBotAI.cpp"

using namespace MS::Battlegrounds;

struct SelectionAdmissionTag
{
    using Type = bool (BattlegroundQueue::*)(uint32) const;
    friend Type Access(SelectionAdmissionTag);
};

template struct FixtureAccess<SelectionAdmissionTag, &BattlegroundQueue::SelectionHasFillerRequesters>;

namespace
{
bool EligibleSelection(BattlegroundQueue const& queue, uint32 minimum)
{
    return (queue.*Access(SelectionAdmissionTag{}))(minimum);
}

void Port(Player& player, uint8 queueType, bool accepted)
{
    WorldPackets::Battleground::Port packet(WorldPacket(CMSG_BATTLEFIELD_PORT, 0));
    packet.Ticket.Id = player.GetBattlegroundQueueIndex(queueType);
    packet.AcceptedInvite = accepted;
    player.GetSession()->HandleBattleFieldPort(packet);
}

void CheckQueue(Map& map, bool arena, bool accept)
{
    uint16 const type = arena ? BattlegroundTypeId::ArenaAll : BattlegroundTypeId::BattlegroundWarsongGulch;
    uint16 const concrete = arena ? BattlegroundTypeId::ArenaNagrandArena : type;
    uint32 const battlegroundMap = arena ? 1505 : 489;
    uint8 const join = arena ? JoinType::Arena2v2 : JoinType::None;
    uint32 const minimum = arena ? 2 : 10;
    uint8 const queueType = GetBgQueueTypeIdByBgTypeID(type, join);
    PVPDifficultyEntry const* bracket = sDB2Manager.GetBattlegroundBracketByLevel(battlegroundMap, 110);
    Require(bracket && queueType != BattlegroundQueueTypeId::None, "Legion PvP bracket unavailable");
    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
    for (auto& pool : queue.m_SelectionPools)
        pool.Init();

    CreateBattlegroundData data = {};
    data.IsArena = arena;
    data.bgTypeId = concrete;
    data.MapID = battlegroundMap;
    data.LevelMin = data.LevelMax = 110;
    data.MinPlayersPerTeam = data.MaxPlayersPerTeam = minimum;
    data.BattlegroundName = "Native Legion bot invite fixture";
    data.TeamStartLoc[TEAM_ALLIANCE] = Position(arena ? 4055.5f : 1519.5f, arena ? 2926.8f : 1481.8f, arena ? 13.6f : 352.0f, 0.0f);
    data.TeamStartLoc[TEAM_HORDE] = Position(arena ? 4083.7f : 933.7f, arena ? 2975.6f : 1433.1f, arena ? 12.0f : 345.5f, 0.0f);
    Battleground bg;
    bg.Initialize(&data);
    bg.SetBracket(bracket);
    bg.SetJoinType(join);
    bg.SetInstanceID(arena ? 9996121 : 9996122);
    bg.SetStatus(STATUS_WAIT_JOIN);
    sBattlegroundMgr->AddBattleground(bg.GetInstanceID(), concrete, &bg);

    std::vector<std::unique_ptr<DungeonPlayer>> players;
    std::vector<GroupQueueInfo*> groups;
    for (uint32 i = 0; i < minimum * 2; ++i)
    {
        uint8 const race = i < minimum ? RACE_HUMAN : RACE_ORC;
        auto player = std::make_unique<DungeonPlayer>(map, race, 300 + i);
        player->GetSession()->SetServerControlledPlayer();
        player->SetQueueRoleMask(bracket->RangeIndex, lfg::PLAYER_ROLE_DAMAGE);
        player->AddBattlegroundQueueId(queueType);
        groups.push_back(queue.AddGroup(player.get(), nullptr, type, bracket, join, false, false, {}, 0,
            i < minimum ? ALLIANCE : HORDE));
        players.push_back(std::move(player));
    }

    ObjectGuid const requester = players.front()->GetGUID();
    for (size_t i = 1; i < players.size(); ++i)
        Require(queue.AttachFillerRequester(players[i]->GetGUID(), requester), "Native queue rejected a valid filler association");
    Require(!queue.AttachFillerRequester(requester, requester) &&
        !queue.AttachFillerRequester(requester, players.back()->GetGUID()), "Queue accepted self or a filler as requester");

    bool const matched = arena ? queue.CheckSkirmishOrLFGBrawl(bracket->RangeIndex) :
        queue.CheckNormalMatch(&bg, bracket->RangeIndex, minimum, minimum);
    Require(matched && EligibleSelection(queue, minimum), "Native team assembly failed");
    Require(queue.m_SelectionPools[TEAM_ALLIANCE].GetPlayerCount() == minimum &&
        queue.m_SelectionPools[TEAM_HORDE].GetPlayerCount() == minimum, "Team assembly produced an incomplete side");
    groups.front()->FillerRequester = ObjectGuid::Create<HighGuid::Player>(999);
    Require(!EligibleSelection(queue, minimum), "Native proposal accepted a missing requester");
    groups.front()->FillerRequester.Clear();

    for (GroupQueueInfo* group : groups)
    {
        Require(queue.InviteGroupToBG(group, &bg, group->Team), "Native match did not invite its selected group");
        ObjectGuid const guid = group->Players.begin()->first;
        Require(queue.IsPlayerInvited(guid, bg.GetInstanceID(), group->RemoveInviteTime) &&
            !queue.IsPlayerInvited(guid, bg.GetInstanceID() + 1, group->RemoveInviteTime), "Invite accepted an unrelated instance");
    }

    Require(bg.GetInvitedCount(ALLIANCE) == minimum && bg.GetInvitedCount(HORDE) == minimum,
        "Native invite counters do not reflect both teams");
    Port(*players.front(), queueType, accept);
    queue.UpdateEvents(20);
    GroupQueueInfo readback = {};
    Require(!queue.GetPlayerGroupInfoData(requester, &readback) &&
        players.front()->GetBattlegroundId() == (accept ? bg.GetInstanceID() : 0), "Native requester port or decline did not apply");
    if (accept)
        Require(players.front()->IsBeingTeleportedFar() && players.front()->GetTeleportDest().GetMapId() == battlegroundMap &&
            players.front()->GetTeleportMap() == bg.GetBgMap() && players.front()->GetSession()->GetMap() == bg.GetBgMap(),
            "Native requester port did not schedule the selected map transfer");

    for (size_t i = 1; i < players.size(); ++i)
    {
        Port(*players[i], queueType, accept);
        queue.UpdateEvents(20);
        Require(!queue.GetPlayerGroupInfoData(players[i]->GetGUID(), &readback) &&
            players[i]->GetBattlegroundId() == (accept ? bg.GetInstanceID() : 0), "Native filler port or decline did not apply");
        if (accept)
            Require(players[i]->IsBeingTeleportedFar() && players[i]->GetTeleportDest().GetMapId() == battlegroundMap &&
                players[i]->GetTeleportMap() == bg.GetBgMap() && players[i]->GetSession()->GetMap() == bg.GetBgMap(),
                "Native filler port did not schedule the selected map transfer");
    }

    if (!accept)
        Require(!bg.GetInvitedCount(ALLIANCE) && !bg.GetInvitedCount(HORDE), "Decline left invited slots reserved");
    queue.KillAllDelayedEvents();
    for (auto& pool : queue.m_SelectionPools)
        pool.Init();
    std::cout << "PASS " << (arena ? "2v2 skirmish" : "Warsong Gulch") << ' '
        << minimum << '+' << minimum << (accept ? " native port" : " native decline and removal") << '\n';
}
}

#include "LegionBotPvpCombatNative.h"
#include "LegionBotPvpObjectivesNative.h"

int main(int argc, char** argv)
{
    try
    {
        InitializeDungeon(argc, argv);
        SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* error) -> LONG
        {
            auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
            auto const image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
            std::cerr << "Native PvP exception address " << std::hex << address << " image base " << image << '\n';
            return CrashTrace(error);
        });
        sWorld->setBoolConfig(CONFIG_BATTLEGROUND_QUEUE_ANNOUNCER_ENABLE, false);
        std::unordered_map<uint32, std::vector<uint32>> nativeMaps = { { 0, {} }, { 489, {} }, { 529, {} }, { 726, {} }, { 1505, {} } };
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(nativeMaps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(nativeMaps);
        auto const* stage = std::getenv("LEGION_BOT_PVP_TEST_STAGE");
        Require(stage, "Native PvP test stage is missing");
        std::string_view const selected(stage);
        if (selected == "Queue")
        {
            Map map(0, 300, 0, DIFFICULTY_NONE);
            for (bool arena : { false, true })
                for (bool accept : { false, true })
                    CheckQueue(map, arena, accept);
            map.UnloadAll();
        }
        else if (selected == "Combat" || selected == "Objectives")
        {
            sSpellMgr->LoadSpellProcEvents();
            sSpellMgr->LoadSpellProcs();
            sSpellMgr->LoadSpellPrcoCheck();
            sSpellMgr->LoadSpellBonusess();
            sSpellMgr->LoadSpellThreats();
            if (selected == "Combat")
                CheckCombat();
            else
                CheckObjectives();
        }
        else
            Require(false, "Unknown native PvP test stage");
        CharacterDatabase.Close();
        LoginDatabase.Close();
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
        std::cout << "PASS LegionBot PvP " << selected << " stage\n";
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
