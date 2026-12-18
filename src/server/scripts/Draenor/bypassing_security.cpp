#include "BypassingSecurity.h"
#include "Creature.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"

namespace
{
constexpr uint32 DiscoverScribe = 36457;
constexpr uint32 StealDeclaration = 36475;
constexpr uint32 IronWolf = 33010;
constexpr uint32 ScribeLocated = 85486;
constexpr uint32 Gromgar = 6779;

bool CanMeetScribe(Player const& player)
{
    return !player.IsActiveQuest(IronWolf) &&
        (player.IsActiveQuest(DiscoverScribe) || player.IsActiveQuest(StealDeclaration) ||
            (player.GetTeam() == HORDE && player.GetQuestRewardStatus(DiscoverScribe) &&
                !player.GetQuestRewardStatus(StealDeclaration)));
}

class npc_bypassing_security_scribe : public CreatureScript
{
public:
    npc_bypassing_security_scribe() : CreatureScript("npc_bypassing_security_scribe") { }

    struct ScribeAI : ScriptedAI
    {
        explicit ScribeAI(Creature* creature) : ScriptedAI(creature) { }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            if (!BypassingSecurity::IsMasterScribe(me->GetMapId(), me->GetEntry(), me->GetDBTableGUIDLow()))
                return true;
            auto const* player = viewer ? viewer->ToPlayer() : nullptr;
            return player && CanMeetScribe(*player);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new ScribeAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (BypassingSecurity::IsMasterScribe(creature->GetMapId(), creature->GetEntry(), creature->GetDBTableGUIDLow()) &&
            player->GetAreaId() == Gromgar && player->GetQuestStatus(DiscoverScribe) == QUEST_STATUS_INCOMPLETE &&
            player->GetNPCIfCanInteractWith(creature->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER))
            player->KilledMonsterCredit(ScribeLocated);

        return false;
    }
};
}

void AddSC_bypassing_security()
{
    new npc_bypassing_security_scribe();
}
