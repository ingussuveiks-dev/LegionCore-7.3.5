#ifndef LEGIONCORE_LOST_ISLES_SNAPFLASH_H
#define LEGIONCORE_LOST_ISLES_SNAPFLASH_H

#include "Item.h"
#include "QuestObjectScope.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"

namespace LostIslesSnapflash
{
constexpr uint32 MapId = 648;
constexpr uint32 QuestId = 14031;
constexpr uint32 CameraItem = 49887;
constexpr uint32 Activate = 68280;
constexpr uint32 Relay = 68279;
constexpr uint32 Capture = 68281;
constexpr uint32 Flash = 68296;
constexpr uint32 BindSight = 70641;
constexpr uint32 Screen = 70649;

struct PhotoSite
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Detection;
};

constexpr PhotoSite Sites[] = {
    {37872, 240124, 70661}, {37895, 240123, 70678}, {37896, 240126, 70680}, {37897, 240125, 70681}
};

inline PhotoSite const* FindSite(Unit const* unit)
{
    auto const* camera = unit ? unit->ToCreature() : nullptr;
    if (!camera || camera->GetMapId() != MapId)
        return nullptr;
    for (auto const& site : Sites)
        if (camera->GetEntry() == site.Entry && camera->GetDBTableGUIDLow() == site.Spawn)
            return &site;
    return nullptr;
}

inline bool CanUseCamera(Player const* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetMapId() == MapId && player->GetZoneId() == 4720 &&
        player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(CameraItem, 1);
}

inline bool CanPhotograph(Player* player, Unit const* camera)
{
    auto const* site = FindSite(camera);
    if (!site || !CanUseCamera(player) || !camera->IsInWorld() || !camera->IsAlive() ||
        !player->HasAura(site->Detection) || player->GetQuestObjectiveData(QuestId, site->Entry))
        return false;

    auto const* use = sSpellMgr->GetSpellInfo(Activate);
    return use && player->InSamePhase(camera) &&
        player->IsWithinDistInMap(camera, use->Effects[EFFECT_0]->CalcRadius(player)) && player->IsWithinLOSInMap(camera);
}

inline void EndView(Unit& camera, ObjectGuid const& owner, Unit* player)
{
    camera.RemoveAurasDueToSpell(BindSight, owner);
    if (player)
        player->RemoveAurasDueToSpell(Screen, owner);
}

class spell_lost_isles_snapflash : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_snapflash);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Relay, Capture, Flash, BindSight, Screen});
    }

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        Item const* camera = GetCastItem();
        if (!CanUseCamera(player) || !camera || camera->GetEntry() != CameraItem || camera->GetOwnerGUID() != player->GetGUID() ||
            player->GetViewpoint() || player->HasAura(Screen) || player->FindCurrentSpellBySpellId(Capture))
            return SPELL_FAILED_CASTER_AURASTATE;
        return player->isMoving() ? SPELL_FAILED_MOVING : SPELL_CAST_OK;
    }

    void SelectCamera(std::list<WorldObject*>& targets)
    {
        auto* player = GetCaster()->ToPlayer();
        WorldObject* nearest = nullptr;
        for (auto* object : targets)
            if (object && CanPhotograph(player, object->ToUnit()) && (!nearest || player->GetExactDist(object) < player->GetExactDist(nearest)))
                nearest = object;
        targets.clear();
        if (nearest)
            targets.push_back(nearest);
    }

    void RequestPhoto(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        if (auto* camera = GetHitUnit(); CanPhotograph(player, camera))
            camera->CastSpell(player, Relay, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_snapflash::CheckCast);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lost_isles_snapflash::SelectCamera, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_snapflash::RequestPhoto, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_photo_capturing : public SpellScript
{
    PrepareSpellScript(spell_photo_capturing);

    void BeginPhoto(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* camera = GetCaster();
        auto* player = GetHitPlayer();
        if (!CanPhotograph(player, camera) || player->GetViewpoint() || player->HasAura(Screen) || player->isMoving())
            return;

        // A triggered channel is prepared now and applies its aura on its own update.
        if (auto const result = player->CastSpell(camera, Capture, true); result != SPELL_CAST_OK)
            TC_LOG_DEBUG("scripts", "Snapflash: failed to start channel at camera %u (%u)", camera->GetEntry(), uint32(result));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_photo_capturing::BeginPhoto, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class aura_lost_isles_snapflash : public AuraScript
{
    PrepareAuraScript(aura_lost_isles_snapflash);

    bool Load() override
    {
        return FindSite(GetUnitOwner()) != nullptr;
    }

    void Begin(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* caster = GetCaster();
        auto* player = caster ? caster->ToPlayer() : nullptr;
        auto* camera = GetTarget();
        if (CanPhotograph(player, camera) && !player->GetViewpoint() && !player->HasAura(Screen) &&
            player->FindCurrentSpellBySpellId(Capture))
        {
            _attempt = player->GetQuestCancellationReceipt(QuestId);
            _origin = player->GetPosition();
            player->CastSpell(player, Screen, true);
            player->CastSpell(camera, BindSight, true);
        }
    }

    Player* GetPhotographer() const
    {
        auto* caster = GetCaster();
        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !_attempt || _attempt->load() || _attempt != player->GetQuestCancellationReceipt(QuestId) ||
            player->GetViewpoint() != GetUnitOwner() || !player->HasAura(Screen, GetCasterGUID()) ||
            player->isMoving() || player->GetExactDist(&_origin) > 0.1f || !CanPhotograph(player, GetUnitOwner()))
            return nullptr;
        return player;
    }

    void Update(uint32)
    {
        if (!_flashed && !GetPhotographer())
            GetAura()->Remove();
    }

    void TakePhoto(AuraEffect const* effect)
    {
        PreventDefaultAction();
        if (_flashed)
            return;
        if (auto* player = GetPhotographer())
        {
            _flashed = true;
            if (auto const result = player->CastSpell(GetTarget(), Flash, true, nullptr, effect); result != SPELL_CAST_OK)
                TC_LOG_DEBUG("scripts", "Snapflash: failed to fire the shutter at camera %u (%u)", GetTarget()->GetEntry(), uint32(result));
        }
    }

    void ReleaseView(AuraEffect const*, AuraEffectHandleModes)
    {
        if (_attempt)
            EndView(*GetTarget(), GetCasterGUID(), GetCaster());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(aura_lost_isles_snapflash::Begin, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnAuraUpdate += AuraUpdateFn(aura_lost_isles_snapflash::Update);
        OnEffectPeriodic += AuraEffectPeriodicFn(aura_lost_isles_snapflash::TakePhoto, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(aura_lost_isles_snapflash::ReleaseView, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    Position _origin;
    bool _flashed = false;
};

class spell_ctu_snap_effect : public SpellScript
{
    PrepareSpellScript(spell_ctu_snap_effect);

    void CreditPhoto(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        auto* camera = GetHitUnit();
        auto const* trigger = GetTriggeredAuraEff();
        if (!CanPhotograph(player, camera) || !trigger || trigger->GetId() != Capture ||
            !trigger->GetTickNumber() || trigger->GetBase() != camera->GetAura(Capture, player->GetGUID()) ||
            player->GetViewpoint() != camera)
            return;

        auto const& site = *FindSite(camera);
        player->KilledMonsterCredit(site.Entry);
        if (player->GetQuestObjectiveData(QuestId, site.Entry))
            player->RemoveAurasDueToSpell(site.Detection);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ctu_snap_effect::CreditPhoto, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

#endif
