struct npc_vashjir_injured_lookout : ScriptedAI
{
    explicit npc_vashjir_injured_lookout(Creature* creature) : ScriptedAI(creature)
    {
        SetCanSeeEvenInPassiveMode(true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player || !player->IsAlive() || !me->IsAlive() || me->GetMapId() != 0)
            return;

        bool const horde = player->GetTeam() == HORDE;
        uint32 const quest = horde ? 25967 : 25892;
        uint32 const lookout = horde ? 41779 : 41562;
        uint32 const spawn = horde ? 161003 : 161002;
        if (me->GetEntry() != lookout || me->GetDBTableGUIDLow() != spawn ||
            player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->GetQuestObjectiveData(quest, lookout) ||
            !me->IsWithinDistInMap(player, 24.f) || !me->IsWithinLOSInMap(player))
            return;

        if (!sCreatureTextMgr->TextExist(lookout, 0))
        {
            if (!_missingReport)
            {
                TC_LOG_WARN("scripts", "The Vashj'ir injured lookout %u is missing the Losing Ground report", lookout);
                _missingReport = true;
            }
            return;
        }

        sCreatureTextMgr->SendChat(me, 0, player->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        player->KilledMonsterCredit(lookout, me->GetGUID());
    }

private:
    bool _missingReport = false;
};
