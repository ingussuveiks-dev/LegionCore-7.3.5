#include "Creature.h"
#include "IsleElsiaBreadcrumbs.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"

namespace
{
using namespace IsleElsiaBreadcrumbs;
constexpr uint32 FindElsia = 137728;

class npc_isle_elsia_breadcrumbs : public CreatureScript
{
public:
    npc_isle_elsia_breadcrumbs() : CreatureScript("npc_isle_elsia_breadcrumbs") { }

    struct ElsiaAI : ScriptedAI
    {
        explicit ElsiaAI(Creature* creature) : ScriptedAI(creature) { }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            uint32 const breadcrumb = QuestForSpawn(me->GetDBTableGUIDLow());
            if (me->GetMapId() != MapId || !breadcrumb)
                return true;

            auto const* player = viewer ? viewer->ToPlayer() : nullptr;
            return player && player->GetTeam() == HORDE && player->GetQuestStatus(breadcrumb) != QUEST_STATUS_NONE;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new ElsiaAI(creature); }

    bool OnGossipHello(Player* player, Creature* elsia) override
    {
        if (elsia->GetMapId() == MapId && elsia->GetDBTableGUIDLow() == BeastPensSpawn &&
            player->GetTeam() == HORDE && player->GetQuestStatus(BeastPens) == QUEST_STATUS_INCOMPLETE &&
            player->GetNPCIfCanInteractWith(elsia->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER))
            player->CastSpell(player, FindElsia, true);

        return false;
    }
};
}

void AddSC_isle_elsia_breadcrumbs()
{
    new npc_isle_elsia_breadcrumbs();
}
