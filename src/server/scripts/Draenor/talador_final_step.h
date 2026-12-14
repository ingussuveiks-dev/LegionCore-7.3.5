#ifndef LEGIONCORE_TALADOR_FINAL_STEP_H
#define LEGIONCORE_TALADOR_FINAL_STEP_H

namespace TaladorFinalStep
{
constexpr uint32 MapId = 1116;
constexpr uint32 QuestId = 34890;
constexpr uint32 Scroll = 112542;
constexpr uint32 ScrollSpell = 164202;
constexpr uint32 Morkurk = 80335;
constexpr uint64 MorkurkSpawn = 378813;
constexpr uint32 Companion = 80389;
constexpr uint32 SummonCompanion = 162328;
constexpr uint32 CompanionAura = 162326;
constexpr uint32 CompanionRequest = 162329;
constexpr uint32 ShieldCaster = 81434;
constexpr uint32 Shield = 162625;
constexpr uint32 ArrivalSpeaker = 81507;
constexpr uint32 ShieldSpeaker = 81505;

struct Reinforcement
{
    uint32 Entry;
    Position Location;
    uint32 CombatSpell;
};

// Hellscream quest-run spawns 58408–58418, including the shield emitter.
Reinforcement const Reinforcements[] =
{
    {81503, {1170.01f, 1994.32f, 356.691f, 1.19017f}, 15536},
    {81500, {1181.26f, 1991.61f, 356.682f, 1.59245f}, 15536},
    {81507, {1178.24f, 1993.77f, 356.69f, 1.55092f}, 158600},
    {81504, {1167.29f, 1996.4f, 356.691f, 1.10081f}, 15536},
    {81505, {1169.15f, 1996.77f, 356.691f, 1.4315f}, 158600},
    {81511, {1179.36f, 1992.04f, 356.684f, 1.59613f}, 38556},
    {81508, {1180.22f, 1993.94f, 356.689f, 1.5907f}, 158600},
    {81509, {1187.94f, 2001.01f, 356.691f, 2.02273f}, 158600},
    {81512, {1189.77f, 1999.93f, 356.691f, 2.1069f}, 38556},
    {81513, {1184.44f, 1947.66f, 351.912f, 1.66514f}, 164207},
    {ShieldCaster, {1170.92f, 1996.84f, 356.691f, 0.0f}, 0},
};

bool HasAttempt(Player const& player)
{
    return player.GetTeam() == HORDE && player.GetMapId() == MapId && player.IsActiveQuest(QuestId) &&
        (player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE || player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE);
}

Creature* GetMorkurk(WorldObject const& actor)
{
    auto* boss = actor.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Morkurk, MorkurkSpawn));
    return boss && boss->IsAlive() && boss->IsInWorld() && boss->InSamePhase(&actor) ? boss : nullptr;
}

Creature* FindOwned(Player& player, uint32 entry, uint32 spell)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
            !creature->IsDespawn() && !creature->IsQuestObjectExpired() && creature->ToTempSummon() &&
            creature->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
            creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell)
            return creature;
    return nullptr;
}

bool CanRead(Player& player)
{
    if (!HasAttempt(player) || !player.IsAlive() || player.IsSpectator() || player.HasPendingTeleport() ||
        player.GetQuestObjectiveData(QuestId, Morkurk) || FindOwned(player, ArrivalSpeaker, ScrollSpell))
        return false;
    auto* boss = GetMorkurk(player);
    return boss && boss->IsWithinDistInMap(&player, 48.0f) &&
        std::abs(player.GetPositionZ() - boss->GetPositionZ()) < 11.0f;
}

void SummonKrelas(Player& player)
{
    if (!HasAttempt(player) || !player.IsAlive() || player.HasPendingTeleport() ||
        FindOwned(player, Companion, SummonCompanion))
        return;
    if (player.HasAura(CompanionAura))
        player.RemoveAurasDueToSpell(CompanionAura);
    player.CastSpell(&player, CompanionRequest, true);
}

class spell_talador_final_krelas : public SpellScript
{
    PrepareSpellScript(spell_talador_final_krelas);

    void Apply(SpellEffIndex index)
    {
        auto* player = GetHitUnit() ? GetHitUnit()->ToPlayer() : nullptr;
        if (!player || player != GetCaster() || !HasAttempt(*player))
            return;
        PreventHitDefaultEffect(index);
        player->CastSpell(player, CompanionAura, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_talador_final_krelas::Apply, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_talador_final_krelas_summon : public SpellScript
{
    PrepareSpellScript(spell_talador_final_krelas_summon);

    void Summon(SpellEffIndex index)
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !HasAttempt(*player))
            return;
        PreventHitDefaultEffect(index);
        if (!player->HasAura(CompanionAura) || FindOwned(*player, Companion, SummonCompanion))
            return;
        auto const* native = GetSpellInfo()->GetEffect(index);
        auto const* properties = sSummonPropertiesStore.LookupEntry(native->MiscValueB);
        if (!properties || properties->ID != 3525 || uint32(native->MiscValue) != Companion)
            return;
        auto const* destination = GetHitDest();
        Position const position = destination ? static_cast<Position>(*destination) : player->GetNearPosition(1.0f, 3.141593f);
        if (auto* krelas = player->GetMap()->SummonCreature(Companion, position, properties, 180000, player,
            player->GetGUID(), SummonCompanion, 0, player->GetGUID()))
        {
            player->BindQuestObject(QuestId, krelas, false);
            krelas->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_talador_final_krelas_summon::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_talador_final_scroll : public SpellScript
{
    PrepareSpellScript(spell_talador_final_scroll);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        return player && GetCastItem() && GetCastItem()->GetEntry() == Scroll && CanRead(*player) ?
            SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
    }

    void Arrive(SpellEffIndex index)
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* effect = GetSpellInfo()->GetEffect(index);
        auto const* properties = sSummonPropertiesStore.LookupEntry(64);
        if (!player || effect->MiscValue != 40876 || !properties || Check() != SPELL_CAST_OK)
            return;

        std::array<TempSummon*, std::size(Reinforcements)> roster{};
        for (size_t i = 0; i < roster.size(); ++i)
        {
            auto const& reinforcement = Reinforcements[i];
            roster[i] = player->GetMap()->SummonCreature(reinforcement.Entry, reinforcement.Location, properties, 180000,
                player, player->GetGUID(), ScrollSpell, 0, player->GetGUID());
            if (!roster[i])
            {
                for (auto* ally : roster)
                    if (ally)
                        ally->UnSummon();
                TC_LOG_WARN("scripts", "The Final Step: event 40876 could not publish reinforcement %u", reinforcement.Entry);
                return;
            }
            player->BindQuestObject(QuestId, roster[i], false);
            roster[i]->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        }

        SummonKrelas(*player);
        if (auto* speaker = FindOwned(*player, ArrivalSpeaker, ScrollSpell))
            speaker->MonsterYell(84321, LANG_UNIVERSAL, player->GetGUID());
        if (auto* shield = FindOwned(*player, ShieldCaster, ScrollSpell))
            if (shield->CastSpell(shield, Shield, true) == SPELL_CAST_OK)
                if (auto* speaker = FindOwned(*player, ShieldSpeaker, ScrollSpell))
                    speaker->MonsterYell(83506, LANG_UNIVERSAL, player->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_talador_final_scroll::Check);
        OnEffectHit += SpellEffectFn(spell_talador_final_scroll::Arrive, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

struct npc_talador_final_ally : ScriptedAI
{
    explicit npc_talador_final_ally(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32 diff) override
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (!owner || !HasAttempt(*owner) || me->IsQuestObjectExpired())
            return;
        if (_reaction > diff)
        {
            _reaction -= diff;
            return;
        }

        auto* boss = GetMorkurk(*owner);
        bool const companion = me->GetEntry() == Companion;
        if (!boss || !boss->isInCombat() || !boss->IsWithinDistInMap(owner, 55.0f) || !owner->IsAlive())
        {
            if (companion && !me->isInCombat() && me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(owner, 2.0f, float(PET_FOLLOW_ANGLE));
            _reaction = 750;
            return;
        }

        if (!me->getVictim())
            AttackStart(boss);
        auto const* data = std::find_if(std::begin(Reinforcements), std::end(Reinforcements), [this](Reinforcement const& ally)
        { return ally.Entry == me->GetEntry(); });
        uint32 const spell = companion ? 162105 : data != std::end(Reinforcements) ? data->CombatSpell : 0;
        if (spell && me->IsWithinDistInMap(boss, 30.0f) && !me->HasUnitState(UNIT_STATE_CASTING))
            me->CastSpell(boss, spell, false);
        if (me->getVictim())
            DoMeleeAttackIfReady();
        _reaction = 3000;
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        if (victim && victim->GetEntry() == Morkurk && damage >= victim->GetHealth(me))
            damage = victim->GetHealth(me) > 1 ? victim->GetHealth(me) - 1 : 0;
    }

private:
    uint32 _reaction = 0;
};

struct npc_talador_final_morkurk : SmartAI
{
    explicit npc_talador_final_morkurk(Creature* actor) : SmartAI(actor) { }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (me->GetMapId() != MapId || me->GetDBTableGUIDLow() != MorkurkSpawn || !killer)
            return;
        auto* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player)
            return;

        auto finish = [&](Player& member)
        {
            if (!HasAttempt(member) || !member.InSamePhase(me) || !member.IsAtGroupRewardDistance(me))
                return;
            if (auto* krelas = FindOwned(member, Companion, SummonCompanion))
                krelas->MonsterSay(82825, LANG_UNIVERSAL, member.GetGUID());
            for (auto const& slot : Reinforcements)
                if (auto* ally = FindOwned(member, slot.Entry, ScrollSpell))
                    ally->DespawnOrUnsummon(8000);
        };
        finish(*player);
        if (auto* group = player->GetGroup())
            group->BroadcastWorker([&](Player* member)
            {
                if (member && member != player)
                    finish(*member);
            });
    }
};

class npc_talador_final_krelas_offer : public CreatureScript
{
public:
    npc_talador_final_krelas_offer() : CreatureScript("npc_talador_final_krelas_offer") { }

    bool OnQuestAccept(Player* player, Creature* actor, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestId && actor->GetMapId() == MapId && actor->GetDBTableGUIDLow() == 377211)
            SummonKrelas(*player);
        return false;
    }

};

class player_talador_final_krelas : public PlayerScript
{
public:
    player_talador_final_krelas() : PlayerScript("player_talador_final_krelas") { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestId)
            player->RemoveAurasDueToSpell(CompanionAura);
    }
};
}

void AddSC_talador_final_step()
{
    using namespace TaladorFinalStep;
    RegisterCreatureAI(npc_talador_final_ally);
    RegisterCreatureAI(npc_talador_final_morkurk);
    RegisterSpellScript(spell_talador_final_scroll);
    RegisterSpellScript(spell_talador_final_krelas);
    RegisterSpellScript(spell_talador_final_krelas_summon);
    new npc_talador_final_krelas_offer();
    new player_talador_final_krelas();
}

#endif
