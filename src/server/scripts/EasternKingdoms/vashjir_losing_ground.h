namespace LosingGroundRide
{
using namespace ::LosingGround;

// Reconstructed from the 7.3.5 terrain and WMO. The lookout points
// are the actual faction actors, followed by the two existing cave approaches.
Position const AlliancePath[] = {
    {-7310.96f, 5249.91f, -422.64f}, {-7278.f, 5246.f, -418.f},
    {-7254.f, 5228.f, -400.f}, {-7218.f, 5228.f, -400.f},
    {-7194.f, 5216.f, -388.f}, {-7164.f, 5204.f, -376.f},
    {-7134.f, 5192.f, -364.f}, {-7110.f, 5192.f, -340.f},
    {-7080.f, 5180.f, -328.f}, {-7050.f, 5168.f, -316.f},
    {-7026.f, 5150.f, -298.f}, {-7008.f, 5132.f, -280.f},
    {-6978.f, 5120.f, -280.f}, {-6948.f, 5102.f, -280.f},
    {-6935.84f, 5098.49f, -283.543f}, {-6924.f, 5072.f, -280.f},
    {-6918.f, 5042.f, -280.f}, {-6918.f, 5018.f, -280.f},
    {-6900.f, 5000.f, -298.f}, {-6882.f, 4982.f, -316.f},
    {-6864.f, 4964.f, -334.f}, {-6846.f, 4946.f, -352.f},
    {-6828.f, 4928.f, -370.f}, {-6816.f, 4898.f, -382.f},
    {-6798.f, 4880.f, -400.f}, {-6780.f, 4862.f, -418.f},
    {-6762.f, 4844.f, -436.f}, {-6744.f, 4826.f, -454.f},
    {-6726.f, 4808.f, -472.f}, {-6708.f, 4790.f, -490.f},
    {-6690.f, 4772.f, -508.f}, {-6678.f, 4742.f, -520.f},
    {-6678.f, 4706.f, -520.f}, {-6678.f, 4670.f, -520.f},
    {-6678.f, 4634.f, -520.f}, {-6678.f, 4604.f, -520.f},
    {-6666.f, 4586.f, -532.f}, {-6666.f, 4550.f, -532.f},
    {-6666.f, 4514.f, -532.f}, {-6666.f, 4484.f, -532.f},
    {-6654.f, 4454.f, -538.f}, {-6642.f, 4424.f, -544.f},
    {-6627.f, 4402.f, -553.f}, {-6621.f, 4408.f, -568.f},
    {-6615.f, 4402.f, -574.f}, {-6615.f, 4378.f, -574.f},
    {-6603.f, 4348.f, -562.f}, {-6600.f, 4315.f, -559.f},
    {-6598.78f, 4281.33f, -560.178f}
};
constexpr uint32 AllianceLookoutPoint = 15;

Position const HordePath[] = {
    {-7310.96f, 5249.91f, -422.64f}, {-7284.f, 5228.f, -418.f},
    {-7254.f, 5216.f, -418.f}, {-7242.f, 5216.f, -418.f},
    {-7224.f, 5204.f, -418.f}, {-7194.f, 5204.f, -418.f},
    {-7170.f, 5180.f, -418.f}, {-7146.f, 5156.f, -418.f},
    {-7116.f, 5144.f, -418.f}, {-7080.f, 5144.f, -418.f},
    {-7044.f, 5144.f, -418.f}, {-7008.f, 5144.f, -418.f},
    {-6978.f, 5138.f, -418.f}, {-6954.f, 5120.f, -412.f},
    {-6930.f, 5096.f, -412.f}, {-6924.f, 5066.f, -412.f},
    {-6924.f, 5030.f, -412.f}, {-6900.f, 5006.f, -418.f},
    {-6876.f, 4982.f, -418.f}, {-6852.f, 4958.f, -418.f},
    {-6828.f, 4934.f, -418.f}, {-6804.f, 4910.f, -424.f},
    {-6792.f, 4898.f, -430.f}, {-6774.f, 4880.f, -448.f},
    {-6756.f, 4862.f, -466.f}, {-6738.f, 4844.f, -484.f},
    {-6708.f, 4832.f, -496.f}, {-6678.f, 4820.f, -508.f},
    {-6654.f, 4808.f, -520.f}, {-6636.f, 4790.f, -538.f},
    {-6618.f, 4784.f, -544.f}, {-6588.f, 4778.f, -550.f},
    {-6564.f, 4766.f, -568.f}, {-6540.f, 4766.f, -586.f},
    {-6528.f, 4760.f, -598.f}, {-6497.37f, 4752.76f, -600.557f},
    {-6510.f, 4748.f, -586.f}, {-6516.f, 4748.f, -586.f},
    {-6540.f, 4724.f, -586.f}, {-6564.f, 4700.f, -586.f},
    {-6588.f, 4676.f, -586.f}, {-6612.f, 4652.f, -586.f},
    {-6636.f, 4628.f, -586.f}, {-6660.f, 4604.f, -586.f},
    {-6684.f, 4580.f, -586.f}, {-6696.f, 4562.f, -580.f},
    {-6720.f, 4538.f, -580.f}, {-6744.f, 4514.f, -580.f},
    {-6756.f, 4484.f, -568.f}, {-6762.f, 4466.f, -562.f},
    {-6786.f, 4442.f, -550.f}, {-6804.f, 4418.f, -538.f},
    {-6816.f, 4394.f, -532.f}, {-6834.f, 4370.f, -532.f},
    {-6852.f, 4352.f, -514.f}, {-6864.f, 4322.f, -502.f},
    {-6864.f, 4292.f, -502.f}, {-6872.f, 4276.f, -490.f},
    {-6860.f, 4270.f, -496.f}, {-6836.f, 4246.f, -496.f},
    {-6812.f, 4222.f, -484.f}, {-6788.f, 4198.f, -478.f},
    {-6778.82f, 4181.41f, -476.977f}
};
constexpr uint32 HordeLookoutPoint = 36;

}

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

        uint32 const quest = LosingGround::QuestFor(*player);
        uint32 const lookout = LosingGround::LookoutFor(*player);
        if (me->GetEntry() != lookout || me->GetDBTableGUIDLow() != LosingGround::LookoutSpawnFor(*player) ||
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

struct npc_vashjir_losing_ground_seahorse : ScriptedAI
{
    explicit npc_vashjir_losing_ground_seahorse(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner || !summoner->IsPlayer() || me->GetEntry() != LosingGround::Seahorse ||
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

    void UpdateAI(uint32 diff) override;

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == _point && _route)
            _arrived = true;
    }

private:
    void StartPoint()
    {
        me->GetMotionMaster()->MovePoint(_point, _route[_point - 1], false, 18.f);
    }

    Position const* _route = nullptr;
    uint32 _end = 0;
    uint32 _lookoutPoint = 0;
    uint32 _point = 1;
    uint32 _wait = 0;
    uint32 _remaining = 4500;
    bool _boarded = false;
    bool _arrived = false;
};

void npc_vashjir_losing_ground_seahorse::UpdateAI(uint32 diff)
{
    using namespace LosingGroundRide;
    // The delayed dismount cleanup can tear down the vehicle earlier in this update.
    if (me->IsDespawn() || !me->IsInWorld())
        return;

    auto* summon = me->ToTempSummon();
    Vehicle* vehicle = me->GetVehicleKit();
    Unit* owner = summon ? summon->GetSummoner() : nullptr;
    Player* rider = owner ? owner->ToPlayer() : nullptr;
    if (!vehicle || !rider || !rider->IsAlive() || !HasRideQuest(*rider) || me->IsQuestObjectExpired() || diff >= _remaining)
    {
        me->DespawnOrUnsummon();
        return;
    }
    _remaining -= diff;

    if (_wait > diff)
    {
        _wait -= diff;
        return;
    }
    bool const waited = _wait != 0;
    _wait = 0;
    if (!_boarded)
    {
        _wait = 500;
        if (!rider->GetVehicle() && rider->IsWithinDistInMap(me, 12.f) && rider->IsWithinLOSInMap(me))
            rider->CastCustomSpell(NespirahEscape::Board, SPELLVALUE_BASE_POINT0, 1, me, true);
        return;
    }

    if (vehicle->GetPassenger(0) != rider || rider->GetVehicleBase() != me)
        return;
    if (!_route)
    {
        bool const horde = rider->GetTeam() == HORDE;
        _route = horde ? HordePath : AlliancePath;
        _end = horde ? std::size(HordePath) : std::size(AlliancePath);
        _lookoutPoint = horde ? HordeLookoutPoint : AllianceLookoutPoint;
        _remaining = 160000;
        StartPoint();
        return;
    }
    if (waited)
    {
        StartPoint();
        return;
    }

    if (!_arrived || me->GetExactDist(&_route[_point - 1]) > 2.f)
        return;
    if (_point == _end)
    {
        rider->ExitVehicle();
        return;
    }
    if (_point == _lookoutPoint)
    {
        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Creature>(0, LookoutFor(*rider), LookoutSpawnFor(*rider));
        Creature* lookout = me->GetMap()->GetCreature(guid);
        auto* ai = lookout && lookout->IsAIEnabled ? dynamic_cast<npc_vashjir_injured_lookout*>(lookout->AI()) : nullptr;
        if (ai)
            ai->MoveInLineOfSight(rider);

        if (!rider->GetQuestObjectiveData(QuestFor(*rider), LookoutFor(*rider)))
        {
            rider->ExitVehicle();
            return;
        }
        // The lookout has delivered the report. Pause before the leg to the cave.
        ++_point;
        _arrived = false;
        _wait = 4500;
        return;
    }
    ++_point;
    _arrived = false;
    StartPoint();
}
