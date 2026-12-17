#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include <algorithm>
#include <array>

namespace
{
constexpr uint32 Deepholm = 646, TempleOfEarth = 5303, ChamberOfRespite = 5395;
constexpr uint32 Rallying = 26827, Rallied = 44133;
constexpr uint32 WestMenu = 11872, EastMenu = 11873, RallyOption = 0;
constexpr uint64 LorvariusSpawn = 14620019, JalaraSpawn = 14620020;
constexpr uint32 LeaveDelay = 2000;
constexpr Seconds ReturnDelay{30};

struct Recruit
{
    uint64 Spawn;
    uint32 Entry;
    uint32 Menu;
    uint32 Reply;
};

constexpr std::array<Recruit, 8> Recruits{{
    {156852, 45034, WestMenu, 44678}, // Yuldris Smolderfury
    {156853, 44631, WestMenu, 44675}, // Tharm Wildfire
    {156851, 44634, WestMenu, 44676}, // Tawn Winterbluff
    {JalaraSpawn, 44633, WestMenu, 44677}, // Stormcaller Jalara
    {LorvariusSpawn, 43836, WestMenu, 44679}, // Windspeaker Lorvarius
    {156849, 44642, EastMenu, 44682}, // Stormcaller Mylra
    {157104, 44678, EastMenu, 44681}, // Mariahn the Soulcleanser
    {156159, 44676, EastMenu, 44680}  // Earthcaller Yevaa
}};

Recruit const* FindRecruit(Creature const& creature)
{
    if (creature.GetMapId() != Deepholm)
        return nullptr;
    auto match = std::find_if(Recruits.begin(), Recruits.end(), [&creature](Recruit const& recruit)
    {
        return recruit.Spawn == creature.GetDBTableGUIDLow() && recruit.Entry == creature.GetEntry();
    });
    return match == Recruits.end() ? nullptr : &*match;
}

bool CanRally(Player& player, Creature const& creature)
{
    uint32 const area = player.GetAreaId();
    return (area == TempleOfEarth || area == ChamberOfRespite) &&
        player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Rallying) == QUEST_STATUS_INCOMPLETE &&
        creature.IsAlive() && !creature.IsDespawn() && !creature.isInCombat() &&
        player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &creature &&
        player.canSeeOrDetect(&creature) && player.IsWithinLOSInMap(&creature);
}

struct npc_deepholm_rally_recruitAI : ScriptedAI
{
    explicit npc_deepholm_rally_recruitAI(Creature* creature) : ScriptedAI(creature) { }

    void JustRespawned() override
    {
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (seer && (me->GetDBTableGUIDLow() == LorvariusSpawn || me->GetDBTableGUIDLow() == JalaraSpawn))
        {
            auto unit = seer->ToUnit();
            auto player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player || player->GetQuestStatus(Rallying) != QUEST_STATUS_INCOMPLETE)
                return false;
        }
        return ScriptedAI::CanBeVisibleFor(seer);
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        auto recruit = FindRecruit(*me);
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        auto item = menu.GetItem(option);
        if (!recruit || option != RallyOption || menuId != recruit->Menu || menu.GetMenuId() != recruit->Menu ||
            !item || item->Sender != me->GetGUIDLow() || item->Action != Rallied || !CanRally(*player, *me))
            return;

        player->PlayerTalkClass->SendCloseGossip();
        if (!player->TalkedToCreature(Rallied, me->GetGUID()))
            return;

        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->SetFacingToObject(player);
        CreatureTextEntry reply{};
        reply.BroadcastTextID = recruit->Reply;
        sCreatureTextMgr->SendText(me, &reply, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        me->ForcedDespawn(LeaveDelay, ReturnDelay);
    }
};

class npc_deepholm_rally_recruit : public CreatureScript
{
public:
    npc_deepholm_rally_recruit() : CreatureScript("npc_deepholm_rally_recruit") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return FindRecruit(*creature) ? new npc_deepholm_rally_recruitAI(creature) : nullptr;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto recruit = FindRecruit(*creature);
        if (!recruit)
            return false;

        player->PlayerTalkClass->ClearMenus();
        if (!CanRally(*player, *creature))
        {
            player->PlayerTalkClass->SendCloseGossip();
            return true;
        }

        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(recruit->Menu);
        menu.AddMenuItem(recruit->Menu, RallyOption, creature->GetGUIDLow(), Rallied);
        player->SendPreparedGossip(creature);
        return true;
    }
};
}

void AddSC_deepholm_earthen_ring()
{
    new npc_deepholm_rally_recruit();
}
