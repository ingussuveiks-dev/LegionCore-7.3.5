namespace DamplightVision
{
constexpr uint32 QuestId = 25334;
constexpr uint32 Credit = 40307;
constexpr uint32 Trance = 75492;
constexpr uint32 EntrySpell = 74391;
constexpr uint32 VisionArea = 5047;
constexpr uint64 SpiritSpawn = 259907;
constexpr std::array<uint32, 5> DialogueDelays{10000, 8000, 6000, 4000, 3000};
Position const ChamberReturn(-5207.24f, 3972.27f, -14.219f, 6.00321f);

bool IsInVision(Player const& player)
{
    return player.HasAura(Trance) && player.IsInWorld() && player.IsAlive() && !player.IsBeingTeleported() &&
        player.GetMapId() == 0 && player.GetAreaId() == VisionArea;
}
}

struct npc_vashjir_gadra_spirit : SmartAI
{
    explicit npc_vashjir_gadra_spirit(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        _listeners.clear();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);
        Player* player = who ? who->ToPlayer() : nullptr;
        if (me->GetDBTableGUIDLow() != DamplightVision::SpiritSpawn || !CanListen(player))
            return;

        if (auto attempt = player->GetQuestCancellationReceipt(DamplightVision::QuestId))
        {
            auto [listener, added] = _listeners.try_emplace(player->GetGUID(), Listener{attempt});
            if (!added && listener->second.Attempt != attempt)
                listener->second = Listener{std::move(attempt)};
        }
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        for (auto listener = _listeners.begin(); listener != _listeners.end();)
        {
            if (Advance(listener->first, listener->second, diff))
                ++listener;
            else
                listener = _listeners.erase(listener);
        }
    }

private:
    struct Listener
    {
        std::shared_ptr<QuestCancellationReceipt const> Attempt;
        uint32 Remaining = DamplightVision::DialogueDelays.front();
        uint8 Line = 0;
    };

    bool CanListen(Player const* player) const
    {
        using namespace DamplightVision;
        return player && IsInVision(*player) && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(QuestId, Credit) && me->InSamePhase(player) &&
            me->IsWithinDistInMap(player, 15.f) && me->IsWithinLOSInMap(player);
    }

    bool Advance(ObjectGuid guid, Listener& listener, uint32 diff)
    {
        using namespace DamplightVision;
        Player* player = ObjectAccessor::GetPlayer(*me, guid);
        if (listener.Attempt->load() || !CanListen(player) || player->GetQuestCancellationReceipt(QuestId) != listener.Attempt)
            return false;

        if (listener.Remaining > diff)
        {
            listener.Remaining -= diff;
            return true;
        }

        if (listener.Line == DialogueDelays.size() - 1)
        {
            player->KilledMonsterCredit(Credit);
            return false;
        }

        uint8 const text = listener.Line + 1;
        if (!sCreatureTextMgr->TextExist(me->GetEntry(), text))
        {
            if (!_missingTextReported)
                TC_LOG_WARN("scripts", "Damplight vision spirit %u is missing dialogue group %u", me->GetEntry(), uint32(text));
            _missingTextReported = true;
            return false;
        }

        sCreatureTextMgr->SendChat(me, text, guid, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        listener.Remaining = DialogueDelays[++listener.Line];
        return true;
    }

    std::unordered_map<ObjectGuid, Listener> _listeners;
    bool _missingTextReported = false;
};

struct player_vashjir_damplight_vision : PlayerScript
{
    player_vashjir_damplight_vision() : PlayerScript("player_vashjir_damplight_vision") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace DamplightVision;
        if (!IsInVision(*player))
            return;

        auto const status = player->GetQuestStatus(QuestId);
        if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
            return;

        if (player->TeleportTo(0, &ChamberReturn))
        {
            // Removing the short entry aura can retrigger the native trance link.
            player->RemoveAurasDueToSpell(EntrySpell);
            player->RemoveAurasDueToSpell(Trance);
        }
    }
};
