#include "DB2Stores.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "SunsongRanchTutorial.h"
#include "TemporarySummon.h"

namespace
{
using namespace SunsongRanch;
constexpr uint32 SecondHand = 30534, HiredCredit = 59674, Tillers = 1272, FullyExpanded = 30574;
constexpr int32 BestFriend = 42000;
constexpr uint32 Hire = GOSSIP_ACTION_INFO_DEF + 30534;
Position const YoonsFarmhand{-177.65f, 630.5f, 165.409f, 2.0f};
Position const PondFarmhand{-190.14f, 636.85f, 165.409f, 0.6f};

struct FriendAtRanch
{
    uint32 Entry;
    uint32 Reputation;
    uint32 TrackingQuest;
    uint32 InviteText;
    uint32 ReplyText;
};

constexpr std::array<FriendAtRanch, 10> Friends{{
    {58709, 1277, 30365, 59192, 59202}, // Chee Chee
    {58647, 1275, 30366, 59193, 59203}, // Ella
    {58708, 1278, 30367, 59200, 59210}, // Sho
    {58707, 1276, 30368, 59199, 59209}, // Old Hillpaw
    {57402, 1279, 30369, 59197, 59208}, // Haohan Mudclaw
    {57298, 1283, 30370, 59195, 59205}, // Farmer Fung
    {58761, 1280, 30371, 59201, 59211}, // Tina Mudclaw
    {58705, 1282, 30372, 59194, 59204}, // Fish Fellreed
    {58710, 1273, 30373, 59198, 59207}, // Jogu the Drunk
    {58706, 1281, 30374, 59196, 59206}, // Gina Mudclaw
}};

FriendAtRanch const* ChosenFriend(Player const& player)
{
    for (auto const& candidate : Friends)
        if (player.GetQuestRewardStatus(candidate.TrackingQuest))
            return &candidate;
    return nullptr;
}

FriendAtRanch const* InviteCandidate(Player& player, Creature const& npc)
{
    if (npc.ToTempSummon() || npc.GetMapId() != MapId || npc.GetZoneId() != 5805 ||
        player.GetQuestStatus(SecondHand) != QUEST_STATUS_INCOMPLETE || !player.GetQuestRewardStatus(FullyExpanded) ||
        player.GetReputationRank(Tillers) < REP_EXALTED)
        return nullptr;

    auto const* selected = ChosenFriend(player);
    for (auto const& candidate : Friends)
        if (npc.GetEntry() == candidate.Entry && (!selected || selected == &candidate) &&
            player.GetReputationMgr().GetReputation(candidate.Reputation) >= BestFriend)
            return &candidate;
    return nullptr;
}

class npc_sunsong_farmhand_candidate : public CreatureScript
{
public:
    npc_sunsong_farmhand_candidate() : CreatureScript("npc_sunsong_farmhand_candidate") { }

    bool OnGossipHello(Player* player, Creature* npc) override
    {
        auto const* candidate = InviteCandidate(*player, *npc);
        if (!candidate)
            return false;
        auto const* invite = sBroadcastTextStore.LookupEntry(candidate->InviteText);
        if (!invite)
            return false;
        player->PrepareGossipMenu(npc, npc->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(invite, player->GetSession()->GetSessionDbLocaleIndex(), player->getGender()),
            GOSSIP_SENDER_MAIN, Hire);
        player->SendPreparedGossip(npc);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* npc, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != Hire)
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        auto const* candidate = InviteCandidate(*player, *npc);
        if (!candidate)
            return true;

        player->KilledMonsterCredit(HiredCredit, ObjectGuid::Empty);
        if (player->GetQuestStatus(SecondHand) == QUEST_STATUS_COMPLETE)
        {
            player->SetRewardedQuest(candidate->TrackingQuest);
            if (auto const* reply = sBroadcastTextStore.LookupEntry(candidate->ReplyText))
                npc->MonsterWhisper(DB2Manager::GetBroadcastTextValue(reply, player->GetSession()->GetSessionDbLocaleIndex(), npc->getGender()),
                    player->GetGUID());
        }
        return true;
    }
};

TempSummon* ExistingFarmhand(Player& player, FriendAtRanch const& choice)
{
    for (auto const& guid : *player.GetSummonList(choice.Entry))
        if (auto* creature = ObjectAccessor::GetCreature(player, guid))
            if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() &&
                summon->GetCreatorGUID() == player.GetGUID() && !summon->IsDespawn())
                return summon;
    return nullptr;
}

class player_sunsong_farmhand : public PlayerScript
{
public:
    player_sunsong_farmhand() : PlayerScript("player_sunsong_farmhand") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->GetMapId() != MapId || player->GetZoneId() != 5805 || !player->GetQuestRewardStatus(FullyExpanded))
            return;
        auto const status = player->GetQuestStatus(SecondHand);
        bool const hiredForQuest = status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED;
        auto const* hired = ChosenFriend(*player);
        if (!hired)
            return;
        auto* current = ExistingFarmhand(*player, *hired);
        if (!hiredForQuest || !AtRanch(*player))
        {
            if (current)
                current->DespawnOrUnsummon();
            return;
        }
        if (current)
            return;
        auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties)
            return;
        auto const& spot = hired->Entry == 58710 ? PondFarmhand : YoonsFarmhand;
        if (auto* helper = player->GetMap()->SummonCreature(hired->Entry, spot, properties, Lifetime, player,
                ObjectGuid::Empty, 0, 0, player->GetGUID()))
        {
            helper->SetCreatorGUID(player->GetGUID());
            helper->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            helper->SetReactState(REACT_PASSIVE);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->GetMapId() == MapId)
            if (auto const* hired = ChosenFriend(*player))
                if (auto* current = ExistingFarmhand(*player, *hired))
                    current->DespawnOrUnsummon();
    }
};
}

void AddSC_sunsong_farmhand()
{
    new npc_sunsong_farmhand_candidate();
    new player_sunsong_farmhand();
}
