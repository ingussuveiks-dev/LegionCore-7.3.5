#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 CatchingHisEye = 33062;
constexpr uint32 DraenorMap = 1116;
constexpr uint32 AllSeeingEye = 72783;
constexpr uint32 OutpostCordana = 72789;
constexpr uint32 CaveCordana = 72806;
constexpr uint32 WardenChain = 148719;
constexpr uint32 CapturedChains = 146234;
constexpr uint64 EyeSpawn = 308102;
constexpr float CombatRange = 35.0f;
Position const CaveApproach{ 1908.3177f, 736.2656f, 55.9351f };

bool IsCaptor(Player const* player, Creature const* eye)
{
    return player && player->IsInWorld() && player->IsAlive() && !player->isGameMaster() &&
        player->GetMap() == eye->GetMap() && player->canSeeOrDetect(eye) &&
        player->IsWithinDistInMap(eye, CombatRange) && player->IsWithinLOSInMap(eye) &&
        player->GetQuestStatus(CatchingHisEye) == QUEST_STATUS_INCOMPLETE;
}

TempSummon* SummonCordana(Player& owner, Creature& anchor, uint32 entry, uint32 lifetime)
{
    auto properties = entry == OutpostCordana ? sSummonPropertiesStore.LookupEntry(2993) : nullptr;
    if (entry == OutpostCordana && !properties)
        return nullptr;

    Position position = anchor.GetNearPosition(3.0f, float(M_PI_2));
    position.SetOrientation(position.GetAngle(&anchor));
    auto summon = std::make_unique<TempSummon>(properties, &owner, false);
    auto map = anchor.GetMap();
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
            anchor.GetPhaseMask(), entry, 0, owner.GetTeam(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    summon->SetPhaseId(anchor.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
    owner.BindQuestObject(CatchingHisEye, summon.get(), entry == OutpostCordana);
    if (entry == OutpostCordana)
        summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, 146048);
    summon->SetReactState(REACT_PASSIVE);
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    summon->InitStats(lifetime);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
}

class npc_starfall_khadgar : public CreatureScript
{
public:
    npc_starfall_khadgar() : CreatureScript("npc_starfall_khadgar") { }

    bool OnQuestAccept(Player* player, Creature* khadgar, Quest const* quest) override
    {
        if (quest->GetQuestId() != CatchingHisEye)
            return false;

        if (auto cordana = SummonCordana(*player, *khadgar, OutpostCordana, 10000))
            cordana->Talk(75003, CHAT_MSG_MONSTER_SAY, 20.0f, player);
        else
            TC_LOG_WARN("scripts", "Catching His Eye: Cordana could not appear at Starfall Outpost");
        khadgar->Talk(75371, CHAT_MSG_MONSTER_SAY, 20.0f, player);
        return true;
    }
};

class player_watchers_den : public PlayerScript
{
public:
    player_watchers_den() : PlayerScript("player_watchers_den") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->GetMapId() != DraenorMap)
            return;

        auto status = player->getQuestStatus(CatchingHisEye);
        if (!status || status->Status != QUEST_STATUS_INCOMPLETE || !player->IsAlive() || player->GetZoneId() != 6719)
        {
            if (player->HasAura(146109))
                player->RemoveAurasDueToSpell(146109);
            if (player->HasAura(146129))
                player->RemoveAurasDueToSpell(146129);
            return;
        }

        // The native scenes supply the actors, dialogue and paths 8864 and 8866.
        if (!(status->SavedScriptData & 1) && player->GetExactDist(1807.8976f, 571.6233f, 33.7304f) < 12.0f &&
            player->CastSpell(player, 146109, true) == SPELL_CAST_OK && player->HasAura(146109))
            status->SavedScriptData |= 1;
        if (!(status->SavedScriptData & 2) && player->GetExactDist(1883.0591f, 686.7656f, 63.8205f) < 12.0f &&
            player->CastSpell(player, 146129, true) == SPELL_CAST_OK && player->HasAura(146129))
            status->SavedScriptData |= 2;
    }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != DraenorMap)
        {
            player->RemoveAurasDueToSpell(146109);
            player->RemoveAurasDueToSpell(146129);
        }
    }
};

struct npc_watchers_den_eye : public ScriptedAI
{
    explicit npc_watchers_den_eye(Creature* creature) : ScriptedAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        return !_subdued && IsCaptor(target->GetCharmerOrOwnerPlayerOrPlayerItself(), me);
    }

    void Reset() override
    {
        if (auto cordana = ObjectAccessor::GetCreature(*me, _cordana))
            cordana->DespawnOrUnsummon();
        _cordana.Clear();
        _owner.Clear();
        _subdued = false;
        _captured = false;
        _captureWait = 0;
        _casts.Reset();
        me->RemoveAurasDueToSpell(WardenChain);
        me->RemoveAurasDueToSpell(CapturedChains);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        me->Talk(74999, CHAT_MSG_MONSTER_SAY, 30.0f, nullptr);
        _casts.ScheduleEvent(36398, 3500);
        _casts.ScheduleEvent(36414, 6500);
        _casts.ScheduleEvent(150439, 11000);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (me->GetMapId() != DraenorMap || me->GetDBTableGUIDLow() != EyeSpawn || !damage)
            return;

        if (_subdued)
        {
            damage = 0;
            return;
        }

        auto player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!IsCaptor(player, me))
        {
            // Only a player on the capture quest can subdue this quest actor.
            damage = 0;
            return;
        }

        if (_owner.IsEmpty())
        {
            _owner = player->GetGUID();
            auto status = player->getQuestStatus(CatchingHisEye);
            if (!status->ScriptLifetime)
                status->ScriptLifetime = std::make_shared<uint8>(0);
            _attempt = status->ScriptLifetime;
        }

        auto owner = ObjectAccessor::GetPlayer(*me, _owner);
        auto status = owner ? owner->getQuestStatus(CatchingHisEye) : nullptr;
        if (!IsCaptor(owner, me) || !status || _attempt.lock() != status->ScriptLifetime ||
            (player != owner && (!owner->GetGroup() || owner->GetGroup() != player->GetGroup())))
        {
            damage = 0;
            return;
        }

        uint64 const floor = std::max<uint64>(1, me->CountPctFromMaxHealth(10));
        if (me->GetHealth() > floor && damage < me->GetHealth() - floor)
            return;

        damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
        _subdued = true;
        _captureWait = 1;
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (!_subdued || _captured || spell->Id != WardenChain || caster->GetGUID() != _cordana ||
            !me->HasAura(WardenChain, caster->GetGUID()))
            return;

        auto owner = ObjectAccessor::GetPlayer(*me, _owner);
        auto status = owner ? owner->getQuestStatus(CatchingHisEye) : nullptr;
        if (!IsCaptor(owner, me) || !status || _attempt.lock() != status->ScriptLifetime ||
            caster->IsQuestObjectExpired() || !caster->IsWithinLOSInMap(me))
            return;

        me->CastSpell(me, CapturedChains, true);
        if (!me->HasAura(CapturedChains))
            return;

        _captured = true;
        me->Talk(124643, CHAT_MSG_MONSTER_YELL, 35.0f, nullptr);
        caster->Talk(75015, CHAT_MSG_MONSTER_SAY, 20.0f, owner);
        owner->KilledMonsterCredit(AllSeeingEye, me->GetGUID());
        if (Group* group = owner->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (auto member = reference->getSource(); member && member != owner && member->IsInWorld() &&
                    member->GetQuestStatus(CatchingHisEye) == QUEST_STATUS_INCOMPLETE &&
                    member->InSamePhase(me) && member->IsAtGroupRewardDistance(me) && (member->IsAlive() || !member->GetCorpse()))
                    member->KilledMonsterCredit(AllSeeingEye, me->GetGUID());
        caster->GetMotionMaster()->MovePoint(1, CaveApproach, true);
        me->GetMotionMaster()->MoveFollow(caster, 3.0f, float(M_PI));
        me->ForcedDespawn(20000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_captured)
            return;

        if (!_owner.IsEmpty())
        {
            auto owner = ObjectAccessor::GetPlayer(*me, _owner);
            auto status = owner ? owner->getQuestStatus(CatchingHisEye) : nullptr;
            if (!IsCaptor(owner, me) || !status || _attempt.lock() != status->ScriptLifetime)
            {
                EnterEvadeMode();
                return;
            }

            if (_subdued)
            {
                if (_captureWait > diff)
                {
                    _captureWait -= diff;
                    return;
                }

                if (!_cordana.IsEmpty())
                {
                    TC_LOG_WARN("scripts", "Catching His Eye: Cordana's Warden Chain did not reach the subdued eye");
                    EnterEvadeMode();
                    return;
                }

                me->InterruptNonMeleeSpells(false);
                me->CombatStop();
                me->GetMotionMaster()->Clear();

                if (auto cordana = SummonCordana(*owner, *me, CaveCordana, 22000))
                {
                    _cordana = cordana->GetGUID();
                    _captureWait = 5000;
                    if (cordana->CastSpell(me, WardenChain, true) == SPELL_CAST_OK)
                        return;
                }
                TC_LOG_WARN("scripts", "Catching His Eye: Cordana could not secure the subdued eye");
                EnterEvadeMode();
                return;
            }
        }

        if (!UpdateVictim())
            return;
        _casts.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (uint32 spell = _casts.ExecuteEvent())
        {
            DoCast(spell == 150439 ? me : me->getVictim(), spell);
            _casts.Repeat(9000);
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _casts;
    ObjectGuid _owner;
    ObjectGuid _cordana;
    std::weak_ptr<uint8> _attempt;
    uint32 _captureWait = 0;
    bool _subdued = false;
    bool _captured = false;
};
}

void AddSC_wod_shadowmoon_valley()
{
    new npc_starfall_khadgar();
    new player_watchers_den();
    RegisterCreatureAI(npc_watchers_den_eye);
}
