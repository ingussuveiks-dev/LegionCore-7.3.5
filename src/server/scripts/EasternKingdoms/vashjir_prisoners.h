#ifndef LEGION_VASHJIR_PRISONERS_SCRIPT_H
#define LEGION_VASHJIR_PRISONERS_SCRIPT_H

#include "Creature.h"
#include "DynamicTree.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "Timer.h"
#include "VashjirPrisoners.h"
#include <algorithm>
#include <iterator>

namespace VashjirPrisoners
{
constexpr uint32 Opening = 3365;
constexpr uint64 FirstAllianceCage = 240195, FirstHordeCage = 240211;
constexpr uint64 AllianceCaptives[] =
{
    159718, 159721, 159720, 159722, 159715, 159712, 159716, 159723,
    159709, 159713, 159708, 159719, 159717, 159714, 159710, 159711
};
constexpr uint64 FirstHordeCaptive = 159725, HordeCageCount = 13;

class npc_vashjir_twilight_prisoner : public CreatureScript
{
public:
    npc_vashjir_twilight_prisoner() : CreatureScript("npc_vashjir_twilight_prisoner") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        uint64 const spawn = creature->GetDBTableGUIDLow();
        if (creature->GetMapId() != 0 || creature->GetAreaId() != 4971)
            return nullptr;
        if (creature->GetEntry() == AlliancePrisoner &&
            std::find(std::begin(AllianceCaptives), std::end(AllianceCaptives), spawn) != std::end(AllianceCaptives))
            return new PassiveAI(creature);
        if (creature->GetEntry() == HordePrisoner && spawn >= FirstHordeCaptive && spawn < FirstHordeCaptive + HordeCageCount)
            return new PassiveAI(creature);
        return nullptr;
    }
};

struct go_vashjir_twilight_cage : GameObjectAI
{
    explicit go_vashjir_twilight_cage(GameObject* object) : GameObjectAI(object)
    {
        uint64 const spawn = object->GetDBTableGUIDLow();
        if (object->GetMapId() != 0 || object->GetAreaId() != 4971)
            return;

        if (object->GetEntry() == AllianceCage && spawn >= FirstAllianceCage && spawn < FirstAllianceCage + std::size(AllianceCaptives))
        {
            Quest = AllianceQuest;
            _key = AllianceKey;
            _team = ALLIANCE;
            _prisoner = ObjectGuid::Create<HighGuid::Creature>(0, AlliancePrisoner, AllianceCaptives[spawn - FirstAllianceCage]);
        }
        else if (object->GetEntry() == HordeCage && spawn >= FirstHordeCage && spawn < FirstHordeCage + HordeCageCount)
        {
            Quest = HordeQuest;
            _key = HordeKey;
            _team = HORDE;
            _prisoner = ObjectGuid::Create<HighGuid::Creature>(0, HordePrisoner, FirstHordeCaptive + spawn - FirstHordeCage);
        }
    }

    Creature* CanOpen(Player* player) const
    {
        if (!Quest || !player || !player->CanContact() || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || player->GetTeam() != _team || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(_key) || !go->isSpawned() || go->getLootState() != GO_READY ||
            go->GetGoState() != GO_STATE_READY || !player->InSamePhase(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->canSeeOrDetect(go) || !CanReachCage(*player))
            return nullptr;

        auto* captive = FindCaptive();
        return captive && player->InSamePhase(captive) ? captive : nullptr;
    }

    void SetOpeningPlayer(ObjectGuid const& player) { _openingPlayer = player; }

    bool GossipUse(Player* player) override
    {
        if (!Quest)
            return false;
        auto* captive = CanOpen(player);
        if (!captive)
            return true;

        if (_openingPlayer != player->GetGUID())
        {
            if (!player->HasUnitState(UNIT_STATE_CASTING))
                player->CastSpell(go, Opening, false);
            return true;
        }

        _openingPlayer.Clear();
        _awaitEmptyCage = true;
        go->UseDoorOrButton(0, false, player);
        captive->CombatStop();
        captive->GetMotionMaster()->MovePoint(1, player->GetPosition());
        captive->DespawnOrUnsummon(3500);
        // The cage opening is the group event. A creature source would dispatch
        // talk credit to the opener and stop before the native group loop.
        player->RewardPlayerAndGroupAtEvent(captive->GetEntry(), go);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!Quest || go->getLootState() != GO_ACTIVATED)
            return;
        _respawnCheck.Update(diff);
        if (!_respawnCheck.Passed())
            return;
        _respawnCheck.Reset(1000);

        auto* captive = go->GetMap()->GetCreature(_prisoner);
        if (!captive || !captive->IsInWorld() || captive->IsDespawn())
            _awaitEmptyCage = false;
        else if (!_awaitEmptyCage && FindCaptive())
        {
            go->ResetDoorOrButton();
            go->SetLootState(GO_READY);
        }
    }

    uint32 Quest = 0;

private:
    bool CanReachCage(Player const& player) const
    {
        // The cage bars cover its own interaction point. Keep all other nearby geometry in the check.
        DynamicTreeCallback filter;
        filter.filter = [cage = go](GameObject const* obstruction) { return obstruction != cage; };
        Position const target = go->GetHitSpherePointFor(player.GetPosition());
        return go->GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
            target.GetPositionX(), target.GetPositionY(), target.GetPositionZ() + 2.0f,
            player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &filter, &player);
    }

    Creature* FindCaptive() const
    {
        auto* captive = go->GetMap()->GetCreature(_prisoner);
        return captive && captive->IsInWorld() && captive->IsAlive() && !captive->IsDespawn() &&
            go->IsWithinDistInMap(captive, 1.0f) ? captive : nullptr;
    }

    ObjectGuid _prisoner;
    ObjectGuid _openingPlayer;
    uint32 _key = 0;
    Team _team = ALLIANCE;
    bool _awaitEmptyCage = false;
    TimeTrackerSmall _respawnCheck{0};
};

class spell_vashjir_twilight_cage_opening : public SpellScript
{
    PrepareSpellScript(spell_vashjir_twilight_cage_opening);

    static go_vashjir_twilight_cage* Cage(GameObject* object)
    {
        auto* cage = object ? dynamic_cast<go_vashjir_twilight_cage*>(object->AI()) : nullptr;
        return cage && cage->Quest ? cage : nullptr;
    }

    SpellCastResult CheckCast()
    {
        auto* cage = Cage(GetExplTargetGObj());
        if (!cage)
            return SPELL_CAST_OK;
        auto* player = GetCaster()->ToPlayer();
        if (!cage->CanOpen(player))
            return SPELL_FAILED_BAD_TARGETS;
        auto const attempt = player->GetQuestCancellationReceipt(cage->Quest);
        if (!_attempt)
            _attempt = attempt;
        return _attempt && _attempt == attempt && !_attempt->load() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BeginOpening(SpellEffIndex effect)
    {
        auto* cage = Cage(GetHitGObj());
        if (!cage)
            return;
        auto* player = GetCaster()->ToPlayer();
        if (!cage->CanOpen(player) || !_attempt || _attempt->load() || _attempt != player->GetQuestCancellationReceipt(cage->Quest))
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        // The native OPEN_LOCK handler must validate lock 1690 and call GameObject::Use.
        cage->SetOpeningPlayer(player->GetGUID());
    }

    void EndOpening()
    {
        if (auto* cage = Cage(GetHitGObj()))
            cage->SetOpeningPlayer(ObjectGuid::Empty);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_twilight_cage_opening::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_twilight_cage_opening::BeginOpening, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
        AfterHit += SpellHitFn(spell_vashjir_twilight_cage_opening::EndOpening);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

#endif
