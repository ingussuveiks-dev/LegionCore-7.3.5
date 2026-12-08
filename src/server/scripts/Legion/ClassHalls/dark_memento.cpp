#include <algorithm>
#include <array>
#include <unordered_set>

#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

namespace DarkMemento
{
constexpr uint32 BrokenIsles = 1220, TrueshotLodge = 7877;
constexpr uint32 Moorgoth = 100633, Velonara = 100452;
constexpr uint64 MoorgothSpawn = 339138, VelonaraSpawn = 339182;
constexpr uint32 QuestId = 45392;
constexpr uint32 AskedForHelp = 60093, DeliveredRoses = 60094, ReportedBack = 60095;
constexpr uint32 BlackRose = 3420, RoseCount = 13;

struct ConversationEnd
{
    uint32 Menu;
    uint32 Actor;
    uint64 Spawn;
    uint32 Receipt;
    uint32 Prerequisite;
};

constexpr std::array<ConversationEnd, 3> Endings{{
    {55124, Moorgoth, MoorgothSpawn, AskedForHelp, 0},
    {55133, Velonara, VelonaraSpawn, DeliveredRoses, AskedForHelp},
    {55126, Moorgoth, MoorgothSpawn, ReportedBack, DeliveredRoses}
}};

struct LodgeGossip : ScriptedAI
{
    explicit LodgeGossip(Creature* actor) : ScriptedAI(actor) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& current = player->PlayerTalkClass->GetGossipMenu();
        if (option != 0 || current.GetMenuId() != menu || !current.GetItem(option) ||
            player->getClass() != CLASS_HUNTER || player->getLevel() < 100 || !player->IsAlive() ||
            !player->CanContact() || player->IsSpectator() || player->GetMapId() != BrokenIsles ||
            player->GetAreaId() != TrueshotLodge || !player->InSamePhase(me) || !player->IsWithinLOSInMap(me) ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
            return;

        auto const finish = std::find_if(Endings.begin(), Endings.end(), [this, menu](ConversationEnd const& entry)
        {
            return entry.Menu == menu && entry.Actor == me->GetEntry() && entry.Spawn == me->GetDBTableGUIDLow();
        });
        if (finish == Endings.end() || player->GetQuestRewardStatus(QuestId) || player->GetQuestRewardStatus(finish->Receipt) ||
            (finish->Prerequisite && !player->GetQuestRewardStatus(finish->Prerequisite)))
            return;

        Quest const* tracker = sQuestDataStore->GetQuestTemplate(finish->Receipt);
        if (!tracker || !tracker->HasFlag(QUEST_FLAGS_TRACKING))
            return;
        if (finish->Receipt == DeliveredRoses)
        {
            if (!player->HasItemCount(BlackRose, RoseCount, false))
                return;
            player->DestroyItemCount(BlackRose, RoseCount, true);
        }

        player->CompleteQuest(finish->Receipt);
        player->PlayerTalkClass->ClearMenus();
        if (finish->Receipt == ReportedBack)
            player->SEND_GOSSIP_MENU(55128, me->GetGUID());
        else
            player->CLOSE_GOSSIP_MENU();
    }
};
}

void AddSC_dark_memento()
{
    RegisterCreatureAI(DarkMemento::LodgeGossip);
}
