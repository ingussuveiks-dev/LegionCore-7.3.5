/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "CreatureTextMgr.h"
#include "ScorpidVenom.h"
#include "SpellScript.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WolfKodoFable.h"

/*######
## Quest 25134: Lazy Peons
## npc_lazy_peon
######*/

enum LazyPeonYells
{
    SAY_SPELL_HIT = 0
};

enum LazyPeon
{
    QUEST_LAZY_PEONS    = 25134,
    GO_LUMBERPILE       = 175784,
    SPELL_BUFF_SLEEP    = 17743,
    SPELL_AWAKEN_PEON   = 19938
};

class npc_lazy_peon : public CreatureScript
{
public:
    npc_lazy_peon() : CreatureScript("npc_lazy_peon") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_lazy_peonAI(creature);
    }

    struct npc_lazy_peonAI : public ScriptedAI
    {
        npc_lazy_peonAI(Creature* creature) : ScriptedAI(creature) {}

        ObjectGuid PlayerGUID;

        uint32 RebuffTimer;
        bool work;

        void Reset() override
        {
            PlayerGUID.Clear();
            RebuffTimer = 0;
            work = false;
        }

        void MovementInform(uint32 /*type*/, uint32 id) override
        {
            if (id == 1)
                work = true;
        }

        void SpellHit(Unit* caster, const SpellInfo* spell) override
        {
            if (spell->Id == SPELL_AWAKEN_PEON && caster->IsPlayer() && CAST_PLR(caster)->GetQuestStatus(QUEST_LAZY_PEONS) == QUEST_STATUS_INCOMPLETE)
            {
                caster->ToPlayer()->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
                Talk(SAY_SPELL_HIT, caster->GetGUID());
                me->RemoveAllAuras();

                if (GameObject* Lumberpile = me->FindNearestGameObject(GO_LUMBERPILE, 20))
                    me->GetMotionMaster()->MovePoint(1, Lumberpile->GetPositionX()-1, Lumberpile->GetPositionY(), Lumberpile->GetPositionZ());
            }
        }

        void UpdateAI(uint32 Diff) override
        {
            if (work == true)
                me->HandleEmoteCommand(EMOTE_ONESHOT_WORK_CHOPWOOD);

            if (RebuffTimer <= Diff)
            {
                DoCast(me, SPELL_BUFF_SLEEP);
                RebuffTimer = 300000; //Rebuff agian in 5 minutes
            }
            else
                RebuffTimer -= Diff;

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

enum VoodooSpells
{
    SPELL_BREW      = 16712, // Special Brew
    SPELL_GHOSTLY   = 16713, // Ghostly
    SPELL_HEX1      = 16707, // Hex
    SPELL_HEX2      = 16708, // Hex
    SPELL_HEX3      = 16709, // Hex
    SPELL_GROW      = 16711, // Grow
    SPELL_LAUNCH    = 16716, // Launch (Whee!)
};

// 17009
class spell_voodoo : public SpellScriptLoader
{
    public:
        spell_voodoo() : SpellScriptLoader("spell_voodoo") {}

        class spell_voodoo_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_voodoo_SpellScript);

            bool Validate(SpellInfo const* /*spell*/) override
            {
                if (!sSpellMgr->GetSpellInfo(SPELL_BREW) || !sSpellMgr->GetSpellInfo(SPELL_GHOSTLY) ||
                    !sSpellMgr->GetSpellInfo(SPELL_HEX1) || !sSpellMgr->GetSpellInfo(SPELL_HEX2) ||
                    !sSpellMgr->GetSpellInfo(SPELL_HEX3) || !sSpellMgr->GetSpellInfo(SPELL_GROW) ||
                    !sSpellMgr->GetSpellInfo(SPELL_LAUNCH))
                    return false;
                return true;
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                uint32 spellid = RAND(SPELL_BREW, SPELL_GHOSTLY, RAND(SPELL_HEX1, SPELL_HEX2, SPELL_HEX3), SPELL_GROW, SPELL_LAUNCH);
                if (Unit* target = GetHitUnit())
                    GetCaster()->CastSpell(target, spellid, false);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_voodoo_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_voodoo_SpellScript();
        }
};

class npc_100874_illidari_enforcer_dh_questline : public CreatureScript
{
public:
    npc_100874_illidari_enforcer_dh_questline() : CreatureScript("npc_100874_illidari_enforcer_dh_questline") { }

    struct npc_100874_illidari_enforcer_dh_questlineAI : ScriptedAI
    {
        npc_100874_illidari_enforcer_dh_questlineAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;

        void Reset() override
        {
            events.RescheduleEvent(EVENT_1, 2000);
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case EVENT_1:
                    events.ScheduleEvent(EVENT_1, 2000);

                    std::list<Player*> list;
                    me->GetPlayerListInGrid(list, 20.0f);
                    for (Player* player : list)
                        if (player->HasAura(188501) && player->GetQuestStatus(40982) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(102563);

                    break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_100874_illidari_enforcer_dh_questlineAI(creature);
    }
};

namespace
{
constexpr uint32 SwiftclawQuest = 24626;
constexpr uint32 BloodtalonLasso = 50053;
constexpr uint32 RideSwiftclaw = 46598;
constexpr uint32 Swiftclaw = 37989;
constexpr uint32 SwiftclawSpawn = 80616;
constexpr uint32 RaptorPens = 5675;
constexpr uint32 PensController = 38003;
constexpr uint32 PensControllerSpawn = 240751;
constexpr uint32 CaptureSwiftclaw = 70943;
constexpr uint32 ReturnSwiftclaw = 70941;
constexpr uint32 ReturnedSwiftclaw = 38002;

class SwiftclawQuestAI : public SmartAI
{
public:
    explicit SwiftclawQuestAI(Creature* creature) : SmartAI(creature) { }

    bool CanLasso(Player const& player, float radius) const
    {
        Vehicle const* vehicle = me->GetVehicleKit();
        return me->GetDBTableGUIDLow() == SwiftclawSpawn && me->IsAlive() && !me->IsDespawn() && !_rider && !_delivered &&
            vehicle && vehicle->HasEmptySeat(0) && !player.GetVehicle() && player.IsAlive() && player.GetMapId() == 1 &&
            player.GetZoneId() == 6453 && player.GetQuestStatus(SwiftclawQuest) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(SwiftclawQuest, ReturnedSwiftclaw) && player.IsWithinDistInMap(me, radius) && player.IsWithinLOSInMap(me);
    }

    void ArmRide(Player& player, float radius)
    {
        if (!CanLasso(player, radius))
            return;

        _attempt = player.GetQuestCancellationReceipt(SwiftclawQuest);
        if (!_attempt || _attempt->load(std::memory_order_acquire))
            return;

        _rider = player.GetGUID();
        _boardingMs = 5000;
        _rideDelayMs = 200;
        _lassoRadius = radius;
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        SmartAI::PassengerBoarded(passenger, seat, apply);
        if (seat != 0 || passenger->GetGUID() != _rider)
            return;

        if (!apply)
        {
            ClearRider();
            if (!_delivered)
                me->GetMotionMaster()->MoveTargetedHome();
            return;
        }

        if (Player* player = passenger->ToPlayer(); IsCurrentRider(player))
        {
            _boardingMs = 0;
            me->CastSpell(player, CaptureSwiftclaw, true);
        }
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != 1 || value != 1)
        {
            SmartAI::SetData(id, value);
            return;
        }

        Player* player = GetSeatedPlayer();
        if (_delivered || !IsCurrentRider(player) || !player->IsInAreaTriggerRadius(RaptorPens) ||
            !player->GetQuestObjectiveData(SwiftclawQuest, Swiftclaw) || player->GetQuestObjectiveData(SwiftclawQuest, ReturnedSwiftclaw))
            return;

        Creature* handler = me->FindNearestCreature(PensController, 10.0f, true);
        if (!handler || handler->GetDBTableGUIDLow() != PensControllerSpawn)
            return;

        handler->CastSpell(player, ReturnSwiftclaw, true);
        if (!player->GetQuestObjectiveData(SwiftclawQuest, ReturnedSwiftclaw))
            return;

        _delivered = true;
        player->ExitVehicle();
        me->DespawnOrUnsummon(1);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_delivered)
            return;

        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(0); passenger && !IsCurrentRider(passenger->ToPlayer()))
            {
                passenger->ExitVehicle();
                return;
            }

        if (_boardingMs && diff >= _boardingMs)
        {
            ClearRider();
            return;
        }
        if (_boardingMs)
            _boardingMs -= diff;

        if (!_rideDelayMs)
            return;
        if (diff < _rideDelayMs)
        {
            _rideDelayMs -= diff;
            return;
        }

        // Keep the original 200 ms ride delay and recheck the attempt before the native cast.
        _rideDelayMs = 0;
        Player* player = ObjectAccessor::GetPlayer(*me, _rider);
        Vehicle* vehicle = me->GetVehicleKit();
        if (!IsAcceptedRider(player) || !vehicle || !vehicle->HasEmptySeat(0) || player->GetVehicle() ||
            !player->HasItemCount(BloodtalonLasso, 1, false) || !player->IsWithinDistInMap(me, _lassoRadius) ||
            !player->IsWithinLOSInMap(me) || player->CastSpell(me, RideSwiftclaw, false) != SPELL_CAST_OK)
            ClearRider();
    }

    void JustRespawned() override
    {
        ClearRider();
        _delivered = false;
        SmartAI::JustRespawned();
    }

private:
    Player* GetSeatedPlayer() const
    {
        Vehicle* vehicle = me->GetVehicleKit();
        Unit* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
        return passenger ? passenger->ToPlayer() : nullptr;
    }

    bool IsCurrentRider(Player* player) const
    {
        return IsAcceptedRider(player) && player == GetSeatedPlayer();
    }

    bool IsAcceptedRider(Player* player) const
    {
        return player && player->GetGUID() == _rider && player->IsAlive() && player->IsInMap(me) &&
            player->GetQuestStatus(SwiftclawQuest) == QUEST_STATUS_INCOMPLETE && _attempt &&
            !_attempt->load(std::memory_order_acquire) && player->GetQuestCancellationReceipt(SwiftclawQuest) == _attempt;
    }

    void ClearRider()
    {
        _rider.Clear();
        _attempt.reset();
        _boardingMs = 0;
        _rideDelayMs = 0;
    }

    ObjectGuid _rider;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _boardingMs = 0;
    uint32 _rideDelayMs = 0;
    float _lassoRadius = 0.0f;
    bool _delivered = false;
};

class npc_swiftclaw_quest_ride : public CreatureScript
{
public:
    npc_swiftclaw_quest_ride() : CreatureScript("npc_swiftclaw_quest_ride") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new SwiftclawQuestAI(creature);
    }
};

class spell_swiftclaw_quest_lasso : public SpellScript
{
    PrepareSpellScript(spell_swiftclaw_quest_lasso);

    SpellCastResult CheckLasso()
    {
        Player* player = GetCaster()->ToPlayer();
        Item* item = GetCastItem();
        if (!player || !item || item->GetEntry() != BloodtalonLasso || !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) ||
            !player->HasItemCount(BloodtalonLasso, 1, false))
            return SPELL_FAILED_BAD_TARGETS;

        float radius = GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(player);
        ObjectGuid target = GetOriginalTargetGUID();
        Creature* raptor = target && target != player->GetGUID() ? ObjectAccessor::GetCreature(*player, target) :
            player->FindNearestCreature(Swiftclaw, radius, true);
        auto ai = raptor && raptor->GetEntry() == Swiftclaw ? dynamic_cast<SwiftclawQuestAI*>(raptor->AI()) : nullptr;
        if (!ai || !ai->CanLasso(*player, radius))
            return SPELL_FAILED_BAD_TARGETS;

        _target = raptor->GetGUID();
        return SPELL_CAST_OK;
    }

    void SelectSwiftclaw(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* target) { return target->GetGUID() != _target; });
    }

    void ArmSwiftclaw(SpellEffIndex /*effect*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* raptor = GetHitCreature();
        auto ai = raptor && raptor->GetGUID() == _target ? dynamic_cast<SwiftclawQuestAI*>(raptor->AI()) : nullptr;
        if (player && ai)
            ai->ArmRide(*player, GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(player));
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_swiftclaw_quest_lasso::CheckLasso);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_swiftclaw_quest_lasso::SelectSwiftclaw, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_swiftclaw_quest_lasso::ArmSwiftclaw, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    ObjectGuid _target;
};
}

namespace
{
class ClatteringScorpidAI : public SmartAI
{
public:
    explicit ClatteringScorpidAI(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        _sampleCollected = false;
    }

    bool CollectSample()
    {
        if (_sampleCollected)
            return false;
        _sampleCollected = true;
        return true;
    }

private:
    bool _sampleCollected = false;
};

class npc_clattering_scorpid_venom : public CreatureScript
{
public:
    npc_clattering_scorpid_venom() : CreatureScript("npc_clattering_scorpid_venom") { }

    CreatureAI* GetAI(Creature* creature) const override { return new ClatteringScorpidAI(creature); }
};

class spell_poison_extraction_totem : public SpellScript
{
    PrepareSpellScript(spell_poison_extraction_totem);

    SpellCastResult CheckPlacement()
    {
        Player* player = GetCaster()->ToPlayer();
        Item* item = GetCastItem();
        if (!item || item->GetEntry() != ScorpidVenom::Item || !ScorpidVenom::CanPlace(player) ||
            item->GetOwnerGUID() != player->GetGUID() || !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_poison_extraction_totem::CheckPlacement);
    }
};

class spell_clattering_scorpid_envenom : public SpellScript
{
    PrepareSpellScript(spell_clattering_scorpid_envenom);

    bool Load() override
    {
        return GetCaster()->GetEntry() == ScorpidVenom::Scorpid && GetCaster()->GetMapId() == 1;
    }

    Player* GetParticipant(Unit* target) const
    {
        if (!target || !target->IsAlive())
            return nullptr;
        Player* player = target->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || !player->IsAlive() || !GetCaster()->IsInMap(player) || !GetCaster()->InSamePhase(player) ||
            player->GetQuestStatus(ScorpidVenom::Quest) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
        return player;
    }

    void WarnParticipant()
    {
        if (Player* player = GetParticipant(GetExplTargetUnit()))
            sCreatureTextMgr->SendChat(GetCaster()->ToCreature(), 0, player->GetGUID(),
                CHAT_MSG_RAID_BOSS_EMOTE, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    void CaptureVenom(SpellEffIndex /*effect*/)
    {
        Unit* target = GetHitUnit();
        Player* player = GetParticipant(target);
        Creature* scorpid = GetCaster()->ToCreature();
        auto ai = scorpid->IsAIEnabled ? dynamic_cast<ClatteringScorpidAI*>(scorpid->AI()) : nullptr;
        if (!player || !ai || !player->HasItemCount(ScorpidVenom::Item, 1, false) || !player->HasAura(ScorpidVenom::PlaceTotem))
            return;

        for (ObjectGuid const& guid : *player->GetSummonList(ScorpidVenom::Totem))
        {
            Creature* totem = player->GetMap()->GetCreature(guid);
            if (!totem || !totem->IsInWorld() || !totem->IsAlive() || totem->IsDespawn() || !totem->HasQuestObjectScope() ||
                !totem->CanTargetQuestObject(player) || totem->GetOwnerGUID() != player->GetGUID() ||
                totem->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != ScorpidVenom::PlaceTotem ||
                !totem->IsWithinDistInMap(scorpid, ScorpidVenom::Range) || !totem->IsWithinDistInMap(target, ScorpidVenom::Range) ||
                !totem->IsWithinLOSInMap(target))
                continue;

            PreventHitDamage();
            if (ai->CollectSample())
                player->RewardPlayerAndGroupAtEvent(ScorpidVenom::Totem, player);
            return;
        }
    }

    void Register() override
    {
        BeforeStartCast += SpellCastFn(spell_clattering_scorpid_envenom::WarnParticipant);
        OnEffectHitTarget += SpellEffectFn(spell_clattering_scorpid_envenom::CaptureVenom, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};
}

namespace
{
namespace Fable = WolfKodoFable;
constexpr uint32 FableKodoSpawns[] = {146730818, 146730816};
Position const FableKodos[] = {
    {1337.27f, -4787.48f, 23.6356f, 0.536606f},
    {1343.04f, -4784.32f, 24.3145f, 3.63893f}
};
Position const FableReturn{1289.54f, -4337.85f, 34.032f, 3.752f};

struct npc_wolf_kodo_actors : PassiveAI
{
    explicit npc_wolf_kodo_actors(Creature* creature) : PassiveAI(creature) { }

    void InitializeAI() override
    {
        PassiveAI::InitializeAI();
        uint32 const spawn = me->GetDBTableGUIDLow();
        if (spawn == FableKodoSpawns[0] || spawn == FableKodoSpawns[1])
            me->SetVisible(false);
    }
};

struct npc_wolf_kodo_vehicle : PassiveAI
{
    explicit npc_wolf_kodo_vehicle(Creature* creature) : PassiveAI(creature), _actors(me) { }

    void OnCharmed(bool) override { } // Keep the scene controller while the rider drives.

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto const* wolf = me->ToTempSummon();
        if (seat != 0 || !wolf || passenger->GetGUID() != wolf->GetSummonerGUID())
            return;

        if (apply)
            _rider = passenger->GetGUID();
        else
            passenger->RemoveAurasDueToSpell(Fable::Hunting, me->GetGUID());
    }

    void JustSummoned(Creature* actor) override { _actors.Summon(actor); }
    void SummonedCreatureDespawn(Creature* actor) override { _actors.Despawn(actor); }
    void JustDied(Unit*) override { _actors.DespawnAll(); }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;

        if (!_rideStarted)
        {
            if (_boardTimeout <= diff)
                return Stop();
            _boardTimeout -= diff;
        }

        Vehicle* vehicle = me->GetVehicleKit();
        Unit* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
        Player* rider = passenger && passenger->GetGUID() == _rider ? passenger->ToPlayer() : nullptr;
        if (!rider || !rider->IsAlive() || rider->GetQuestStatus(Fable::Quest) != QUEST_STATUS_INCOMPLETE ||
            !me->HasQuestObjectScope() || me->IsQuestObjectExpired())
        {
            if (_rideStarted)
                Stop();
            return;
        }

        if (!_rideStarted)
        {
            _rideStarted = true;
            me->CastSpell(me, Fable::Hunting, true);
        }

        if (_remaining > diff)
        {
            _remaining -= diff;
            if (_finale)
                return;
        }
        else if (!_finale && _wolfLine < 9)
        {
            Talk(_wolfLine++, _rider);
            _remaining = _wolfLine == 1 ? 10000 : 6000;
        }

        if (!_finale)
        {
            if (me->GetExactDist(&FableKodos[0]) <= 10.0f && _wolfLine)
                StartFinale();
            return;
        }

        Creature* standing = me->GetMap()->GetCreature(_standing);
        Creature* fallen = me->GetMap()->GetCreature(_fallen);
        if (!standing || !fallen || !standing->IsAlive() || !fallen->IsAlive() ||
            me->GetExactDist(&FableKodos[0]) > 20.0f)
            return Stop();

        if (_kodoLine == 5)
        {
            // Native exit restores the player's mover. Progress follows only this rider's
            // complete narration and accepted transfer.
            rider->ExitVehicle();
            if (rider->TeleportTo(Fable::MapId, &FableReturn))
                rider->KilledMonsterCredit(Fable::Kodo, standing->GetGUID());
            return Stop();
        }

        standing->AI()->Talk(_kodoLine, _rider);
        if (_kodoLine == 1)
        {
            standing->HandleEmoteCommand(567);
            fallen->HandleEmoteCommand(567);
        }
        else if (_kodoLine == 2)
            fallen->CastSpell(fallen, Fable::FeignDeath, true);
        else if (_kodoLine == 4)
        {
            standing->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
            me->CastSpell(me, Fable::FeignDeath, true);
        }
        _remaining = ++_kodoLine == 5 ? 5000 : 6000;
    }

private:
    void StartFinale()
    {
        TempSummon* standing = me->SummonCreature(Fable::Kodo, FableKodos[0], TEMPSUMMON_TIMED_DESPAWN, 35000);
        TempSummon* fallen = standing ? me->SummonCreature(Fable::Kodo, FableKodos[1], TEMPSUMMON_TIMED_DESPAWN, 35000) : nullptr;
        if (!fallen)
            return Stop();

        _standing = standing->GetGUID();
        _fallen = fallen->GetGUID();
        _finale = true;
        _remaining = 1;
        me->StopMoving();
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void Stop()
    {
        _finished = true;
        _actors.DespawnAll();
        if (TempSummon* wolf = me->ToTempSummon())
            wolf->UnSummon();
    }

    SummonList _actors;
    ObjectGuid _rider;
    ObjectGuid _standing;
    ObjectGuid _fallen;
    uint32 _boardTimeout = 5000;
    uint32 _remaining = 0;
    uint8 _wolfLine = 0;
    uint8 _kodoLine = 0;
    bool _rideStarted = false;
    bool _finale = false;
    bool _finished = false;
};

constexpr uint32 FizzledQuest = 25260;
constexpr uint32 FizzleDarkclaw = 3203;
constexpr uint32 FizzleCorpseSpawn = 79976;
constexpr uint32 FizzleDrowned = 87259;
constexpr uint32 FizzleHandMenu = 11239;
constexpr uint32 FizzleOrb = 52580;
constexpr uint32 RemoveFizzleHand = 74024;

bool CanRemoveFizzleOrb(Player& player, Creature const& corpse)
{
    return corpse.GetEntry() == FizzleDarkclaw && corpse.GetMapId() == 1 && corpse.GetDBTableGUIDLow() == FizzleCorpseSpawn
        && corpse.HasAura(FizzleDrowned) && player.IsAlive() && player.GetQuestStatus(FizzledQuest) == QUEST_STATUS_INCOMPLETE
        && !player.GetItemCount(FizzleOrb) && player.GetNPCIfCanInteractWith(corpse.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &corpse
        && player.IsWithinLOSInMap(&corpse);
}

struct npc_fizzle_darkclaw : ScriptedAI
{
    explicit npc_fizzle_darkclaw(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || menu != FizzleHandMenu || option > 1)
            return;

        PlayerMenu& talk = *player->PlayerTalkClass;
        GossipMenu const& shown = talk.GetGossipMenu();
        if (shown.GetMenuId() != menu || !shown.GetItem(option))
            return;

        talk.ClearMenus();
        talk.SendCloseGossip();
        if (option == 0 && CanRemoveFizzleOrb(*player, *me))
            player->CastSpell(player, RemoveFizzleHand, false, nullptr, nullptr, me->GetGUID());
    }
};

class spell_remove_fizzle_hand : public SpellScript
{
    PrepareSpellScript(spell_remove_fizzle_hand);

    bool Load() override
    {
        if (Player* player = GetCaster()->ToPlayer())
            _attempt = player->GetQuestCancellationReceipt(FizzledQuest);
        return true;
    }

    SpellCastResult CheckHand()
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* source = GetOriginalCaster();
        Creature const* corpse = source ? source->ToCreature() : nullptr;
        if (!player || !corpse || !_attempt || _attempt->load() || _attempt != player->GetQuestCancellationReceipt(FizzledQuest)
            || !CanRemoveFizzleOrb(*player, *corpse))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void CheckOrb(SpellEffIndex effect)
    {
        if (GetHitUnit() != GetCaster() || CheckHand() != SPELL_CAST_OK)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_remove_fizzle_hand::CheckHand);
        OnEffectHitTarget += SpellEffectFn(spell_remove_fizzle_hand::CheckOrb, EFFECT_0, SPELL_EFFECT_CREATE_ITEM);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

void AddSC_durotar()
{
    new npc_lazy_peon();
    new spell_voodoo();
    new npc_100874_illidari_enforcer_dh_questline();
    new npc_swiftclaw_quest_ride();
    RegisterSpellScript(spell_swiftclaw_quest_lasso);
    new npc_clattering_scorpid_venom();
    RegisterSpellScript(spell_poison_extraction_totem);
    RegisterSpellScript(spell_clattering_scorpid_envenom);
    RegisterCreatureAI(npc_wolf_kodo_vehicle);
    RegisterCreatureAI(npc_wolf_kodo_actors);
    RegisterCreatureAI(npc_fizzle_darkclaw);
    RegisterSpellScript(spell_remove_fizzle_hand);
}
