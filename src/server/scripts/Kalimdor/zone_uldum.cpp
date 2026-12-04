#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>

namespace
{
constexpr uint32 PrisonQuest = 27707, Prisoner = 46425, Enforcer = 46432, Captain = 46441, TahetClue = 46461;
constexpr uint32 UldumMap = 1, PrisonSpawn = 191290;
Position const AttackersEntrance{-11087.9f, -1957.6f, 3.89f, 5.5f};

constexpr uint32 WibsonQuest = 27778, WibsonCredit = 47028, MaintenanceAxe = 62621;
constexpr uint64 WibsonSpawn = 118451;
constexpr uint32 HackingVisual = 87032, HackingAnimation = 87033, HackingSparks = 87048;
constexpr std::array<uint32, 3> HackingEffects{87043, HackingSparks, 87052};

class npc_uldum_wibson_mainframe : public CreatureScript
{
public:
    npc_uldum_wibson_mainframe() : CreatureScript("npc_uldum_wibson_mainframe") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
        {
            Player* player = occupant ? occupant->ToPlayer() : nullptr;
            if (!player || seat != 0)
                return;
            if (!apply)
            {
                if (_operator == player->GetGUID())
                    Clear(*player);
                return;
            }

            auto receipt = !_operator && CanHack(*player) ? player->GetQuestCancellationReceipt(WibsonQuest) : nullptr;
            if (!receipt || receipt->load())
            {
                // Leave after the native seat dispatcher finishes installing its passenger.
                player->AddDelayedEvent(0, [player, guid = me->GetGUID()]
                {
                    if (Unit* vehicle = player->GetVehicleBase(); vehicle && vehicle->GetGUID() == guid)
                        player->ExitVehicle();
                });
                return;
            }

            _operator = player->GetGUID();
            _receipt = std::move(receipt);
            _nextEffect = 0;
            _delay = 1500;
            me->CastSpell(player, HackingVisual, true);
            player->CastSpell(player, HackingAnimation, true);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_operator)
                return;
            Vehicle* kit = me->GetVehicleKit();
            Unit* occupant = kit ? kit->GetPassenger(0) : nullptr;
            Player* player = occupant && occupant->GetGUID() == _operator ? occupant->ToPlayer() : nullptr;
            if (!player)
            {
                _operator.Clear();
                _receipt.reset();
                me->RemoveAurasDueToSpell(HackingSparks);
                return;
            }

            if (_receipt->load() || !CanHack(*player) || !player->HasAura(HackingVisual, me->GetGUID()) ||
                !player->HasAura(HackingAnimation, player->GetGUID()))
            {
                Finish(*player);
                return;
            }
            if (_delay > diff)
            {
                _delay -= diff;
                return;
            }

            uint32 const effect = HackingEffects[_nextEffect];
            if (me->CastSpell(me, effect, true) != SPELL_CAST_OK || (effect == HackingSparks && !me->HasAura(effect)))
            {
                Finish(*player);
                return;
            }

            if (++_nextEffect == HackingEffects.size())
            {
                player->KilledMonsterCredit(WibsonCredit);
                Finish(*player);
            }
            else
                _delay = 2500;
        }

    private:
        bool CanHack(Player& player) const
        {
            return player.IsAlive() && player.CanContact() && !player.HasPendingTeleport() && !player.IsSpectator() &&
                player.GetQuestStatus(WibsonQuest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(WibsonQuest, WibsonCredit) &&
                player.HasItemCount(MaintenanceAxe, 1) && player.InSamePhase(me);
        }

        void Clear(Player& player)
        {
            _operator.Clear();
            _receipt.reset();
            player.RemoveAura(HackingVisual, me->GetGUID());
            player.RemoveAura(HackingAnimation, player.GetGUID());
            me->RemoveAurasDueToSpell(HackingSparks);
        }

        void Finish(Player& player)
        {
            Clear(player);
            player.ExitVehicle();
        }

        ObjectGuid _operator;
        std::shared_ptr<QuestCancellationReceipt const> _receipt;
        uint32 _delay = 0;
        std::size_t _nextEffect = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == UldumMap && creature->GetDBTableGUIDLow() == WibsonSpawn)
            return new AI(creature);
        return new ScriptedAI(creature);
    }
};

bool NeedsRescue(Player const& player, Creature const& prisoner, float distance)
{
    return player.IsAlive() && player.GetMap() == prisoner.GetMap() && player.InSamePhase(&prisoner) &&
        player.IsWithinDistInMap(&prisoner, distance) && player.GetQuestStatus(PrisonQuest) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(PrisonQuest) < MAX_QUEST_LOG_SIZE;
}

Creature* GetPrisoner(WorldObject const& actor)
{
    return actor.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(UldumMap, Prisoner, PrisonSpawn));
}

class npc_uldum_ramkahen_prisoner : public CreatureScript
{
public:
    npc_uldum_ramkahen_prisoner() : CreatureScript("npc_uldum_ramkahen_prisoner") { }

    struct AI : SmartAI
    {
        explicit AI(Creature* creature) : SmartAI(creature) { }

        void sGossipSelect(Player* player, uint32 menu, uint32 option) override
        {
            if (menu != Prisoner || option != 0)
            {
                SmartAI::sGossipSelect(player, menu, option);
                return;
            }
            if (!NeedsRescue(*player, *me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
                return;

            player->PlayerTalkClass->SendCloseGossip();
            for (auto const& [owner, active] : _rescues)
                if (auto participant = active.Receipts.find(player->GetGUID()); participant != active.Receipts.end() &&
                    !participant->second->load())
                    return;

            if (auto old = _rescues.find(player->GetGUID()); old != _rescues.end())
            {
                RemoveAttackers(old->second);
                _rescues.erase(old);
            }
            Rescue& rescue = _rescues[player->GetGUID()];
            rescue.Receipts.emplace(player->GetGUID(), player->GetQuestCancellationReceipt(PrisonQuest));
            if (Group* group = player->GetGroup())
                for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                    if (Player* member = reference->getSource(); member && NeedsRescue(*member, *me, 50.0f) && member->IsAtGroupRewardDistance(me))
                        rescue.Receipts.emplace(member->GetGUID(), member->GetQuestCancellationReceipt(PrisonQuest));
            Speak(*player, 0);
        }

        void UpdateLifecycle(uint32 diff) override
        {
            for (auto rescue = _rescues.begin(); rescue != _rescues.end();)
            {
                Player* owner = ObjectAccessor::GetPlayer(*me, rescue->first);
                if (!owner || !Tick(*owner, rescue->second, diff))
                {
                    RemoveAttackers(rescue->second);
                    rescue = _rescues.erase(rescue);
                }
                else
                    ++rescue;
            }
        }

        bool CanFight(TempSummon const& attacker, Player const& player) const
        {
            auto rescue = _rescues.find(attacker.GetSummonerGUID());
            if (rescue == _rescues.end() || !NeedsRescue(player, *me, 50.0f) || !player.InSamePhase(&attacker))
                return false;
            Player* owner = ObjectAccessor::GetPlayer(*me, rescue->first);
            auto participant = rescue->second.Receipts.find(player.GetGUID());
            return owner && participant != rescue->second.Receipts.end() && !participant->second->load() &&
                (&player == owner || player.IsInSameGroupWith(owner));
        }

    private:
        struct Rescue
        {
            std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> Receipts;
            std::vector<ObjectGuid> Attackers;
            uint32 Delay = 8000;
            uint32 Remaining = 160000;
            uint8 Wave = 0;
        };

        void Speak(Player& player, uint8 group) const
        {
            sCreatureTextMgr->SendChat(me, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        void RemoveAttackers(Rescue& rescue, Milliseconds delay = 0ms) const
        {
            for (ObjectGuid const& guid : rescue.Attackers)
                if (Creature* actor = me->GetMap()->GetCreature(guid))
                    actor->DespawnOrUnsummon(delay);
            rescue.Attackers.clear();
        }

        bool Publish(Player& player, Rescue& rescue, uint32 entry, float xOffset)
        {
            auto attacker = std::make_unique<TempSummon>(nullptr, &player, false);
            Map* map = me->GetMap();
            Position pos = AttackersEntrance;
            pos.m_positionX += xOffset;
            if (!attacker->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, me->GetPhaseMask(), entry, 0,
                    player.GetTeam(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation()))
                return false;

            attacker->SetPhaseId(me->GetPhases(), false);
            attacker->SetHomePosition(pos);
            attacker->setActive(true);
            player.BindQuestObject(PrisonQuest, attacker.get(), false);
            if (!attacker->HasQuestObjectScope())
                return false;
            for (auto const& [guid, receipt] : rescue.Receipts)
                if (!receipt->load())
                    attacker->AddPlayerInPersonnalVisibilityList(guid);
            attacker->InitStats(160000);
            attacker->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            if (!map->AddToMap(static_cast<Creature*>(attacker.get())))
                return false;

            TempSummon* published = attacker.release();
            rescue.Attackers.push_back(published->GetGUID());
            published->InitSummon();
            if (published->AI())
                published->AI()->AttackStart(&player);
            return true;
        }

        bool Tick(Player& owner, Rescue& rescue, uint32 diff)
        {
            if (!NeedsRescue(owner, *me, 50.0f) || rescue.Receipts.at(owner.GetGUID())->load() || rescue.Remaining <= diff)
                return false;
            rescue.Remaining -= diff;

            if (!rescue.Attackers.empty())
            {
                bool fighting = false;
                for (ObjectGuid const& guid : rescue.Attackers)
                {
                    Creature* attacker = me->GetMap()->GetCreature(guid);
                    if (!attacker || attacker->IsDespawn() || attacker->IsQuestObjectExpired())
                        return false;
                    if (!attacker->IsAlive())
                        continue;

                    fighting = true;
                    if (me->isAttackReady(BASE_ATTACK) && me->IsWithinMeleeRange(attacker) && owner.IsWithinDistInMap(me, 12.0f))
                    {
                        me->AttackerStateUpdate(attacker, BASE_ATTACK);
                        me->resetAttackTimer(BASE_ATTACK);
                    }
                }
                if (fighting)
                    return true;

                if (rescue.Wave == 3)
                {
                    for (auto const& [guid, receipt] : rescue.Receipts)
                        if (Player* member = ObjectAccessor::GetPlayer(*me, guid); member && !receipt->load() &&
                            NeedsRescue(*member, *me, 50.0f) && member->IsAtGroupRewardDistance(me) &&
                            (member == &owner || member->IsInSameGroupWith(&owner)))
                        {
                            member->KilledMonsterCredit(TahetClue);
                            Speak(*member, 1);
                        }
                    return false;
                }

                RemoveAttackers(rescue, 2000ms);
                rescue.Delay = rescue.Wave == 1 ? 7000 : 10000;
            }

            if (rescue.Delay > diff)
            {
                rescue.Delay -= diff;
                return true;
            }

            ++rescue.Wave;
            return rescue.Wave == 3 ? Publish(owner, rescue, Captain, 0.0f) :
                Publish(owner, rescue, Enforcer, -0.75f) && Publish(owner, rescue, Enforcer, 0.75f);
        }

        std::unordered_map<ObjectGuid, Rescue> _rescues;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == UldumMap && creature->GetDBTableGUIDLow() == PrisonSpawn)
            return new AI(creature);
        return new SmartAI(creature);
    }
};

class npc_uldum_neferset_rescue_enemy : public CreatureScript
{
public:
    npc_uldum_neferset_rescue_enemy() : CreatureScript("npc_uldum_neferset_rescue_enemy") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit*) override { }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
        {
            Creature* prisoner = GetPrisoner(*me);
            if (prisoner && attacker == prisoner)
                return;

            auto player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            auto rescue = prisoner ? dynamic_cast<npc_uldum_ramkahen_prisoner::AI*>(prisoner->AI()) : nullptr;
            if (!player || !rescue || !rescue->CanFight(*me->ToTempSummon(), *player))
                damage = 0;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == UldumMap && creature->ToTempSummon() && creature->HasQuestObjectScope() &&
            creature->IsWithinDist3d(&AttackersEntrance, 2.0f))
            return new AI(creature);
        return new SmartAI(creature);
    }
};
}

void AddSC_zone_uldum()
{
    new npc_uldum_wibson_mainframe();
    new npc_uldum_ramkahen_prisoner();
    new npc_uldum_neferset_rescue_enemy();
}
