namespace NespirahEscape
{
using namespace ::NespirahEscape;

uint32 QuestFor(Player const& player) { return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest; }
uint32 MountFor(Player const& player) { return player.GetTeam() == HORDE ? HordeSeahorse : AllianceSeahorse; }

bool HeardDuarn(Player const& player)
{
    uint32 const quest = QuestFor(player);
    return player.IsActiveQuest(quest) && player.GetQuestObjectiveData(quest, NespirahContact::Duarn);
}

Creature* FindActor(Player& player, uint32 entry, uint32 spell)
{
    for (ObjectGuid const& guid : *player.GetSummonList(entry))
        if (Creature* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            !actor->IsQuestObjectExpired() && actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell &&
            actor->IsInPersonnalVisibilityList(player.GetGUID()))
            return actor;
    return nullptr;
}

bool CanLaunch(Player& player, Creature const* departure)
{
    uint32 const summon = player.GetTeam() == HORDE ? SummonHordeSeahorse : SummonAllianceSeahorse;
    return departure && departure->GetEntry() == Departure && departure->GetDBTableGUIDLow() == DepartureSpawn &&
        departure->GetMapId() == 0 && departure->IsAlive() && player.IsAlive() && !player.GetVehicle() && !player.isInFlight() &&
        !player.IsBeingTeleported() && HeardDuarn(player) && departure->IsWithinDistInMap(&player, INTERACTION_DISTANCE) &&
        departure->IsWithinLOSInMap(&player) && !FindActor(player, MountFor(player), summon);
}

// Reconstructed through the extracted cave openings. Each straight segment was
// checked against the 7.3.5 terrain and WMO at the base and passenger height.
Position const AlliancePath[] = {
    {-6626.48f, 4249.47f, -468.418f}, {-6636.f, 4267.f, -487.f}, {-6639.f, 4291.f, -511.f},
    {-6627.f, 4309.f, -526.f}, {-6627.f, 4342.f, -529.f}, {-6627.f, 4375.f, -535.f},
    {-6627.f, 4402.f, -553.f}, {-6621.f, 4408.f, -568.f}, {-6615.f, 4402.f, -574.f},
    {-6615.f, 4378.f, -574.f}, {-6603.f, 4348.f, -562.f}, {-6600.f, 4315.f, -559.f},
    {-6598.78f, 4281.33f, -560.178f}
};
Position const HordePath[] = {
    {-6626.48f, 4249.47f, -468.418f}, {-6644.f, 4234.f, -454.f}, {-6674.f, 4228.f, -448.f},
    {-6704.f, 4222.f, -442.f}, {-6734.f, 4222.f, -442.f}, {-6752.f, 4210.f, -442.f},
    {-6776.f, 4216.f, -454.f}, {-6794.f, 4234.f, -466.f}, {-6818.f, 4246.f, -472.f},
    {-6848.f, 4258.f, -484.f}, {-6866.f, 4252.f, -490.f}, {-6878.f, 4264.f, -490.f},
    {-6872.f, 4276.f, -490.f}, {-6860.f, 4270.f, -496.f}, {-6836.f, 4246.f, -496.f},
    {-6812.f, 4222.f, -484.f}, {-6788.f, 4198.f, -478.f}, {-6778.82f, 4181.41f, -476.977f}
};
Position const GuidePath[] = {
    {-6600.f, 4303.f, -559.f}, {-6600.f, 4339.f, -559.f}, {-6612.f, 4369.f, -571.f},
    {-6615.f, 4402.f, -574.f}, {-6621.f, 4408.f, -568.f}, {-6627.f, 4402.f, -553.f},
    {-6627.f, 4375.f, -535.f}, {-6627.f, 4342.f, -529.f}, {-6627.f, 4309.f, -526.f},
    {-6639.f, 4291.f, -511.f}, {-6636.f, 4267.f, -487.f}, {-6626.48f, 4249.47f, -469.418f}
};

class Dialogue
{
public:
    explicit Dialogue(Creature& duarn) : _duarn(duarn) { }

    void Reset()
    {
        for (auto const& listener : _listeners)
            Cleanup(listener.second);
        _listeners.clear();
    }

    void Start(Player& player)
    {
        if (!CanListen(player))
            return;
        auto receipt = player.GetQuestCancellationReceipt(QuestFor(player));
        if (!receipt || receipt->load())
            return;
        if (auto existing = _listeners.find(player.GetGUID()); existing != _listeners.end())
        {
            if (existing->second.Receipt == receipt)
            {
                player.PlayerTalkClass->SendCloseGossip();
                return;
            }
            Cleanup(existing->second);
            _listeners.erase(existing);
        }

        _duarn.CastSpell(&player, CallForEscape, true);
        Creature* voice = FindActor(player, Voice, SummonVoice);
        Creature* guide = FindActor(player, Erunak, SummonErunak);
        if (!voice || !guide)
        {
            if (voice)
                voice->DespawnOrUnsummon();
            if (guide)
                guide->DespawnOrUnsummon();
            if (!_missingActors)
            {
                TC_LOG_WARN("scripts", "Duarn could not publish the two Waking the Beast speakers for quest %u", QuestFor(player));
                _missingActors = true;
            }
            return;
        }
        voice->CastSpell(voice, 89194, true);
        _listeners.emplace(player.GetGUID(), Listener{std::move(receipt), voice->GetGUID(), guide->GetGUID(), Lines[0].Delay, 0});
        player.PlayerTalkClass->SendCloseGossip();
    }

    void Update(uint32 diff)
    {
        for (auto listener = _listeners.begin(); listener != _listeners.end();)
        {
            if (Advance(listener->first, listener->second, diff))
                ++listener;
            else
            {
                Cleanup(listener->second);
                listener = _listeners.erase(listener);
            }
        }
    }

private:
    struct Line { bool IsGuide; uint8 TextGroup; uint32 Delay; };
    static constexpr std::array<Line, 7> Lines{{
        {false, 0, 1000}, {false, 1, 6000}, {false, 2, 9000}, {true, 0, 4000},
        {true, 1, 5000}, {false, 3, 5000}, {true, 2, 3000}
    }};

    struct Listener
    {
        std::shared_ptr<QuestCancellationReceipt const> Receipt;
        ObjectGuid VoiceGuid;
        ObjectGuid GuideGuid;
        uint32 Remaining;
        size_t LineNumber;
    };

    bool CanListen(Player const& player) const
    {
        return _duarn.GetMapId() == 0 && _duarn.GetEntry() == NespirahContact::Duarn &&
            _duarn.GetDBTableGUIDLow() == NespirahContact::DuarnSpawn && _duarn.IsAlive() && player.IsAlive() &&
            !player.IsBeingTeleported() && player.IsActiveQuest(QuestFor(player)) && !HeardDuarn(player) &&
            _duarn.IsWithinDistInMap(&player, NespirahContact::DialogueRange) && _duarn.IsWithinLOSInMap(&player);
    }

    Creature* Resolve(ObjectGuid guid, Player const& player) const
    {
        auto* actor = guid ? _duarn.GetMap()->GetCreature(guid) : nullptr;
        auto* summon = actor ? actor->ToTempSummon() : nullptr;
        return summon && summon->IsAlive() && !summon->IsDespawn() && !summon->IsQuestObjectExpired() &&
            summon->GetSummonerGUID() == player.GetGUID() && summon->IsWithinDistInMap(&player, 22.f) &&
            summon->IsWithinLOSInMap(&player) ? summon : nullptr;
    }

    bool Advance(ObjectGuid guid, Listener& listener, uint32 diff)
    {
        Player* player = ObjectAccessor::GetPlayer(_duarn, guid);
        if (!player || listener.Receipt->load() || !CanListen(*player) || player->GetQuestCancellationReceipt(QuestFor(*player)) != listener.Receipt)
            return false;
        Creature* voice = Resolve(listener.VoiceGuid, *player);
        Creature* guide = Resolve(listener.GuideGuid, *player);
        if (!voice || !guide)
            return false;
        if (listener.Remaining > diff)
        {
            listener.Remaining -= diff;
            return true;
        }

        Line const& line = Lines[listener.LineNumber];
        Creature* speaker = line.IsGuide ? guide : voice;
        if (!sCreatureTextMgr->TextExist(speaker->GetEntry(), line.TextGroup))
        {
            if (!_missingActors)
            {
                TC_LOG_WARN("scripts", "Waking the Beast speaker %u is missing dialogue group %u", speaker->GetEntry(), uint32(line.TextGroup));
                _missingActors = true;
            }
            return false;
        }
        sCreatureTextMgr->SendChat(speaker, line.TextGroup, guid, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        if (++listener.LineNumber == Lines.size())
        {
            player->KilledMonsterCredit(NespirahContact::Duarn, _duarn.GetGUID());
            if (HeardDuarn(*player))
            {
                guide->AI()->DoAction(1);
                listener.GuideGuid.Clear();
            }
            return false;
        }
        listener.Remaining = Lines[listener.LineNumber].Delay;
        return true;
    }

    void Cleanup(Listener const& listener) const
    {
        for (ObjectGuid const& guid : {listener.VoiceGuid, listener.GuideGuid})
            if (Creature* actor = guid ? _duarn.GetMap()->GetCreature(guid) : nullptr)
                actor->DespawnOrUnsummon();
    }

    Creature& _duarn;
    std::unordered_map<ObjectGuid, Listener> _listeners;
    bool _missingActors = false;
};
}

struct npc_vashjir_erunak_escape_guide : ScriptedAI
{
    explicit npc_vashjir_erunak_escape_guide(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32 action) override
    {
        if (action != 1 || _point || !FindListener())
            return;
        me->SetReactState(REACT_PASSIVE);
        me->SetSwim(true);
        me->SetDisableGravity(true);
        me->setActive(true);
        _point = 1;
        me->GetMotionMaster()->MovePoint(_point, NespirahEscape::GuidePath[0], false, 9.f);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && _point && _point == point)
            _pointArrived = true;
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        using namespace NespirahEscape;
        if (!_pointArrived || me->GetExactDist(&GuidePath[_point - 1]) > 2.f)
            return;
        _pointArrived = false;
        if (_point < std::size(GuidePath))
        {
            ++_point;
            me->GetMotionMaster()->MovePoint(_point, GuidePath[_point - 1], false, 9.f);
        }
        else
        {
            if (Player* listener = FindListener())
                sCreatureTextMgr->SendChat(me, 3, listener->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            me->DespawnOrUnsummon(20000);
        }
    }

private:
    Player* FindListener() const
    {
        auto* summon = me->ToTempSummon();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        Player* player = owner ? owner->ToPlayer() : nullptr;
        return player && player->IsAlive() && NespirahEscape::HeardDuarn(*player) && !me->IsQuestObjectExpired() ? player : nullptr;
    }

    uint32 _point = 0;
    bool _pointArrived = false;
};

struct npc_vashjir_swiftfin_escape : ScriptedAI
{
    explicit npc_vashjir_swiftfin_escape(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        using namespace NespirahEscape;
        if (!summoner || !summoner->IsPlayer() || me->GetEntry() != MountFor(*summoner->ToPlayer()) ||
            !me->GetVehicleKit() || !me->HasQuestObjectScope())
        {
            me->DespawnOrUnsummon();
            return;
        }
        me->SetReactState(REACT_PASSIVE);
        me->SetSwim(true);
        me->SetDisableGravity(true);
        me->setActive(true);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* summon = me->ToTempSummon();
        if (seat != 0 || !passenger->IsPlayer() || !summon || summon->GetSummonerGUID() != passenger->GetGUID())
            return;
        if (apply)
            _boarded = true;
        else if (_boarded)
            me->DespawnOrUnsummon(200);
    }

    bool CanCredit(Player const& player) const
    {
        auto* kit = me->GetVehicleKit();
        return _started && _boarded && kit && kit->GetPassenger(0) == &player && player.GetVehicleBase() == me;
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace NespirahEscape;
        if (me->IsDespawn() || !me->IsInWorld())
            return;

        auto* summon = me->ToTempSummon();
        Vehicle* vehicle = me->GetVehicleKit();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        Player* rider = owner ? owner->ToPlayer() : nullptr;
        if (!vehicle || !rider || !rider->IsAlive() || !HeardDuarn(*rider) || me->IsQuestObjectExpired() || diff >= _remaining)
        {
            me->DespawnOrUnsummon();
            return;
        }
        _remaining -= diff;

        if (!_boarded)
        {
            if (diff >= _boardDelay)
            {
                _boardDelay = 500;
                if (!rider->GetVehicle() && rider->IsWithinDistInMap(me, 12.f) && rider->IsWithinLOSInMap(me))
                    rider->CastCustomSpell(Board, SPELLVALUE_BASE_POINT0, 1, me, true);
            }
            else
                _boardDelay -= diff;
            return;
        }

        if (!_started && vehicle->GetPassenger(0) == rider && rider->GetVehicleBase() == me)
        {
            bool const horde = rider->GetTeam() == HORDE;
            _route = horde ? HordePath : AlliancePath;
            _length = horde ? std::size(HordePath) : std::size(AlliancePath);
            _started = true;
            _remaining = 75000;
            me->GetMotionMaster()->MovePoint(1, _route[0], false, 18.f);
            rider->CastSpell(rider, ::NespirahEscape::Launch, true);
        }
        if (_pointArrived && CanCredit(*rider) && me->GetExactDist(&_route[_waypoint - 1]) <= 2.f)
        {
            _pointArrived = false;
            if (_waypoint == _length)
                rider->ExitVehicle();
            else
            {
                ++_waypoint;
                me->GetMotionMaster()->MovePoint(_waypoint, _route[_waypoint - 1], false, 18.f);
            }
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == _waypoint && _route)
            _pointArrived = true;
    }

private:
    Position const* _route = nullptr;
    size_t _length = 0;
    uint32 _waypoint = 1;
    uint32 _remaining = 4500;
    uint32 _boardDelay = 0;
    bool _boarded = false;
    bool _started = false;
    bool _pointArrived = false;
};

class spell_vashjir_swiftfin_launch : public SpellScript
{
    PrepareSpellScript(spell_vashjir_swiftfin_launch);

    bool HasSeat(Player& player) const
    {
        auto* horse = player.GetVehicleCreatureBase();
        auto* ai = horse ? dynamic_cast<npc_vashjir_swiftfin_escape*>(horse->AI()) : nullptr;
        return ai && NespirahEscape::HeardDuarn(player) && ai->CanCredit(player);
    }

    SpellCastResult CheckLaunch()
    {
        Player* player = GetCaster()->ToPlayer();
        auto* target = GetOriginalTarget();
        return player && (HasSeat(*player) || NespirahEscape::CanLaunch(*player, target ? target->ToCreature() : nullptr)) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Summon(SpellEffIndex effect)
    {
        using namespace NespirahEscape;
        PreventHitDefaultEffect(effect);
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetOriginalTarget();
        if (!player || !CanLaunch(*player, target ? target->ToCreature() : nullptr))
            return;
        bool const horde = player->GetTeam() == HORDE;
        if (effect == (horde ? EFFECT_0 : EFFECT_1))
            player->CastSpell(target, horde ? SummonHordeSeahorse : SummonAllianceSeahorse, true);
    }

    void Credit(SpellEffIndex effect)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !HasSeat(*player))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_swiftfin_launch::CheckLaunch);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_swiftfin_launch::Summon, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_swiftfin_launch::Summon, EFFECT_1, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_swiftfin_launch::Credit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT2);
    }
};

class spell_vashjir_swiftfin_instruction : public SpellScript
{
    PrepareSpellScript(spell_vashjir_swiftfin_instruction);

    void Launch(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetOriginalTarget();
        Creature const* departure = target ? target->ToCreature() : nullptr;
        if (!player)
            return;
        if (LosingGround::CanDepart(*player, departure))
            player->CastSpell(target, LosingGround::SummonSeahorse, true);
        else if (NespirahEscape::CanLaunch(*player, departure))
            player->CastSpell(target, NespirahEscape::Launch, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_swiftfin_instruction::Launch, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
