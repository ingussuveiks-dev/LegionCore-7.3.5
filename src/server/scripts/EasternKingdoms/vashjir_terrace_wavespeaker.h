namespace TerraceHandoff
{
using namespace VashjirTerraceWavespeaker;

// Contemporary faction guide waypoints converted with WorldMapArea 615.
Position const AllianceSpot{-7307.35f, 5250.5f, -426.64f, 1.1f};
Position const HordeSpot{-7305.41f, 5250.985f, -426.64f, 1.1f};

bool IsNearTerrace(Player const& player)
{
    return player.IsWithinDist3d(&SecondFocusPosition, 45.f);
}

bool CanPublish(Player& player, Creature const* horse)
{
    if (!horse || horse->GetEntry() != LosingGround::Departure || horse->GetDBTableGUIDLow() != LosingGround::DepartureSpawn ||
        horse->GetMapId() != VashjirBattlemaiden::MapId || !horse->IsAlive() || !horse->InSamePhase(&player) ||
        !NeedsSpeaker(player) || !IsNearTerrace(player))
        return false;

    for (auto const& guid : *player.GetSummonList(EntryFor(player)))
        if (Creature const* existing = player.GetMap()->GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn())
            return false;
    return true;
}
}

struct npc_vashjir_terrace_handoff : ScriptedAI
{
    explicit npc_vashjir_terrace_handoff(Creature* creature) : ScriptedAI(creature) { SetCanSeeEvenInPassiveMode(true); }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who ? who->ToPlayer() : nullptr;
        if (player && TerraceHandoff::CanPublish(*player, me))
            player->CastSpell(me, VashjirTerraceWavespeaker::PostVision, true);
    }
};

struct npc_vashjir_terrace_wavespeaker : ScriptedAI
{
    explicit npc_vashjir_terrace_wavespeaker(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !VashjirTerraceWavespeaker::NeedsSpeaker(*player) || !TerraceHandoff::IsNearTerrace(*player))
        {
            me->DespawnOrUnsummon();
            return;
        }
        me->SetReactState(REACT_PASSIVE);
        me->SetSwim(true);
        me->SetDisableGravity(true);
        me->setActive(true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->IsDespawn())
            return;
        TempSummon* summon = me->ToTempSummon();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        Player* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || !VashjirTerraceWavespeaker::NeedsSpeaker(*player) || !TerraceHandoff::IsNearTerrace(*player))
            me->DespawnOrUnsummon();
    }
};

class spell_vashjir_terrace_handoff : public SpellScript
{
    PrepareSpellScript(spell_vashjir_terrace_handoff);

    void PublishSpeaker()
    {
        using namespace TerraceHandoff;
        Player* player = GetCaster()->ToPlayer();
        Unit* source = GetOriginalTarget();
        if (!player || !CanPublish(*player, source ? source->ToCreature() : nullptr))
            return;

        auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties)
            return;
        auto const& spot = player->GetTeam() == HORDE ? HordeSpot : AllianceSpot;
        player->GetMap()->SummonCreature(EntryFor(*player), spot, properties, 0, player, source->GetGUID(), PostVision, 0, player->GetGUID());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_vashjir_terrace_handoff::PublishSpeaker);
    }
};
