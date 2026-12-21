// DRAENOR START LOCATION FOR THE HORDE + GARRIZONE

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "CreatureTextMgr.h"
#include "ConditionMgr.h"
#include "DenOfWolves.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Item.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include <mutex>

namespace
{
constexpr uint32 CutEmOut = 36516;
constexpr uint32 BloodstainedKnife = 116246;
constexpr uint32 PristineClefthoofHide = 116195;
constexpr uint32 WoolyClefthoof = 72162;
constexpr uint32 CutClefthoofHide = 171204;
constexpr uint32 WolvesAndWarriors = 34402;
constexpr uint32 FrostfireRidge = 1116;
constexpr uint32 FrostfireRidgeZone = 6720;
constexpr uint32 DurotanStartArea = 7765;
constexpr uint32 DurotanRideSpell = 158228;
constexpr uint32 DurotanRideScene = 594;
constexpr uint32 DurotanRideCredit = 78407;
constexpr uint32 Smeltcraft = 33838;
constexpr uint32 NashraMiningPick = 108736;
constexpr uint32 FomicOreDeposit = 226872;
constexpr uint32 SmeltcraftSceneAura = 154640;
constexpr uint32 InitiateNashra = 74977;
constexpr uint32 WeaponsmithNashra = 76452;
constexpr uint32 InitiateNashraSpawn = 25310210;
constexpr uint32 WeaponsmithNashraSpawn = 25310211;
constexpr uint32 SmeltcraftScene = 444;
constexpr uint32 SmeltcraftScenePackage = 705;
constexpr uint32 BonesOfAgurak = 6994;
constexpr uint32 EndOfYourRope = 34070;
constexpr uint32 BarbedHarpoon = 109082;
constexpr uint32 HarpoonThrow = 156304;
constexpr uint32 WarRylak = 77122;
constexpr uint32 SkyRider = 77111;
Position const RideStart(5435.16f, 4949.4f, 64.7644f, 0.0f);
Position const RideDestination(5611.71f, 4525.86f, 120.264f, 0.0f);
std::mutex RideAttemptsMutex;
std::unordered_map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> RideAttempts;

bool NeedsSkyRiders(Player const* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetMapId() == FrostfireRidge && player->GetAreaId() == BonesOfAgurak &&
        player->GetQuestStatus(EndOfYourRope) == QUEST_STATUS_INCOMPLETE;
}

struct npc_frostfire_agurak_sky_rider : ScriptedAI
{
    explicit npc_frostfire_agurak_sky_rider(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType) override
    {
        if (!_landed)
            damage = 0;
    }

    bool CanUnseat(Creature const& rylak) const
    {
        return !_lifetime && me->IsAlive() && me->GetVehicleBase() == &rylak;
    }

    void Unseat(Player& player, Creature& rylak, Position const& landing)
    {
        if (!CanUnseat(rylak))
            return;

        me->ExitVehicle();
        if (me->GetVehicle())
            return;

        _harpooner = player.GetGUID();
        _landing = landing;
        _landingTimeout = 8000;
        _lifetime = 90000;
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        me->GetMotionMaster()->MoveJump(_landing, 26.0f, 4.0f, HarpoonThrow, true);
        rylak.DespawnOrUnsummon(10s, 30s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != HarpoonThrow || !_landingTimeout || me->GetExactDist(&_landing) > 1.0f)
            return;

        _landingTimeout = 0;
        _landed = true;
        me->SetHomePosition(_landing);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        if (auto player = ObjectAccessor::GetPlayer(*me, _harpooner))
            if (NeedsSkyRiders(player) && me->IsWithinDistInMap(player, 25.0f) && me->IsWithinLOSInMap(player))
                AttackStart(player);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_lifetime)
        {
            // Failed boarding and departures other than a harpoon must not leave a rider in the air.
            if (me->GetVehicle())
                _unseatedTime = 0;
            else if ((_unseatedTime += diff) >= 5000)
                me->DespawnOrUnsummon();
            return;
        }

        if ((_landingTimeout && _landingTimeout <= diff) || _lifetime <= diff)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_landingTimeout)
            _landingTimeout -= diff;
        _lifetime -= diff;
        if (_landed && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _harpooner;
    Position _landing;
    uint32 _unseatedTime = 0;
    uint32 _landingTimeout = 0;
    uint32 _lifetime = 0;
    bool _landed = false;
};

class spell_frostfire_agurak_harpoon : public SpellScript
{
    PrepareSpellScript(spell_frostfire_agurak_harpoon);

    npc_frostfire_agurak_sky_rider* FindRider(Creature* rylak)
    {
        if (!rylak || rylak->GetEntry() != WarRylak || !rylak->IsAlive() || !rylak->GetVehicleKit() ||
            !rylak->GetCreatureData() || rylak->GetCreatureData()->areaId != BonesOfAgurak)
            return nullptr;

        auto passenger = rylak->GetVehicleKit()->GetPassenger(0);
        if (!passenger || passenger->GetEntry() != SkyRider)
            return nullptr;

        auto rider = CAST_AI(npc_frostfire_agurak_sky_rider, passenger->ToCreature()->AI());
        return rider && rider->CanUnseat(*rylak) ? rider : nullptr;
    }

    bool FindLanding(Player& player, Creature const& rylak, Position& landing)
    {
        landing = player.GetFirstCollisionPosition(2.5f, player.GetRelativeAngle(&rylak));
        float const height = player.GetHeight(landing.GetPositionX(), landing.GetPositionY(),
            player.GetPositionZ() + 2.0f, true, 6.0f);
        if (height <= INVALID_HEIGHT || std::abs(height - player.GetPositionZ()) > 4.0f)
            return false;

        landing.Relocate(landing.GetPositionX(), landing.GetPositionY(), height, landing.GetAngle(&rylak));
        return rylak.IsWithinLOS(landing.GetPositionX(), landing.GetPositionY(), height + 1.0f);
    }

    SpellCastResult CheckThrow()
    {
        auto player = GetCaster()->ToPlayer();
        auto item = GetCastItem();
        auto target = GetExplTargetUnit();
        auto rylak = target ? target->ToCreature() : nullptr;
        Position landing;
        if (!NeedsSkyRiders(player) || !item || item->GetEntry() != BarbedHarpoon ||
            item->GetOwnerGUID() != player->GetGUID() || !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) ||
            !FindRider(rylak) || !FindLanding(*player, *rylak, landing))
            return SPELL_FAILED_BAD_TARGETS;

        auto attempt = player->GetQuestCancellationReceipt(EndOfYourRope);
        if (!attempt || (_attempt && _attempt != attempt))
            return SPELL_FAILED_BAD_TARGETS;

        _attempt = attempt;
        return SPELL_CAST_OK;
    }

    void UnseatRider()
    {
        auto player = GetCaster()->ToPlayer();
        auto rylak = GetHitCreature();
        auto rider = FindRider(rylak);
        Position landing;
        if (rider && NeedsSkyRiders(player) && _attempt && _attempt == player->GetQuestCancellationReceipt(EndOfYourRope) &&
            GetHitAura() && FindLanding(*player, *rylak, landing))
            rider->Unseat(*player, *rylak, landing);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_frostfire_agurak_harpoon::CheckThrow);
        AfterHit += SpellHitFn(spell_frostfire_agurak_harpoon::UnseatRider);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

bool NeedsClefthoofHide(Player const* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetMapId() == FrostfireRidge && player->GetZoneId() == FrostfireRidgeZone &&
        player->GetQuestStatus(CutEmOut) == QUEST_STATUS_INCOMPLETE && player->HasQuestForItem(PristineClefthoofHide);
}

bool CanCutClefthoof(Player const* player, Creature* corpse)
{
    return NeedsClefthoofHide(player) && corpse && corpse->IsInWorld() && corpse->GetEntry() == WoolyClefthoof &&
        corpse->getDeathState() == CORPSE && corpse->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE) &&
        corpse->hasLootRecipient() && corpse->isTappedBy(player) && player->IsWithinLOSInMap(corpse);
}

class condition_frostfire_clefthoof_corpse : public ConditionScript
{
public:
    condition_frostfire_clefthoof_corpse() : ConditionScript("condition_frostfire_clefthoof_corpse") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto const corpse = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToCreature() : nullptr;
        auto const player = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToPlayer() : nullptr;
        return CanCutClefthoof(player, corpse) && !corpse->HasAura(CutClefthoofHide);
    }
};

constexpr uint32 DiamondsAreForever = 36380;
constexpr uint32 OrolakCraftCredit = 170399;

bool IsOriginalOrolak(Creature const& creature)
{
    return creature.GetMapId() == FrostfireRidge &&
        (creature.GetDBTableGUIDLow() == 336468 || creature.GetDBTableGUIDLow() == 345447);
}

class OrolakAI : public ScriptedAI
{
public:
    explicit OrolakAI(Creature* creature) : ScriptedAI(creature) { }

    void StartCraft(Player& player)
    {
        if (!CanWatchCraft(player))
            return;

        auto attempt = player.GetQuestCancellationReceipt(DiamondsAreForever);
        if (!attempt)
            return;

        auto& pending = _crafts[player.GetGUID()];
        if (pending.Attempt.lock() == attempt)
            return;

        pending = {attempt, 6000};
        if (!_previousEmote)
        {
            _previousEmote = me->GetUInt32Value(UNIT_FIELD_EMOTE_STATE);
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_WORK);
        }
    }

    void Reset() override
    {
        _crafts.clear();
        FinishEmote();
    }

    void UpdateAI(uint32 diff) override
    {
        for (auto it = _crafts.begin(); it != _crafts.end();)
        {
            auto player = ObjectAccessor::GetPlayer(*me, it->first);
            auto attempt = it->second.Attempt.lock();
            if (!player || !attempt || !CanWatchCraft(*player) ||
                player->GetQuestCancellationReceipt(DiamondsAreForever) != attempt ||
                me->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) != EMOTE_STATE_WORK)
            {
                it = _crafts.erase(it);
                continue;
            }

            if (it->second.Remaining > diff)
            {
                it->second.Remaining -= diff;
                ++it;
                continue;
            }

            player->CastSpell(player, OrolakCraftCredit, true);
            it = _crafts.erase(it);
        }

        if (_crafts.empty())
            FinishEmote();
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    struct Craft
    {
        std::weak_ptr<QuestCancellationReceipt const> Attempt;
        uint32 Remaining = 0;
    };

    bool CanWatchCraft(Player& player) const
    {
        return IsOriginalOrolak(*me) && me->IsAlive() && !me->isInCombat() && player.GetTeam() == HORDE &&
            player.IsAlive() && player.CanContact() && !player.HasPendingTeleport() &&
            player.GetQuestStatus(DiamondsAreForever) == QUEST_STATUS_INCOMPLETE &&
            me->IsWithinDistInMap(&player, 12.0f) && player.IsWithinLOSInMap(me);
    }

    void FinishEmote()
    {
        if (_previousEmote && me->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == EMOTE_STATE_WORK)
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, *_previousEmote);
        _previousEmote.reset();
    }

    std::unordered_map<ObjectGuid, Craft> _crafts;
    Optional<uint32> _previousEmote;
};

class npc_frostfire_orolak : public CreatureScript
{
public:
    npc_frostfire_orolak() : CreatureScript("npc_frostfire_orolak") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        constexpr uint32 LocatingTheLapidarist = 36352;
        constexpr uint32 PendantForOrolak = 115489;
        constexpr uint32 PendantOwnerLocated = 85323;
        if (IsOriginalOrolak(*creature) &&
            player->GetTeam() == HORDE && player->IsAlive() && player->IsWithinLOSInMap(creature) &&
            player->GetQuestStatus(LocatingTheLapidarist) == QUEST_STATUS_INCOMPLETE &&
            player->HasItemCount(PendantForOrolak, 1, false))
            player->KilledMonsterCredit(PendantOwnerLocated);

        if (auto ai = dynamic_cast<OrolakAI*>(creature->AI()))
            ai->StartCraft(*player);
        return false;
    }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == DiamondsAreForever)
            if (auto ai = dynamic_cast<OrolakAI*>(creature->AI()))
                ai->StartCraft(*player);
        return false;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new OrolakAI(creature);
    }
};

class spell_frostfire_cut_clefthoof_hide : public SpellScriptLoader
{
public:
    spell_frostfire_cut_clefthoof_hide() : SpellScriptLoader("spell_frostfire_cut_clefthoof_hide") { }

    class KnifeSpell : public SpellScript
    {
        PrepareSpellScript(KnifeSpell);

        SpellCastResult CheckKnife()
        {
            auto const player = GetCaster()->ToPlayer();
            auto const knife = GetCastItem();
            if (!NeedsClefthoofHide(player) || !knife || knife->GetEntry() != BloodstainedKnife ||
                knife->GetOwnerGUID() != player->GetGUID() || !Player::IsInventoryPos(knife->GetBagSlot(), knife->GetSlot()))
                return SPELL_FAILED_BAD_TARGETS;

            auto receipt = player->GetQuestCancellationReceipt(CutEmOut);
            if (!receipt || (_attempt && _attempt != receipt))
                return SPELL_FAILED_BAD_TARGETS;
            _attempt = receipt;
            return SPELL_CAST_OK;
        }

        void CheckBeforeTransform()
        {
            auto const corpse = GetHitCreature();
            _alreadyCut = corpse && corpse->HasAura(CutClefthoofHide);
        }

        void StoreHide()
        {
            // The death-persistent native transform marks this corpse until its normal removal.
            if (_alreadyCut || !GetHitAura())
                return;

            auto player = GetCaster()->ToPlayer();
            auto corpse = GetHitCreature();
            if (!CanCutClefthoof(player, corpse) || !_attempt || _attempt != player->GetQuestCancellationReceipt(CutEmOut))
            {
                PreventHitAura();
                return;
            }

            ItemPosCountVec destination;
            auto const error = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, PristineClefthoofHide, 1);
            if (error == EQUIP_ERR_OK)
                if (auto hide = player->StoreNewItem(destination, PristineClefthoofHide, true))
                {
                    player->SendNewItem(hide, 1, true, false);
                    return;
                }

            PreventHitAura();
            if (error != EQUIP_ERR_OK)
                player->SendEquipError(error, nullptr, nullptr, PristineClefthoofHide);
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(KnifeSpell::CheckKnife);
            BeforeHit += SpellHitFn(KnifeSpell::CheckBeforeTransform);
            AfterHit += SpellHitFn(KnifeSpell::StoreHide);
        }

        bool _alreadyCut = false;
        std::shared_ptr<QuestCancellationReceipt const> _attempt;
    };

    SpellScript* GetSpellScript() const override
    {
        return new KnifeSpell();
    }
};

bool NeedsDurotanRide(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && !player->IsSpectator() &&
        player->GetTeam() == HORDE && player->GetMapId() == FrostfireRidge &&
        player->GetQuestStatus(WolvesAndWarriors) == QUEST_STATUS_INCOMPLETE &&
        !player->GetQuestObjectiveData(WolvesAndWarriors, DurotanRideCredit);
}

void CreditDurotanArrival(Player* player)
{
    if (!NeedsDurotanRide(player) || player->IsFlying() || player->GetVehicle() || player->HasPendingTeleport() ||
        player->GetExactDist(RideDestination) > 25.0f)
        return;

    auto const receipt = player->GetQuestCancellationReceipt(WolvesAndWarriors);
    {
        std::lock_guard lock(RideAttemptsMutex);
        auto const attempt = RideAttempts.find(player->GetGUID());
        if (!receipt || attempt == RideAttempts.end() || attempt->second.lock() != receipt)
            return;
        RideAttempts.erase(attempt);
    }

    player->KilledMonsterCredit(DurotanRideCredit);
}

class spell_frostfire_durotan_ride : public SpellScriptLoader
{
public:
    spell_frostfire_durotan_ride() : SpellScriptLoader("spell_frostfire_durotan_ride") { }

    class RideSpell : public SpellScript
    {
        PrepareSpellScript(RideSpell);

        SpellCastResult CheckStart()
        {
            auto const player = GetCaster()->ToPlayer();
            return NeedsDurotanRide(player) && !player->IsFlying() && !player->HasPendingTeleport() &&
                player->GetExactDist(RideStart) <= 35.0f
                ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
        }

        void WaitForRide(SpellEffIndex effect)
        {
            PreventHitDefaultEffect(effect);
        }

        void RememberStart()
        {
            auto const player = GetCaster()->ToPlayer();
            if (!NeedsDurotanRide(player) || !player->HasAura(DurotanRideSpell))
                return;

            auto const receipt = player->GetQuestCancellationReceipt(WolvesAndWarriors);
            if (receipt)
            {
                std::lock_guard lock(RideAttemptsMutex);
                RideAttempts[player->GetGUID()] = receipt;
            }
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(RideSpell::CheckStart);
            OnEffectHitTarget += SpellEffectFn(RideSpell::WaitForRide, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
            AfterCast += SpellCastFn(RideSpell::RememberStart);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new RideSpell();
    }
};

class scene_durotan_ride : public SceneTriggerScript
{
public:
    scene_durotan_ride() : SceneTriggerScript("scene_durotan_ride") { }

    bool OnTrigger(Player* player, SpellScene const* /*scene*/, std::string type) override
    {
        if (type == "DurotanDeparts" && player->HasAura(DurotanRideSpell))
            CreditDurotanArrival(player);
        return false;
    }
};

class player_durotan_ride : public PlayerScript
{
public:
    player_durotan_ride() : PlayerScript("player_durotan_ride") { }

    void OnUpdateZone(Player* player, uint32 zone, uint32 area) override
    {
        if (zone != FrostfireRidgeZone || area != DurotanStartArea || !NeedsDurotanRide(player) ||
            player->HasAura(DurotanRideSpell) || player->GetExactDist(RideStart) > 35.0f)
            return;

        if (player->HasSceneStatus(DurotanRideScene, SCENE_COMPLETE))
        {
            auto const receipt = player->GetQuestCancellationReceipt(WolvesAndWarriors);
            std::lock_guard lock(RideAttemptsMutex);
            auto const attempt = RideAttempts.find(player->GetGUID());
            if (receipt && attempt != RideAttempts.end() && attempt->second.lock() == receipt)
                return;
        }

        player->CastSpell(player, DurotanRideSpell, true);
    }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->GetMapId() == FrostfireRidge && player->HasSceneStatus(DurotanRideScene, SCENE_COMPLETE))
            CreditDurotanArrival(player);
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard lock(RideAttemptsMutex);
        RideAttempts.erase(player->GetGUID());
    }
};
}

namespace
{
constexpr uint32 SongOfFrostAndFire = 33815;
constexpr uint32 DurotanIntroduction = 578;
constexpr uint32 DurotanIntroductionPackage = 771;
constexpr uint32 FirstDurotan = 78272;
constexpr uint64 FirstDurotanSpawn = 344679;
constexpr uint8 DurotanGreeting = 3;
Position const IntroductionStart(5540.101563f, 5012.244629f, 12.881217f, 5.009095f);

struct DurotanIntroductionAttempt
{
    std::weak_ptr<QuestCancellationReceipt const> Receipt;
    bool LeftCamp = false;
    bool IntroductionSignaled = false;
};

std::mutex IntroductionAttemptsMutex;
std::unordered_map<ObjectGuid, DurotanIntroductionAttempt> IntroductionAttempts;

class player_durotan_introduction : public PlayerScript
{
public:
    player_durotan_introduction() : PlayerScript("player_durotan_introduction") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        bool const active = player->GetMapId() == FrostfireRidge && player->IsActiveQuest(SongOfFrostAndFire);
        if (!active && !player->HasSceneStatus(DurotanIntroduction, SCENE_LAUNCH))
            return;

        auto const receipt = active ? player->GetQuestCancellationReceipt(SongOfFrostAndFire) : nullptr;
        std::lock_guard lock(IntroductionAttemptsMutex);
        auto attempt = IntroductionAttempts.find(player->GetGUID());
        if (attempt != IntroductionAttempts.end() && (!receipt || attempt->second.Receipt.lock() != receipt))
        {
            player->SendSpellScene(DurotanIntroduction, nullptr, false, nullptr);
            IntroductionAttempts.erase(attempt);
            attempt = IntroductionAttempts.end();
        }

        if (!receipt || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(SongOfFrostAndFire) != QUEST_STATUS_INCOMPLETE)
            return;

        if (attempt != IntroductionAttempts.end() && attempt->second.IntroductionSignaled &&
            player->GetExactDist(RideStart) <= 30.0f)
        {
            Creature* durotan = player->FindNearestCreature(FirstDurotan, 35.0f);
            if (durotan && durotan->GetDBTableGUIDLow() == FirstDurotanSpawn && player->InSamePhase(durotan))
            {
                player->KilledMonsterCredit(FirstDurotan, ObjectGuid::Empty);
                sCreatureTextMgr->SendChat(durotan, DurotanGreeting, player->GetGUID(),
                    CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                return;
            }
        }

        float const distance = player->GetExactDist(IntroductionStart);
        if (attempt != IntroductionAttempts.end() && distance > 40.0f)
            attempt->second.LeftCamp = true;
        if (distance > 15.0f || (attempt != IntroductionAttempts.end() && !attempt->second.LeftCamp))
            return;

        SpellScene const* scene = sSpellMgr->GetSpellScene(DurotanIntroduction);
        if (!scene || scene->SceneScriptPackageID != DurotanIntroductionPackage)
            return;

        player->SendSpellScene(DurotanIntroduction, nullptr, false, nullptr);
        Position start = IntroductionStart;
        player->SendSpellScene(DurotanIntroduction, nullptr, true, &start);
        IntroductionAttempts[player->GetGUID()] = {receipt};
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard lock(IntroductionAttemptsMutex);
        IntroductionAttempts.erase(player->GetGUID());
    }
};

class sceneTrigger_q33815 : public SceneTriggerScript
{
public:
    sceneTrigger_q33815() : SceneTriggerScript("sceneTrigger_q33815") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string type) override
    {
        if (type != "durotanIntroduced" || scene->MiscValue != DurotanIntroduction ||
            scene->SceneScriptPackageID != DurotanIntroductionPackage || player->GetMapId() != FrostfireRidge ||
            !player->IsAlive() || player->HasPendingTeleport() ||
            player->GetQuestStatus(SongOfFrostAndFire) != QUEST_STATUS_INCOMPLETE)
            return true;

        auto const receipt = player->GetQuestCancellationReceipt(SongOfFrostAndFire);
        std::lock_guard lock(IntroductionAttemptsMutex);
        auto const attempt = IntroductionAttempts.find(player->GetGUID());
        if (receipt && attempt != IntroductionAttempts.end() && attempt->second.Receipt.lock() == receipt)
            attempt->second.IntroductionSignaled = true;
        return true;
    }
};
}

void AddSC_frostfire_durotan_introduction()
{
    new player_durotan_introduction();
    new sceneTrigger_q33815();
}

// 230527
class go_wod_q34375 : public GameObjectScript
{
public:
    go_wod_q34375() : GameObjectScript("go_wod_q34375") { }

    struct go_wod_q34375AI : public GameObjectAI
    {
        go_wod_q34375AI(GameObject* go) : GameObjectAI(go)
        {

        }

        enum data
        {
            SPELL_SUMMON = 160657,
            NPC_TREE = 79525,
            __QUEST = 34375,
        };

        EventMap events;
        ObjectGuid treeGUID;

        void InitializeAI()
        { 
            Reset();
            events.RescheduleEvent(TEXT_GENERIC_2, 1000);

            go->m_invisibility.AddFlag(INVISIBILITY_UNK7);
            go->m_invisibility.AddValue(INVISIBILITY_UNK7, 1000);
        }

        bool GossipUse(Player* player) override
        {
            if (player->GetQuestStatus(__QUEST) != QUEST_STATUS_INCOMPLETE)
                return true;

            Creature * tree = go->GetMap()->GetCreature(treeGUID);

            if (!tree 
                || !tree->IsAlive()
                || tree->GetUInt32Value(UNIT_FIELD_STATE_SPELL_VISUAL_ID))
                return true;
            player->KillCreditGO(go->GetEntry(), go->GetGUID());

            tree->SetUInt32Value(UNIT_FIELD_STATE_SPELL_VISUAL_ID, 39303);
            player->CastSpell(player, go->GetGOInfo()->GetSpell(), true);
            events.RescheduleEvent(TEXT_GENERIC_1, 15000);

            go->UseDoorOrButton(30, false, player);
            go->SetUInt32Value(GAMEOBJECT_FIELD_STATE_SPELL_VISUAL_ID, 8743);
            return true;
        }

        void UpdateAI(uint32 diff)
        {
            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == TEXT_GENERIC_1)
                {
                    if (Creature * tree = go->GetMap()->GetCreature(treeGUID))
                    {
                        tree->SetUInt32Value(UNIT_FIELD_STATE_SPELL_VISUAL_ID, 0);
                        tree->SetCorpseDelay(0);
                        tree->SetRespawnDelay(30);
                        tree->ForcedDespawn();
                    }
                }else
                { 
                    if (Creature *tree = go->FindNearestCreature(NPC_TREE, 5.0f))
                    {
                        tree->SetUInt32Value(UNIT_FIELD_STATE_SPELL_VISUAL_ID, 0);
                        treeGUID = tree->GetGUID();
                        if (!tree->IsAlive())
                            tree->Respawn();
                    }
                    else
                    {
                        Position pos = go->GetRandomNearPosition(5.0f);
                        if (TempSummon* summon = go->SummonCreature(NPC_TREE, pos))
                            treeGUID = summon->GetGUID();
                    }
                }
            }
        }
    };

    GameObjectAI* GetAI(GameObject* go) const
    {
        return new go_wod_q34375AI(go);
    }
};

// 79526
class mob_wod_q34375 : public CreatureScript
{
public:
    mob_wod_q34375() : CreatureScript("mob_wod_q34375") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_wod_q34375AI(creature);
    }

    struct mob_wod_q34375AI : public ScriptedAI
    {

        mob_wod_q34375AI(Creature* creature) : ScriptedAI(creature)
        {
        }

        enum data
        {
            SOUNDID = 7514,
            NPC_TREE = 79525
        };

        ObjectGuid treeGUID;
        void MovementInform(uint32 type, uint32 /*id*/)
        {
            if (type != POINT_MOTION_TYPE)
                return;
            if (Creature * tree = me->GetMap()->GetCreature(treeGUID))
                me->SetFacingToObject(tree);
            me->HandleEmoteCommand(EMOTE_STATE_WORK_CHOPWOOD_2);
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_WORK_CHOPWOOD_2);
        }

        void IsSummonedBy(Unit* summoner)
        {
            Player *player = summoner->ToPlayer();
            if (!player)
            {
                me->MonsterSay("SCRIPT::mob_wod_q34375 summoner is not player", LANG_UNIVERSAL, ObjectGuid::Empty);
                return;
            }
            me->PlayDirectSound(SOUNDID, player);
            if (Creature *tree = player->FindNearestCreature(NPC_TREE, 10.0f))
            {
                Position pos = tree->GetRandomNearPosition(5.0f);
                me->GetMotionMaster()->MovePoint(1, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
                treeGUID = tree->GetGUID();
            }
        }
    };
};

//80582
class npc_q34462 : public CreatureScript
{
public:
    npc_q34462() : CreatureScript("npc_q34462") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_q34462AI(creature);
    }

    struct npc_q34462AI : public ScriptedAI
    {
        npc_q34462AI(Creature* creature) : ScriptedAI(creature) {}

        EventMap _events;

        void IsSummonedBy(Unit* summoner) override
        {
            Player* player = summoner->ToPlayer();
            if (!player)
                return;

            me->PlayOneShotAnimKit(655);
            me->AddPlayerInPersonnalVisibilityList(player->GetGUID());
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0);
            me->DespawnOrUnsummon(15000);
            _events.RescheduleEvent(EVENT_1, 5000);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            if (_events.ExecuteEvent() == EVENT_1)
                me->GetMotionMaster()->MovePoint(1, 5733.759f, 4133.515f, 60.66695f);
        }
    };
};

void AddSC_frostwall_olin()
{
    new npc_q34462();
}

void AddSC_frostfire_agurak_harpoon()
{
    RegisterCreatureAI(npc_frostfire_agurak_sky_rider);
    RegisterSpellScript(spell_frostfire_agurak_harpoon);
}

namespace
{
bool IsFomicDeposit(GameObject const* ore)
{
    return ore && ore->GetEntry() == FomicOreDeposit && ore->GetMapId() == FrostfireRidge && ore->GetZoneId() == FrostfireRidgeZone;
}

bool CanSeeFomicOre(Player const* player)
{
    return player && player->GetQuestStatus(Smeltcraft) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(NashraMiningPick, 1);
}

bool CanMineFomicOre(Player* player, GameObject const& ore)
{
    return CanSeeFomicOre(player) && player->IsAlive() && player->CanContact() && !player->IsSpectator() && ore.isSpawned() &&
        player->InSamePhase(&ore) && ore.IsWithinDistInMap(player, ore.GetInteractionDistance()) &&
        player->IsWithinLOSInMap(&ore);
}

struct npc_frostfire_nashra : public ScriptedAI
{
    explicit npc_frostfire_nashra(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const initiate = me->GetEntry() == InitiateNashra && me->GetDBTableGUIDLow() == InitiateNashraSpawn;
        bool const weaponsmith = me->GetEntry() == WeaponsmithNashra && me->GetDBTableGUIDLow() == WeaponsmithNashraSpawn;
        if (me->GetMapId() != FrostfireRidge || (!initiate && !weaponsmith))
            return true;

        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || player->GetTeamId() != TEAM_HORDE)
            return false;

        bool const smelted = player->GetQuestRewardStatus(Smeltcraft);
        if (initiate)
            return !smelted;

        return smelted && !player->HasAura(SmeltcraftSceneAura);
    }
};

struct go_frostfire_fomic_ore : public GameObjectAI
{
    explicit go_frostfire_fomic_ore(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        return !IsFomicDeposit(go) || CanSeeFomicOre(viewer ? viewer->ToPlayer() : nullptr);
    }

    bool GossipHello(Player* player, bool) override
    {
        return IsFomicDeposit(go) && !CanMineFomicOre(player, *go);
    }
};

class spell_frostfire_fomic_ore : public SpellScript
{
    PrepareSpellScript(spell_frostfire_fomic_ore);

    SpellCastResult CheckDeposit()
    {
        GameObject* ore = GetExplTargetGObj();
        if (!IsFomicDeposit(ore))
            return SPELL_CAST_OK;

        Player* player = GetCaster()->ToPlayer();
        if (!CanMineFomicOre(player, *ore))
            return SPELL_FAILED_BAD_TARGETS;

        if (!_attempt)
            _attempt = player->GetQuestCancellationReceipt(Smeltcraft);
        return _attempt && !_attempt->load(std::memory_order_acquire) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void CheckHit(SpellEffIndex effect)
    {
        GameObject* ore = GetHitGObj();
        if (IsFomicDeposit(ore) && (!_attempt || _attempt->load(std::memory_order_acquire) ||
            ore != GetExplTargetGObj() || !CanMineFomicOre(GetCaster()->ToPlayer(), *ore)))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_frostfire_fomic_ore::CheckDeposit);
        OnEffectHitTarget += SpellEffectFn(spell_frostfire_fomic_ore::CheckHit, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        OnEffectHitTarget += SpellEffectFn(spell_frostfire_fomic_ore::CheckHit, EFFECT_1, SPELL_EFFECT_OPEN_LOCK);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class scene_frostfire_smeltcraft : public SceneTriggerScript
{
public:
    scene_frostfire_smeltcraft() : SceneTriggerScript("scene_frostfire_smeltcraft") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string type) override
    {
        if (scene->MiscValue == SmeltcraftScene && scene->SceneScriptPackageID == SmeltcraftScenePackage &&
            type == "complete" && player->GetMapId() == FrostfireRidge && player->GetQuestRewardStatus(Smeltcraft))
            player->AddDelayedEvent(200, [player] { player->UpdateObjectVisibility(); });
        return false;
    }
};
}

void AddSC_frostfire_smeltcraft()
{
    RegisterCreatureAI(npc_frostfire_nashra);
    RegisterGameObjectAI(go_frostfire_fomic_ore);
    RegisterSpellScript(spell_frostfire_fomic_ore);
    new scene_frostfire_smeltcraft();
}

namespace
{
constexpr uint32 FarseersRockQuest = 32979;
constexpr uint32 FarseersRitual = 32980;
constexpr uint32 FarseersGiants = 32983;
constexpr uint32 FarseersAscent = 32984;
constexpr uint32 FarseersFury = 32985;
constexpr uint32 OursIsTheFury = 33427;
constexpr uint32 FarseersEatercology = 33444;
constexpr uint32 FarseersRockDraka = 72230;
constexpr uint32 FarseersRockDrekThar = 74253;
constexpr uint64 FarseersRockDrakaSpawn = 25393997;
constexpr uint64 FarseersRockDrekTharSpawn = 25393998;
constexpr uint64 AscentOfFrostfireDrakaSpawn = 25393999;
constexpr uint64 AscentOfFrostfireDrekTharSpawn = 25394000;
constexpr uint64 FirstAnvilDrekTharSpawn = 25394003;
constexpr uint32 Exurotus = 72377;
constexpr uint64 FirstAnvilExurotusSpawn = 25394004;
constexpr uint32 Kron = 72631;
constexpr uint64 KronSpawn = 25394005;
constexpr uint32 FirstAnvilThrall = 76622;
constexpr uint64 FirstAnvilThrallSpawn = 25394006;
constexpr uint32 GorenShardback = 74689;
constexpr uint32 FlamingGoren = 74352;
constexpr uint32 FlamingGorenDeathScene = 145586;
constexpr uint32 FarseerWaveEndScene = 230;
constexpr std::array<uint32, 2> FarseerWaveCredits{74359, 74360};
std::array<Position, 4> const FarseerGorenSpawns{{
    {6584.f, 3986.f, 92.15f, 1.48f}, {6594.f, 3989.f, 93.8f, 2.45f},
    {6575.f, 3988.f, 92.13f, 0.79f}, {6586.f, 3978.f, 92.13f, 1.62f}
}};

struct AscentCompanion
{
    uint32 entry, summonSpell, properties, display;
    float angle;
};

constexpr std::array<AscentCompanion, 2> AscentCompanions{{
    {74426, 149823, 3457, 53609, 2.4f}, {72502, 149822, 3440, 49286, 3.9f}
}};

bool IsOnAscent(Player const& player)
{
    return player.GetMapId() == FrostfireRidge && player.GetTeam() == HORDE &&
        player.GetQuestStatus(FarseersAscent) == QUEST_STATUS_INCOMPLETE;
}

Creature* FindAscentCompanion(Player& player, AscentCompanion const& companion)
{
    for (auto const& guid : *player.GetSummonList(companion.entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
            !creature->IsDespawn() && creature->HasQuestObjectScope() && !creature->IsQuestObjectExpired() &&
            creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == companion.summonSpell)
            return creature;
    return nullptr;
}

void RegroupAtAscent(Player& player, Creature& farseer)
{
    if (!IsOnAscent(player) || !player.IsAlive() || !player.CanContact() || player.IsSpectator() ||
        player.HasPendingTeleport() || player.isInCombat() || player.IsFlying() || player.GetVehicle() ||
        !farseer.IsWithinDistInMap(&player, 12.0f) || !farseer.IsWithinLOSInMap(&player))
        return;

    for (auto const& companion : AscentCompanions)
    {
        if (auto* follower = FindAscentCompanion(player, companion))
        {
            if (follower->IsWithinDistInMap(&player, 20.0f) && follower->IsWithinLOSInMap(&player))
                continue;
            follower->DespawnOrUnsummon();
        }

        auto const* properties = sSummonPropertiesStore.LookupEntry(companion.properties);
        if (!properties)
            continue;
        Position position = player.GetNearPosition(1.7f, companion.angle);
        auto* follower = player.GetMap()->SummonCreature(companion.entry, position, properties, 600000,
            &player, ObjectGuid::Empty, companion.summonSpell, 0, player.GetGUID());
        if (!follower)
            continue;
        player.BindQuestObject(FarseersAscent, follower, false);
        follower->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        follower->SetDisplayId(companion.display);
        follower->SetReactState(REACT_PASSIVE);
        follower->GetMotionMaster()->MoveFollow(&player, 2.3f, companion.angle);
    }
}

struct npc_frostfire_farseers_rock : ScriptedAI
{
    explicit npc_frostfire_farseers_rock(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const onRock = IsDraka();
        bool const drakaAtAscent = me->GetEntry() == FarseersRockDraka &&
            me->GetDBTableGUIDLow() == AscentOfFrostfireDrakaSpawn && me->GetMapId() == FrostfireRidge;
        bool const farseerAtAscent = me->GetEntry() == FarseersRockDrekThar &&
            me->GetDBTableGUIDLow() == AscentOfFrostfireDrekTharSpawn && me->GetMapId() == FrostfireRidge;
        if (!onRock && !drakaAtAscent && !farseerAtAscent && !IsFarseer())
            return true;

        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || player->GetTeam() != HORDE)
            return false;

        auto const motes = player->GetQuestStatus(FarseersEatercology);
        bool const gatheringMotes = motes == QUEST_STATUS_INCOMPLETE || motes == QUEST_STATUS_COMPLETE;
        if (drakaAtAscent)
            return gatheringMotes && player->GetQuestRewardStatus(FarseersRitual);
        if (onRock && gatheringMotes)
            return false;

        auto const giants = player->GetQuestStatus(FarseersGiants);
        if (farseerAtAscent)
        {
            auto const ascent = player->GetQuestStatus(FarseersAscent);
            return player->GetQuestRewardStatus(FarseersRitual) &&
                (giants == QUEST_STATUS_INCOMPLETE || giants == QUEST_STATUS_COMPLETE ||
                    (giants == QUEST_STATUS_REWARDED && (ascent == QUEST_STATUS_NONE || ascent == QUEST_STATUS_INCOMPLETE)));
        }
        if (IsFarseer() && giants != QUEST_STATUS_NONE)
            return false;

        auto const arrival = player->GetQuestStatus(FarseersRockQuest);
        return arrival == QUEST_STATUS_INCOMPLETE || arrival == QUEST_STATUS_COMPLETE ||
            (arrival == QUEST_STATUS_REWARDED && player->GetQuestStatus(FarseersAscent) == QUEST_STATUS_NONE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        auto* player = who ? who->ToPlayer() : nullptr;
        if (!player || !CanBeVisibleFor(player))
            return;
        if (me->GetEntry() == FarseersRockDrekThar && me->GetDBTableGUIDLow() == AscentOfFrostfireDrekTharSpawn)
        {
            RegroupAtAscent(*player, *me);
            return;
        }

        if (IsFarseer())
        {
            QueueRitual(*player);
            return;
        }

        if (!IsDraka() || !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(FarseersRockQuest) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 8.0f) || !me->IsWithinLOSInMap(player))
            return;

        auto* farseer = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(
            FrostfireRidge, FarseersRockDrekThar, FarseersRockDrekTharSpawn));
        if (farseer && farseer->IsAlive() && farseer->InSamePhase(player) && farseer->IsWithinDistInMap(me, 35.0f))
            player->KilledMonsterCredit(FarseersRockDraka, me->GetGUID());
    }

    void UpdateAI(uint32 diff) override
    {
        for (auto iter = _rituals.begin(); iter != _rituals.end();)
        {
            auto& attempt = iter->second;
            auto* owner = ObjectAccessor::GetPlayer(*me, iter->first);
            if (!owner || !CanParticipate(*owner, attempt) || attempt.lifetime <= diff)
            {
                Retire(iter++);
                continue;
            }

            attempt.lifetime -= diff;
            if (attempt.enemies.empty() && attempt.delay <= diff)
            {
                if (!SpawnWave(*owner, attempt))
                {
                    Retire(iter++);
                    continue;
                }
            }
            else if (attempt.enemies.empty())
                attempt.delay -= diff;
            ++iter;
        }
    }

    void Reset() override
    {
        while (!_rituals.empty())
            Retire(_rituals.begin());
    }

    void SummonedCreatureDies(Creature* enemy, Unit* killer) override
    {
        auto iter = FindAttempt(enemy->GetGUID());
        if (iter == _rituals.end())
            return;
        auto& attempt = iter->second;
        auto* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        bool const finale = enemy->GetEntry() == FlamingGoren;
        if (!player || !CanParticipate(*player, attempt, finale))
        {
            Retire(iter);
            return;
        }

        attempt.enemies.erase(enemy->GetGUID());
        if (!attempt.enemies.empty())
            return;

        if (finale)
        {
            Position death = enemy->GetPosition();
            for (auto const& [guid, receipt] : attempt.participants)
                if (auto* member = ObjectAccessor::GetPlayer(*me, guid); member && CanParticipate(*member, attempt, true))
                    member->AddQuestDelayedEvent(FarseersRitual, 150, [member, death]() mutable
                    {
                        if (member->GetMapId() == FrostfireRidge && member->IsAlive() && member->GetExactDist(&death) < 38.0f &&
                            member->GetQuestObjectiveData(FarseersRitual, FlamingGoren))
                            member->SendSpellScene(FarseerWaveEndScene, sSpellMgr->GetSpellInfo(FlamingGorenDeathScene), true, &death);
                    });
            Retire(iter);
            return;
        }

        if (attempt.stage < FarseerWaveCredits.size())
        {
            uint32 const credit = FarseerWaveCredits[attempt.stage];
            for (auto const& [guid, receipt] : attempt.participants)
                if (auto* member = ObjectAccessor::GetPlayer(*me, guid); member && CanParticipate(*member, attempt))
                    member->KilledMonsterCredit(credit);
        }
        ++attempt.stage;
        attempt.delay = 2500;
    }

    void SummonedCreatureDespawn(Creature* enemy) override
    {
        auto iter = FindAttempt(enemy->GetGUID());
        if (iter != _rituals.end())
            Retire(iter);
    }

    bool CanDamageRitualEnemy(Creature const& creature, Unit* attacker)
    {
        auto iter = FindAttempt(creature.GetGUID());
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return iter != _rituals.end() && player && CanParticipate(*player, iter->second);
    }

private:
    struct RitualAttempt
    {
        std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> participants;
        GuidUnorderedSet enemies;
        ObjectGuid owner;
        uint32 stage = 0;
        uint32 delay = 1000;
        uint32 lifetime = 180000;
    };

    using Rituals = std::unordered_map<ObjectGuid, RitualAttempt>;
    Rituals _rituals;

    bool IsDraka() const
    {
        return me->GetMapId() == FrostfireRidge && me->GetEntry() == FarseersRockDraka &&
            me->GetDBTableGUIDLow() == FarseersRockDrakaSpawn;
    }

    bool IsFarseer() const
    {
        return me->GetMapId() == FrostfireRidge && me->GetEntry() == FarseersRockDrekThar &&
            me->GetDBTableGUIDLow() == FarseersRockDrekTharSpawn;
    }

    bool AtRitual(Player& player) const
    {
        return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
            player.GetTeam() == HORDE && me->IsWithinDistInMap(&player, 38.0f);
    }

    bool CanParticipate(Player& player, RitualAttempt const& attempt, bool afterKill = false) const
    {
        auto const participant = attempt.participants.find(player.GetGUID());
        if (participant == attempt.participants.end() || participant->second->load(std::memory_order_acquire) ||
            !AtRitual(player) || player.GetQuestCancellationReceipt(FarseersRitual) != participant->second)
            return false;
        if (player.GetGUID() != attempt.owner)
        {
            auto const* owner = ObjectAccessor::GetPlayer(*me, attempt.owner);
            if (!owner || !player.GetGroup() || owner->GetGroup() != player.GetGroup())
                return false;
        }

        auto const status = player.GetQuestStatus(FarseersRitual);
        return status == QUEST_STATUS_INCOMPLETE || (afterKill && status == QUEST_STATUS_COMPLETE);
    }

    uint32 NextRitualWave(Player const& player) const
    {
        if (!player.GetQuestObjectiveData(FarseersRitual, FarseerWaveCredits[0]))
            return 0;
        return player.GetQuestObjectiveData(FarseersRitual, FarseerWaveCredits[1]) ? 2 : 1;
    }

    void QueueRitual(Player& player)
    {
        if (!AtRitual(player) || !me->IsWithinDistInMap(&player, 16.0f) ||
            !me->IsWithinLOSInMap(&player) || player.GetQuestStatus(FarseersRitual) != QUEST_STATUS_INCOMPLETE)
            return;
        for (auto const& [guid, attempt] : _rituals)
            if (CanParticipate(player, attempt))
                return;

        auto [iter, added] = _rituals.try_emplace(player.GetGUID());
        if (!added)
            return;
        auto& attempt = iter->second;
        attempt.owner = player.GetGUID();
        attempt.stage = NextRitualWave(player);
        auto addMember = [&](Player* member)
        {
            if (member && AtRitual(*member) && member->GetQuestStatus(FarseersRitual) == QUEST_STATUS_INCOMPLETE &&
                NextRitualWave(*member) == attempt.stage)
                if (auto receipt = member->GetQuestCancellationReceipt(FarseersRitual))
                    attempt.participants.emplace(member->GetGUID(), std::move(receipt));
        };
        addMember(&player);
        if (Group* group = player.GetGroup())
            group->BroadcastWorker(addMember);
    }

    bool SpawnWave(Player& owner, RitualAttempt& attempt)
    {
        GuidUnorderedSet viewers;
        for (auto const& [guid, receipt] : attempt.participants)
            if (auto* member = ObjectAccessor::GetPlayer(*me, guid); member && CanParticipate(*member, attempt))
                viewers.insert(guid);

        constexpr std::array<uint32, 4> waveSize{3, 4, 2, 1};
        if (attempt.stage >= waveSize.size())
            return false;

        bool const finale = attempt.stage == waveSize.size() - 1;
        uint32 const count = waveSize[attempt.stage];
        for (uint32 index = 0; index < count; ++index)
        {
            auto* enemy = me->GetMap()->SummonCreature(finale ? FlamingGoren : GorenShardback,
                FarseerGorenSpawns[index], nullptr, attempt.lifetime, me, ObjectGuid::Empty, 0, 0, owner.GetGUID(), &viewers);
            if (!enemy)
                return false;
            owner.BindQuestObject(FarseersRitual, enemy, false);
            enemy->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            attempt.enemies.insert(enemy->GetGUID());
            if (!enemy->IsAIEnabled)
                return false;
            enemy->AI()->AttackStart(&owner);
        }
        return true;
    }

    Rituals::iterator FindAttempt(ObjectGuid const& enemy)
    {
        return std::find_if(_rituals.begin(), _rituals.end(), [&](auto const& attempt)
        {
            return attempt.second.enemies.count(enemy);
        });
    }

    void Retire(Rituals::iterator iter)
    {
        auto enemies = std::move(iter->second.enemies);
        _rituals.erase(iter);
        for (auto const& guid : enemies)
            if (auto* enemy = me->GetMap()->GetCreature(guid))
                enemy->DespawnOrUnsummon();
    }
};

struct npc_frostfire_ritual_goren : ScriptedAI
{
    explicit npc_frostfire_ritual_goren(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        auto* farseer = owner ? owner->ToCreature() : nullptr;
        if (farseer && farseer->GetEntry() == FarseersRockDrekThar && farseer->GetDBTableGUIDLow() == FarseersRockDrekTharSpawn)
            if (auto* controller = CAST_AI(npc_frostfire_farseers_rock, farseer->AI());
                !controller || !controller->CanDamageRitualEnemy(*me, attacker))
                damage = 0;
    }

    void UpdateAI(uint32) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

constexpr uint32 FireTotem = 101774;
constexpr uint32 FuryChildClick = 150305;
constexpr uint32 FuryRescueScene = 306;
constexpr uint32 FuryRescueScenePackage = 605;
constexpr uint32 FuryRescueTimeout = 15000;
constexpr std::array<std::pair<uint32, uint64>, 2> FuryChildren{{{74589, 25394001}, {74591, 25394002}}};

struct npc_frostfire_fury_child : ScriptedAI
{
    explicit npc_frostfire_fury_child(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (!IsRescueActor())
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && NeedsRescue(*player);
    }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        if (!player || !IsRescueActor() || !CanRescue(*player))
            return;

        auto const* scene = sSpellMgr->GetSpellScene(FuryRescueScene);
        auto receipt = player->GetQuestCancellationReceipt(FarseersGiants);
        if (!receipt || !scene || scene->SceneScriptPackageID != FuryRescueScenePackage)
            return;

        auto const previous = _pending.find(player->GetGUID());
        uint32 const now = getMSTime();
        if (previous != _pending.end() && previous->second.receipt == receipt &&
            getMSTimeDiff(previous->second.started, now) < FuryRescueTimeout)
            return;

        _pending.insert_or_assign(player->GetGUID(), PendingRescue{std::move(receipt), now});
        Position position = me->GetPosition();
        player->SendSpellScene(FuryRescueScene, sSpellMgr->GetSpellInfo(FuryChildClick), true, &position);
    }

    void Acknowledge(Player& player, bool credit)
    {
        auto const pending = _pending.find(player.GetGUID());
        if (pending == _pending.end())
            return;
        bool const valid = pending->second.receipt == player.GetQuestCancellationReceipt(FarseersGiants) &&
            !pending->second.receipt->load(std::memory_order_acquire) &&
            getMSTimeDiff(pending->second.started, getMSTime()) < FuryRescueTimeout;
        _pending.erase(pending);
        if (credit && valid && CanRescue(player))
            player.KilledMonsterCredit(me->GetEntry(), me->GetGUID());
    }

    void UpdateAI(uint32) override
    {
        uint32 const now = getMSTime();
        for (auto iter = _pending.begin(); iter != _pending.end();)
        {
            if (getMSTimeDiff(iter->second.started, now) >= FuryRescueTimeout ||
                iter->second.receipt->load(std::memory_order_acquire))
                iter = _pending.erase(iter);
            else
                ++iter;
        }
    }

    void Reset() override { _pending.clear(); }

private:
    struct PendingRescue
    {
        std::shared_ptr<QuestCancellationReceipt const> receipt;
        uint32 started;
    };

    std::unordered_map<ObjectGuid, PendingRescue> _pending;

    bool IsRescueActor() const
    {
        return me->GetMapId() == FrostfireRidge &&
            std::find(FuryChildren.begin(), FuryChildren.end(),
                std::pair{me->GetEntry(), me->GetDBTableGUIDLow()}) != FuryChildren.end();
    }

    bool NeedsRescue(Player const& player) const
    {
        return player.GetTeam() == HORDE && player.GetQuestStatus(FarseersGiants) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(FarseersGiants, me->GetEntry());
    }

    bool CanRescue(Player& player) const
    {
        return NeedsRescue(player) && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
            !player.HasPendingTeleport() && player.HasItemCount(FireTotem, 1) &&
            me->IsAlive() && me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(&player);
    }
};

class scene_frostfire_fury_rescue : public SceneTriggerScript
{
public:
    scene_frostfire_fury_rescue() : SceneTriggerScript("scene_frostfire_fury_rescue") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        if (!player || scene->MiscValue != FuryRescueScene || player->GetMapId() != FrostfireRidge ||
            (event != "CREDIT" && event != "complete" && event != "cancel"))
            return false;

        for (auto const& [entry, spawn] : FuryChildren)
            if (auto* creature = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(
                FrostfireRidge, entry, spawn)); creature && creature->IsWithinDistInMap(player, 12.0f))
                if (auto* ai = CAST_AI(npc_frostfire_fury_child, creature->AI()))
                    ai->Acknowledge(*player, event == "CREDIT");
        return true;
    }
};

struct npc_frostfire_first_anvil : ScriptedAI
{
    explicit npc_frostfire_first_anvil(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const thrall = me->GetMapId() == FrostfireRidge && me->GetDBTableGUIDLow() == FirstAnvilThrallSpawn;
        if (!IsExurotus() && !thrall &&
            !(me->GetMapId() == FrostfireRidge && me->GetDBTableGUIDLow() == FirstAnvilDrekTharSpawn))
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || player->GetTeam() != HORDE)
            return false;
        if (thrall)
            return player->GetQuestRewardStatus(FarseersFury) && !player->GetQuestRewardStatus(OursIsTheFury);
        auto const ascent = player->GetQuestStatus(FarseersAscent);
        return ascent == QUEST_STATUS_COMPLETE || ascent == QUEST_STATUS_REWARDED ||
            (IsExurotus() && ascent == QUEST_STATUS_INCOMPLETE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        auto* player = who ? who->ToPlayer() : nullptr;
        if (!IsExurotus() || !player || !IsOnAscent(*player) || !player->IsAlive() ||
            !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->IsFlying() || !me->IsWithinDistInMap(player, 8.0f) || !me->IsWithinLOSInMap(player))
            return;

        std::array<Creature*, AscentCompanions.size()> followers{};
        for (size_t i = 0; i < AscentCompanions.size(); ++i)
        {
            followers[i] = FindAscentCompanion(*player, AscentCompanions[i]);
            if (!followers[i] || !me->IsWithinDistInMap(followers[i], 11.0f) || !me->IsWithinLOSInMap(followers[i]))
                return;
        }

        player->KilledMonsterCredit(Exurotus, me->GetGUID());
        if (player->GetQuestObjectiveData(FarseersAscent, Exurotus))
            for (auto* follower : followers)
                follower->DespawnOrUnsummon();
    }

private:
    bool IsExurotus() const
    {
        return me->GetMapId() == FrostfireRidge && me->GetEntry() == Exurotus &&
            me->GetDBTableGUIDLow() == FirstAnvilExurotusSpawn;
    }
};

struct npc_frostfire_kron : ScriptedAI
{
    explicit npc_frostfire_kron(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (!IsEncounter())
            return true;
        auto const* unit = viewer ? viewer->ToUnit() : nullptr;
        auto const* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && player->GetTeam() == HORDE &&
            (player->GetQuestStatus(FarseersFury) == QUEST_STATUS_INCOMPLETE ||
             player->GetQuestStatus(FarseersFury) == QUEST_STATUS_COMPLETE);
    }

    void Reset() override
    {
        if (!IsEncounter())
            return;
        ClearBattle();
        _reinforcements = false;
        _attackTimer = 3000;
        _totemTimer = 4000;
        _boonTimer = 1000;
        _attack = 0;
        me->setFaction(14);
        me->SetReactState(REACT_PASSIVE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!IsEncounter())
            return;
        if (auto* player = who ? who->ToPlayer() : nullptr; player && !me->getVictim() &&
            CanFight(*player) && me->IsWithinDistInMap(player, 16.0f) && me->IsWithinLOSInMap(player))
            AttackStart(player);
    }

    void EnterCombat(Unit*) override
    {
        if (IsEncounter())
            Talk(0);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!IsEncounter())
            return;
        if (attacker && _allies.count(attacker->GetGUID()))
        {
            damage = me->GetHealth() > 1 ? std::min<uint64>(damage, me->GetHealth() - 1) : 0;
            return;
        }

        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !CanFight(*player))
        {
            damage = 0;
            return;
        }
        if (!me->getVictim())
            AttackStart(attacker);
        if (!_reinforcements && me->HealthBelowPctDamaged(50, damage) && damage < me->GetHealth())
        {
            _reinforcements = true;
            constexpr std::array<uint32, 3> entries{FirstAnvilThrall, 74282, 74283};
            std::array<Position, 3> const positions{{
                {6712.f, 3219.f, 259.312f, 0.3f}, {6717.f, 3219.f, 259.095f, 0.3f}, {6720.f, 3222.f, 258.781f, 0.3f}
            }};
            for (size_t i = 0; i < entries.size(); ++i)
                if (auto* ally = me->SummonCreature(entries[i], positions[i], TEMPSUMMON_TIMED_DESPAWN, 90000))
                {
                    _allies.insert(ally->GetGUID());
                    ally->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                    ally->setFaction(35);
                    if (ally->AI())
                        ally->AI()->AttackStart(me);
                }
        }
    }

    void JustDied(Unit*) override { ClearBattle(); }

    void UpdateAI(uint32 diff) override
    {
        if (!IsEncounter() || !UpdateVictim())
            return;
        auto* victim = me->getVictim();
        auto* player = victim ? victim->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !CanFight(*player))
        {
            EnterEvadeMode();
            return;
        }
        if (_totemTimer <= diff)
        {
            PlaceTotem(*player);
            _totemTimer = 15000;
        }
        else
            _totemTimer -= diff;

        if (_boonTimer <= diff)
        {
            ApplyTotemBoon();
            _boonTimer = 1000;
        }
        else
            _boonTimer -= diff;

        if (_attackTimer <= diff)
        {
            constexpr std::array<uint32, 3> attacks{146108, 146107, 144596};
            if (!me->HasUnitState(UNIT_STATE_CASTING))
            {
                DoCast(victim, attacks[_attack]);
                _attack = (_attack + 1) % attacks.size();
                _attackTimer = 8000;
            }
        }
        else
            _attackTimer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    static constexpr uint32 FireTotemEntry = 72445;
    static constexpr uint32 ExurotusBoon = 145342;
    uint32 _attackTimer = 3000, _totemTimer = 4000, _boonTimer = 1000;
    size_t _attack = 0;
    bool _reinforcements = false;
    ObjectGuid _totem;
    GuidUnorderedSet _allies, _blessed;

    bool IsEncounter() const { return me->GetMapId() == FrostfireRidge && me->GetDBTableGUIDLow() == KronSpawn; }

    bool CanFight(Player& player) const
    {
        return player.GetTeam() == HORDE && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
            !player.HasPendingTeleport() && player.GetQuestStatus(FarseersFury) == QUEST_STATUS_INCOMPLETE &&
            me->IsWithinDistInMap(&player, 50.0f);
    }

    void PlaceTotem(Player& player)
    {
        auto* farseer = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(
            FrostfireRidge, 74330, FirstAnvilDrekTharSpawn));
        if (!farseer || !farseer->IsAlive())
            return;
        if (auto* old = me->GetMap()->GetCreature(_totem))
            old->DespawnOrUnsummon();
        if (auto* totem = farseer->SummonCreature(FireTotemEntry, player.GetNearPosition(3.0f, 0.f),
            TEMPSUMMON_TIMED_DESPAWN, 16000))
        {
            _totem = totem->GetGUID();
            if (farseer->AI())
                farseer->AI()->Talk(0);
        }
    }

    void ApplyTotemBoon()
    {
        auto* totem = me->GetMap()->GetCreature(_totem);
        if (!totem || totem->IsDespawn())
            return;
        std::list<Player*> nearby;
        totem->GetPlayerListInGrid(nearby, 5.0f);
        for (auto* player : nearby)
            if (CanFight(*player) && totem->IsWithinDistInMap(player, 5.0f) && totem->IsWithinLOSInMap(player))
            {
                _blessed.insert(player->GetGUID());
                player->CastSpell(player, ExurotusBoon, true);
            }
    }

    void ClearBattle()
    {
        for (auto const& guid : _blessed)
            if (auto* player = ObjectAccessor::GetPlayer(*me, guid))
                player->RemoveAurasDueToSpell(ExurotusBoon);
        _blessed.clear();
        if (auto* totem = me->GetMap()->GetCreature(_totem))
            totem->DespawnOrUnsummon();
        _totem.Clear();
        for (auto const& guid : _allies)
            if (auto* ally = me->GetMap()->GetCreature(guid))
                ally->DespawnOrUnsummon();
        _allies.clear();
    }
};
}

void AddSC_frostfire_farseers_rock()
{
    RegisterCreatureAI(npc_frostfire_farseers_rock);
    RegisterCreatureAI(npc_frostfire_ritual_goren);
    RegisterCreatureAI(npc_frostfire_fury_child);
    RegisterCreatureAI(npc_frostfire_first_anvil);
    RegisterCreatureAI(npc_frostfire_kron);
    new scene_frostfire_fury_rescue();
}

namespace
{
constexpr uint32 MissingGrunt = 36261;
constexpr uint32 FrostwallSmoke = 36242;
constexpr uint32 BurningBladeAssassin = 84272;

bool IsFrostwallOwner(Player const* player)
{
    return player && player->IsInWorld() && player->GetTeam() == HORDE && player->GetMap()->IsGarrison() &&
        player->GetInstanceId() == player->GetGUIDLow() &&
        (player->GetMapId() == 1152 || player->GetMapId() == 1153 || player->GetMapId() == 1330);
}

class condition_frostwall_campaign_owner : public ConditionScript
{
public:
    condition_frostwall_campaign_owner() : ConditionScript("condition_frostwall_campaign_owner") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* viewer = source.mConditionTargets[condition->ConditionTarget];
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        return IsFrostwallOwner(player) && (player->GetMapId() != 1152 || condition->SourceEntry == FrostwallSmoke);
    }
};

struct npc_frostwall_dulzak : ScriptedAI
{
    explicit npc_frostwall_dulzak(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCanSeeEvenInPassiveMode(true);
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return IsFrostwallOwner(player) && (player->GetQuestStatus(MissingGrunt) == QUEST_STATUS_INCOMPLETE ||
            player->GetQuestStatus(MissingGrunt) == QUEST_STATUS_COMPLETE);
    }

    void MoveInLineOfSight(Unit* viewer) override
    {
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!IsFrostwallOwner(player) || !player->IsAlive() || player->IsSpectator() || !player->CanContact() ||
            player->HasPendingTeleport() || player->GetQuestStatus(MissingGrunt) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 8.f) || !me->IsWithinLOSInMap(player))
            return;

        std::array<TempSummon*, 2> ambush{};
        for (std::size_t i = 0; i < ambush.size(); ++i)
        {
            Position pos = me->GetPosition();
            me->MovePositionToFirstCollision(pos, 4.f, i == 0 ? 1.57f : -1.57f);
            ambush[i] = me->SummonCreature(BurningBladeAssassin, pos, TEMPSUMMON_TIMED_DESPAWN, 60000, 0, player->GetGUID());
            if (!ambush[i])
            {
                if (ambush[0])
                    ambush[0]->DespawnOrUnsummon();
                return;
            }
            player->BindQuestObject(MissingGrunt, ambush[i]);
            ambush[i]->setFaction(14);
        }

        if (!player->TalkedToCreature(me->GetEntry(), me->GetGUID()))
        {
            for (auto* assassin : ambush)
                assassin->DespawnOrUnsummon();
            return;
        }

        for (auto* assassin : ambush)
            assassin->AI()->AttackStart(player);
    }
};

struct go_frostwall_bloody_blade : GameObjectAI
{
    explicit go_frostwall_bloody_blade(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!IsFrostwallOwner(player))
            return false;
        return player->GetQuestStatus(MissingGrunt) == QUEST_STATUS_COMPLETE ||
            (player->GetQuestRewardStatus(MissingGrunt) && player->GetQuestStatus(FrostwallSmoke) == QUEST_STATUS_NONE);
    }

    bool GossipUse(Player* player) override { return !CanBeVisibleFor(player); }
    bool GossipHello(Player* player, bool) override { return GossipUse(player); }
};

namespace DenFlight
{
using namespace DenOfWolves;

TaxiPathNodeList const* Route()
{
    if (FlightPath >= sTaxiPathNodesByPath.size())
        return nullptr;

    auto const& nodes = sTaxiPathNodesByPath[FlightPath];
    if (nodes.size() != 14 || std::any_of(nodes.begin(), nodes.end(), [](TaxiPathNodeEntry const* node)
        { return !node || node->ContinentID != WorldMap; }))
        return nullptr;
    return &nodes;
}

bool IsDepartureRylak(Creature const& rylak)
{
    switch (rylak.GetMapId())
    {
        case 1152: return rylak.GetDBTableGUIDLow() == 344877;
        case 1153: return rylak.GetDBTableGUIDLow() == 261196;
        case 1330: return rylak.GetDBTableGUIDLow() == 347891;
        default: return false;
    }
}

struct npc_den_of_wolves_departure : ScriptedAI
{
    explicit npc_den_of_wolves_departure(Creature* rylak) : ScriptedAI(rylak) { }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        if (!IsFrostwallOwner(player) || !IsDepartureRylak(*me) || !NeedsRide(*player) || !player->CanContact() ||
            player->HasPendingTeleport() || player->GetVehicle() || player->IsFlying() || player->isInCombat() ||
            !player->InSamePhase(me) || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        auto const* route = Route();
        if (!route || !BeginDeparture(*player))
            return;

        auto const* start = route->front();
        if (!player->TeleportTo(WorldMap, start->Loc.X, start->Loc.Y, start->Loc.Z, me->GetOrientation(), TELE_TO_SEAMLESS))
            EndDeparture(*player);
    }
};

class spell_den_of_wolves_ride : public SpellScript
{
    PrepareSpellScript(spell_den_of_wolves_ride);

    SpellCastResult CheckDeparture()
    {
        auto const* player = GetCaster()->ToPlayer();
        return player && player->GetMapId() == WorldMap && NeedsRide(*player) && HasDeparture(*player)
            ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Defer(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_den_of_wolves_ride::CheckDeparture);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_wolves_ride::Defer, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_wolves_ride::Defer, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_wolves_ride::Defer, EFFECT_3, SPELL_EFFECT_DISCOVER_TAXI);
    }
};

struct npc_den_of_wolves_flight : ScriptedAI
{
    explicit npc_den_of_wolves_flight(Creature* rylak) : ScriptedAI(rylak) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!me->HasQuestObjectScope() || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonSpell)
            return;

        auto* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !NeedsRide(*owner) || !HasDeparture(*owner) || !me->GetVehicleKit() ||
            !me->IsWithinDistInMap(owner, INTERACTION_DISTANCE))
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        _owner = owner->GetGUID();
        _start = owner->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        me->setActive(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        owner->EnterVehicle(me, 0, true);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_owner.IsEmpty())
            return;

        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !owner->CanContact() || !NeedsRide(*owner) || !HasDeparture(*owner) || me->IsQuestObjectExpired() ||
            owner->HasPendingTeleport() || _remaining <= diff)
        {
            Abort(owner);
            return;
        }
        _remaining -= diff;

        if (!me->GetVehicleKit() || me->GetVehicleKit()->GetPassenger(0) != owner)
        {
            if (_spline)
                Abort(owner);
            return;
        }

        if (!_spline)
        {
            if (!me->NeedChangeAI && !Launch(*owner))
                Abort(owner);
            return;
        }

        if (me->movespline->GetId() != _spline)
            Abort(owner);
        else if (me->movespline->Finalized())
        {
            if (me->GetExactDist(_landing) > 3.0f)
            {
                Abort(owner);
                return;
            }
            owner->ExitVehicle(&_landing);
            owner->KilledMonsterCredit(ParkedRylak);
            owner->GetSession()->SendDiscoverNewTaxiNode(WorGolFlightPoint);
            EndDeparture(*owner);
            owner->RemoveAurasDueToSpell(RideSpell);
            _owner.Clear();
            me->DespawnOrUnsummon(1);
        }
    }

    void Abort(Player* owner)
    {
        _owner.Clear();
        if (owner)
        {
            if (owner->GetVehicleBase() == me)
                owner->ExitVehicle(&_start);
            owner->RemoveAurasDueToSpell(FlightScene);
            owner->RemoveAurasDueToSpell(RideSpell);
            EndDeparture(*owner);
        }
        me->DespawnOrUnsummon(1);
    }

    Position const& DeparturePosition() const { return _start; }

private:
    bool Launch(Player& owner)
    {
        auto const* route = Route();
        if (!route)
            return false;

        Movement::PointsArray points;
        for (auto const* node : *route)
            points.emplace_back(node->Loc.X, node->Loc.Y, node->Loc.Z);
        auto const& last = points.back();
        _landing.Relocate(last.x, last.y, last.z, me->GetOrientation());

        owner.SetClientControl(me, false);
        Movement::MoveSplineInit spline(*me);
        spline.MovebyPath(points);
        spline.SetSmooth();
        spline.SetFly();
        spline.SetUncompressed();
        spline.SetVelocity(30.0f);
        int32 const duration = spline.Launch();
        if (duration <= 0)
            return false;

        _remaining = duration + 5000;
        _spline = me->movespline->GetId();
        owner.CastSpell(&owner, FlightScene, true);
        return true;
    }

    ObjectGuid _owner;
    Position _start;
    Position _landing;
    uint32 _remaining = 5000;
    uint32 _spline = 0;
};

class player_den_of_wolves : public PlayerScript
{
public:
    player_den_of_wolves() : PlayerScript("player_den_of_wolves") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->GetMapId() != WorldMap || !player->IsInWorld() || player->HasPendingTeleport() ||
            !NeedsRide(*player) || !HasDeparture(*player))
            return;

        auto const* route = Route();
        if (!route)
            return;
        auto const* start = route->front();
        if (player->GetExactDist(start->Loc.X, start->Loc.Y, start->Loc.Z) > 6.0f || !StartRide(*player))
            return;

        player->CastSpell(player, RideSpell, true);
        for (auto const& guid : *player->GetSummonList(FlyingRylak))
            if (auto* ride = player->GetMap()->GetCreature(guid); ride && !ride->IsDespawn() && ride->HasQuestObjectScope())
                return;

        // The shipped summon uses a nearby-entry target at a spot with no such target.
        // The worldport has proved the exact first path point, so publish the same
        // native summon there using its original identity and properties.
        auto const* nativeSummon = sSpellMgr->GetSpellInfo(SummonSpell);
        auto const* effect = nativeSummon ? nativeSummon->GetEffect(EFFECT_0) : nullptr;
        if (effect && effect->Effect == SPELL_EFFECT_SUMMON && effect->MiscValue == FlyingRylak &&
            effect->MiscValueB == SummonProperties)
            if (auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties))
                if (player->GetMap()->SummonCreature(FlyingRylak, player->GetPosition(), properties, 100000,
                    player, player->GetGUID(), SummonSpell, 0, player->GetGUID()))
                    return;

        player->RemoveAurasDueToSpell(RideSpell);
        EndDeparture(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* base = player->GetVehicleBase(); base && base->GetEntry() == FlyingRylak && base->HasQuestObjectScope())
            if (auto* ai = CAST_AI(npc_den_of_wolves_flight, base->GetDisabledAI() ? base->GetDisabledAI() : base->GetAI()))
            {
                Position const start = ai->DeparturePosition();
                ai->Abort(player);
                player->Relocate(start);
            }
        EndDeparture(*player);
    }
};

class scene_den_of_wolves : public SceneTriggerScript
{
public:
    scene_den_of_wolves() : SceneTriggerScript("scene_den_of_wolves") { }

    bool OnTrigger(Player* player, SpellScene const*, std::string type) override
    {
        auto const* route = Route();
        if (type != "PlayGanarScene" || !route || player->GetMapId() != WorldMap || !player->IsAlive() ||
            player->GetVehicle() || !player->IsActiveQuest(DenOfWolves::Quest) ||
            !player->GetQuestObjectiveData(DenOfWolves::Quest, ParkedRylak))
            return false;

        auto const* end = route->back();
        if (player->GetExactDist(end->Loc.X, end->Loc.Y, end->Loc.Z) <= 65.0f && player->HasAura(FlightScene) &&
            !player->HasSceneStatus(438, SCENE_LAUNCH))
            player->CastSpell(player, 154446, true);
        return false;
    }
};
}
}

void AddSC_frostwall_missing_grunt()
{
    new condition_frostwall_campaign_owner();
    RegisterCreatureAI(npc_frostwall_dulzak);
    RegisterGameObjectAI(go_frostwall_bloody_blade);
}

void AddSC_den_of_wolves()
{
    using namespace DenFlight;
    RegisterCreatureAI(npc_den_of_wolves_departure);
    RegisterCreatureAI(npc_den_of_wolves_flight);
    RegisterSpellScript(spell_den_of_wolves_ride);
    new player_den_of_wolves();
    new scene_den_of_wolves();
}

namespace
{
constexpr uint32 HuntQuest = 32791;
constexpr uint32 HuntStartSpawn = 347044;
constexpr uint32 HuntControllerSpawn = 385174;
constexpr uint32 HuntController = 231006;
constexpr uint32 HuntEscort = 70878;
constexpr uint32 HuntConfrontation = 70909;
constexpr uint32 HuntHerald = 71716;
constexpr uint32 HuntSnowfury = 73755;
constexpr uint32 HuntSkal = 73998;
constexpr uint32 HuntKalgor = 74199;
constexpr uint32 HuntLigra = 74202;
constexpr uint32 HuntKalgorCredit = 71846;
constexpr uint32 HuntLigraCredit = 71765;
constexpr uint32 HuntMap = 1116;
constexpr uint32 HuntLifetime = 300000;
constexpr uint32 HuntReadyMenu = 17053;

TempSummon* SummonHuntActor(Player& owner, uint32 entry, Position const& position)
{
    auto summon = std::make_unique<TempSummon>(nullptr, &owner, false);
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), owner.GetMap(), owner.GetPhaseMask(),
        entry, 0, owner.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    owner.BindQuestObject(HuntQuest, summon.get());
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    summon->InitStats(HuntLifetime);
    if (!owner.GetMap()->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;
    summon->InitSummon();
    return summon.release();
}

struct npc_frostfire_ganar_hunt_start : SmartAI
{
    explicit npc_frostfire_ganar_hunt_start(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() == HuntQuest && me->GetMapId() == HuntMap && me->GetDBTableGUIDLow() == HuntStartSpawn)
            if (auto* controller = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(HuntMap, HuntController, HuntControllerSpawn));
                controller && controller->IsAlive() && controller->GetExactDist(me) <= 5.0f && controller->AI())
                controller->AI()->MoveInLineOfSight_Safe(player);
    }
};

struct npc_frostfire_ganar_hunt_controller : SmartAI
{
    explicit npc_frostfire_ganar_hunt_controller(Creature* creature) : SmartAI(creature) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        SmartAI::MoveInLineOfSight(unit);
        TryStart(unit->ToPlayer());
    }

private:
    void TryStart(Player* player)
    {
        if (!player || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->GetTeam() != HORDE ||
            player->GetQuestStatus(HuntQuest) != QUEST_STATUS_INCOMPLETE || me->GetMapId() != HuntMap ||
            me->GetDBTableGUIDLow() != HuntControllerSpawn || !me->IsWithinDistInMap(player, 8.0f) || !me->IsWithinLOSInMap(player))
            return;

        std::list<Creature*> escorts;
        player->GetCreatureListWithEntryInGrid(escorts, HuntEscort, 95.0f);
        for (Creature* escort : escorts)
            if (auto* summon = escort->ToTempSummon(); summon && summon->GetSummonerGUID() == player->GetGUID() &&
                summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && !summon->IsDespawn())
                return;

        player->CancelQuestObjects(HuntQuest);
        auto* wolf = SummonHuntActor(*player, HuntSnowfury, {7223.02f, 5614.62f, 125.878f, 2.55402f});
        auto* prisoner = SummonHuntActor(*player, HuntSkal, {7220.0f, 5616.53f, 126.178f, 5.83489f});
        auto* escort = wolf && prisoner ? SummonHuntActor(*player, HuntEscort, {7221.95f, 5617.12f, 125.878f, 2.6933f}) : nullptr;
        if (!escort)
            player->CancelQuestObjects(HuntQuest);
    }
};

struct npc_frostfire_ganar_hunt_escort : SmartAI
{
    explicit npc_frostfire_ganar_hunt_escort(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != HuntReadyMenu || option != 0)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }
        if (_started || Owner() != player || !player->IsAlive() || player->HasPendingTeleport() ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        _started = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        player->PlayerTalkClass->SendCloseGossip();
        SmartAI::sGossipSelect(player, menu, option);
    }

    void SetData(uint32 field, uint32 value) override
    {
        if (field == HuntQuest && value == HuntConfrontation)
        {
            if (Creature* herald = me->FindNearestCreature(HuntHerald, 55.0f); herald &&
                herald->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
                Credit(HuntConfrontation);
            return;
        }
        SmartAI::SetData(field, value);
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (!Owner() || summon->GetQuestObjectScope().lock() != me->GetQuestObjectScope().lock())
            return;

        switch (summon->GetEntry())
        {
            case HuntKalgor:
                Credit(HuntKalgorCredit);
                break;
            case HuntLigra:
                sCreatureTextMgr->SendChat(summon, 3);
                Credit(HuntLigraCredit);
                break;
            case 70900:
            case 78644:
            case 78645:
                if (auto* owner = Owner(); owner && summon->IsValidAttackTarget(owner) && summon->AI())
                    summon->AI()->AttackStart(owner);
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasQuestObjectScope() && _started)
        {
            if (auto* owner = Owner(); owner && (!owner->IsAlive() || !me->IsWithinDistInMap(owner, 110.0f)))
            {
                _lostTime += diff;
                if (_lostTime >= 12000)
                {
                    owner->CancelQuestObjects(HuntQuest);
                    return;
                }
            }
            else
                _lostTime = 0;
        }
        SmartAI::UpdateAI(diff);
    }

private:
    Player* Owner() const
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!scope || scope->Cancelled)
            return nullptr;
        auto* owner = ObjectAccessor::GetPlayer(*me, scope->Owner);
        return owner && owner->GetQuestStatus(HuntQuest) == QUEST_STATUS_INCOMPLETE ? owner : nullptr;
    }

    void Credit(uint32 entry)
    {
        if (auto* owner = Owner(); owner && owner->IsAlive() && owner->IsAtGroupRewardDistance(me))
            owner->RewardPlayerAndGroupAtEvent(entry, me);
    }

    bool _started = false;
    uint32 _lostTime = 0;
};
}

void AddSC_frostfire_ganar_hunt()
{
    RegisterCreatureAI(npc_frostfire_ganar_hunt_start);
    RegisterCreatureAI(npc_frostfire_ganar_hunt_controller);
    RegisterCreatureAI(npc_frostfire_ganar_hunt_escort);
}

namespace GloomspireCrystals
{
constexpr uint32 MapId = 1116;
constexpr uint32 Quest = 34294;
constexpr uint32 HeartItem = 110545;
constexpr uint32 HeartClick = 149036;
constexpr uint32 HeartUse = 149073;
constexpr uint32 Wall = 229364;
constexpr uint32 Barrier = 78635;
constexpr uint32 BarrierSpawn = 336754;
constexpr uint32 BarrierBurst = 149046;
Position const WallPosition{7672.72f, 6283.67f, 43.4122f, 4.90819f};

struct Crystal
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Burst;
};

Crystal const Crystals[] = {{78652, 336755, 148913}, {78653, 336762, 148925}, {78656, 336772, 149029}};

Crystal const* For(uint32 entry)
{
    for (auto const& crystal : Crystals)
        if (crystal.Entry == entry)
            return &crystal;
    return nullptr;
}

bool Eligible(Player const& player)
{
    return player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetTeam() == HORDE && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

bool OwnsActor(Player const& owner, Creature const& actor)
{
    auto scope = actor.GetQuestObjectScope().lock();
    return scope && !scope->Cancelled && scope->Owner == owner.GetGUID() && actor.IsAlive() && !actor.IsDespawn();
}

Creature* FindActor(Player const& owner, uint32 entry, float radius)
{
    std::list<Creature*> actors;
    owner.GetCreatureListWithEntryInGrid(actors, entry, radius);
    for (Creature* actor : actors)
        if (OwnsActor(owner, *actor))
            return actor;
    return nullptr;
}

TempSummon* PublishActor(Player& owner, Creature& anchor, uint32 quest = Quest)
{
    auto actor = std::make_unique<TempSummon>(nullptr, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), owner.GetMap(), owner.GetPhaseMask(),
        anchor.GetEntry(), 0, owner.GetTeam(), anchor.GetPositionX(), anchor.GetPositionY(), anchor.GetPositionZ(), anchor.GetOrientation()))
        return nullptr;
    actor->SetHomePosition(anchor.GetPosition());
    actor->SetPhaseId(owner.GetPhases(), false);
    owner.BindQuestObject(quest, actor.get());
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    actor->InitStats(300000);
    if (!owner.GetMap()->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

void PublishBarrier(Player& owner, Creature& anchor)
{
    std::list<GameObject*> walls;
    anchor.GetGameObjectListWithEntryInGrid(walls, Wall, 3.0f);
    for (auto* existing : walls)
        if (auto scope = existing->GetQuestObjectScope().lock(); scope && !scope->Cancelled && scope->Owner == owner.GetGUID())
        {
            PublishActor(owner, anchor);
            return;
        }

    auto wall = std::make_unique<GameObject>();
    Map* map = owner.GetMap();
    if (!wall->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Wall, map, owner.GetPhaseMask(),
        WallPosition, G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY))
        return;
    wall->SetSpawnedByDefault(false);
    wall->SetRespawnTime(0);
    owner.BindQuestObject(Quest, wall.get());
    if (!wall->EnableQuestScopedCollision() || !map->AddToMap(wall.get()))
    {
        wall->CleanupsBeforeDelete();
        return;
    }
    if (!PublishActor(owner, anchor))
    {
        wall.release()->Delete();
        return;
    }
    wall.release();
}

struct npc_frostfire_gloomspire_crystal_anchor : ScriptedAI
{
    explicit npc_frostfire_gloomspire_crystal_anchor(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        auto const* crystal = For(me->GetEntry());
        _anchor = me->GetMapId() == MapId && me->GetDBTableGUIDLow() == (crystal ? crystal->Spawn : BarrierSpawn);
        if (_anchor)
            me->SetVisible(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_anchor)
            return;
        if (_poll > diff)
        {
            _poll -= diff;
            return;
        }
        _poll = 500;
        std::list<Player*> visitors;
        me->GetPlayerListInGrid(visitors, 35.0f);
        for (auto* player : visitors)
        {
            if (!Eligible(*player) || player->GetQuestObjectiveData(Quest, me->GetEntry()) || FindActor(*player, me->GetEntry(), 40.0f))
                continue;
            if (me->GetEntry() == Barrier)
                PublishBarrier(*player, *me);
            else
                PublishActor(*player, *me);
        }
    }

private:
    uint32 _poll = 0;
    bool _anchor = false;
};

class spell_frostfire_heart_of_fernus : public SpellScript
{
    PrepareSpellScript(spell_frostfire_heart_of_fernus);

    bool CanDestroy(Player const& player, Creature const& crystal) const
    {
        return Eligible(player) && For(crystal.GetEntry()) && OwnsActor(player, crystal) &&
            player.IsWithinDistInMap(&crystal, 5.0f) && player.IsWithinLOSInMap(&crystal) &&
            !player.GetQuestObjectiveData(Quest, crystal.GetEntry());
    }

    SpellCastResult Check()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !Eligible(*player) || !player->HasItemCount(HeartItem, 1))
            return SPELL_FAILED_BAD_TARGETS;
        if (m_scriptSpellId == HeartClick)
        {
            Unit* explicitTarget = GetOriginalTarget();
            if (auto* crystal = explicitTarget ? explicitTarget->ToCreature() : nullptr; crystal && CanDestroy(*player, *crystal))
                return Remember(*player, *crystal);
            return SPELL_FAILED_BAD_TARGETS;
        }

        if (!GetCastItem() || GetCastItem()->GetEntry() != HeartItem)
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& crystal : Crystals)
            if (auto* actor = FindActor(*player, crystal.Entry, 5.0f); actor && CanDestroy(*player, *actor))
                return Remember(*player, *actor);
        return SPELL_FAILED_NO_VALID_TARGETS;
    }

    SpellCastResult Remember(Player& player, Creature& crystal)
    {
        if (_receipt && (_receipt != player.GetQuestCancellationReceipt(Quest) || _target != crystal.GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;
        _target = crystal.GetGUID();
        _receipt = player.GetQuestCancellationReceipt(Quest);
        return _receipt ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Shatter()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !_receipt || _receipt != player->GetQuestCancellationReceipt(Quest))
            return;
        auto* crystal = ObjectAccessor::GetCreature(*player, _target);
        if (!crystal || !CanDestroy(*player, *crystal))
            return;

        auto const* definition = For(crystal->GetEntry());
        player->CastSpell(crystal, definition->Burst, true);
        player->KilledMonsterCredit(definition->Entry, crystal->GetGUID());
        crystal->DespawnOrUnsummon(1500);
        if (player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE)
        {
            if (auto* barrier = FindActor(*player, Barrier, 90.0f))
                player->CastSpell(barrier, BarrierBurst, true);
            player->AddQuestDelayedEvent(Quest, 1500, [player] { player->CancelQuestObjects(Quest); });
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_frostfire_heart_of_fernus::Check);
        AfterCast += SpellCastFn(spell_frostfire_heart_of_fernus::Shatter);
    }

    ObjectGuid _target;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
};
}

void AddSC_frostfire_gloomspire_crystals()
{
    using namespace GloomspireCrystals;
    RegisterCreatureAI(npc_frostfire_gloomspire_crystal_anchor);
    RegisterSpellScript(spell_frostfire_heart_of_fernus);
}

namespace GloomspireConfrontation
{
constexpr uint32 Quest = 34295;
constexpr uint32 Guldan = 74749;
constexpr uint32 Giselda = 75933;
constexpr uint32 Repulsor = 149085;
constexpr uint32 Transformation = 149080;

enum Event : uint32
{
    Refuse = 1,
    Threaten,
    CallGiselda,
    Transform,
    ConfirmTransformation,
    Farewell,
    Depart
};

struct npc_frostfire_gloomspire_confrontation : ScriptedAI
{
    explicit npc_frostfire_gloomspire_confrontation(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _anchor = me->GetMapId() == GloomspireCrystals::MapId &&
            me->GetDBTableGUIDLow() == (me->GetEntry() == Guldan ? 336823 : 336809);
        if (_anchor)
            me->SetVisible(false);
        me->SetReactState(REACT_PASSIVE);
        if (me->GetEntry() == Giselda)
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        _events.Reset();
        _started = false;
        _released = false;
        _tries = 0;
    }


    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (me->GetEntry() == Guldan)
        {
            damage = 0;
            if (player)
                Begin(*player);
        }
        else if (!_released || !player || Owner() != player)
            damage = 0;
    }

    void JustDied(Unit* killer) override
    {
        if (me->GetEntry() != Giselda || !_released)
            return;
        if (auto* owner = Owner(); owner && killer && killer->GetCharmerOrOwnerPlayerOrPlayerItself() == owner)
            if (auto* guldan = GloomspireCrystals::FindActor(*owner, Guldan, 65.0f))
                guldan->AI()->DoAction(Farewell);
    }

    void EnterEvadeMode() override
    {
        if (me->GetEntry() == Giselda && _released)
        {
            auto* summon = me->ToTempSummon();
            auto* summoner = summon ? summon->GetSummoner() : nullptr;
            if (auto* owner = summoner ? summoner->ToPlayer() : nullptr)
                if (auto* guldan = GloomspireCrystals::FindActor(*owner, Guldan, 65.0f))
                    guldan->AI()->Reset();
        }
        ScriptedAI::EnterEvadeMode();
    }

    void DoAction(int32 action) override
    {
        if (action == Farewell && _started && !_released)
        {
            _released = true;
            Talk(15);
            _events.ScheduleEvent(Farewell, 5000);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_anchor)
        {
            if (_poll > diff)
            {
                _poll -= diff;
                return;
            }
            _poll = 500;
            std::list<Player*> visitors;
            me->GetPlayerListInGrid(visitors, 35.0f);
            for (auto* player : visitors)
                if (Eligible(*player) && !player->GetQuestObjectiveData(Quest, me->GetEntry()) &&
                    !GloomspireCrystals::FindActor(*player, me->GetEntry(), 65.0f))
                    GloomspireCrystals::PublishActor(*player, *me, Quest);
            return;
        }

        auto* owner = Owner();
        if (!owner)
            return;
        if (me->GetEntry() == Giselda)
        {
            if (_released && UpdateVictim())
                DoMeleeAttackIfReady();
            return;
        }
        if (!_started && me->IsWithinDistInMap(owner, 12.0f))
            Begin(*owner);
        _events.Update(diff);
        if (uint32 event = _events.ExecuteEvent())
            Advance(*owner, event);
    }

private:
    static bool Eligible(Player const& player)
    {
        return player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
            player.GetMapId() == GloomspireCrystals::MapId && player.GetTeam() == HORDE &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
    }

    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        auto* actor = summon ? summon->GetSummoner() : nullptr;
        auto* owner = actor ? actor->ToPlayer() : nullptr;
        auto scope = me->GetQuestObjectScope().lock();
        return owner && Eligible(*owner) && scope && !scope->Cancelled && scope->Owner == owner->GetGUID() ? owner : nullptr;
    }

    void Begin(Player& owner)
    {
        if (_started || Owner() != &owner || !me->IsWithinDistInMap(&owner, 30.0f) || !me->IsWithinLOSInMap(&owner))
            return;
        _started = true;
        if (owner.GetQuestObjectiveData(Quest, Giselda))
        {
            DoAction(Farewell);
            return;
        }
        Talk(10);
        me->CastSpell(me, Repulsor, true);
        _events.ScheduleEvent(Refuse, 3500);
    }

    void Advance(Player& owner, uint32 event)
    {
        switch (event)
        {
            case Refuse:
                Talk(11);
                _events.ScheduleEvent(Threaten, 5000);
                break;
            case Threaten:
                Talk(12);
                _events.ScheduleEvent(CallGiselda, 7000);
                break;
            case CallGiselda:
                Talk(13);
                _events.ScheduleEvent(Transform, 3500);
                break;
            case Transform:
            case ConfirmTransformation:
            {
                auto* giselda = GloomspireCrystals::FindActor(owner, Giselda, 65.0f);
                if (giselda && event == Transform)
                {
                    giselda->AI()->Talk(10);
                    Talk(14);
                }
                if (giselda && !giselda->HasAura(Transformation))
                    giselda->CastSpell(giselda, Transformation, true);
                if (giselda && giselda->HasAura(Transformation))
                {
                    auto* ai = CAST_AI(npc_frostfire_gloomspire_confrontation, giselda->AI());
                    if (!ai)
                        return;
                    ai->_released = true;
                    ai->Talk(11);
                    giselda->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);
                    giselda->SetReactState(REACT_AGGRESSIVE);
                    giselda->AddThreat(&owner, 1.0f);
                    ai->AttackStart(&owner);
                }
                else if (++_tries < 5)
                    _events.ScheduleEvent(ConfirmTransformation, 1000);
                else
                {
                    TC_LOG_WARN("scripts", "Gloomspire: Giselda did not receive Demonic Transformation after five attempts");
                    me->DespawnOrUnsummon();
                }
                break;
            }
            case Farewell:
                Talk(16);
                _events.ScheduleEvent(Depart, 4500);
                break;
            case Depart:
                if (owner.GetQuestObjectiveData(Quest, Giselda))
                    owner.KilledMonsterCredit(Guldan, me->GetGUID());
                me->DespawnOrUnsummon();
                break;
        }
    }

    EventMap _events;
    uint32 _poll = 0;
    uint8 _tries = 0;
    bool _anchor = false;
    bool _started = false;
    bool _released = false;
};
}

void AddSC_frostfire_gloomspire_confrontation()
{
    using namespace GloomspireConfrontation;
    RegisterCreatureAI(npc_frostfire_gloomspire_confrontation);
}

namespace WarukQuest
{
constexpr uint32 FindGrave = 36207, RestlessSpirit = 36230, Reconcile = 36238;
constexpr uint32 Gravesite = 84682, Waruk = 84494, Kugra = 78989;
constexpr uint32 FindGraveHammer = 114981, SalvageHammer = 114969, SalvagedMetal = 114977, SalvageArmor = 169335;
constexpr uint32 ThunderlordArea = 6775, MetalRequired = 50;
constexpr uint32 KugraSpawn = 25319981, GravesiteSpawn = 25319982;
Position const GhostAtGrave{6288.f, 4688.f, 142.819f, 4.1f};

bool IsFrostfireBlacksmith(Player* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->CanContact() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && player->GetTeam() == HORDE && player->HasSkill(SKILL_BLACKSMITHING) &&
        player->GetMapId() == FrostfireRidge && player->GetZoneId() == FrostfireRidgeZone;
}

bool NeedsGraveVisit(Player const& player)
{
    if (player.IsActiveQuest(FindGrave) || player.IsActiveQuest(RestlessSpirit))
        return true;
    return player.GetQuestRewardStatus(FindGrave) &&
        (!player.GetQuestRewardStatus(RestlessSpirit) || player.GetQuestStatus(Reconcile) == QUEST_STATUS_NONE);
}

struct npc_frostfire_waruk_grave : PassiveAI
{
    explicit npc_frostfire_waruk_grave(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        if (me->GetMapId() == FrostfireRidge && me->GetDBTableGUIDLow() == GravesiteSpawn)
            me->SetVisible(false);
    }

    void UpdateAI(uint32 diff) override
    {
        _poll.Update(diff);
        if (me->GetMapId() != FrostfireRidge || me->GetDBTableGUIDLow() != GravesiteSpawn || !_poll.Passed())
            return;
        _poll.Reset(500);
        std::erase_if(_visitors, [this](auto const& entry)
        {
            auto const* ghost = me->GetMap()->GetCreature(entry.second);
            return !ghost || ghost->IsDespawn();
        });

        std::list<Player*> nearby;
        me->GetPlayerListInGrid(nearby, 22.0f);
        for (auto* player : nearby)
        {
            if (!IsFrostfireBlacksmith(player) || !NeedsGraveVisit(*player) || !me->IsWithinLOSInMap(player))
                continue;
            auto const playerGuid = player->GetGUID();
            if (!_visitors.contains(playerGuid))
            {
                auto* ghost = player->SummonCreature(Waruk, GhostAtGrave, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, playerGuid);
                if (!ghost)
                {
                    TC_LOG_ERROR("scripts", "Waruk: failed to summon the gravesite actor");
                    continue;
                }
                _visitors.emplace(playerGuid, ghost->GetGUID());
            }
            if (me->GetExactDist(player) <= 7.0f && player->GetQuestStatus(FindGrave) == QUEST_STATUS_INCOMPLETE &&
                player->HasItemCount(FindGraveHammer, 1) && !player->GetQuestObjectiveData(FindGrave, Gravesite))
                player->KilledMonsterCredit(Gravesite, me->GetGUID());
        }
    }

private:
    TimeTracker _poll{0};
    std::unordered_map<ObjectGuid, ObjectGuid> _visitors;
};

bool IsKugra(Creature const& creature)
{
    return creature.GetEntry() == Kugra && creature.GetMapId() == FrostfireRidge && creature.GetDBTableGUIDLow() == KugraSpawn;
}

struct npc_frostfire_waruk : PassiveAI
{
    explicit npc_frostfire_waruk(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        if (!owner || !owner->IsPlayer() || me->GetMapId() != FrostfireRidge)
            return;
        _owner = owner->GetGUID();
        _atGrave = me->GetExactDist(&GhostAtGrave) < 2.0f;
        if (!_atGrave)
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
    }

    void UpdateAI(uint32 diff) override
    {
        _timer.Update(diff);
        if (_owner.IsEmpty() || !_timer.Passed())
            return;
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!IsFrostfireBlacksmith(player) || player->GetExactDist(me) > 40.0f)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_atGrave)
        {
            if (!NeedsGraveVisit(*player))
                me->DespawnOrUnsummon();
            _timer.Reset(500);
            return;
        }

        auto* kugra = me->FindNearestCreature(Kugra, 10.0f);
        constexpr std::array<bool, 10> speakerIsKugra{true, false, false, true, false, true, false, true, false, true};
        if (!kugra || !IsKugra(*kugra) || _line >= speakerIsKugra.size())
        {
            me->DespawnOrUnsummon();
            return;
        }
        auto* speaker = speakerIsKugra[_line] ? kugra : me;
        auto const duration = sCreatureTextMgr->SendChat(speaker, _line++, _owner, CHAT_MSG_MONSTER_SAY, LANG_ORCISH,
            TEXT_RANGE_PERSONAL, 0, TEAM_OTHER, false, player);
        _timer.Reset(std::max(4000u, duration));
    }

private:
    ObjectGuid _owner;
    TimeTracker _timer{1000};
    uint8 _line = 0;
    bool _atGrave = false;
};

struct npc_frostfire_kugra : PassiveAI
{
    explicit npc_frostfire_kugra(Creature* creature) : PassiveAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (!quest || quest->GetQuestId() != Reconcile || !IsKugra(*me) || !IsFrostfireBlacksmith(player))
            return;
        Position const guest = me->GetNearPosition(2.0f, 0.0f);
        if (!player->SummonCreature(Waruk, guest, TEMPSUMMON_TIMED_DESPAWN, 60000, 0, player->GetGUID()))
            TC_LOG_ERROR("scripts", "Waruk: failed to summon Kugra's reconciliation actor");
    }
};

bool IsSalvageCorpse(Player* player, Creature* corpse)
{
    if (!IsFrostfireBlacksmith(player) || !corpse || !corpse->IsInWorld() || corpse->GetMapId() != FrostfireRidge ||
        corpse->GetAreaId() != ThunderlordArea || corpse->getDeathState() != CORPSE ||
        !corpse->hasLootRecipient() || !corpse->isTappedBy(player) || !player->IsWithinLOSInMap(corpse) ||
        player->GetQuestStatus(RestlessSpirit) != QUEST_STATUS_INCOMPLETE || !player->HasQuestForItem(SalvagedMetal))
        return false;
    switch (corpse->GetEntry())
    {
        case 72240: // Thunderlord Crag-Leaper
        case 72270: // Thunderlord Grappler
        case 74598: // Sky-Singer Strag
        case 78765: // Thunderlord Windreader
        case 84506: // Kurgthuk the Merciless
            return true;
        default:
            return false;
    }
}

bool CanSalvage(Player* player, Creature* corpse)
{
    return IsSalvageCorpse(player, corpse) && !corpse->HasAura(SalvageArmor);
}

class condition_frostfire_waruk_salvage : public ConditionScript
{
public:
    condition_frostfire_waruk_salvage() : ConditionScript("condition_frostfire_waruk_salvage") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto* corpse = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToCreature() : nullptr;
        auto* player = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToPlayer() : nullptr;
        return CanSalvage(player, corpse);
    }
};

class spell_frostfire_waruk_salvage : public SpellScript
{
    PrepareSpellScript(spell_frostfire_waruk_salvage);

    SpellCastResult CheckHammer()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        if (!IsFrostfireBlacksmith(player) || player->GetQuestStatus(RestlessSpirit) != QUEST_STATUS_INCOMPLETE ||
            !player->HasQuestForItem(SalvagedMetal) || !item || item->GetEntry() != SalvageHammer ||
            item->GetOwnerGUID() != player->GetGUID() || !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            return SPELL_FAILED_BAD_TARGETS;
        auto const receipt = player->GetQuestCancellationReceipt(RestlessSpirit);
        if (!_attempt)
            _attempt = receipt;
        return _attempt && _attempt == receipt && !_attempt->load(std::memory_order_acquire) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectCorpse(WorldObject*& target)
    {
        if (!target || !CanSalvage(GetCaster()->ToPlayer(), target->ToCreature()))
            target = nullptr;
        else
            _corpse = target->GetGUID();
    }

    void RememberCorpseState()
    {
        auto* corpse = GetHitCreature();
        _alreadySalvaged = corpse && corpse->HasAura(SalvageArmor);
    }

    void StoreMetal()
    {
        if (_alreadySalvaged || !GetHitAura())
            return;

        auto* player = GetCaster()->ToPlayer();
        auto* corpse = GetHitCreature();
        if (!_attempt || _attempt->load(std::memory_order_acquire) || !IsSalvageCorpse(player, corpse) || _corpse != corpse->GetGUID() ||
            _attempt != player->GetQuestCancellationReceipt(RestlessSpirit))
        {
            PreventHitAura();
            return;
        }

        uint32 const current = player->GetItemCount(SalvagedMetal);
        uint32 const amount = std::min(3u, MetalRequired - std::min(current, MetalRequired));
        if (amount)
        {
            ItemPosCountVec destination;
            auto const error = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, SalvagedMetal, amount);
            if (error == EQUIP_ERR_OK)
                if (auto* item = player->StoreNewItem(destination, SalvagedMetal, true))
                {
                    player->SendNewItem(item, amount, true, false);
                    return;
                }
            if (error != EQUIP_ERR_OK)
                player->SendEquipError(error, nullptr, nullptr, SalvagedMetal);
        }
        PreventHitAura();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_frostfire_waruk_salvage::CheckHammer);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_frostfire_waruk_salvage::SelectCorpse, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        BeforeHit += SpellHitFn(spell_frostfire_waruk_salvage::RememberCorpseState);
        AfterHit += SpellHitFn(spell_frostfire_waruk_salvage::StoreMetal);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _corpse;
    bool _alreadySalvaged = false;
};
}

void AddSC_frostfire_waruk()
{
    using namespace WarukQuest;
    RegisterCreatureAI(npc_frostfire_waruk_grave);
    RegisterCreatureAI(npc_frostfire_waruk);
    RegisterCreatureAI(npc_frostfire_kugra);
    RegisterSpellScript(spell_frostfire_waruk_salvage);
    new condition_frostfire_waruk_salvage();
}

void AddSC_wod_frostfire_ridge()
{
    AddSC_frostfire_agurak_harpoon();
    AddSC_frostfire_smeltcraft();
    AddSC_frostfire_farseers_rock();
    AddSC_frostwall_missing_grunt();
    AddSC_den_of_wolves();
    new npc_frostfire_orolak();
    new condition_frostfire_clefthoof_corpse();
    new spell_frostfire_cut_clefthoof_hide();
    new spell_frostfire_durotan_ride();
    new scene_durotan_ride();
    new player_durotan_ride();
    AddSC_frostfire_durotan_introduction();
    AddSC_frostfire_ganar_hunt();
    AddSC_frostfire_gloomspire_crystals();
    AddSC_frostfire_gloomspire_confrontation();
    new go_wod_q34375();
    new mob_wod_q34375();
    AddSC_frostwall_olin();
    AddSC_frostfire_waruk();
}
