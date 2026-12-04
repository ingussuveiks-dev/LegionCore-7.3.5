#include "Creature.h"
#include "CreatureTextMgr.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestItemObjectUse.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"

namespace
{
using namespace QuestionTheSlaves;

struct npc_deepholm_enslaved_miner : ScriptedAI
{
    explicit npc_deepholm_enslaved_miner(Creature* miner) : ScriptedAI(miner) { }

    uint32 GetData(uint32 type) const override
    {
        return type == InChains && !_released && me->GetMapId() == MapId && me->GetZoneId() == Zone &&
            me->IsAlive() && !me->IsDespawn();
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != ReleasedBy || !GetData(InChains))
            return;
        Player* player = ObjectAccessor::GetPlayer(*me, guid);
        if (!player || !player->IsAlive() || player->GetQuestStatus(QuestionTheSlaves::Quest) != QUEST_STATUS_INCOMPLETE || !player->InSamePhase(me))
            return;

        _released = true;
        _runner = guid;
        _departure = 2500;
        me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_NONE);
        me->SetFacingToObject(player);
        sCreatureTextMgr->SendChat(me, 0, guid, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        player->KilledMonsterCredit(Freedom);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_departure)
            return;
        if (_departure > diff)
        {
            _departure -= diff;
            return;
        }

        _departure = 0;
        if (auto player = ObjectAccessor::GetPlayer(*me, _runner))
            me->SetFacingTo(me->GetAngle(player) + float(M_PI));
        Position const safety = me->GetFirstCollisionPosition(9.0f, 0.0f);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(1, safety);
        me->DespawnOrUnsummon(6500ms);
    }

    void JustRespawned() override
    {
        _released = false;
        _runner.Clear();
        _departure = 0;
        ScriptedAI::JustRespawned();
    }

private:
    ObjectGuid _runner;
    uint32 _departure = 0;
    bool _released = false;
};
}

void AddSC_question_the_slaves()
{
    RegisterCreatureAI(npc_deepholm_enslaved_miner);
}
