#include "CreatureTextMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 SafePassage = 34216;
constexpr uint32 Cordana = 72814;
constexpr uint32 FarseerUrquan = 72837;
constexpr uint32 ArchmageKhadgar = 72646;
constexpr uint32 SummonKhadgar = 147219;
constexpr uint32 HearCordana = 72835;
constexpr uint32 MapId = 1116;
constexpr uint64 StartingCordana = 146980552;
constexpr uint64 UrquanSpawn = 146980530;
constexpr uint32 AudienceText = 20;
constexpr uint32 EscortLifetime = 180000;

Position const Ridge{7695.24f, 5560.59f, 137.875f};
Position const Thromvar{7792.54f, 5560.48f, 111.503f};

enum EscortEvent : uint32
{
    BeginWalk = 1,
    Scouting,
    ShadowCouncil,
    KhadgarArrives,
    KhadgarIntroduction,
    CordanaAcknowledgesKhadgar,
    KhadgarReports,
    WalkIntoThromvar,
    AskForIntroduction,
    AddressUrquan,
    Welcome,
    Depart
};

enum EscortPoint : uint32 { AtRidge = 1, AtThromvar };

struct npc_frostfire_safe_passage_cordana : ScriptedAI
{
    explicit npc_frostfire_safe_passage_cordana(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCanSeeEvenInPassiveMode(true);
        if (me->ToTempSummon())
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == SafePassage)
            StartEscort(player);
    }

    void MoveInLineOfSight(Unit* unit) override
    {
        if (auto* player = unit ? unit->ToPlayer() : nullptr)
            StartEscort(player);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetDBTableGUIDLow() != StartingCordana)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return !player || player->GetQuestStatus(SafePassage) != QUEST_STATUS_INCOMPLETE || !FindEscort(*player);
    }

    void IsSummonedBy(Unit* summoner) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!scope || !summoner || summoner->GetGUID() != scope->Owner)
            return;

        me->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
        me->SetWalk(true);
        Talk(10, scope->Owner);
        _events.ScheduleEvent(BeginWalk, 2000);
        _events.ScheduleEvent(Scouting, 5500);
        _events.ScheduleEvent(ShadowCouncil, 9500);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || me->IsQuestObjectExpired() || !me->ToTempSummon())
            return;
        if (point == AtRidge && me->GetExactDist(&Ridge) < 3.0f)
            _events.ScheduleEvent(KhadgarArrives, 100);
        if (point == AtThromvar && me->GetExactDist(&Thromvar) < 3.0f)
            _events.ScheduleEvent(AskForIntroduction, 100);
    }

    void JustSummoned(Creature* companion) override
    {
        if (companion->GetEntry() != ArchmageKhadgar ||
            companion->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonKhadgar || !companion->HasQuestObjectScope())
            return;

        _khadgar = companion->GetGUID();
        companion->SetReactState(REACT_PASSIVE);
        companion->SetWalk(true);
        companion->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC);
        companion->GetMotionMaster()->MoveFollow(me, 2.0f, float(M_PI_2));
        _events.ScheduleEvent(KhadgarIntroduction, 700);
    }

    void UpdateAI(uint32 diff) override
    {
        auto* escort = me->ToTempSummon();
        if (!escort)
            return;

        auto* owner = ObjectAccessor::GetPlayer(*me, escort->GetSummonerGUID());
        if (!owner || !owner->IsAlive() || me->IsQuestObjectExpired() || !owner->IsActiveQuest(SafePassage))
        {
            EndEscort();
            return;
        }
        if (!owner->IsWithinDistInMap(me, 65.0f))
        {
            _lostTime += diff;
            if (_lostTime >= 12000)
                EndEscort();
            return;
        }
        _lostTime = 0;
        _events.Update(diff);
        auto* khadgar = ObjectAccessor::GetCreature(*me, _khadgar);
        auto const ownerGuid = owner->GetGUID();
        switch (_events.ExecuteEvent())
        {
            case BeginWalk:
                me->GetMotionMaster()->MovePoint(AtRidge, Ridge);
                break;
            case Scouting:
                Talk(11, ownerGuid);
                break;
            case ShadowCouncil:
                Talk(12, ownerGuid);
                break;
            case KhadgarArrives:
                if (khadgar)
                    break;
                if (_summonAttempts++ >= 3)
                {
                    EndEscort();
                    break;
                }
                me->CastSpell(me, SummonKhadgar, true);
                _events.ScheduleEvent(KhadgarArrives, 1000);
                break;
            case KhadgarIntroduction:
                if (!khadgar)
                {
                    EndEscort();
                    break;
                }
                khadgar->AI()->Talk(10, ownerGuid);
                _events.ScheduleEvent(CordanaAcknowledgesKhadgar, 2400);
                _events.ScheduleEvent(KhadgarReports, 4800);
                _events.ScheduleEvent(WalkIntoThromvar, 8500);
                break;
            case CordanaAcknowledgesKhadgar:
                Talk(13, ownerGuid);
                break;
            case KhadgarReports:
                if (khadgar)
                    khadgar->AI()->Talk(11, ownerGuid);
                break;
            case WalkIntoThromvar:
                me->GetMotionMaster()->MovePoint(AtThromvar, Thromvar);
                break;
            case AskForIntroduction:
                if (!khadgar || !khadgar->IsWithinDistInMap(me, 10.0f) || !FindUrquan(*owner))
                {
                    _events.ScheduleEvent(AskForIntroduction, 1000);
                    break;
                }
                khadgar->AI()->Talk(12, ownerGuid);
                _events.ScheduleEvent(AddressUrquan, 4000);
                break;
            case AddressUrquan:
                if (!khadgar || !FindUrquan(*owner))
                {
                    EndEscort();
                    break;
                }
                khadgar->AI()->Talk(13, ownerGuid);
                _events.ScheduleEvent(Welcome, 4500);
                break;
            case Welcome:
                if (auto* farseer = FindUrquan(*owner); farseer && khadgar && owner->IsWithinDistInMap(farseer, 40.0f))
                {
                    farseer->AI()->Talk(AudienceText, ownerGuid);
                    owner->KilledMonsterCredit(HearCordana);
                    _events.ScheduleEvent(Depart, 4500);
                }
                else
                    EndEscort();
                break;
            case Depart:
                EndEscort();
                break;
            default:
                break;
        }
    }

private:
    static bool FindEscort(Player const& player)
    {
        std::list<Creature*> nearby;
        player.GetCreatureListWithEntryInGrid(nearby, Cordana, 225.0f);
        for (auto* creature : nearby)
            if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() &&
                summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && !summon->IsDespawn())
                return true;
        return false;
    }

    Creature* FindUrquan(Player& owner) const
    {
        auto* urquan = ObjectAccessor::GetCreature(owner, ObjectGuid::Create<HighGuid::Creature>(MapId, FarseerUrquan, UrquanSpawn));
        return urquan && urquan->IsAlive() && owner.InSamePhase(urquan) && me->GetDistance(urquan) <= 12.0f &&
            me->IsWithinLOSInMap(urquan) ? urquan : nullptr;
    }

    void StartEscort(Player* owner)
    {
        if (me->GetMapId() != MapId || me->GetDBTableGUIDLow() != StartingCordana || !owner || !owner->IsAlive() ||
            owner->IsSpectator() || owner->HasPendingTeleport() || owner->GetTeam() != HORDE ||
            owner->GetQuestStatus(SafePassage) != QUEST_STATUS_INCOMPLETE || owner->GetQuestObjectiveData(SafePassage, HearCordana) ||
            !owner->IsWithinDistInMap(me, 7.0f) || !owner->IsWithinLOSInMap(me) || FindEscort(*owner))
            return;

        auto escort = std::make_unique<TempSummon>(nullptr, owner, false);
        if (!escort->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), me->GetMap(), me->GetPhaseMask(),
            Cordana, 0, owner->GetTeam(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation()))
            return;

        escort->SetPhaseId(owner->GetPhases(), false);
        owner->BindQuestObject(SafePassage, escort.get());
        escort->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        escort->InitStats(EscortLifetime);
        if (!me->GetMap()->AddToMap(static_cast<Creature*>(escort.get())))
            return;
        escort->InitSummon();
        escort.release();
        me->UpdateObjectVisibility();
    }

    void EndEscort()
    {
        if (auto* khadgar = ObjectAccessor::GetCreature(*me, _khadgar))
            khadgar->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    ObjectGuid _khadgar;
    EventMap _events;
    uint32 _lostTime = 0;
    uint8 _summonAttempts = 0;
};
}

void AddSC_frostfire_safe_passage()
{
    RegisterCreatureAI(npc_frostfire_safe_passage_cordana);
}
