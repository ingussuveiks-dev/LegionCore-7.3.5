#include "Creature.h"
#include "GossipDef.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SlashingWinds.h"

namespace
{
using namespace SlashingWinds;
constexpr uint32 Quest = 29335;
constexpr uint32 Doubt = 29327;
constexpr uint32 SummitAggra = 54312;
constexpr uint64 SummitAggraSpawn = 146894661;
constexpr uint32 TravelMenu = 12985;
constexpr uint32 TravelText = 18260;
constexpr uint32 TeleportToUldum = 100509;

class npc_slashing_winds_aggra : public CreatureScript
{
public:
    npc_slashing_winds_aggra() : CreatureScript("npc_slashing_winds_aggra") { }

    bool OnGossipHello(Player* player, Creature* aggra) override
    {
        if (!CanTravel(*player, *aggra))
            return false;

        auto* talk = player->PlayerTalkClass;
        talk->ClearMenus();
        player->PrepareQuestMenu(aggra->GetGUID());
        auto& menu = talk->GetGossipMenu();
        menu.SetMenuId(TravelMenu);
        menu.AddMenuItem(TravelMenu, 0, TravelMenu, TravelMenu);
        talk->SendGossipMenu(TravelText, aggra->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* aggra, uint32 sender, uint32 action) override
    {
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        if (sender != TravelMenu || action != TravelMenu || menu.GetMenuId() != TravelMenu || !menu.GetItem(0) ||
            !CanTravel(*player, *aggra))
            return false;

        player->PlayerTalkClass->SendCloseGossip();
        player->CastSpell(player, TeleportToUldum, true);
        return true;
    }

private:
    static bool CanTravel(Player& player, Creature const& aggra)
    {
        return aggra.GetEntry() == SummitAggra && aggra.GetMapId() == MapId &&
            aggra.GetDBTableGUIDLow() == SummitAggraSpawn && player.IsAlive() &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && !player.HasPendingTeleport() &&
            player.GetNPCIfCanInteractWith(aggra.GetGUID(), UNIT_NPC_FLAG_GOSSIP) && player.IsWithinLOSInMap(&aggra);
    }
};

struct npc_slashing_winds_bluff : ScriptedAI
{
    explicit npc_slashing_winds_bluff(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (!IsBluffActor(me->GetMapId(), me->GetEntry(), me->GetDBTableGUIDLow()))
            return true;

        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->IsActiveQuest(Quest) ||
            (player->GetQuestRewardStatus(Quest) && !player->GetQuestRewardStatus(Doubt)));
    }
};
}

void AddSC_slashing_winds()
{
    new npc_slashing_winds_aggra();
    RegisterCreatureAI(npc_slashing_winds_bluff);
}
