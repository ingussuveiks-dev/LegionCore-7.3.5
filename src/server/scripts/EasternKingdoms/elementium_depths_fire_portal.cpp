#include "GameObject.h"
#include "Item.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 EasternKingdoms = 0, TwilightHighlands = 4922;
constexpr uint32 FieryReunion = 27745, Controller = 62394, ControllerSpell = 86873, Portal = 206300, ArrivalCredit = 46677;
constexpr uint32 RushOfFlame = 75025;
constexpr uint64 PortalSpawn = 910938;
Position const CaveEntrance{-5273.22f, -4418.14f, 402.741f, 2.5748f};

bool HasActiveReunion(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && player.GetMapId() == EasternKingdoms &&
        player.GetZoneId() == TwilightHighlands && player.FindQuestSlot(FieryReunion) < MAX_QUEST_LOG_SIZE &&
        player.GetQuestStatus(FieryReunion) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(FieryReunion, ArrivalCredit);
}

void ConfirmPortalArrival(Player& player, uint8 attempts)
{
    if (!HasActiveReunion(player) || !player.HasItemCount(Controller, 1, false))
        return;
    if (!player.HasPendingTeleport())
    {
        if (player.GetExactDist(&CaveEntrance) <= 5.0f)
            player.KilledMonsterCredit(ArrivalCredit, ObjectGuid::Empty, ControllerSpell);
        return;
    }
    if (attempts > 1)
        player.AddQuestDelayedEvent(FieryReunion, 250, [&player, attempts] { ConfirmPortalArrival(player, attempts - 1); });
}

class spell_elementium_depths_fire_portal : public SpellScript
{
    PrepareSpellScript(spell_elementium_depths_fire_portal);

    SpellCastResult CheckController()
    {
        auto player = GetCaster()->ToPlayer();
        Item const* controller = GetCastItem();
        if (!player || !controller || controller->GetEntry() != Controller || controller->GetOwnerGUID() != player->GetGUID() ||
            !HasActiveReunion(*player) || player->HasPendingTeleport() || player->GetVehicle() || player->isInFlight())
            return SPELL_FAILED_BAD_TARGETS;

        GameObject* portal = player->FindNearestGameObject(Portal, 6.0f);
        if (!portal || portal->GetDBTableGUIDLow() != PortalSpawn || !portal->isSpawned() || !player->canSeeOrDetect(portal) ||
            !player->IsWithinLOSInMap(portal) || player->GetExactDist2d(portal) > 5.0f ||
            std::abs(player->GetPositionZ() - portal->GetPositionZ()) > 2.0f)
            return SPELL_FAILED_REQUIRES_AREA;
        return SPELL_CAST_OK;
    }

    void AwaitArrival(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
    }

    void AfterTransfer()
    {
        auto player = GetHitPlayer();
        if (!player || !player->HasPendingTeleport() || player != GetCaster())
            return;
        WorldLocation const& destination = player->GetTeleportDest();
        if (destination.GetMapId() != EasternKingdoms || destination.GetExactDist(&CaveEntrance) > 1.0f)
            return;
        player->AddQuestDelayedEvent(FieryReunion, 250, [player] { ConfirmPortalArrival(*player, 120); });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_elementium_depths_fire_portal::CheckController);
        OnEffectHitTarget += SpellEffectFn(spell_elementium_depths_fire_portal::AwaitArrival, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
        AfterHit += SpellHitFn(spell_elementium_depths_fire_portal::AfterTransfer);
    }
};

struct npc_elementium_depths_magmatooth : ScriptedAI
{
    explicit npc_elementium_depths_magmatooth(Creature* elemental) : ScriptedAI(elemental) { }

    void Reset() override { _rushTimer = 6000; }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (_rushTimer <= diff)
        {
            Unit* victim = me->getVictim();
            float const distance = me->GetExactDist(victim);
            if (distance >= 7.0f && distance <= 25.0f && me->CastSpell(victim, RushOfFlame, false) == SPELL_CAST_OK)
                _rushTimer = 12000;
            else
                _rushTimer = 1000;
        }
        else
            _rushTimer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _rushTimer = 6000;
};
}

void AddSC_elementium_depths_fire_portal()
{
    RegisterSpellScript(spell_elementium_depths_fire_portal);
    RegisterCreatureAI(npc_elementium_depths_magmatooth);
}
