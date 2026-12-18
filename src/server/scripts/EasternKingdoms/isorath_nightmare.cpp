#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>

namespace
{
constexpr uint32 Devoured = 27377, Worldbreaker = 27378;
constexpr uint32 StomachMap = 0, StomachArea = 5664, NightmareMap = 730;
constexpr uint32 Yevaa = 47991, AwakenedYevaa = 48059, Thrall = 48051, Deathwing = 48005;
constexpr uint64 YevaaSpawn = 250646, ThrallSpawn = 189396, AwakenedYevaaSpawn = 19616941;
constexpr uint32 Blood = 47994, NightmareProperties = 3054;
constexpr uint32 StomachPhase = 89206, StomachWard = 89444, StomachDeath = 89458, StomachCredit = 89470;
constexpr uint32 EnterNightmare = 89471, AncestralSpirit = 89474, NightmareBreath = 89518, BreathAftermath = 89519;
constexpr uint32 BreathImpact = 89627, NightmareWard = 89655, NightmareDeath = 89656, NightmareCredit = 89657, WakeUp = 89659;
constexpr uint32 CreditEntry = 48161;
constexpr uint32 CreatureLifetime = 180000;
Position const StomachCamp{-2670.08f, -4991.28f, -128.808f};
Position const NightmareCamp{842.956f, 1047.26f, -7.20094f, 0.863908f};
Position const AwakeningSite{-2738.46f, -5003.31f, -127.314f};
Position const DragonEntrance{928.285f, 826.519f, 52.9494f};

struct Actor
{
    uint32 Entry;
    uint32 SummonSpell;
    Position Site;
    uint32 VictimLine;
};

std::array<Actor, 3> const Allies{{
    {48079, 89612, {850.8f, 1052.0f, -6.5f}, 48377},
    {48076, 89610, {836.573f, 1054.9f, -8.0286f}, 48380},
    {48084, 89611, {850.5f, 1039.2f, -5.3f}, 48382},
}};

bool Active(Player const& player, uint32 quest)
{
    return player.IsAlive() && player.IsInWorld() && !player.IsSpectator() && player.IsActiveQuest(quest) &&
        player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
}

bool Near(Player const& player, uint32 map, Position const& site, float distance)
{
    return player.GetMapId() == map && player.GetExactDist(&site) < distance;
}

bool InStomach(Player const& player)
{
    return player.GetMapId() == StomachMap && player.GetAreaId() == StomachArea;
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = ObjectAccessor::GetCreature(player, guid); actor && actor->IsAlive() &&
            !actor->IsDespawn() && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() &&
            actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return actor;
    return nullptr;
}

TempSummon* PublishActor(Player& player, uint32 quest, uint32 entry, uint32 spell, Position const& site)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(NightmareProperties);
    if (!properties)
        return nullptr;

    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    auto* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
        entry, 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return nullptr;

    player.BindQuestObject(quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetHomePosition(site);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    if (entry != Blood)
    {
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }
    if (entry == Deathwing)
    {
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
    }
    actor->setActive(entry == Thrall || entry == Blood);
    actor->InitStats(CreatureLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

void Speak(Creature& speaker, Player const& player, uint32 broadcast, ChatMsg type = CHAT_MSG_MONSTER_SAY)
{
    CreatureTextEntry line{};
    line.BroadcastTextID = broadcast;
    sCreatureTextMgr->SendText(&speaker, &line, player.GetGUID(), type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

bool CanEnterNightmare(Player const& player)
{
    if (!player.IsAlive() || player.HasPendingTeleport() || !InStomach(player) || !Near(player, StomachMap, StomachCamp, 37.f))
        return false;

    return player.GetQuestStatus(Devoured) == QUEST_STATUS_COMPLETE || (player.GetQuestRewardStatus(Devoured) &&
        !player.GetQuestRewardStatus(Worldbreaker) && player.GetQuestStatus(Worldbreaker) != QUEST_STATUS_COMPLETE);
}

void StartDefenses(Player& player)
{
    if (!Active(player, Devoured) || player.HasPendingTeleport() || !InStomach(player) ||
        !Near(player, StomachMap, StomachCamp, 14.f) || player.HasAura(StomachDeath) || PersonalActor(player, Blood))
        return;

    if (player.CastSpell(&player, StomachWard, true) != SPELL_CAST_OK || !player.HasAura(StomachWard))
        return;

    // Blood of Iso'rath approaches the ritual from the original stomach floor.
    for (Position const& site : {Position(-2680.72f, -5007.44f, -128.699f), Position(-2694.77f, -4979.83f, -128.706f),
        Position(-2695.19f, -5000.48f, -128.081f), Position(-2695.08f, -4987.75f, -128.712f)})
        if (auto* blood = PublishActor(player, Devoured, Blood, 0, site))
            blood->AI()->AttackStart(&player);
}

struct npc_isorath_nightmare_blood : ScriptedAI
{
    explicit npc_isorath_nightmare_blood(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || !me->HasQuestObjectScope())
        {
            if (UpdateVictim())
                DoMeleeAttackIfReady();
            return;
        }

        auto* owner = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID());
        if (!owner || !Active(*owner, Devoured) || !Near(*owner, StomachMap, StomachCamp, 37.f))
        {
            summon->UnSummon();
            return;
        }

        if (!UpdateVictim())
            AttackStart(owner);
        DoMeleeAttackIfReady();
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        auto* player = victim->ToPlayer();
        auto* summon = me->ToTempSummon();
        if (!damage || !player || !summon || summon->GetSummonerGUID() != player->GetGUID() ||
            !me->HasQuestObjectScope() || me->IsQuestObjectExpired() || !Active(*player, Devoured) ||
            !InStomach(*player) || !Near(*player, StomachMap, StomachCamp, 37.f) || !player->HasAura(StomachWard))
            return;

        // A non-absorbed melee blow still matters to a Legion-geared player.
        damage = std::max(damage, uint32(player->CountPctFromMaxHealth(5)));
        if (damage >= player->GetHealth() &&
            (player->HasAura(StomachDeath) || player->CastSpell(player, StomachDeath, true) == SPELL_CAST_OK))
            damage = 0;
    }
};

class spell_isorath_nightmare_breath : public SpellScript
{
    PrepareSpellScript(spell_isorath_nightmare_breath);

    bool Load() override
    {
        auto* dragon = GetCaster()->ToTempSummon();
        return dragon && dragon->GetMapId() == NightmareMap && dragon->GetEntry() == Deathwing &&
            dragon->HasQuestObjectScope() && !dragon->IsQuestObjectExpired();
    }

    void SelectVictim(std::list<WorldObject*>& targets)
    {
        auto* dragon = GetCaster();
        targets.remove_if([dragon](WorldObject const* target)
        {
            auto const* unit = target->ToUnit();
            return !unit || !dragon->CanTargetQuestObject(unit) || !unit->HasAura(NightmareBreath, dragon->GetGUID());
        });
    }

    void PlayOnly(SpellEffIndex effect)
    {
        // The nightmare's impact animates the selected victim. The staged
        // allies and player remain alive for the native fake-death spells.
        PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_isorath_nightmare_breath::SelectVictim, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_isorath_nightmare_breath::SelectVictim, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_isorath_nightmare_breath::PlayOnly, EFFECT_0, SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT);
    }
};

class spell_isorath_nightmare_transition : public SpellScript
{
    PrepareSpellScript(spell_isorath_nightmare_transition);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || player->HasPendingTeleport())
            return SPELL_FAILED_BAD_TARGETS;

        bool allowed = false;
        switch (GetSpellInfo()->Id)
        {
            case StomachCredit:
                allowed = Active(*player, Devoured) && InStomach(*player) && player->HasAura(StomachDeath) && PersonalActor(*player, Blood);
                break;
            case EnterNightmare:
                allowed = CanEnterNightmare(*player);
                break;
            case NightmareCredit:
                allowed = Active(*player, Worldbreaker) && Near(*player, NightmareMap, NightmareCamp, 58.f) &&
                    player->HasAura(NightmareDeath) && PersonalActor(*player, Thrall);
                break;
            case WakeUp:
                allowed = Near(*player, NightmareMap, NightmareCamp, 58.f) && player->IsActiveQuest(Worldbreaker) &&
                    player->GetQuestStatus(Worldbreaker) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(Worldbreaker, CreditEntry) == 1;
                break;
        }
        return allowed ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_isorath_nightmare_transition::Check); }
};

struct npc_isorath_nightmare_thrall : ScriptedAI
{
    explicit npc_isorath_nightmare_thrall(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto* player = viewer ? const_cast<Player*>(viewer->ToPlayer()) : nullptr;
        return me->GetDBTableGUIDLow() != ThrallSpawn || !player || !PersonalActor(*player, Thrall);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        auto* player = who->ToPlayer();
        if (me->GetDBTableGUIDLow() != ThrallSpawn || !player || !Active(*player, Worldbreaker) ||
            !player->GetQuestRewardStatus(Devoured) || player->HasPendingTeleport() ||
            !Near(*player, NightmareMap, NightmareCamp, 18.f) || PersonalActor(*player, Thrall) || _spawnCooldown)
            return;

        _spawnCooldown = 2000;
        if (auto* thrall = PublishActor(*player, Worldbreaker, Thrall, 89607, me->GetPosition()); thrall && thrall->AI())
        {
            thrall->AI()->DoAction(1);
            player->UpdateVisibilityForPlayer();
        }
    }

    void DoAction(int32 action) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || action != 1 || _dragon)
            return;
        auto* owner = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID());
        if (!owner || !Active(*owner, Worldbreaker))
            return;

        if (auto* dragon = PublishActor(*owner, Worldbreaker, Deathwing, 89613, DragonEntrance))
            _dragon = dragon->GetGUID();
        if (!_dragon)
        {
            Finish();
            return;
        }
        for (std::size_t i = 0; i < Allies.size(); ++i)
        {
            auto* ally = PublishActor(*owner, Worldbreaker, Allies[i].Entry, Allies[i].SummonSpell, Allies[i].Site);
            if (!ally)
            {
                Finish();
                return;
            }
            _allies[i] = ally->GetGUID();
        }

        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        if (me->CastSpell(owner, AncestralSpirit, true) == SPELL_CAST_OK)
            owner->SetFullHealth();
        owner->CastSpell(owner, NightmareWard, true);
        Speak(*me, *owner, 48336);
        _delay = 3500;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetDBTableGUIDLow() == ThrallSpawn)
        {
            _spawnCooldown = diff >= _spawnCooldown ? 0 : _spawnCooldown - diff;
            return;
        }
        if (!_dragon || _finished)
            return;

        auto* owner = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        auto* dragon = me->GetMap()->GetCreature(_dragon);
        if (!owner || !dragon || !Near(*owner, NightmareMap, NightmareCamp, 58.f) ||
            !owner->IsActiveQuest(Worldbreaker) || me->IsQuestObjectExpired())
        {
            Finish();
            return;
        }
        if (diff < _delay)
        {
            _delay -= diff;
            return;
        }
        if (_stage > Allies.size())
        {
            Finish();
            return;
        }
        Advance(*owner, *dragon);
    }

private:
    void Advance(Player& owner, Creature& dragon)
    {
        auto* target = _stage < Allies.size() ? static_cast<Unit*>(me->GetMap()->GetCreature(_allies[_stage])) : &owner;
        if (!target || !Active(owner, Worldbreaker))
        {
            Finish();
            return;
        }

        if (!_approaching)
        {
            auto site = target->GetPosition().GetPositionWithOffset(Position(13.f, -5.f, 18.f));
            dragon.GetMotionMaster()->MovePoint(1, site, false);
            _approaching = true;
            _moveRetries = 0;
            _delay = 2500;
            return;
        }
        if (dragon.GetExactDist(target) > 31.f)
        {
            if (++_moveRetries >= 10)
                Finish();
            _delay = 1000;
            return;
        }

        if (!_breathing)
        {
            if (_stage == Allies.size())
                Speak(*me, owner, 48386);
            dragon.SetFacingTo(target);
            if (dragon.CastSpell(target, NightmareBreath, true) != SPELL_CAST_OK)
            {
                Finish();
                return;
            }
            _breathing = true;
            _delay = 1800;
            return;
        }

        if (!target->HasAura(BreathImpact, dragon.GetGUID()))
        {
            Finish();
            return;
        }
        if (_stage == Allies.size())
        {
            if (owner.CastSpell(&owner, NightmareDeath, true) != SPELL_CAST_OK || !owner.HasAura(NightmareDeath))
            {
                Finish();
                return;
            }
            _delay = 15000;
        }
        else
        {
            target->CastSpell(target, BreathAftermath, true);
            target->SetStandState(UNIT_STAND_STATE_DEAD);
            Speak(*me, owner, Allies[_stage].VictimLine);
            if (_stage == 0)
                Speak(*me, owner, 48379, CHAT_MSG_MONSTER_YELL);
            else if (_stage == 1)
                Speak(*me, owner, 48381);
            else
                Speak(*me, owner, 48383);
            _delay = _stage == 0 ? 5000 : 9500;
        }
        target->RemoveAura(NightmareBreath, dragon.GetGUID());
        ++_stage;
        _approaching = false;
        _breathing = false;
    }

    void Finish()
    {
        _finished = true;
        for (auto const& guid : _allies)
            if (auto* actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon();
        if (auto* dragon = me->GetMap()->GetCreature(_dragon))
            dragon->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<ObjectGuid, Allies.size()> _allies;
    ObjectGuid _dragon;
    uint32 _delay = 0, _spawnCooldown = 0;
    std::size_t _stage = 0;
    uint8 _moveRetries = 0;
    bool _approaching = false, _breathing = false, _finished = false;
};

class npc_isorath_yevaa : public CreatureScript
{
public:
    npc_isorath_yevaa() : CreatureScript("npc_isorath_yevaa") { }

    struct YevaaAI : ScriptedAI
    {
        explicit YevaaAI(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            auto* player = who->ToPlayer();
            if (player && me->GetDBTableGUIDLow() == YevaaSpawn)
                StartDefenses(*player);
        }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            auto const* player = viewer ? viewer->ToPlayer() : nullptr;
            if (me->GetDBTableGUIDLow() == AwakenedYevaaSpawn)
                return player && (player->GetQuestStatus(Worldbreaker) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(Worldbreaker));
            return me->GetDBTableGUIDLow() != YevaaSpawn || !player || !player->GetQuestRewardStatus(Worldbreaker);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new YevaaAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->GetDBTableGUIDLow() == YevaaSpawn && player->GetNPCIfCanInteractWith(creature->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) &&
            CanEnterNightmare(*player) && player->CastSpell(player, EnterNightmare, true) == SPELL_CAST_OK)
            return true;
        return false;
    }
};

class isorath_nightmare_player : public PlayerScript
{
public:
    isorath_nightmare_player() : PlayerScript("isorath_nightmare_player") { }

    void OnUpdateZone(Player* player, uint32, uint32 area) override
    {
        if (player->GetMapId() != NightmareMap && player->HasAura(NightmareWard))
            player->RemoveAurasDueToSpell(NightmareWard);
        if (player->GetMapId() == StomachMap && area == StomachArea &&
            (player->GetQuestStatus(Worldbreaker) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(Worldbreaker)))
        {
            if (!player->HasAura(StomachPhase))
                player->AddDelayedEvent(100, [player]
                {
                    // This hook runs before the player's cached area is set.
                    if (!player->IsInWorld() || player->HasPendingTeleport() || !InStomach(*player) || player->HasAura(StomachPhase) ||
                        (player->GetQuestStatus(Worldbreaker) != QUEST_STATUS_COMPLETE && !player->GetQuestRewardStatus(Worldbreaker)))
                        return;
                    if (player->CastSpell(player, StomachPhase, true) == SPELL_CAST_OK && Near(*player, StomachMap, AwakeningSite, 12.f))
                        if (auto* yevaa = player->FindNearestCreature(AwakenedYevaa, 16.f))
                            Speak(*yevaa, *player, 48384);
                });
        }
        else if (player->HasAura(StomachPhase))
            player->RemoveAurasDueToSpell(StomachPhase);
    }

    void OnLogin(Player* player) override
    {
        if (!player->HasPendingTeleport() && Near(*player, NightmareMap, NightmareCamp, 58.f) &&
            player->IsActiveQuest(Worldbreaker) && player->GetQuestStatus(Worldbreaker) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(Worldbreaker, CreditEntry) == 1)
            player->CastSpell(player, WakeUp, true);
    }
};
}

void AddSC_isorath_nightmare()
{
    RegisterCreatureAI(npc_isorath_nightmare_blood);
    RegisterCreatureAI(npc_isorath_nightmare_thrall);
    RegisterSpellScript(spell_isorath_nightmare_breath);
    RegisterSpellScript(spell_isorath_nightmare_transition);
    new npc_isorath_yevaa();
    new isorath_nightmare_player();
}
