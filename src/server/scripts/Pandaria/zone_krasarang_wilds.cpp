#include "ScriptedEscortAI.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "DominationPointSiege.h"
#include "GossipDef.h"
#include "Item.h"
#include "Map.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>
#include <mutex>

enum eArnessSpells
{
    SPELL_GRAPPLING_HOOK    = 125623,
    SPELL_VANISH            = 125632,
    SPELL_VICIOUS_REND        = 125624,
};

enum eArnessEvents
{
    EVENT_GRAPPLING_HOOK        = 1,
    EVENT_VANISH                = 2,
    EVENT_VICIOUS_REND            = 3,
};

class mob_arness_the_scale : public CreatureScript
{
    public:
        mob_arness_the_scale() : CreatureScript("mob_arness_the_scale")
        { 
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_arness_the_scaleAI(creature);
        }

        struct mob_arness_the_scaleAI : public ScriptedAI
        {
            mob_arness_the_scaleAI(Creature* creature) : ScriptedAI(creature)
            {
            }

            EventMap events;

            void Reset()
            {
                events.Reset();
                
                events.RescheduleEvent(EVENT_GRAPPLING_HOOK,  40000);
                events.RescheduleEvent(EVENT_VANISH,            20000);
                events.RescheduleEvent(EVENT_VICIOUS_REND,    15000);
            }

            void JustDied(Unit* /*killer*/)
            {
            }

            void UpdateAI(uint32 diff)
            {
                if (!UpdateVictim())
                    return;
                
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                events.Update(diff);
                

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_GRAPPLING_HOOK:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_GRAPPLING_HOOK, false);
                            events.RescheduleEvent(EVENT_GRAPPLING_HOOK,      10000);
                            break;
                        case EVENT_VANISH:
                            me->CastSpell(me, SPELL_VANISH, false);
                            events.RescheduleEvent(EVENT_VANISH, 20000);
                            break;
                        case EVENT_VICIOUS_REND:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_VICIOUS_REND, false);
                            events.RescheduleEvent(EVENT_VICIOUS_REND, 15000);
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }
        };
};

namespace
{
using namespace DominationPointSiege;

struct SiegePlayback
{
    Operation const* Action;
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    uint64 Sequence;
    uint8 Events = 0;
    bool MinimumPlayback = false;
    bool CanCredit = false;
};

std::mutex SiegePlaybacksMutex;
std::unordered_map<ObjectGuid, SiegePlayback> SiegePlaybacks;
uint64 SiegeSequence = 0;

bool NeedsScout(Player const& player, Operation const& operation, float range)
{
    if (!player.IsAlive() || player.GetTeam() != ALLIANCE || player.GetMapId() != DominationPointSiege::Map || player.GetZoneId() != Zone ||
        player.GetQuestStatus(DominationPointSiege::Quest) != QUEST_STATUS_INCOMPLETE ||
        player.FindQuestSlot(DominationPointSiege::Quest) >= MAX_QUEST_LOG_SIZE ||
        player.GetQuestObjectiveData(DominationPointSiege::Quest, operation.Scout))
        return false;

    Creature* scout = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(DominationPointSiege::Map, operation.Scout, operation.Spawn));
    return scout && scout->IsAlive() && player.InSamePhase(scout) && player.IsWithinDistInMap(scout, range) && player.IsWithinLOSInMap(scout);
}

void EndSiegePlayback(Player& player)
{
    uint32 scene = 0;
    {
        std::lock_guard guard(SiegePlaybacksMutex);
        if (auto playback = SiegePlaybacks.find(player.GetGUID()); playback != SiegePlaybacks.end())
        {
            scene = playback->second.Action->Scene;
            SiegePlaybacks.erase(playback);
        }
    }
    if (scene)
        player.SendSpellScene(scene, nullptr, false, nullptr);
}

class npc_krasarang_siege_scout : public CreatureScript
{
public:
    npc_krasarang_siege_scout() : CreatureScript("npc_krasarang_siege_scout") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void OnSpellClick(Unit* clicker) override
        {
            Player* player = clicker ? clicker->ToPlayer() : nullptr;
            auto operation = std::find_if(Operations.begin(), Operations.end(), [this](Operation const& action)
            {
                return action.Scout == me->GetEntry() && action.Spawn == me->GetDBTableGUIDLow();
            });
            if (!player || operation == Operations.end() || !NeedsScout(*player, *operation, INTERACTION_DISTANCE) ||
                !sSpellMgr->GetSpellScene(operation->Scene))
                return;

            {
                std::lock_guard guard(SiegePlaybacksMutex);
                auto previous = SiegePlaybacks.find(player->GetGUID());
                if (previous != SiegePlaybacks.end() && !previous->second.Receipt->load() && NeedsScout(*player, *previous->second.Action, 65.0f))
                    return;
            }
            EndSiegePlayback(*player);

            auto receipt = player->GetQuestCancellationReceipt(DominationPointSiege::Quest);
            if (!receipt || receipt->load())
                return;

            uint64 sequence;
            {
                std::lock_guard guard(SiegePlaybacksMutex);
                sequence = ++SiegeSequence;
                SiegePlaybacks.emplace(player->GetGUID(), SiegePlayback{&*operation, std::move(receipt), sequence});
            }
            Position pos = me->GetPosition();
            player->SendSpellScene(operation->Scene, nullptr, true, &pos);

            // Every original package plays the opening scout upload before the result.
            player->AddDelayedEvent(10000, [player, sequence]()
            {
                std::lock_guard guard(SiegePlaybacksMutex);
                if (auto active = SiegePlaybacks.find(player->GetGUID()); active != SiegePlaybacks.end() && active->second.Sequence == sequence)
                    active->second.MinimumPlayback = true;
            });
            player->AddDelayedEvent(120000, [player, sequence]()
            {
                {
                    std::lock_guard guard(SiegePlaybacksMutex);
                    auto active = SiegePlaybacks.find(player->GetGUID());
                    if (active == SiegePlaybacks.end() || active->second.Sequence != sequence)
                        return;
                }
                EndSiegePlayback(*player);
            });
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class scene_krasarang_siege_scout : public SceneTriggerScript
{
public:
    scene_krasarang_siege_scout() : SceneTriggerScript("scene_krasarang_siege_scout") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        static constexpr std::array<char const*, 2> Demolishers{"demolisher1 - destroy", "demolisher2 - destroy"};
        static constexpr std::array<char const*, 5> Wolves{"wolf1", "wolf2", "wolf3", "wolf4", "wolf5"};
        uint32 spell = 0;
        {
            std::lock_guard guard(SiegePlaybacksMutex);
            auto active = SiegePlaybacks.find(player->GetGUID());
            if (active == SiegePlaybacks.end())
                return true;
            SiegePlayback& playback = active->second;
            Operation const& operation = *playback.Action;
            if (operation.Scene != uint32(scene->MiscValue))
                return true;
            if (event == "cancel" || playback.Receipt->load() || !NeedsScout(*player, operation, 65.0f))
            {
                SiegePlaybacks.erase(active);
                return true;
            }

            if (event == "complete" && player->HasSceneStatus(operation.Scene, SCENE_COMPLETE))
            {
                if (!playback.MinimumPlayback || playback.Events != operation.Events || playback.CanCredit)
                {
                    SiegePlaybacks.erase(active);
                    return true;
                }
                playback.CanCredit = true;
                spell = operation.CreditSpell;
            }
            else if (playback.Events < operation.Events)
            {
                char const* expected = operation.Events == Demolishers.size() ? Demolishers[playback.Events] : Wolves[playback.Events];
                if (event == expected)
                    ++playback.Events;
            }
        }

        if (spell)
        {
            player->CastSpell(player, spell, true);
            player->RemoveAurasDueToSpell(spell);
            std::lock_guard guard(SiegePlaybacksMutex);
            SiegePlaybacks.erase(player->GetGUID());
        }
        return true;
    }
};

class spell_krasarang_siege_scout_credit : public SpellScript
{
    PrepareSpellScript(spell_krasarang_siege_scout_credit);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_BAD_TARGETS;

        std::lock_guard guard(SiegePlaybacksMutex);
        auto active = SiegePlaybacks.find(player->GetGUID());
        return active != SiegePlaybacks.end() && active->second.CanCredit && !active->second.Receipt->load() &&
            active->second.Action->CreditSpell == GetSpellInfo()->Id && NeedsScout(*player, *active->second.Action, 65.0f) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    // The completed original client package has already played for this attempt.
    void SkipReplay(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_siege_scout_credit::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_siege_scout_credit::SkipReplay, EFFECT_0, SPELL_EFFECT_ACTIVATE_SCENE3);
    }
};

class krasarang_siege_playback : public PlayerScript
{
public:
    krasarang_siege_playback() : PlayerScript("krasarang_siege_playback") { }

    void OnMapChanged(Player* player) override { EndSiegePlayback(*player); }
    void OnLogout(Player* player) override { EndSiegePlayback(*player); }
};

class spell_krasarang_bug_off_sprayer : public SpellScript
{
    PrepareSpellScript(spell_krasarang_bug_off_sprayer);

    static constexpr uint32 Quest = 32236;
    static constexpr uint32 Sprayer = 93026;
    static constexpr uint32 Dig = 6371;
    static constexpr uint32 Spider = 67759;
    static constexpr uint32 SprayCredit = 67641;
    static constexpr uint32 Shard = 68653;
    static constexpr uint32 SummonShard = 135226;
    static constexpr std::size_t ShardCount = 3;

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({SummonShard}); }

    SpellCastResult CheckCast()
    {
        Player const* player = GetCaster()->ToPlayer();
        Item const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != Sprayer || item->GetOwnerGUID() != player->GetGUID() ||
            !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->GetTeam() != HORDE ||
            player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || player->FindQuestSlot(Quest) >= MAX_QUEST_LOG_SIZE)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        if (player->GetMapId() != 870 || player->GetAreaId() != Dig)
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Spray(SpellEffIndex)
    {
        if (CheckCast() != SPELL_CAST_OK)
            return;

        auto* player = GetCaster()->ToPlayer();
        auto* spider = GetHitCreature();
        if (!spider || spider->GetEntry() != Spider || spider->GetAreaId() != Dig || !spider->GetDBTableGUIDLow() ||
            !spider->IsAlive() || spider->IsDespawn() || !player->canSeeOrDetect(spider) ||
            !player->IsWithinLOSInMap(spider) || !player->IsWithinDistInMap(spider, GetSpellInfo()->GetMaxRange()))
            return;

        GuidList const previous = *spider->GetSummonList(Shard);
        for (std::size_t slot = 0; slot < ShardCount; ++slot)
            spider->CastSpell(spider->GetPosition(), SummonShard, true);

        std::vector<TempSummon*> shards;
        for (ObjectGuid const& guid : *spider->GetSummonList(Shard))
            if (std::find(previous.begin(), previous.end(), guid) == previous.end())
                if (auto* creature = spider->GetMap()->GetCreature(guid); creature && creature->IsAlive() && creature->IsInWorld())
                    if (auto* shard = creature->ToTempSummon(); shard && shard->GetSummonerGUID() == spider->GetGUID())
                        shards.push_back(shard);

        if (shards.size() != ShardCount)
        {
            for (auto* shard : shards)
                shard->DespawnOrUnsummon();
            TC_LOG_ERROR("scripts", "Bug Off: spell %u published %zu of %zu Shale Shards for spider %u",
                SummonShard, shards.size(), ShardCount, spider->GetDBTableGUIDLow());
            return;
        }

        for (auto* shard : shards)
            if (shard->AI())
                shard->AI()->AttackStart(player);

        // The visible spider is not the credit entry on the quest objective.
        player->KilledMonsterCredit(SprayCredit);
        spider->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_bug_off_sprayer::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_bug_off_sprayer::Spray, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

namespace
{
namespace Korja
{
constexpr uint32 MapId = 870, Area = 6015;
constexpr uint32 AllianceQuest = 30359, HordeQuest = 30174;
constexpr uint32 Lyalia = 58833, Kor = 58205, Vaeldrin = 58894, Dezco = 58666, Kang = 58668;
constexpr uint32 Brojai = 58380, SummonBrojai = 110553, BrojaiProperties = 2841;
constexpr uint32 Guardian = 58645, Stone = 111241, Revive = 111242;
constexpr uint32 SceneProperties = 719, Lifetime = 300000;
constexpr uint64 LyaliaSpawn = 14620016, KorSpawn = 14620017;
Position const BossSite{-1637.f, 1842.f, -2.40f, 0.f};
std::array<Position, 5> const Places{{
    {-1625.f,1844.f,-2.548f,3.14f}, {-1625.f,1840.f,-2.51f,3.14f},
    {-1621.f,1846.f,-2.569f,3.14f}, {-1621.f,1838.f,-2.752f,3.14f},
    {-1621.f,1842.f,-2.615f,3.14f}
}};
std::array<uint32, Places.size()> constexpr Actors{{Lyalia,Kor,Vaeldrin,Dezco,Kang}};
std::array<uint64, 4> constexpr Statues{{204446,204468,204450,204457}};

uint32 Route(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
}

bool Eligible(Player const& player)
{
    return player.IsAlive() && player.IsInWorld() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetAreaId() == Area &&
        player.GetQuestStatus(Route(player)) == QUEST_STATUS_INCOMPLETE;
}

Player* Owner(Creature const& actor)
{
    auto summon = actor.ToTempSummon();
    return summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
}

Creature* FindBoss(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Brojai))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->IsAlive() &&
            !actor->IsDespawn() && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && Owner(*actor) == &player)
            return actor;
    return nullptr;
}

TempSummon* Publish(Player& player, uint32 entry, Position const& position, uint32 propertiesId, uint32 spell = 0)
{
    auto properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    ::Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
        player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    actor->SetHomePosition(position);
    player.BindQuestObject(Route(player), actor.get());
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    if (entry == Brojai)
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

void Speak(Creature& speaker, Player const& player, uint32 text, ChatMsg type = CHAT_MSG_MONSTER_SAY)
{
    if (!sBroadcastTextStore.LookupEntry(text))
        return;
    CreatureTextEntry message{};
    message.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&speaker, &message, player.GetGUID(), type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}
}

struct npc_krasarang_korja_brojai : ScriptedAI
{
    explicit npc_krasarang_korja_brojai(Creature* actor) : ScriptedAI(actor) { }

    void SetGUID(ObjectGuid const& guid, int32 role) override
    {
        if (role >= 0 && std::size_t(role) < _actors.size())
            _actors[role] = guid;
    }

    ObjectGuid GetGUID(int32) override { return _wakingGuardian; }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto owner = Korja::Owner(*me);
        if (!_fighting || !owner || !Korja::Eligible(*owner) || me->IsQuestObjectExpired())
            damage = 0;
        else if (!attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
            damage = attacker && attacker->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock()
                ? std::min<uint64>(damage, me->GetHealth() - 1) : 0;
    }

    void EnterEvadeMode() override
    {
        if (_fighting)
            Stop();
    }

    void UpdateAI(uint32 diff) override
    {
        auto owner = Korja::Owner(*me);
        if (!owner || !Korja::Eligible(*owner) || me->IsQuestObjectExpired() || !me->IsWithinDistInMap(owner, 55.f))
        {
            Stop();
            return;
        }
        if (!_fighting)
        {
            if (diff < _timer)
            {
                _timer -= diff;
                return;
            }
            if (!_announced)
            {
                _announced = true;
                _timer = 1800;
                Korja::Speak(*me, *owner, 57437);
                return;
            }
            BeginFight(*owner);
            return;
        }
        if (!UpdateVictim())
            return;
        if (_timer > diff)
            _timer -= diff;
        else if (!me->HasUnitState(UNIT_STATE_CASTING))
        {
            if (_wakingGuardian)
                ConfirmGuardian();
            else
                WakeGuardian(*owner);
        }
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit*) override
    {
        auto owner = Korja::Owner(*me);
        if (owner && _fighting)
        {
            auto vaeldrin = me->GetMap()->GetCreature(_actors[2]);
            auto dezco = me->GetMap()->GetCreature(_actors[3]);
            if (vaeldrin && dezco)
            {
                vaeldrin->CombatStop(true);
                dezco->CombatStop(true);
                vaeldrin->SetFacingToObject(dezco);
                dezco->SetFacingToObject(vaeldrin);
                Korja::Speak(*vaeldrin, *owner, 58095);
                Korja::Speak(*dezco, *owner, 58097);
                bool const alliance = owner->GetTeam() == ALLIANCE;
                Creature* mourner = alliance ? vaeldrin : dezco;
                if (auto captive = me->GetMap()->GetCreature(_actors[alliance ? 0 : 1]))
                    mourner->SetFacingToObject(captive);
                mourner->SetStandState(UNIT_STAND_STATE_KNEEL);
                Korja::Speak(*mourner, *owner, alliance ? 57631 : 57500);
                Korja::Speak(*mourner, *owner, alliance ? 57632 : 57501);
            }
        }
        RemoveActors(7000);
        me->DespawnOrUnsummon(7000);
    }

private:
    void BeginFight(Player& owner)
    {
        for (std::size_t role = 0; role < _actors.size(); ++role)
        {
            auto actor = me->GetMap()->GetCreature(_actors[role]);
            if (!actor)
            {
                Stop();
                return;
            }
            if (role < 2)
                actor->SetStandState(UNIT_STAND_STATE_DEAD);
            else if (role < 4)
                Korja::Speak(*actor, owner, role == 2 ? 57635 : 57440, CHAT_MSG_MONSTER_YELL);
        }
        _fighting = true;
        _timer = 8000;
        me->setFaction(14);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(&owner);
        if (owner.GetTeam() == HORDE)
            for (std::size_t role = 2; role < _actors.size(); ++role)
                if (auto actor = me->GetMap()->GetCreature(_actors[role]); actor && actor->IsAIEnabled)
                    actor->AI()->AttackStart(me);
    }

    void WakeGuardian(Player& owner)
    {
        _timer = 12000;
        if (_nextStatue == Korja::Statues.size())
            return;
        auto marker = sObjectMgr->GetCreatureData(Korja::Statues[_nextStatue]);
        if (!marker)
            return;
        auto guardian = Korja::Publish(owner, Korja::Guardian, {marker->posX,marker->posY,marker->posZ,marker->orientation},
            Korja::SceneProperties);
        if (!guardian)
            return;
        _wakingGuardian = guardian->GetGUID();
        _timer = 2500;
        if (++_wakeAttempts == 1)
        {
            Korja::Speak(*me, owner, 57436, CHAT_MSG_MONSTER_EMOTE);
            Korja::Speak(*me, owner, 57435, CHAT_MSG_MONSTER_YELL);
        }
        me->CastSpell(guardian, Korja::Revive, false);
    }

    void ConfirmGuardian()
    {
        auto guardian = me->GetMap()->GetCreature(_wakingGuardian);
        bool const awakened = guardian && !guardian->HasAura(Korja::Stone);
        if (awakened)
            _guardians[_nextStatue] = _wakingGuardian;
        else if (guardian)
            guardian->DespawnOrUnsummon();
        _wakingGuardian.Clear();
        if (awakened || _wakeAttempts == 3)
        {
            ++_nextStatue;
            _wakeAttempts = 0;
            _timer = 9500;
        }
        else
            _timer = 500;
    }

    void RemoveActors(uint32 delay)
    {
        if (auto guardian = me->GetMap()->GetCreature(_wakingGuardian))
            guardian->DespawnOrUnsummon();
        for (auto const& guid : _actors)
            if (auto actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon(delay);
        for (auto const& guid : _guardians)
            if (auto actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon();
    }

    void Stop()
    {
        RemoveActors(0);
        me->DespawnOrUnsummon();
    }

    std::array<ObjectGuid, Korja::Actors.size()> _actors;
    std::array<ObjectGuid, Korja::Statues.size()> _guardians;
    ObjectGuid _wakingGuardian;
    std::size_t _nextStatue = 0;
    uint8 _wakeAttempts = 0;
    uint32 _timer = 400;
    bool _announced = false;
    bool _fighting = false;
};

struct npc_krasarang_korja_captive : ScriptedAI
{
    explicit npc_krasarang_korja_captive(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override { me->SetStandState(UNIT_STAND_STATE_KNEEL); }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (me->ToTempSummon() || !seer)
            return ScriptedAI::CanBeVisibleFor(seer);
        auto unit = seer->ToUnit();
        auto player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && Korja::Eligible(*player) && !Korja::FindBoss(*player) && ScriptedAI::CanBeVisibleFor(seer);
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        if (menuId != me->GetEntry() || option != 0 || menu.GetMenuId() != menuId || !menu.GetItem(option) || !CanStart(*player))
            return;
        std::array<TempSummon*, Korja::Actors.size()> actors{};
        for (std::size_t role = 0; role < actors.size(); ++role)
        {
            actors[role] = Korja::Publish(*player, Korja::Actors[role], Korja::Places[role], Korja::SceneProperties);
            if (!actors[role])
                break;
            if (role < 2)
                actors[role]->SetStandState(UNIT_STAND_STATE_KNEEL);
        }
        auto boss = actors.back() ? Korja::Publish(*player, Korja::Brojai, Korja::BossSite, Korja::BrojaiProperties, Korja::SummonBrojai) : nullptr;
        if (!boss || !boss->IsAIEnabled)
        {
            for (auto actor : actors)
                if (actor)
                    actor->UnSummon();
            if (boss)
                boss->UnSummon();
            return;
        }
        for (std::size_t role = 0; role < actors.size(); ++role)
            boss->AI()->SetGUID(actors[role]->GetGUID(), role);
        player->PlayerTalkClass->SendCloseGossip();
        player->UpdateVisibilityForPlayer();
    }

private:
    bool CanStart(Player& player) const
    {
        uint64 const expected = player.GetTeam() == ALLIANCE ? Korja::LyaliaSpawn : Korja::KorSpawn;
        return Korja::Eligible(player) && me->GetDBTableGUIDLow() == expected && !Korja::FindBoss(player) &&
            player.canSeeOrDetect(me) && player.IsWithinDistInMap(me, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me);
    }
};

class spell_krasarang_korja_revive_guardian : public SpellScript
{
    PrepareSpellScript(spell_krasarang_korja_revive_guardian);

    void SelectGuardian(WorldObject*& target)
    {
        auto boss = GetCaster()->ToCreature();
        if (!boss || boss->GetEntry() != Korja::Brojai || !boss->HasQuestObjectScope() || boss->IsQuestObjectExpired() || !boss->IsAIEnabled)
            return;
        auto guardian = ObjectAccessor::GetCreature(*boss, boss->AI()->GetGUID());
        target = guardian && guardian->GetEntry() == Korja::Guardian &&
            boss->GetQuestObjectScope().lock() == guardian->GetQuestObjectScope().lock() ? guardian : nullptr;
    }

    void Awaken()
    {
        auto guardian = GetHitCreature();
        auto boss = GetCaster()->ToCreature();
        auto owner = boss ? Korja::Owner(*boss) : nullptr;
        if (!owner || !Korja::Eligible(*owner) || !guardian || guardian->GetEntry() != Korja::Guardian ||
            !boss->IsAIEnabled || boss->AI()->GetGUID() != guardian->GetGUID() ||
            !guardian->HasQuestObjectScope() || guardian->IsQuestObjectExpired() ||
            guardian->GetQuestObjectScope().lock() != boss->GetQuestObjectScope().lock())
            return;
        guardian->RemoveAurasDueToSpell(Korja::Stone);
        guardian->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED | UNIT_FLAG_IMMUNE_TO_PC);
        guardian->SetReactState(REACT_AGGRESSIVE);
        if (guardian->IsAIEnabled)
            guardian->AI()->AttackStart(owner);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_krasarang_korja_revive_guardian::SelectGuardian, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_krasarang_korja_revive_guardian::SelectGuardian, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        AfterHit += SpellHitFn(spell_krasarang_korja_revive_guardian::Awaken);
    }
};
}

void AddSC_krasarang_wilds()
{
    new mob_arness_the_scale();
    new npc_krasarang_siege_scout();
    new scene_krasarang_siege_scout();
    RegisterSpellScript(spell_krasarang_siege_scout_credit);
    RegisterSpellScript(spell_krasarang_bug_off_sprayer);
    new krasarang_siege_playback();
    RegisterCreatureAI(npc_krasarang_korja_brojai);
    RegisterCreatureAI(npc_krasarang_korja_captive);
    RegisterSpellScript(spell_krasarang_korja_revive_guardian);
}
