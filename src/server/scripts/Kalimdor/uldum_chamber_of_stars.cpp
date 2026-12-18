#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "UldumChamberOfStars.h"

namespace
{
using namespace UldumChamberOfStars;
constexpr uint32 Chamber = 5431, Obelisk = 5423;
constexpr uint32 OrbItem = 62054, OrbUse = 89314, Fade = 89315, CameraBeam = 89316, SiphonStars = 89317;
constexpr uint32 MoveCamera = 89322, ObeliskCredit = 89324, CreditEntry = 46283;
constexpr uint32 CameraProperties = 3054, Mechanism = 206501;
constexpr uint32 Harrison = 48034, Lifetime = 65000;
constexpr uint64 MechanismSpawn = 36921, HarrisonSpawn = 19616942;

Position const ChamberRail{-9310.85f, -1552.06f, -169.209f};
Position const InsideCamera{-9307.85f, -1552.06f, -154.25f, 0.05f};
Position const OutsideCamera{-9328.38f, -1590.56f, 130.016f};
Position const Exit{-9323.43f, -1590.56f, 65.4516f, 1.57f};

bool NeedsActivation(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.IsActiveQuest(QuestId) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool AtMechanism(Player const& player)
{
    if (player.GetAreaId() != Chamber || player.GetExactDist(&ChamberRail) >= 18.f)
        return false;
    std::list<GameObject*> mechanisms;
    player.GetGameObjectListWithEntryInGrid(mechanisms, Mechanism, 75.f);
    return std::any_of(mechanisms.begin(), mechanisms.end(), [&player](GameObject const* mechanism)
    {
        return mechanism->GetDBTableGUIDLow() == MechanismSpawn && mechanism->isSpawned() && player.InSamePhase(mechanism);
    });
}

Creature* PersonalCamera(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Camera))
        if (auto* camera = ObjectAccessor::GetCreature(player, guid); camera && !camera->IsDespawn() &&
            camera->HasQuestObjectScope() && !camera->IsQuestObjectExpired() && camera->ToTempSummon() &&
            camera->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return camera;
    return nullptr;
}

TempSummon* PublishCamera(Player& player)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(CameraProperties);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(),
        Camera, 0, player.GetTeam(), InsideCamera.GetPositionX(), InsideCamera.GetPositionY(),
        InsideCamera.GetPositionZ(), InsideCamera.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetHomePosition(InsideCamera);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    actor->SetCanFly(true);
    actor->SetDisableGravity(true);
    actor->setActive(true);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!player.GetMap()->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

enum CameraPhase : uint8
{
    WaitingForFade,
    WatchingMechanism,
    WatchingExterior,
    WaitingForPlayerArrival,
    Finished,
};

struct npc_uldum_stars_camera : ScriptedAI
{
    explicit npc_uldum_stars_camera(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32) override
    {
        auto* player = Owner();
        if (!player || !NeedsActivation(*player) || !AtMechanism(*player) || player->GetViewpoint() || _started)
            return;
        _started = player->CastSpell(player, Fade, true) == SPELL_CAST_OK;
    }

    uint32 GetData(uint32) const override { return _phase; }

    void UpdateAI(uint32 diff) override
    {
        if (!_started || _phase == Finished)
            return;
        auto* player = Owner();
        if (!player || !NeedsActivation(*player) || me->IsQuestObjectExpired() ||
            (_phase < WaitingForPlayerArrival && !AtMechanism(*player)))
        {
            Finish(player);
            return;
        }

        if (diff < _wait)
        {
            _wait -= diff;
            return;
        }
        switch (_phase)
        {
            case WaitingForFade:
                player->SetViewpoint(me, true);
                if (player->GetViewpoint() != me || !me->AddAura(CameraBeam, me) || !me->AddAura(SiphonStars, me))
                {
                    Finish(player);
                    return;
                }
                _phase = WatchingMechanism;
                _wait = 18000;
                break;
            case WatchingMechanism:
                if (player->CastSpell(player, Fade, true) != SPELL_CAST_OK || me->CastSpell(me, MoveCamera, true) != SPELL_CAST_OK)
                {
                    Finish(player);
                    return;
                }
                _phase = WatchingExterior;
                _wait = 12000;
                break;
            case WatchingExterior:
                if (me->GetExactDist(&OutsideCamera) >= 2.f || player->GetViewpoint() != me)
                {
                    Finish(player);
                    return;
                }
                player->SetViewpoint(me, false);
                if (!player->TeleportTo(MapId, Exit.GetPositionX(), Exit.GetPositionY(), Exit.GetPositionZ(), Exit.GetOrientation(), TELE_TO_SPELL))
                {
                    Finish(player);
                    return;
                }
                _phase = WaitingForPlayerArrival;
                _wait = 500;
                break;
            case WaitingForPlayerArrival:
                if (player->HasPendingTeleport() && _arrivalChecks++ < 15)
                {
                    _wait = 500;
                    return;
                }
                if (!player->HasPendingTeleport() && player->GetAreaId() == Obelisk && player->GetExactDist(&Exit) < 3.f)
                    me->CastSpell(player, ObeliskCredit, true);
                Finish(player);
                break;
            default:
                break;
        }
    }

private:
    Player* Owner() const
    {
        auto* camera = me->ToTempSummon();
        return camera ? ObjectAccessor::GetPlayer(*me, camera->GetSummonerGUID()) : nullptr;
    }

    void Finish(Player* player)
    {
        _phase = Finished;
        if (player && player->GetViewpoint() == me)
            player->SetViewpoint(me, false);
        me->DespawnOrUnsummon();
    }

    bool _started = false;
    CameraPhase _phase = WaitingForFade;
    uint32 _wait = 3700;
    uint8 _arrivalChecks = 0;
};

class spell_uldum_orbs_of_the_stars : public SpellScript
{
    PrepareSpellScript(spell_uldum_orbs_of_the_stars);

    SpellCastResult CheckUse()
    {
        auto* owner = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        if (!owner || !item || item->GetEntry() != OrbItem || item->GetOwnerGUID() != owner->GetGUID() ||
            !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) || !NeedsActivation(*owner) ||
            !AtMechanism(*owner) || owner->HasPendingTeleport() || owner->GetViewpoint() ||
            owner->HasAura(OrbUse) || PersonalCamera(*owner))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_uldum_orbs_of_the_stars::CheckUse); }
};

class aura_uldum_orbs_of_the_stars : public AuraScript
{
    PrepareAuraScript(aura_uldum_orbs_of_the_stars);

    bool Load() override
    {
        if (auto* owner = GetUnitOwner()->ToPlayer(); owner && NeedsActivation(*owner))
            _attempt = owner->GetQuestCancellationReceipt(QuestId);
        return bool(_attempt);
    }

    void Activate(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* owner = GetTarget()->ToPlayer();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !owner || !NeedsActivation(*owner) ||
            !AtMechanism(*owner) || owner->HasPendingTeleport() || owner->GetViewpoint() || PersonalCamera(*owner) ||
            _attempt->load(std::memory_order_acquire) || owner->GetQuestCancellationReceipt(QuestId) != _attempt ||
            !owner->HasItemCount(OrbItem, 1, false))
            return;
        if (auto* camera = PublishCamera(*owner); camera && camera->AI())
            camera->AI()->DoAction(1);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(aura_uldum_orbs_of_the_stars::Activate, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_uldum_stars_credit : public SpellScript
{
    PrepareSpellScript(spell_uldum_stars_credit);

    SpellCastResult Check()
    {
        auto* camera = GetCaster()->ToTempSummon();
        auto* target = GetExplTargetUnit();
        auto* player = target ? target->ToPlayer() : nullptr;
        if (!camera || !player || camera->GetEntry() != Camera || camera->GetSummonerGUID() != player->GetGUID() ||
            !camera->HasQuestObjectScope() || camera->IsQuestObjectExpired() || !camera->AI() ||
            camera->AI()->GetData(0) != WaitingForPlayerArrival || !NeedsActivation(*player) || player->HasPendingTeleport() ||
            player->GetAreaId() != Obelisk || player->GetExactDist(&Exit) >= 3.f)
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_uldum_stars_credit::Check); }
};

struct npc_uldum_stars_harrison : ScriptedAI
{
    explicit npc_uldum_stars_harrison(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetDBTableGUIDLow() != HarrisonSpawn || me->GetEntry() != Harrison)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(QuestId));
    }
};
}

void AddSC_uldum_chamber_of_stars()
{
    RegisterCreatureAI(npc_uldum_stars_camera);
    RegisterCreatureAI(npc_uldum_stars_harrison);
    RegisterSpellScript(spell_uldum_orbs_of_the_stars);
    RegisterAuraScript(aura_uldum_orbs_of_the_stars);
    RegisterSpellScript(spell_uldum_stars_credit);
}
