class npc_vashjir_earthmender_duarn : public CreatureScript
{
public:
    npc_vashjir_earthmender_duarn() : CreatureScript("npc_vashjir_earthmender_duarn") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override { _listeners.clear(); }

        void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
        {
            using namespace NespirahContact;
            if (menuId != ContactMenu || option != 0 || !CanListen(*player))
                return;

            auto receipt = player->GetQuestCancellationReceipt(QuestId);
            if (!receipt || receipt->load())
                return;

            for (uint8 group = 0; group < LineDelays.size(); ++group)
                if (!sCreatureTextMgr->TextExist(me->GetEntry(), group))
                {
                    if (!_reportedMissingText)
                    {
                        TC_LOG_WARN("scripts", "Earthmender Duarn is missing Making Contact dialogue group %u", uint32(group));
                        _reportedMissingText = true;
                    }
                    return;
                }

            auto listener = _listeners.find(player->GetGUID());
            if (listener == _listeners.end() || listener->second.Receipt != receipt)
                _listeners.insert_or_assign(player->GetGUID(), Listener{std::move(receipt)});
            player->PlayerTalkClass->SendCloseGossip();
        }

        void UpdateAI(uint32 diff) override
        {
            for (auto listener = _listeners.begin(); listener != _listeners.end();)
                if (Advance(listener->first, listener->second, diff))
                    ++listener;
                else
                    listener = _listeners.erase(listener);
        }

    private:
        static constexpr uint32 ContactMenu = 11525;
        static constexpr std::array<uint32, 4> LineDelays{1000, 4000, 2000, 2000};

        struct Listener
        {
            std::shared_ptr<QuestCancellationReceipt const> Receipt;
            uint32 Remaining = LineDelays.front();
            uint8 Line = 0;
        };

        bool CanListen(Player const& player) const
        {
            using namespace NespirahContact;
            return IsChamberDuarn(*me) && me->IsAlive() && player.IsAlive() && player.IsInWorld() && !player.IsBeingTeleported() &&
                player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Duarn) &&
                me->IsWithinDistInMap(&player, 18.0f) && me->IsWithinLOSInMap(&player);
        }

        bool Advance(ObjectGuid guid, Listener& listener, uint32 diff)
        {
            using namespace NespirahContact;
            auto* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || listener.Receipt->load() || !CanListen(*player) || player->GetQuestCancellationReceipt(QuestId) != listener.Receipt)
                return false;

            if (listener.Remaining > diff)
            {
                listener.Remaining -= diff;
                return true;
            }

            sCreatureTextMgr->SendChat(me, listener.Line, guid, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            if (++listener.Line == LineDelays.size())
            {
                GrantContactCredit(*player);
                return false;
            }
            listener.Remaining = LineDelays[listener.Line];
            return true;
        }

        void GrantContactCredit(Player& player) const
        {
            using namespace NespirahContact;
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.ID == ObjectiveId && objective.Type == QUEST_OBJECTIVE_TALKTO && objective.ObjectID == Duarn && objective.Amount == 1)
                    {
                        player.SetQuestObjectiveData(quest, &objective, 1);
                        player.SendQuestUpdateAddCredit(quest, me->GetGUID(), objective, 1);
                        if (player.CanCompleteQuest(QuestId))
                            player.CompleteQuest(QuestId);
                        return;
                    }
        }

        std::unordered_map<ObjectGuid, Listener> _listeners;
        bool _reportedMissingText = false;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        using namespace NespirahContact;
        if (IsChamberDuarn(*creature) && player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player->GetQuestObjectiveData(QuestId, Duarn))
            player->IncompleteQuest(QuestId);
        return false;
    }

private:
    static bool IsChamberDuarn(Creature const& creature)
    {
        return creature.GetMapId() == 0 && creature.GetDBTableGUIDLow() == 160680 && creature.GetEntry() == NespirahContact::Duarn;
    }
};
