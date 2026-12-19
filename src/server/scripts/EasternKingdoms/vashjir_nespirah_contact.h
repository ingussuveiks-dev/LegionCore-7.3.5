class npc_vashjir_earthmender_duarn : public CreatureScript
{
public:
    npc_vashjir_earthmender_duarn() : CreatureScript("npc_vashjir_earthmender_duarn") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature), _escape(*creature) { }

        void Reset() override
        {
            for (auto const& listener : _listeners)
                RemoveVoice(listener.second.VoiceGuid);
            _listeners.clear();
            _escape.Reset();
        }

        void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
        {
            using namespace NespirahContact;
            if (menuId != ContactMenu)
                return;
            if (option == 2)
            {
                _escape.Start(*player);
                return;
            }
            if (option > 1)
                return;

            uint32 const questId = option == 0 ? QuestId : RitualQuest(*player);
            if (!CanListen(*player, questId))
                return;

            auto receipt = player->GetQuestCancellationReceipt(questId);
            if (!receipt || receipt->load())
                return;

            bool const ritual = IsRitualQuest(questId);
            uint32 const speaker = ritual ? Voice : Duarn;
            for (uint8 group = 0; group < LineCount(questId); ++group)
                if (!sCreatureTextMgr->TextExist(speaker, group))
                {
                    if (!_reportedMissingText)
                    {
                        TC_LOG_WARN("scripts", "Nespirah speaker %u is missing quest %u dialogue group %u", speaker, questId, uint32(group));
                        _reportedMissingText = true;
                    }
                    return;
                }

            auto listener = _listeners.find(player->GetGUID());
            if (listener != _listeners.end())
            {
                if (listener->second.Receipt == receipt)
                {
                    player->PlayerTalkClass->SendCloseGossip();
                    return;
                }
                RemoveVoice(listener->second.VoiceGuid);
                _listeners.erase(listener);
            }

            ObjectGuid voiceGuid;
            if (ritual)
            {
                player->CastSpell(player, SummonVoice, true);
                for (ObjectGuid const& guid : *player->GetSummonList(Voice))
                    if (Creature* voice = ResolveVoice(guid, *player, receipt))
                    {
                        voiceGuid = guid;
                        voice->CastSpell(voice, VoiceState, true);
                        break;
                    }
                if (voiceGuid.IsEmpty())
                {
                    if (!_reportedMissingVoice)
                    {
                        TC_LOG_WARN("scripts", "Earthmender Duarn could not publish the voice for quest %u", questId);
                        _reportedMissingVoice = true;
                    }
                    return;
                }
            }
            _listeners.emplace(player->GetGUID(), Listener{std::move(receipt), voiceGuid, questId, Delay(questId, 0), 0});
            player->PlayerTalkClass->SendCloseGossip();
        }

        void UpdateAI(uint32 diff) override
        {
            _escape.Update(diff);
            for (auto listener = _listeners.begin(); listener != _listeners.end();)
                if (Advance(listener->first, listener->second, diff))
                    ++listener;
                else
                {
                    RemoveVoice(listener->second.VoiceGuid);
                    listener = _listeners.erase(listener);
                }
        }

    private:
        static constexpr uint32 ContactMenu = 11525;
        static constexpr uint32 VoiceState = 89194;
        static constexpr std::array<uint32, 4> ContactDelays{1000, 4000, 2000, 2000};
        static constexpr std::array<uint32, 6> RitualDelays{6000, 4000, 6000, 5000, 5000, 5000};

        struct Listener
        {
            std::shared_ptr<QuestCancellationReceipt const> Receipt;
            ObjectGuid VoiceGuid;
            uint32 Quest;
            uint32 Remaining;
            uint8 Line;
        };

        static uint8 LineCount(uint32 questId) { return uint8(NespirahContact::IsRitualQuest(questId) ? RitualDelays.size() : ContactDelays.size()); }
        static uint32 Delay(uint32 questId, uint8 line) { return NespirahContact::IsRitualQuest(questId) ? RitualDelays[line] : ContactDelays[line]; }

        bool CanListen(Player const& player, uint32 questId) const
        {
            using namespace NespirahContact;
            return IsChamberDuarn(*me) && me->IsAlive() && player.IsAlive() && player.IsInWorld() && !player.IsBeingTeleported() &&
                player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(questId, Duarn) &&
                me->IsWithinDistInMap(&player, DialogueRange) && me->IsWithinLOSInMap(&player);
        }

        Creature* ResolveVoice(ObjectGuid const& guid, Player const& player, std::shared_ptr<QuestCancellationReceipt const> const& receipt) const
        {
            auto* creature = me->GetMap()->GetCreature(guid);
            auto* voice = creature ? creature->ToTempSummon() : nullptr;
            if (!voice || !voice->IsAlive() || voice->IsDespawn() || voice->GetEntry() != NespirahContact::Voice ||
                voice->GetSummonerGUID() != player.GetGUID() || voice->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != NespirahContact::SummonVoice ||
                !voice->IsWithinDistInMap(&player, 20.0f) || !voice->IsWithinLOSInMap(&player))
                return nullptr;
            auto scope = voice->GetQuestObjectScope().lock();
            return scope && !scope->Cancelled && scope->CancellationReceipt() == receipt ? voice : nullptr;
        }

        void RemoveVoice(ObjectGuid const& guid) const
        {
            if (!guid.IsEmpty())
                if (Creature* voice = me->GetMap()->GetCreature(guid))
                    voice->DespawnOrUnsummon();
        }

        bool Advance(ObjectGuid guid, Listener& listener, uint32 diff)
        {
            auto* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || listener.Receipt->load() || !CanListen(*player, listener.Quest) ||
                player->GetQuestCancellationReceipt(listener.Quest) != listener.Receipt)
                return false;

            Creature* speaker = NespirahContact::IsRitualQuest(listener.Quest) ? ResolveVoice(listener.VoiceGuid, *player, listener.Receipt) : me;
            if (!speaker)
                return false;

            if (listener.Remaining > diff)
            {
                listener.Remaining -= diff;
                return true;
            }

            sCreatureTextMgr->SendChat(speaker, listener.Line, guid, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            if (++listener.Line == LineCount(listener.Quest))
            {
                if (speaker != me)
                {
                    speaker->DespawnOrUnsummon(10000);
                    listener.VoiceGuid.Clear();
                }
                GrantDialogueCredit(*player, listener.Quest);
                return false;
            }
            listener.Remaining = Delay(listener.Quest, listener.Line);
            return true;
        }

        void GrantDialogueCredit(Player& player, uint32 questId) const
        {
            using namespace NespirahContact;
            uint32 const expected = questId == QuestId ? ObjectiveId : (questId == HordeRitual ? HordeRitualObjective : AllianceRitualObjective);
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(questId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.ID == expected && objective.Type == QUEST_OBJECTIVE_TALKTO && objective.ObjectID == Duarn && objective.Amount == 1)
                    {
                        player.SetQuestObjectiveData(quest, &objective, 1);
                        player.SendQuestUpdateAddCredit(quest, me->GetGUID(), objective, 1);
                        if (player.CanCompleteQuest(questId))
                            player.CompleteQuest(questId);
                        return;
                    }
        }

        std::unordered_map<ObjectGuid, Listener> _listeners;
        NespirahEscape::Dialogue _escape;
        bool _reportedMissingText = false;
        bool _reportedMissingVoice = false;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        using namespace NespirahContact;
        if (IsChamberDuarn(*creature))
            for (uint32 questId : {QuestId, RitualQuest(*player)})
                if (player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && !player->GetQuestObjectiveData(questId, Duarn))
                    player->IncompleteQuest(questId);
        return false;
    }

private:
    static uint32 RitualQuest(Player const& player)
    {
        return player.GetTeam() == HORDE ? NespirahContact::HordeRitual : NespirahContact::AllianceRitual;
    }

    static bool IsChamberDuarn(Creature const& creature)
    {
        return creature.GetMapId() == 0 && creature.GetDBTableGUIDLow() == NespirahContact::DuarnSpawn && creature.GetEntry() == NespirahContact::Duarn;
    }
};
