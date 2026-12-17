#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"
#include <array>
#include <vector>

namespace
{
constexpr uint32 MapId = 0;
constexpr uint32 Quest = 27468;
constexpr uint32 Crate = 61282;
constexpr uint32 Commander = 45524;
constexpr uint32 Tank = 45526;
constexpr uint32 Controller = 45527;
constexpr uint32 Engineer = 45523;
constexpr uint32 Grunt = 45187;
constexpr uint32 SpokeToCommander = 45580;
constexpr uint32 DefendedTank = 45581;
constexpr uint32 CommanderMenu = 45714;
constexpr uint32 RepairWork = 70000;
constexpr uint32 RepairTimeLimit = 90000;
constexpr uint32 GruntInterval = 5000;
constexpr uint8 GruntCount = 6;
constexpr float DefenseRadius = 55.0f;
constexpr int8 TankSeat = 0;
constexpr int8 CommanderSeat = 1;

bool NeedsDefense(Player& player, Creature const& site)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetTeam() == ALLIANCE && player.InSamePhase(&site) &&
        player.IsWithinDistInMap(&site, DefenseRadius) && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(Quest, DefendedTank) && player.HasItemCount(Crate, 1);
}

struct DefenseParticipant
{
    ObjectGuid PlayerGuid;
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
};

struct npc_siege_tank_rescue_controller : ScriptedAI
{
    explicit npc_siege_tank_rescue_controller(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { me->SetReactState(REACT_PASSIVE); }

    void JustRespawned() override
    {
        DespawnEncounter();
        _participants.clear();
        _commander.Clear();
        _initiator.Clear();
        _party.Clear();
        _elapsed = 0;
        _work = 0;
        _sentGrunts = 0;
        _active = false;
        _departing = false;
        Reset();
    }

    bool CanStart(Player& player, Creature const& commander) const
    {
        auto* vehicle = me->GetVehicleKit();
        auto const* tank = vehicle ? vehicle->GetPassenger(TankSeat) : nullptr;
        return !_active && !_departing && tank && tank->GetEntry() == Tank && tank->IsAlive() && commander.IsAlive() &&
            vehicle->GetPassenger(CommanderSeat) == &commander && me->GetDBTableGUIDLow() &&
            NeedsDefense(player, *me) && player.IsWithinDistInMap(&commander, INTERACTION_DISTANCE) &&
            player.IsWithinLOSInMap(&commander);
    }

    bool Start(Player& player, Creature& commander)
    {
        if (!CanStart(player, commander))
            return false;

        for (size_t i = 0; i < _engineers.size(); ++i)
        {
            Position pos = me->GetPosition();
            me->MovePositionToFirstCollision(pos, 4.0f, i == 0 ? 1.4f : -1.4f);
            Creature* engineer = me->SummonCreature(Engineer, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, RepairTimeLimit + 5000);
            if (!engineer)
            {
                DespawnEncounter();
                TC_LOG_ERROR("scripts.ai", "Siege Tank Rescue site %u could not publish an engineer", uint32(me->GetDBTableGUIDLow()));
                return false;
            }
            engineer->SetReactState(REACT_PASSIVE);
            engineer->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_WORK);
            _engineers[i] = engineer->GetGUID();
        }

        _commander = commander.GetGUID();
        _initiator = player.GetGUID();
        Enroll(player);
        if (Group* party = player.GetGroup(); party && !party->isRaidGroup())
        {
            _party = party->GetGUID();
            for (auto* ref = party->GetFirstMember(); ref; ref = ref->next())
                if (auto* member = ref->getSource(); member && member != &player && NeedsDefense(*member, *me))
                    Enroll(*member);
        }

        _active = true;
        Speak(&commander, 45718);
        Speak(me, 45771, CHAT_MSG_RAID_BOSS_EMOTE);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        _elapsed += diff;
        auto engineers = GetWorkingEngineers();
        if (_elapsed >= RepairTimeLimit || !HasParticipants() || engineers.empty())
        {
            End(false);
            return;
        }

        for (uint8 i = 0; i < _sentGrunts; ++i)
            if (auto* grunt = ObjectAccessor::GetCreature(*me, _attackers[i]); grunt && grunt->IsAlive())
                if (auto* victim = grunt->getVictim(); !victim || !victim->IsAlive())
                    grunt->AI()->AttackStart(engineers[i % engineers.size()]);

        if (_sentGrunts < GruntCount && _elapsed >= 4000 + _sentGrunts * GruntInterval)
        {
            if (!SendGrunt(*engineers[_sentGrunts % engineers.size()]))
            {
                End(false);
                return;
            }
            ++_sentGrunts;
            if (_sentGrunts == 3)
                Speak(ObjectAccessor::GetCreature(*me, _commander), 45772);
        }

        _work += diff * uint32(engineers.size());
        if (_work >= RepairWork && _sentGrunts == GruntCount)
            End(true);
    }

private:
    void DespawnEncounter()
    {
        auto despawn = [this](auto& guids)
        {
            for (auto& guid : guids)
            {
                if (auto* creature = ObjectAccessor::GetCreature(*me, guid))
                    creature->DespawnOrUnsummon();
                guid.Clear();
            }
        };
        despawn(_engineers);
        despawn(_attackers);
    }

    void Enroll(Player& player)
    {
        if (auto receipt = player.GetQuestCancellationReceipt(Quest))
        {
            _participants.push_back({player.GetGUID(), std::move(receipt)});
            if (!player.GetQuestObjectiveData(Quest, SpokeToCommander))
                player.KilledMonsterCredit(SpokeToCommander);
        }
    }

    Player* GetParticipant(DefenseParticipant const& participant) const
    {
        if (participant.Receipt->load(std::memory_order_acquire))
            return nullptr;

        Player* player = ObjectAccessor::GetPlayer(*me, participant.PlayerGuid);
        if (!player || !NeedsDefense(*player, *me) || player->GetQuestCancellationReceipt(Quest) != participant.Receipt ||
            (player->GetGUID() != _initiator && (!player->GetGroup() || player->GetGroup()->GetGUID() != _party)))
            return nullptr;
        return player;
    }

    bool HasParticipants() const
    {
        for (auto const& participant : _participants)
            if (GetParticipant(participant))
                return true;
        return false;
    }

    std::vector<Creature*> GetWorkingEngineers() const
    {
        std::vector<Creature*> working;
        for (auto const& guid : _engineers)
            if (auto* engineer = ObjectAccessor::GetCreature(*me, guid); engineer && engineer->IsAlive() &&
                engineer->IsWithinDistInMap(me, 12.0f))
                working.push_back(engineer);
        return working;
    }

    bool SendGrunt(Creature& target)
    {
        Position pos = me->GetPosition();
        float const direction = me->GetRelativeAngle(-4657.4f, -6443.01f);
        me->MovePositionToFirstCollision(pos, 19.0f, direction + (_sentGrunts % 2 ? 0.30f : -0.30f));
        auto* grunt = me->SummonCreature(Grunt, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, RepairTimeLimit);
        if (grunt)
            _attackers[_sentGrunts] = grunt->GetGUID();
        if (!grunt || !grunt->AI())
        {
            TC_LOG_ERROR("scripts.ai", "Siege Tank Rescue site %u could not publish Axebite Grunt", uint32(me->GetDBTableGUIDLow()));
            return false;
        }
        grunt->AI()->AttackStart(&target);
        return true;
    }

    void Speak(Creature* speaker, uint32 broadcast, ChatMsg type = CHAT_MSG_MONSTER_SAY) const
    {
        if (!speaker)
            return;
        CreatureTextEntry line{};
        line.BroadcastTextID = broadcast;
        for (auto const& participant : _participants)
            if (auto* player = GetParticipant(participant))
                sCreatureTextMgr->SendText(speaker, &line, player->GetGUID(), type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    }

    void End(bool defended)
    {
        _active = false;
        _departing = true;
        if (defended)
        {
            Speak(me, 45775, CHAT_MSG_RAID_BOSS_EMOTE);
            Speak(ObjectAccessor::GetCreature(*me, _commander), 45773);
            for (auto const& participant : _participants)
                if (auto* player = GetParticipant(participant))
                    player->KilledMonsterCredit(DefendedTank);
        }
        else
            Speak(me, 45774, CHAT_MSG_RAID_BOSS_EMOTE);

        DespawnEncounter();
        _participants.clear();

        if (defended)
        {
            Position exit = me->GetPosition();
            me->MovePositionToFirstCollision(exit, 20.0f, me->GetRelativeAngle(-4684.6f, -6498.34f));
            me->GetMotionMaster()->MovePoint(1, exit);
        }
        me->DespawnOrUnsummon(defended ? 10000 : 2000, Seconds(25));
    }

    std::vector<DefenseParticipant> _participants;
    std::array<ObjectGuid, 2> _engineers;
    std::array<ObjectGuid, GruntCount> _attackers;
    ObjectGuid _commander;
    ObjectGuid _initiator;
    ObjectGuid _party;
    uint32 _elapsed = 0;
    uint32 _work = 0;
    uint8 _sentGrunts = 0;
    bool _active = false;
    bool _departing = false;
};

struct npc_siege_tank_rescue_commander : ScriptedAI
{
    explicit npc_siege_tank_rescue_commander(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        Creature* vehicle = me->GetVehicleCreatureBase();
        if (menu != CommanderMenu || option != 0 || !vehicle || vehicle->GetEntry() != Controller)
            return;
        if (auto* site = dynamic_cast<npc_siege_tank_rescue_controller*>(vehicle->AI()); site && site->Start(*player, *me))
            player->PlayerTalkClass->SendCloseGossip();
    }
};
}

void AddSC_siege_tank_rescue()
{
    RegisterCreatureAI(npc_siege_tank_rescue_controller);
    RegisterCreatureAI(npc_siege_tank_rescue_commander);
}
