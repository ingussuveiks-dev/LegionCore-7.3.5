#include "AreaTriggerAI.h"
#include "CircleTheWagon.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "DraenorNavalEquipment.h"
#include "DraenorShipwright.h"
#include "EmbaariYrel.h"
#include "GameObjectAI.h"
#include "GarrisonBurningBlade.h"
#include "Garrison.h"
#include "GarrisonPackets.h"
#include "GossipDef.h"
#include "Group.h"
#include "InvisibleRamparts.h"
#include "InstanceScript.h"
#include "Item.h"
#include "Log.h"
#include "LunarfallPortal.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestObjectScope.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointManager.h"

#include "den_of_secrets.h"
#include "karabor_defense.h"
#include "karabor_vision.h"

namespace
{
constexpr uint32 CatchingHisEye = 33062;
constexpr uint32 DraenorMap = 1116;

namespace RighteousMarch
{
constexpr uint32 Quest = 33255;
constexpr uint32 Maraad = 75145;
constexpr uint64 LightsFallMaraad = 357510;
constexpr uint32 Flight = 149625;
constexpr uint32 Scene = 720;
constexpr uint32 Package = 898;
constexpr uint32 Landing = 165484;
constexpr uint32 SiegeCredit = 72458;

bool CanStart(Player const& player)
{
    if (!player.IsAlive() || player.GetMapId() != DraenorMap ||
        player.GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || player.IsBeingTeleported())
        return false;

    Creature const* maraad = player.FindNearestCreature(Maraad, INTERACTION_DISTANCE);
    return maraad && maraad->GetDBTableGUIDLow() == LightsFallMaraad && player.IsWithinLOSInMap(maraad);
}

bool HasLanding(Player& player)
{
    SpellTargetPosition const* landing = sSpellMgr->GetSpellTargetPosition(Landing);
    WorldLocation const& destination = player.GetTeleportDest();
    return landing && landing->target_mapId == KaraborDefense::MapId && player.IsBeingTeleportedFar() &&
        destination.GetMapId() == landing->target_mapId &&
        destination.GetExactDistSq(landing->target_X, landing->target_Y, landing->target_Z) < 0.01f;
}

struct Attempt
{
    std::shared_ptr<QuestCancellationReceipt const> receipt;
    bool defeatedSiege = false;
};

std::mutex AttemptsLock;
std::unordered_map<ObjectGuid, Attempt> Attempts;

class flight_spell : public SpellScript
{
    PrepareSpellScript(flight_spell);

    SpellCastResult Check()
    {
        Player const* player = GetCaster()->ToPlayer();
        return player && !player->HasAura(Flight) && CanStart(*player) ? SPELL_CAST_OK : SPELL_FAILED_NOT_READY;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(flight_spell::Check);
    }
};

class flight_aura : public AuraScript
{
    PrepareAuraScript(flight_aura);

    void Start(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            auto receipt = player->GetQuestCancellationReceipt(Quest);
            if (receipt && CanStart(*player))
            {
                std::lock_guard lock(AttemptsLock);
                Attempts.insert_or_assign(player->GetGUID(), Attempt{std::move(receipt)});
            }
        }
    }

    void Stop(AuraEffect const*, AuraEffectHandleModes)
    {
        std::lock_guard lock(AttemptsLock);
        Attempts.erase(GetTarget()->GetGUID());
    }

    void Update(uint32)
    {
        Player* player = GetUnitOwner()->ToPlayer();
        if (player && !CanStart(*player) && !HasLanding(*player))
            Remove();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(flight_aura::Start, EFFECT_0, SPELL_AURA_ACTIVATE_SCENE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(flight_aura::Stop, EFFECT_0, SPELL_AURA_ACTIVATE_SCENE, AURA_EFFECT_HANDLE_REAL);
        OnAuraUpdate += AuraUpdateFn(flight_aura::Update);
    }
};

class flight_scene : public SceneTriggerScript
{
public:
    flight_scene() : SceneTriggerScript("scene_righteous_march_flight") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        if (scene->MiscValue != Scene || scene->SceneScriptPackageID != Package ||
            (event != "Credit" && event != "Teleport") || !player->HasAura(Flight) || !CanStart(*player))
            return true;

        auto receipt = player->GetQuestCancellationReceipt(Quest);
        {
            std::lock_guard lock(AttemptsLock);
            auto attempt = Attempts.find(player->GetGUID());
            if (attempt == Attempts.end() || !receipt || attempt->second.receipt != receipt || receipt->load())
                return true;

            if (event == "Credit")
            {
                // Package 898 runs the aerial combat locally, including its kill counter.
                attempt->second.defeatedSiege = true;
                return true;
            }

            if (!attempt->second.defeatedSiege)
                return true;
        }

        uint32 const previousScenario = player->GetScenarioId();
        player->SetScenarioId(KaraborDefense::ScenarioId);
        player->CastSpell(player, Landing, true);
        if (HasLanding(*player))
            player->KilledMonsterCredit(SiegeCredit);
        else
            player->SetScenarioId(previousScenario);
        return true;
    }
};
}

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

constexpr uint32 OminousPortents = 33112;
constexpr uint32 CompulsionVehicle = 72906;
constexpr uint32 CompulsionEye = 72971;
constexpr uint32 CompulsionCredit = 72907;
constexpr uint32 Interrogation = 146382;
constexpr uint32 MoonWater = 146419;
constexpr uint32 Scripture = 146420;
constexpr uint32 WaterStacks = 146435;
constexpr uint32 ScriptureReady = 146439;
constexpr uint32 WaterBlocked = 146192;
constexpr uint32 PortentsScene = 276;
constexpr uint32 PlayPortents = 148754;

TempSummon* SummonCompulsionActor(Player& player, Creature& anchor, uint32 entry, uint32 spell, uint32 propertiesId)
{
    auto properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Position position = entry == CompulsionVehicle ? player.GetPosition() : anchor.GetPosition();
    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = anchor.GetMap();
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
            player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    summon->SetPhaseId(player.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(OminousPortents, summon.get());
    summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    summon->SetReactState(REACT_PASSIVE);
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    summon->InitStats(240000);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
}

Creature* FindCompulsionVehicle(Player& player)
{
    for (auto const& guid : *player.GetSummonList(CompulsionVehicle))
        if (auto vehicle = ObjectAccessor::GetCreature(player, guid); vehicle && vehicle->HasQuestObjectScope() &&
            !vehicle->IsQuestObjectExpired() && !vehicle->IsDespawn())
            return vehicle;
    return nullptr;
}

void ClearPortentsScene(Player& player)
{
    player.RemoveAurasDueToSpell(PlayPortents);
    player.SendSpellScene(PortentsScene, nullptr, false, nullptr);
}

void ClearCompulsionAuras(Player& player)
{
    player.RemoveAurasDueToSpell(WaterStacks);
    player.RemoveAurasDueToSpell(ScriptureReady);
    player.RemoveAurasDueToSpell(WaterBlocked);
}

struct npc_starfall_compulsion : ScriptedAI
{
    explicit npc_starfall_compulsion(Creature* creature) : ScriptedAI(creature) { }

    // Keep the seat's encounter controller while the authorized passenger drives it.
    void OnCharmed(bool /*apply*/) override { }

    void Start(Player& owner, Creature& eye)
    {
        _owner = owner.GetGUID();
        _eye = eye.GetGUID();
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    bool CanAct(uint32 spell) const
    {
        Player const* player = Owner();
        auto vehicle = me->GetVehicleKit();
        auto eye = Eye();
        if (_pendingScene || !player || !vehicle || vehicle->GetPassenger(0) != player ||
            !eye || !eye->IsAlive() || eye->IsDespawn() || !me->IsWithinLOSInMap(eye))
            return false;
        return spell == Scripture ? player->HasAura(ScriptureReady) : !player->HasAura(WaterBlocked);
    }

    void ApplyAction(uint32 spell)
    {
        if (!CanAct(spell))
            return;

        Player* player = Owner();
        if (spell == MoonWater)
        {
            player->CastSpell(player, WaterStacks, true);
            if (auto water = player->GetAura(WaterStacks); water && water->GetStackAmount() == 3)
            {
                player->CastSpell(player, ScriptureReady, true);
                if (player->HasAura(ScriptureReady))
                    player->CastSpell(player, WaterBlocked, true);
            }
            return;
        }

        ClearCompulsionAuras(*player);
        constexpr std::array<uint32, 5> verses{ 146482, 146483, 146484, 146484, 146525 };
        player->CastSpell(player, verses[_verses], true);
        if (++_verses < verses.size())
            return;

        _pendingScene = true;
        _sceneTimeout = 185000;
        Eye()->Talk(75350, CHAT_MSG_MONSTER_SAY, 20.0f, player);
        player->ExitVehicle();
        if (player->CastSpell(player, PlayPortents, true) != SPELL_CAST_OK ||
            !player->HasSceneStatus(PortentsScene, SCENE_LAUNCH) || !player->HasAura(PlayPortents))
        {
            TC_LOG_WARN("scripts", "Ominous Portents: the completed compulsion did not open its vision");
            Stop(player);
        }
    }

    bool Finish(Player& player)
    {
        if (!_pendingScene || Owner() != &player || !Eye())
            return false;
        _pendingScene = false;
        player.KilledMonsterCredit(CompulsionCredit);
        Stop(&player);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = Owner();
        if (!player || !Eye())
        {
            Stop(player);
            return;
        }

        if (_pendingScene)
        {
            if (_sceneTimeout > diff)
                _sceneTimeout -= diff;
            else
                Stop(player);
            return;
        }

        if (player->GetVehicleBase() == me)
            _rode = true;
        else if (_rode || _boardWait <= diff)
            Stop(player);
        else
            _boardWait -= diff;
    }

private:
    Player* Owner() const
    {
        auto player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || !player->IsInWorld() || player->GetMap() != me->GetMap() ||
            player->GetExactDist(me) > 25.0f || me->IsQuestObjectExpired() ||
            player->GetQuestStatus(OminousPortents) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
        return player;
    }

    Creature* Eye() const
    {
        auto eye = ObjectAccessor::GetCreature(*me, _eye);
        return eye && eye->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock() ? eye : nullptr;
    }

    void Stop(Player* player)
    {
        if (player)
        {
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            ClearCompulsionAuras(*player);
            if (player->HasAura(PlayPortents))
                ClearPortentsScene(*player);
        }
        if (auto eye = Eye())
            eye->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    ObjectGuid _owner;
    ObjectGuid _eye;
    uint32 _boardWait = 5000;
    uint32 _sceneTimeout = 0;
    uint8 _verses = 0;
    bool _rode = false;
    bool _pendingScene = false;
};

struct npc_starfall_captive : ScriptedAI
{
    explicit npc_starfall_captive(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto player = viewer->ToPlayer();
        return player && (player->GetQuestRewardStatus(CatchingHisEye) ||
            player->GetQuestStatus(CatchingHisEye) == QUEST_STATUS_COMPLETE) &&
            (!player->GetVehicleBase() || player->GetVehicleBase()->GetEntry() != CompulsionVehicle) &&
            !player->HasAura(PlayPortents);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 15802 || option != 0 || !player->IsAlive() || player->isInCombat() || player->GetVehicle() ||
            player->HasPendingTeleport() || me->GetMapId() != DraenorMap ||
            player->GetQuestStatus(OminousPortents) != QUEST_STATUS_INCOMPLETE ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me) ||
            FindCompulsionVehicle(*player))
            return;

        player->PlayerTalkClass->SendCloseGossip();
        auto vehicle = SummonCompulsionActor(*player, *me, CompulsionVehicle, 146304, 3090);
        auto controller = vehicle ? dynamic_cast<npc_starfall_compulsion*>(vehicle->AI()) : nullptr;
        auto eye = controller && vehicle->GetVehicleKit() ? SummonCompulsionActor(*player, *me, CompulsionEye, 146485, 2993) : nullptr;
        if (!eye)
        {
            if (vehicle)
                vehicle->DespawnOrUnsummon();
            TC_LOG_WARN("scripts", "Ominous Portents: unable to create the private interrogation actors");
            return;
        }

        eye->CastSpell(eye, CapturedChains, true);
        eye->CastSpell(eye, 179221, true);
        controller->Start(*player, *eye);
        // The native ride spell carries the master aura ID in the amount field.
        // The generic vehicle handler needs the actual one-based driver seat.
        player->CastCustomSpell(Interrogation, SPELLVALUE_BASE_POINT0, 1, vehicle, true);
    }
};

class spell_starfall_compulsion_action : public SpellScript
{
    PrepareSpellScript(spell_starfall_compulsion_action);

    npc_starfall_compulsion* Controller() const
    {
        // Both buttons use the native CAST_BY_CHARMER attribute.
        auto base = GetCaster()->GetVehicleBase();
        auto vehicle = base ? base->ToCreature() : nullptr;
        return vehicle && vehicle->GetEntry() == CompulsionVehicle ? dynamic_cast<npc_starfall_compulsion*>(vehicle->AI()) : nullptr;
    }

    SpellCastResult Check()
    {
        auto controller = Controller();
        return controller && controller->CanAct(GetSpellInfo()->Id) ? SPELL_CAST_OK : SPELL_FAILED_NOT_READY;
    }

    void Apply()
    {
        if (auto controller = Controller())
            controller->ApplyAction(GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_starfall_compulsion_action::Check);
        AfterCast += SpellCastFn(spell_starfall_compulsion_action::Apply);
    }
};

class scene_starfall_portents : public SceneTriggerScript
{
public:
    scene_starfall_portents() : SceneTriggerScript("scene_starfall_portents") { }

    bool OnTrigger(Player* player, SpellScene const*, std::string event) override
    {
        if (event != "complete" || !player->HasSceneStatus(PortentsScene, SCENE_COMPLETE))
            return true;

        if (auto vehicle = FindCompulsionVehicle(*player))
            if (auto controller = dynamic_cast<npc_starfall_compulsion*>(vehicle->AI()))
                controller->Finish(*player);
        return true;
    }
};

class player_starfall_portents : public PlayerScript
{
public:
    player_starfall_portents() : PlayerScript("player_starfall_portents") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if ((player->HasAura(PlayPortents) || player->HasAura(WaterStacks) || player->HasAura(ScriptureReady) ||
                player->HasAura(WaterBlocked)) && !FindCompulsionVehicle(*player))
        {
            ClearCompulsionAuras(*player);
            if (player->HasAura(PlayPortents))
                ClearPortentsScene(*player);
        }
    }
};

constexpr uint32 ToCatchAShadow = 33116;
constexpr uint32 ShadowRise = 6857;
constexpr uint32 ShadowGuldan = 73857;
constexpr uint32 ShadowRazuun = 72793;
constexpr uint64 ShadowGuldanSpawn = 307832;
constexpr uint64 ShadowRazuunSpawn = 307870;
constexpr uint32 GuldanTrapItem = 109246;
constexpr uint32 GuldanTrapSpell = 146915;
constexpr uint32 GuldanRepulsor = 149085;
constexpr uint32 GuldanRepulsorEntry = 6669;
constexpr uint32 RazuunChannel = 146130;
constexpr uint32 RazuunGrowth = 149135;
constexpr uint32 RazuunGrowthStack = 149126;
constexpr uint32 RazuunBlaze = 175507;
constexpr uint32 ShadowCombatImmunities = UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;
constexpr float TrapRange = 50.0f;

enum GulvarShadowEvent
{
    RaiseRepulsor = 1,
    AddressRazuun,
    TransformRazuun,
    StartRazuunFight,
    RespondToVictory,
    Farewell,
    ResetShadowRise
};

bool IsShadowParticipant(Player const* player, Creature const* actor, bool requireAlive = true)
{
    return player && player->IsInWorld() && (!requireAlive || player->IsAlive()) && !player->isGameMaster() &&
        player->GetMap() == actor->GetMap() && player->GetAreaId() == ShadowRise &&
        player->InSamePhase(actor) && player->GetQuestStatus(ToCatchAShadow) == QUEST_STATUS_INCOMPLETE;
}

Creature* ShadowActor(WorldObject const& origin, uint32 entry, uint64 spawn)
{
    return origin.GetMapId() == DraenorMap ?
        origin.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(DraenorMap, entry, spawn)) : nullptr;
}

struct npc_gulvar_shadow_guldan : public ScriptedAI
{
    explicit npc_gulvar_shadow_guldan(Creature* creature) : ScriptedAI(creature) { }

    bool CanTrap(Player const& player) const
    {
        auto razuun = ShadowActor(*me, ShadowRazuun, ShadowRazuunSpawn);
        return _owner.IsEmpty() && me->GetDBTableGUIDLow() == ShadowGuldanSpawn && me->IsAlive() &&
            razuun && razuun->IsAlive() && player.InSamePhase(razuun) && IsShadowParticipant(&player, me) &&
            player.IsWithinDistInMap(me, TrapRange) && player.IsWithinLOSInMap(me);
    }

    bool CanFight(Player const* player, Creature const* razuun) const
    {
        auto owner = ObjectAccessor::GetPlayer(*me, _owner);
        return _fighting && OwnsAttempt(owner) && IsShadowParticipant(player, razuun) &&
            player->GetQuestObjectiveData(ToCatchAShadow, ShadowGuldan) > 0 &&
            (player == owner || (owner->GetGroup() && owner->GetGroup() == player->GetGroup()));
    }

    void Trap(Player& owner, std::shared_ptr<QuestCancellationReceipt const> const& receipt);
    void Victory();
    void Reset() override;
    void UpdateAI(uint32 diff) override;

private:
    bool OwnsAttempt(Player* owner) const
    {
        auto receipt = _receipt.lock();
        return receipt && !receipt->load() && IsShadowParticipant(owner, me, !_fighting) &&
            owner->GetQuestCancellationReceipt(ToCatchAShadow) == receipt &&
            owner->IsWithinDistInMap(me, TrapRange + 20.0f);
    }

    void ClearField()
    {
        std::list<AreaTrigger*> fields;
        me->GetAreaTriggersWithEntryInRange(fields, GuldanRepulsorEntry, me->GetGUID(), 15.0f);
        for (auto field : fields)
            if (field->GetSpellId() == GuldanRepulsor)
                field->Remove();
    }

    EventMap _events;
    ObjectGuid _owner;
    std::weak_ptr<QuestCancellationReceipt const> _receipt;
    uint32 _timeout = 0;
    bool _fighting = false;
    bool _victory = false;
};

struct npc_gulvar_shadow_razuun : public ScriptedAI
{
    explicit npc_gulvar_shadow_razuun(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, ShadowCombatImmunities);
        me->RemoveAurasDueToSpell(RazuunGrowth);
        me->RemoveAurasDueToSpell(RazuunGrowthStack);
        me->RemoveAurasDueToSpell(RazuunBlaze);
        _growthStacks = 0;
        if (me->IsAlive() && !me->HasAura(RazuunChannel))
            DoCastSelf(RazuunChannel, true);
    }

    bool CanAIAttack(Unit const* unit) const override
    {
        auto guldan = Controller();
        return guldan && guldan->CanFight(unit->GetCharmerOrOwnerPlayerOrPlayerItself(), me);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!attacker || !CanAIAttack(attacker))
            damage = 0;
    }

    bool Awaken(Player& owner)
    {
        if (!_growthStacks)
            return false;
        // The short native growth controller removes its permanent child at expiration.
        // Keep the actual stacks that reached Razuun for the lifetime of this combat.
        auto growth = me->GetAura(RazuunGrowthStack);
        if (!growth)
            growth = me->AddAura(RazuunGrowthStack, me);
        if (!growth)
            return false;
        growth->SetStackAmount(_growthStacks);
        DoCastSelf(RazuunBlaze, true);
        if (!me->HasAura(RazuunBlaze))
            return false;
        me->RemoveAurasDueToSpell(RazuunChannel);
        me->RemoveFlag(UNIT_FIELD_FLAGS, ShadowCombatImmunities);
        me->SetReactState(REACT_AGGRESSIVE);
        me->Talk(102136, CHAT_MSG_MONSTER_SAY, 50.0f, &owner);
        owner.SetInCombatWith(me);
        me->SetInCombatWith(&owner);
        me->AddThreat(&owner, 1.0f);
        AttackStart(&owner);
        return true;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (auto guldan = Controller())
            guldan->Victory();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->HasAura(RazuunGrowth))
            _growthStacks = std::max(_growthStacks, me->GetAuraCount(RazuunGrowthStack));
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    npc_gulvar_shadow_guldan* Controller() const
    {
        if (me->GetDBTableGUIDLow() == ShadowRazuunSpawn)
            if (auto guldan = ShadowActor(*me, ShadowGuldan, ShadowGuldanSpawn))
                return dynamic_cast<npc_gulvar_shadow_guldan*>(guldan->AI());
        return nullptr;
    }

    uint32 _growthStacks = 0;
};

void npc_gulvar_shadow_guldan::Trap(Player& owner, std::shared_ptr<QuestCancellationReceipt const> const& receipt)
{
    if (!receipt || receipt->load() || owner.GetQuestCancellationReceipt(ToCatchAShadow) != receipt || !CanTrap(owner))
        return;
    auto razuun = ShadowActor(*me, ShadowRazuun, ShadowRazuunSpawn);
    if (!dynamic_cast<npc_gulvar_shadow_razuun*>(razuun->AI()))
        return;
    _owner = owner.GetGUID();
    _receipt = receipt;
    _timeout = 180000;
    owner.KilledMonsterCredit(ShadowGuldan);
    if (Group* group = owner.GetGroup())
        for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
            if (auto member = reference->getSource(); member && member != &owner &&
                IsShadowParticipant(member, me) && member->IsAtGroupRewardDistance(me))
                member->KilledMonsterCredit(ShadowGuldan);
    me->Talk(77120, CHAT_MSG_MONSTER_YELL, 50.0f, &owner);
    _events.ScheduleEvent(RaiseRepulsor, 4000);
    _events.ScheduleEvent(AddressRazuun, 9000);
    _events.ScheduleEvent(TransformRazuun, 14000);
    _events.ScheduleEvent(StartRazuunFight, 19500);
}

void npc_gulvar_shadow_guldan::Victory()
{
    if (!_fighting)
        return;
    _fighting = false;
    _victory = true;
    _events.Reset();
    _events.ScheduleEvent(RespondToVictory, 1500);
    _events.ScheduleEvent(Farewell, 7500);
    _events.ScheduleEvent(ResetShadowRise, 14000);
}

void npc_gulvar_shadow_guldan::Reset()
{
    _events.Reset();
    _owner.Clear();
    _receipt.reset();
    _timeout = 0;
    _fighting = false;
    _victory = false;
    me->SetReactState(REACT_PASSIVE);
    me->SetFlag(UNIT_FIELD_FLAGS, ShadowCombatImmunities);
    me->SetHover(false);
    ClearField();
}

void npc_gulvar_shadow_guldan::UpdateAI(uint32 diff)
{
    if (_owner.IsEmpty())
        return;
    auto owner = ObjectAccessor::GetPlayer(*me, _owner);
    auto razuun = ShadowActor(*me, ShadowRazuun, ShadowRazuunSpawn);
    auto controller = razuun && razuun->IsAlive() ? dynamic_cast<npc_gulvar_shadow_razuun*>(razuun->AI()) : nullptr;
    if (!_victory && (!OwnsAttempt(owner) || !controller || _timeout <= diff ||
        (_fighting && razuun->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))))
    {
        if (controller)
            controller->EnterEvadeMode();
        Reset();
        return;
    }
    if (!_victory)
        _timeout -= diff;
    _events.Update(diff);
    while (uint32 event = _events.ExecuteEvent())
        switch (event)
        {
            case RaiseRepulsor:
                DoCastSelf(GuldanRepulsor, true);
                me->SetHover(true);
                me->Talk(76042, CHAT_MSG_MONSTER_YELL, 50.0f, owner);
                break;
            case AddressRazuun:
                me->Talk(76043, CHAT_MSG_MONSTER_YELL, 50.0f, owner);
                razuun->Talk(91787, CHAT_MSG_MONSTER_SAY, 50.0f, owner);
                break;
            case TransformRazuun:
                me->Talk(75991, CHAT_MSG_MONSTER_YELL, 50.0f, owner);
                razuun->CastSpell(razuun, RazuunGrowth, true);
                break;
            case StartRazuunFight:
                _fighting = true;
                if (!controller->Awaken(*owner))
                {
                    TC_LOG_WARN("scripts", "To Catch a Shadow: Razuun's growth or Blaze of the Legion did not reach the combat actor");
                    controller->EnterEvadeMode();
                    Reset();
                    return;
                }
                break;
            case RespondToVictory:
                me->Talk(76045, CHAT_MSG_MONSTER_YELL, 50.0f, owner);
                break;
            case Farewell:
                me->Talk(75974, CHAT_MSG_MONSTER_YELL, 50.0f, owner);
                break;
            case ResetShadowRise:
                Reset();
                return;
        }
}

class spell_gulvar_shadow_trap : public SpellScript
{
    PrepareSpellScript(spell_gulvar_shadow_trap);

    SpellCastResult Check()
    {
        auto player = GetCaster()->ToPlayer();
        auto item = GetCastItem();
        auto guldan = player ? ShadowActor(*player, ShadowGuldan, ShadowGuldanSpawn) : nullptr;
        auto controller = guldan ? dynamic_cast<npc_gulvar_shadow_guldan*>(guldan->AI()) : nullptr;
        return item && item->GetEntry() == GuldanTrapItem && controller && controller->CanTrap(*player) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gulvar_shadow_trap::Check);
    }
};

class aura_gulvar_shadow_trap : public AuraScript
{
    PrepareAuraScript(aura_gulvar_shadow_trap);

    void Applied(AuraEffect const*, AuraEffectHandleModes)
    {
        if (auto caster = GetCaster())
            if (auto owner = caster->ToPlayer())
                _receipt = owner->GetQuestCancellationReceipt(ToCatchAShadow);
    }

    void Trigger(AuraEffect const*)
    {
        PreventDefaultAction();
        auto caster = GetCaster();
        auto owner = caster ? caster->ToPlayer() : nullptr;
        auto guldan = GetTarget()->ToCreature();
        if (owner && owner->HasItemCount(GuldanTrapItem, 1, false) &&
            guldan && guldan->GetDBTableGUIDLow() == ShadowGuldanSpawn)
            if (auto controller = dynamic_cast<npc_gulvar_shadow_guldan*>(guldan->AI()))
                controller->Trap(*owner, _receipt.lock());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(aura_gulvar_shadow_trap::Applied, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(aura_gulvar_shadow_trap::Trigger, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    std::weak_ptr<QuestCancellationReceipt const> _receipt;
};

struct at_gulvar_shadow_repulsor : public AreaTriggerAI
{
    explicit at_gulvar_shadow_repulsor(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    bool CreateUnitList(std::list<Unit*>& units) override
    {
        std::list<Player*> nearby;
        at->GetPlayerListInGrid(nearby, at->GetRadius());
        units.assign(nearby.begin(), nearby.end());
        return true;
    }

    void OnUnitEnter(Unit* unit) override
    {
        auto caster = at->GetCaster();
        auto player = unit->ToPlayer();
        auto guldan = caster ? caster->ToCreature() : nullptr;
        if (at->GetSpellId() != GuldanRepulsor || !guldan || guldan->GetDBTableGUIDLow() != ShadowGuldanSpawn ||
            !IsShadowParticipant(player, guldan) || player->GetVehicle() || player->isInFlight())
            return;

        player->CastSpell(player, 149120, true);
        player->KnockbackFrom(at->GetPositionX(), at->GetPositionY(), 10.0f, 4.0f);
    }
};
}

namespace
{
constexpr uint32 EveryRoseHasItsThorn = 36160;
constexpr uint32 BarosAfterFindingRose = 84270;

bool IsLunarfallOwner(Player const* player)
{
    return player && player->IsInWorld() && player->GetTeam() == ALLIANCE && player->GetMap()->IsGarrison() &&
        player->GetInstanceId() == player->GetGUIDLow() &&
        (player->GetMapId() == 1158 || player->GetMapId() == 1159 || player->GetMapId() == 1331);
}

bool CanPickLunarfallRose(Player const* player)
{
    return IsLunarfallOwner(player) && player->IsAlive() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && player->GetQuestStatus(EveryRoseHasItsThorn) == QUEST_STATUS_INCOMPLETE;
}

class condition_lunarfall_rose_owner : public ConditionScript
{
public:
    condition_lunarfall_rose_owner() : ConditionScript("condition_lunarfall_rose_owner") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* player = source.mConditionTargets[condition->ConditionTarget] ?
            source.mConditionTargets[condition->ConditionTarget]->ToPlayer() : nullptr;
        if (condition->SourceType == CONDITION_SOURCE_TYPE_GAMEOBJECT_LOOT_TEMPLATE)
            return CanPickLunarfallRose(player) && player->CanContact();
        return IsLunarfallOwner(player) && player->GetMapId() != 1158;
    }
};

struct go_lunarfall_rose : GameObjectAI
{
    explicit go_lunarfall_rose(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        return CanPickLunarfallRose(viewer ? viewer->ToPlayer() : nullptr);
    }

    bool GossipUse(Player* player) override
    {
        return !CanPickLunarfallRose(player) || !player->CanContact() || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) ||
            !go->IsWithinLOSInMap(player);
    }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }
};

struct npc_lunarfall_rose_baros : SmartAI
{
    explicit npc_lunarfall_rose_baros(Creature* creature) : SmartAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        bool const ready = IsLunarfallOwner(player) && player->GetQuestStatus(EveryRoseHasItsThorn) == QUEST_STATUS_COMPLETE;
        if (me->GetEntry() == BarosAfterFindingRose)
            return ready;
        return !ready || !me->GetMap()->IsGarrison();
    }
};
}

void AddSC_lunarfall_rose()
{
    new condition_lunarfall_rose_owner();
    RegisterGameObjectAI(go_lunarfall_rose);
    RegisterCreatureAI(npc_lunarfall_rose_baros);
}

namespace
{
using namespace GarrisonBurningBlade;
constexpr uint32 RoseCampaignQuest = 36160;
constexpr uint32 ThornBeforeSmoke = 84684;
constexpr uint32 ThornAfterSmoke = 84511;

bool HasSmokeHandoff(Player const& player)
{
    return player.GetQuestStatus(LunarfallSmoke) == QUEST_STATUS_COMPLETE || player.GetQuestRewardStatus(LunarfallSmoke);
}

class condition_lunarfall_smoke_owner : public ConditionScript
{
public:
    condition_lunarfall_smoke_owner() : ConditionScript("condition_lunarfall_smoke_owner") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* viewer = source.mConditionTargets[condition->ConditionTarget];
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && OwnsGarrison(*player) && GetBattleQuest(player->GetMapId()) == LunarfallSmoke &&
            player->GetMapId() != 1158;
    }
};

struct npc_lunarfall_smoke_thorn : ScriptedAI
{
    explicit npc_lunarfall_smoke_thorn(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || !OwnsGarrison(*player) || GetBattleQuest(player->GetMapId()) != LunarfallSmoke)
            return false;
        if (me->GetEntry() == ThornAfterSmoke)
            return HasSmokeHandoff(*player) && player->GetQuestStatus(LunarfallHeart) != QUEST_STATUS_COMPLETE &&
                !player->GetQuestRewardStatus(LunarfallHeart);
        return !HasSmokeHandoff(*player) && (player->GetQuestRewardStatus(RoseCampaignQuest) ||
            player->GetQuestStatus(LunarfallSmoke) == QUEST_STATUS_INCOMPLETE);
    }
};

struct npc_garrison_burning_blade_guard : ScriptedAI
{
    explicit npc_garrison_burning_blade_guard(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        SetCanSeeEvenInPassiveMode(true);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        uint32 const quest = GetGuardQuest(*me);
        return quest && player && OwnsGarrison(*player) &&
            (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE || (!me->IsAlive() && player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)) &&
            (!me->IsAlive() || !player->GetQuestObjectiveData(quest, me->GetEntry()));
    }

    bool CanAIAttack(Unit const* attacker) const override
    {
        auto const* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && player->IsAlive() && !player->IsSpectator() && player->GetMap() == me->GetMap() &&
            CanBeVisibleFor(player);
    }

    void MoveInLineOfSight(Unit* viewer) override
    {
        if (viewer && !me->getVictim() && CanAIAttack(viewer) && me->IsWithinDistInMap(viewer, 15.f) &&
            me->IsWithinLOSInMap(viewer))
            AttackStart(viewer);
    }

    void AttackStart(Unit* target) override
    {
        if (!CanAIAttack(target))
            return;
        ScriptedAI::AttackStart(target);
        if (me->getVictim() != target || !_events.Empty())
            return;

        _events.ScheduleEvent(OpeningAbility, 4000);
        _events.ScheduleEvent(SecondAbility, 8000);
        if (IsRagsla() || IsAkatha())
            _events.ScheduleEvent(ThirdAbility, 12000);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (!CanAIAttack(me->getVictim()))
        {
            EnterEvadeMode();
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 const event = _events.ExecuteEvent())
        {
            if (IsRagsla())
            {
                if (event == OpeningAbility)
                    DoCastSelf(166722); // Molten Weapon
                else if (event == SecondAbility)
                    DoCastVictim(175438); // Crushing Swipe
                else
                    DoCastSelf(166748); // Blade Tempest
            }
            else if (IsAkatha())
            {
                if (event == OpeningAbility)
                    DoCastVictim(166693); // Decisive Strike
                else if (event == SecondAbility)
                    DoCastSelf(175371); // Blazing Coil
                else
                    DoCastSelf(175362); // Wind Walk
            }
            else if (event == OpeningAbility)
                DoCastVictim(162074); // Lava Burst
            else
                DoCastVictim(175420); // Blazing Winds
            _events.ScheduleEvent(event, event == OpeningAbility ? 10000 : 16000);
        }

        DoMeleeAttackIfReady();
    }

private:
    enum Events { OpeningAbility = 1, SecondAbility, ThirdAbility };

    bool IsRagsla() const { return me->GetEntry() == 84352 || me->GetEntry() == 84738; }
    bool IsAkatha() const { return me->GetEntry() == 84354 || me->GetEntry() == 84741; }

    EventMap _events;
};
}

void AddSC_garrison_where_there_is_smoke()
{
    new condition_lunarfall_smoke_owner();
    RegisterCreatureAI(npc_lunarfall_smoke_thorn);
    RegisterCreatureAI(npc_garrison_burning_blade_guard);
}

namespace
{
using namespace GarrisonBurningBlade;
constexpr uint32 BurningBladeRylakDisplay = 53152;
constexpr uint32 HeartOfGorgorek = 88646;
constexpr uint32 AzukaTakeoff = 1;

struct npc_lunarfall_azuka_receiver : ScriptedAI
{
    explicit npc_lunarfall_azuka_receiver(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && OwnsGarrison(*player) && (player->GetQuestStatus(LunarfallHeart) == QUEST_STATUS_COMPLETE ||
            player->GetQuestRewardStatus(LunarfallHeart));
    }
};

struct npc_garrison_azuka_escape : ScriptedAI
{
    explicit npc_garrison_azuka_escape(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        RemoveHeart();
        _owner.Clear();
        _receipt.reset();
        _escaping = false;
        _escapeTimeout = 0;
        _attackTimer = 4000;
        _attackIndex = 0;
        me->Dismount();
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_PASSIVE);
        SetCanSeeEvenInPassiveMode(true);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        uint32 const quest = GetAzukaQuest(*me);
        return quest && player && OwnsGarrison(*player) && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }

    bool CanAIAttack(Unit const* attacker) const override
    {
        auto const* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return !_escaping && player && player->IsAlive() && !player->IsSpectator() && player->GetMap() == me->GetMap() &&
            CanBeVisibleFor(player);
    }

    void MoveInLineOfSight(Unit* viewer) override
    {
        if (viewer && !me->getVictim() && CanAIAttack(viewer) && me->IsWithinDistInMap(viewer, 15.f) &&
            me->IsWithinLOSInMap(viewer))
            AttackStart(viewer);
    }

    void AttackStart(Unit* target) override
    {
        if (!CanAIAttack(target))
            return;
        auto* player = target->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!_heart)
        {
            Position pos = me->GetHomePosition();
            me->MovePositionToFirstCollision(pos, 4.f, 3.14159f);
            if (auto* heart = me->SummonCreature(HeartOfGorgorek, pos, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player->GetGUID()))
            {
                player->BindQuestObject(GetAzukaQuest(*me), heart);
                heart->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                _heart = heart->GetGUID();
            }
        }
        ScriptedAI::AttackStart(target);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
        {
            damage = 0;
            return;
        }

        uint64 const healthFloor = std::max<uint64>(1, me->CountPctFromMaxHealth(70));
        uint64 const untilRetreat = me->GetHealth() > healthFloor ? me->GetHealth() - healthFloor : 0;
        if (!damage || damage < untilRetreat)
            return;

        auto* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        _receipt = player->GetQuestCancellationReceipt(GetAzukaQuest(*me));
        if (!_receipt)
        {
            damage = 0;
            return;
        }
        damage = uint32(untilRetreat);
        _owner = player->GetGUID();
        _escaping = true;
        _escapeTimeout = 12000;
        auto receipt = _receipt;
        me->AddDelayedEvent(1, [this, receipt]
        {
            if (!_escaping || receipt != _receipt || receipt->load(std::memory_order_acquire))
                return;
            me->CombatStop(true);
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->Mount(BurningBladeRylakDisplay);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            me->GetMotionMaster()->MovePoint(AzukaTakeoff, _escapeEnd, false);
        });
        _escapeEnd = me->GetPosition();
        _escapeEnd.RelocateOffset(Position(18.f, 0.f, 25.f));
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != AzukaTakeoff || !_escaping || !me->IsMounted() || !_receipt ||
            _receipt->load(std::memory_order_acquire) || me->GetExactDist(&_escapeEnd) > 1.f)
            return;

        uint32 const quest = GetAzukaQuest(*me);
        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !OwnsGarrison(*owner) || !owner->IsAlive() || owner->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE ||
            owner->GetQuestCancellationReceipt(quest) != _receipt || !me->IsWithinDistInMap(owner, 70.f))
            return;

        owner->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
        RemoveHeart();
        me->DespawnOrUnsummon(2000);
    }

    void JustDied(Unit*) override { RemoveHeart(); }

    void UpdateAI(uint32 diff) override
    {
        if (_escaping)
        {
            if (_escapeTimeout <= diff || !_receipt || _receipt->load(std::memory_order_acquire))
            {
                Reset();
                me->SetFullHealth();
                me->GetMotionMaster()->MoveTargetedHome();
            }
            else
                _escapeTimeout -= diff;
            return;
        }

        if (!UpdateVictim())
            return;
        if (!CanAIAttack(me->getVictim()))
        {
            EnterEvadeMode();
            return;
        }
        if (_attackTimer <= diff && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            constexpr std::array<uint32, 3> attacks{166722, 162078, 174509};
            if (_attackIndex == 2)
                DoCastVictim(attacks[_attackIndex]);
            else
                DoCastSelf(attacks[_attackIndex]);
            _attackIndex = (_attackIndex + 1) % attacks.size();
            _attackTimer = 4500;
        }
        else if (_attackTimer > diff)
            _attackTimer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    void RemoveHeart()
    {
        if (_heart)
            if (auto* heart = ObjectAccessor::GetCreature(*me, _heart))
                heart->DespawnOrUnsummon();
        _heart.Clear();
    }

    ObjectGuid _owner;
    ObjectGuid _heart;
    bool _escaping = false;
    uint32 _escapeTimeout = 0;
    uint32 _attackTimer = 4000;
    std::size_t _attackIndex = 0;
    Position _escapeEnd;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
};
}

void AddSC_garrison_stolen_heart()
{
    RegisterCreatureAI(npc_lunarfall_azuka_receiver);
    RegisterCreatureAI(npc_garrison_azuka_escape);
}

namespace
{
class npc_embaari_yrel : public ScriptedAI
{
public:
    explicit npc_embaari_yrel(Creature* npc) : ScriptedAI(npc) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        auto* summon = me->ToTempSummon();
        if (!owner || !summon || !EmbaariYrel::IsCompanion(*summon, *owner) || !EmbaariYrel::NeedsCompanion(*owner))
        {
            me->DespawnOrUnsummon();
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
        if (me->GetMapId() == EmbaariYrel::Lunarfall)
            Speak(*me, 3, *owner);
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace EmbaariYrel;
        auto* summon = me->ToTempSummon();
        Unit* summoner = summon ? summon->GetSummoner() : nullptr;
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !IsCompanion(*summon, *owner) || !IsOnRoute(*owner) ||
            (owner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE &&
                (owner->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE || owner->GetAreaId() != Embaari)))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (InGloomshade(*owner))
        {
            if (me->IsWithinDistInMap(owner, 20.0f))
                Speak(*me, 4, *owner);
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->IsWithinDistInMap(owner, 55.0f))
        {
            PauseFollowing();
            _separatedFor += diff;
            if (_separatedFor >= 5000)
                me->DespawnOrUnsummon();
            return;
        }
        _separatedFor = 0;

        if (_ending)
            return;
        _dialogue.Update(diff);
        if (uint32 event = _dialogue.ExecuteEvent())
        {
            if (Creature* sister = ObjectAccessor::GetCreature(*me, _sister);
                sister && sister->IsWithinDistInMap(owner, 20.0f) && me->IsWithinDistInMap(sister, 20.0f))
            {
                if (event == SisterReply)
                {
                    Speak(*sister, 0, *owner);
                    _dialogue.ScheduleEvent(YrelReply, 4000);
                    return;
                }
                Speak(*me, 6, *owner);
            }
            _ending = true;
            me->DespawnOrUnsummon(4500);
            return;
        }
        if (_sister)
            return;

        if (owner->GetAreaId() == Embaari)
            if (Creature* sister = FindSamaara(*owner))
            {
                _sister = sister->GetGUID();
                PauseFollowing();
                me->SetFacingToObject(sister);
                Speak(*me, 5, *owner);
                _dialogue.ScheduleEvent(SisterReply, 2500);
                return;
            }

        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
    }

private:
    enum Dialogue : uint32
    {
        SisterReply = 1,
        YrelReply
    };

    static void Speak(Creature& speaker, uint8 group, Player const& owner)
    {
        sCreatureTextMgr->SendChat(&speaker, group, owner.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    }

    Creature* FindSamaara(Player const& owner) const
    {
        using namespace EmbaariYrel;
        // The two village spawns share a position, so check the owner's phase before choosing the speaker.
        for (uint64 spawn : {352229ull, 314149ull})
            if (auto* sister = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, Samaara, spawn));
                sister && sister->IsAlive() && owner.IsWithinDistInMap(sister, 22.0f) &&
                me->IsWithinDistInMap(sister, 16.0f) && me->IsWithinLOSInMap(sister))
                return sister;
        return nullptr;
    }

    void PauseFollowing()
    {
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
        {
            me->GetMotionMaster()->MoveIdle();
            me->GetMotionMaster()->Clear(false);
            me->StopMoving();
        }
    }

    EventMap _dialogue;
    ObjectGuid _sister;
    uint32 _separatedFor = 0;
    bool _ending = false;
};

class player_embaari_yrel : public PlayerScript
{
public:
    player_embaari_yrel() : PlayerScript("player_embaari_yrel") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace EmbaariYrel;
        if (!NeedsCompanion(*player) || player->isInCombat() || FindCompanion(*player))
            return;

        {
            std::lock_guard<std::mutex> lock(_mutex);
            uint32& elapsed = _retry[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }

        player->CastSpell(player, SummonSpell, true);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _retry.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _retry;
};
}

void AddSC_embaari_yrel()
{
    RegisterCreatureAI(npc_embaari_yrel);
    new player_embaari_yrel();
}

namespace
{
class npc_circle_the_wagon_controller : public SmartAI
{
public:
    explicit npc_circle_the_wagon_controller(Creature* npc) : SmartAI(npc) { }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);
        using namespace CircleTheWagon;
        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player || me->GetDBTableGUIDLow() != ControllerSpawn || !CanBegin(*player) ||
            !me->IsWithinDistInMap(player, 20.0f) || !me->IsWithinLOSInMap(player) || FindActor(*player, Maraad))
            return;

        player->CancelQuestObjects(QuestId);
        for (CaravanActor const& spec : Caravan)
        {
            player->CastSpell(player, spec.Spell, true);
            if (!FindActor(*player, spec))
            {
                player->CancelQuestObjects(QuestId);
                return;
            }
        }

        if (!player->GetQuestObjectiveData(QuestId, LocateCredit))
            player->KilledMonsterCredit(LocateCredit, ObjectGuid::Empty);
    }
};
}

void AddSC_circle_the_wagon()
{
    RegisterCreatureAI(npc_circle_the_wagon_controller);
}

namespace
{
class npc_invisible_ramparts_pylon : public SmartAI
{
public:
    explicit npc_invisible_ramparts_pylon(Creature* npc) : SmartAI(npc) { }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);

        using namespace InvisibleRamparts;
        Player* player = who ? who->ToPlayer() : nullptr;
        TempSummon const* actor = me->ToTempSummon();
        Pylon const* pylon = FindPylon(me->GetEntry());
        if (!player || !actor || !pylon || !HasActiveQuest(*player) || !IsPylon(*actor, *player, *pylon) ||
            !player->HasAura(Charged) || player->GetQuestObjectiveData(QuestId, pylon->Entry) ||
            !me->IsWithinDistInMap(player, 5.0f) || !me->IsWithinLOSInMap(player))
            return;

        player->KilledMonsterCredit(pylon->Entry, ObjectGuid::Empty);
        if (!player->GetQuestObjectiveData(QuestId, pylon->Entry))
            return;

        player->RemoveAurasDueToSpell(Charged);
        player->UpdateForQuestWorldObjects();
        SmartScriptHolder invocation{};
        SetScript9(invocation, pylon->VisualActionList, player);
    }
};

class player_invisible_ramparts : public PlayerScript
{
public:
    player_invisible_ramparts() : PlayerScript("player_invisible_ramparts") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace InvisibleRamparts;
        if (player->HasAura(Charged) && !HasActiveQuest(*player))
        {
            player->RemoveAurasDueToSpell(Charged);
            player->UpdateForQuestWorldObjects();
        }

        if (!HasActiveQuest(*player) || player->GetExactDist(FieldCenter) > 115.0f || player->isInFlight() || player->GetVehicle())
            return;

        {
            std::lock_guard<std::mutex> lock(_mutex);
            uint32& elapsed = _retry[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }

        for (Pylon const& pylon : Pylons)
            if (NeedsPylon(*player, pylon))
                player->CastSpell(player, pylon.SummonSpell, true);
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }

private:
    void Forget(Player* player)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _retry.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _retry;
};
}

void AddSC_invisible_ramparts()
{
    RegisterCreatureAI(npc_invisible_ramparts_pylon);
    new player_invisible_ramparts();
}

namespace
{
constexpr uint32 DefenstrationsQuest = 34781;
constexpr uint32 ExarchCouncilQuest = 34782;
constexpr uint32 ElodorWitnessEntry = 231016;
constexpr uint32 ElodorWitnessLifetime = 120000;
Position const ElodorWitnessPoint{1161.03f, -1508.44f, -5.4362f, 6.28123f};

struct ElodorWitnessActor
{
    uint32 Entry;
    uint32 Spell;
};

constexpr ElodorWitnessActor ElodorWitnessActors[] =
{
    {82288, 165611}, // Hataaru
    {82291, 165619}, // Enraged Fungal Giant
    {82287, 165612}  // Naielle
};

bool IsAtElodorWorkshop(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == DraenorMap && player.GetAreaId() == 7117;
}

bool CanStartElodorWitness(Player const& player)
{
    return IsAtElodorWorkshop(player) && player.HasPhaseId(5088) && !player.isInCombat() &&
        !player.isInFlight() && !player.GetVehicle() && player.GetQuestRewardStatus(DefenstrationsQuest) &&
        player.GetQuestStatus(ExarchCouncilQuest) == QUEST_STATUS_NONE &&
        player.GetExactDist(ElodorWitnessPoint) <= 20.0f &&
        player.IsWithinLOS(ElodorWitnessPoint.GetPositionX(), ElodorWitnessPoint.GetPositionY(), ElodorWitnessPoint.GetPositionZ());
}

class npc_elodor_defense_witness : public SmartAI
{
public:
    explicit npc_elodor_defense_witness(Creature* npc) : SmartAI(npc) { }

    bool Start(Player const& player)
    {
        TempSummon const* cue = me->ToTempSummon();
        if (_scope || !cue || !CanStartElodorWitness(player) || cue->GetSummonerGUID() != player.GetGUID())
            return false;

        _scope = std::make_shared<QuestObjectScope>();
        _scope->Owner = player.GetGUID();
        me->BindQuestObjectScope(_scope, true);

        for (ElodorWitnessActor const& spec : ElodorWitnessActors)
        {
            me->CastSpell(me, spec.Spell, true);
            auto const& summons = *me->GetSummonList(spec.Entry);
            if (summons.size() != 1)
                return false;
        }
        return true;
    }

    void Retire()
    {
        if (_scope)
            _scope->Cancel();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_scope)
        {
            Player const* player = ObjectAccessor::GetPlayer(*me, _scope->Owner);
            if (!player || !IsAtElodorWorkshop(*player) || player->GetMap() != me->GetMap())
            {
                Retire();
                return;
            }
        }
        SmartAI::UpdateAI(diff);
    }

private:
    std::shared_ptr<QuestObjectScope> _scope;
};

class player_elodor_defense_witness : public PlayerScript
{
public:
    player_elodor_defense_witness() : PlayerScript("player_elodor_defense_witness") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        if (!CanStartElodorWitness(*player))
            return;

        auto const guid = player->GetGUID();
        {
            std::lock_guard<std::mutex> lock(_mutex);
            Attempt& attempt = _attempts[guid];
            if (attempt.Marker || attempt.Failures == 3)
                return;
            attempt.Elapsed += diff;
            if (attempt.Elapsed < 1000)
                return;
            attempt.Elapsed = 0;
        }

        Map* map = player->GetMap();
        for (auto const& existing : *player->GetSummonList(ElodorWitnessEntry))
            if (Creature* cue = map->GetCreature(existing); cue && cue->HasQuestObjectScope() && !cue->IsQuestObjectExpired() && !cue->IsDespawn())
            {
                std::lock_guard<std::mutex> lock(_mutex);
                _attempts[guid].Marker = existing;
                return;
            }

        auto const* properties = sSummonPropertiesStore.LookupEntry(3054);
        TempSummon* cue = properties ? map->SummonCreature(ElodorWitnessEntry, ElodorWitnessPoint, properties,
            ElodorWitnessLifetime, player, ObjectGuid::Empty, 0, 0, guid) : nullptr;

        bool started = false;
        if (cue)
        {
            cue->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            if (auto* witness = dynamic_cast<npc_elodor_defense_witness*>(cue->AI()))
            {
                started = witness->Start(*player);
                if (!started)
                    witness->Retire();
            }
            else
                cue->DespawnOrUnsummon();
        }

        std::lock_guard<std::mutex> lock(_mutex);
        Attempt& attempt = _attempts[guid];
        if (started)
            attempt.Marker = cue->GetGUID();
        else if (++attempt.Failures == 3)
            TC_LOG_ERROR("scripts", "Defenstrations 34781: failed to publish the personal Elodor aftermath after three attempts");
    }

    void OnMapChanged(Player* player) override { Forget(*player); }
    void OnBeforeLogout(Player* player) override { Forget(*player); }

private:
    struct Attempt
    {
        ObjectGuid Marker;
        uint32 Elapsed = 0;
        uint8 Failures = 0;
    };

    void Forget(Player& player)
    {
        ObjectGuid marker;
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (auto const it = _attempts.find(player.GetGUID()); it != _attempts.end())
            {
                marker = it->second.Marker;
                _attempts.erase(it);
            }
        }

        if (Map* map = player.FindMap(); map && marker)
            if (Creature* cue = map->GetCreature(marker))
                if (auto* witness = dynamic_cast<npc_elodor_defense_witness*>(cue->AI()))
                    witness->Retire();
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, Attempt> _attempts;
};
}

void AddSC_elodor_defense_witness()
{
    RegisterCreatureAI(npc_elodor_defense_witness);
    new player_elodor_defense_witness();
}

namespace
{
constexpr uint32 FunWithFungus = 34784;
constexpr uint32 UmbrafenSpore = 82328;
constexpr uint32 VolatileSporeCredit = 91062;
constexpr uint32 Shimmershroom = 165892;

bool CanGatherUmbrafenSpore(Player const* player, Creature const* spore)
{
    return player && spore && player->IsInWorld() && player->IsAlive() && spore->IsInWorld() && spore->IsAlive() &&
        spore->GetEntry() == UmbrafenSpore && spore->GetMapId() == DraenorMap && spore->GetAreaId() == 7225 &&
        spore->GetDBTableGUIDLow() && !spore->IsDespawn() && spore->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
        player->GetQuestStatus(FunWithFungus) == QUEST_STATUS_INCOMPLETE && player->HasAura(Shimmershroom) &&
        player->IsWithinDistInMap(spore, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(spore);
}

class spell_umbrafen_gather_spore : public SpellScript
{
    PrepareSpellScript(spell_umbrafen_gather_spore);

    bool Validate(SpellInfo const* info) override
    {
        auto const* effect = info->GetEffect(EFFECT_0);
        return ValidateSpellInfo({Shimmershroom}) && effect && effect->Effect == SPELL_EFFECT_KILL_CREDIT2 &&
            effect->MiscValue == VolatileSporeCredit && effect->TargetA.GetTarget() == TARGET_UNIT_CASTER_AREA_PARTY;
    }

    Creature* GetSpore()
    {
        if (Unit* target = GetOriginalTarget())
            return target->ToCreature();
        return nullptr;
    }

    SpellCastResult CheckSpore()
    {
        return CanGatherUmbrafenSpore(GetCaster()->ToPlayer(), GetSpore()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectCollector(std::list<WorldObject*>& targets)
    {
        // The native credit effect already propagates to eligible party members.
        targets.remove_if([this](WorldObject const* target) { return target != GetCaster(); });
    }

    void GrantCredit(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Player* player = GetCaster()->ToPlayer();
        Creature* spore = GetSpore();
        if (GetHitUnit() != player || !CanGatherUmbrafenSpore(player, spore))
            return;

        int32 const previous = player->GetQuestObjectiveData(FunWithFungus, VolatileSporeCredit);
        player->RewardPlayerAndGroupAtEvent(VolatileSporeCredit, player);
        if (player->GetQuestObjectiveData(FunWithFungus, VolatileSporeCredit) > previous)
            spore->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_umbrafen_gather_spore::CheckSpore);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_umbrafen_gather_spore::SelectCollector, EFFECT_0, TARGET_UNIT_CASTER_AREA_PARTY);
        OnEffectHitTarget += SpellEffectFn(spell_umbrafen_gather_spore::GrantCredit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT2);
    }
};
}

void AddSC_umbrafen_gather_spore()
{
    RegisterSpellScript(spell_umbrafen_gather_spore);
}

namespace
{
constexpr uint32 TrustNoOne = 35552;
constexpr uint32 VestigesOfFel = 166814;

class player_elodor_fel_tracking : public PlayerScript
{
public:
    player_elodor_fel_tracking() : PlayerScript("player_elodor_fel_tracking") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        // Abandoning the quest does not invoke the reward hook. Removing the
        // aura also cancels its original tracking scene through the core.
        if (!player->HasAura(VestigesOfFel))
            return;

        QuestStatus const status = player->GetQuestStatus(TrustNoOne);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            player->RemoveAurasDueToSpell(VestigesOfFel);
    }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == TrustNoOne)
            player->RemoveAurasDueToSpell(VestigesOfFel);
    }
};
}

void AddSC_elodor_fel_tracking()
{
    new player_elodor_fel_tracking();
}

namespace
{
constexpr uint32 SpeakerForTheDead = 34789;
constexpr uint32 RitualMenu = 16690;
constexpr uint32 RitualNyami = 77582;
constexpr uint32 RitualChannel = 166253;
constexpr uint32 Shrakun = 82543;
constexpr uint32 HataaruSpirit = 82545;
constexpr uint32 TormentorImp = 82544;
constexpr uint32 BeginRitualCredit = 82547;
constexpr uint32 DefendSpiritCredit = 82548;
constexpr uint64 RitualMaladaarSpawn = 353297;
constexpr uint64 RitualNyamiSpawn = 353296;
constexpr float RitualRange = 70.0f;

struct npc_elodor_ritual_maladaar : SmartAI
{
    explicit npc_elodor_ritual_maladaar(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (me->GetDBTableGUIDLow() != RitualMaladaarSpawn || menu != RitualMenu || option != 0)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        player->PlayerTalkClass->SendCloseGossip();
        if (_stage != Stage::Idle || me->GetMapId() != DraenorMap ||
            player->GetQuestStatus(SpeakerForTheDead) != QUEST_STATUS_INCOMPLETE || !player->IsAlive() ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me) || !player->HasPhaseId(2550))
            return;

        auto* nyami = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(DraenorMap, RitualNyami, RitualNyamiSpawn));
        auto const* imps = sObjectMgr->GetSummonGroup(HataaruSpirit, SUMMONER_TYPE_CREATURE, 0);
        auto receipt = player->GetQuestCancellationReceipt(SpeakerForTheDead);
        if (!nyami || !nyami->IsAlive() || !imps || imps->empty() || !receipt || receipt->load())
            return;

        _owner = player->GetGUID();
        _receipt = std::move(receipt);
        _nyami = nyami->GetGUID();
        _expectedImps = imps->size();
        _stage = Stage::Opening;
        _timeout = 180000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        SmartAI::sGossipSelect(player, menu, option);
        CreditRitual(*player, BeginRitualCredit);
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (_stage == Stage::Opening && summon->GetEntry() == Shrakun)
            _shrakun = summon->GetGUID();
        if (_stage == Stage::Defending && summon->GetEntry() == HataaruSpirit)
            _spirit = summon->GetGUID();
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (me->GetDBTableGUIDLow() != RitualMaladaarSpawn)
        {
            SmartAI::SetData(id, value);
            return;
        }

        if (id == 1 && value == 1 && _stage == Stage::Opening && !_shrakun.IsEmpty())
        {
            _stage = Stage::Fighting;
            _openingSpeech = 6500;
            SmartAI::SetData(id, value);
        }
        if (id == 3 && value == 3 && _stage == Stage::Defending && !_spirit.IsEmpty())
            _spiritFinished = true;
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (_stage == Stage::Fighting && summon->GetGUID() == _shrakun)
        {
            if (IsEligibleKiller(killer))
                _shrakunDefeated = true;
            else
                _timeout = 0;
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if ((_stage == Stage::Opening || (_stage == Stage::Fighting && !_shrakunDefeated)) &&
            summon->GetGUID() == _shrakun)
            _timeout = 0;
        if (_stage == Stage::Defending && summon->GetGUID() == _spirit)
            _timeout = 0;
        SmartAI::SummonedCreatureDespawn(summon);
    }

    void ObserveImp(Creature const& spirit, Creature const& imp)
    {
        if (_stage == Stage::Defending && spirit.GetGUID() == _spirit && imp.GetEntry() == TormentorImp)
            _imps.emplace(imp.GetGUID(), false);
    }

    void ObserveImpDeath(Creature const& spirit, Creature const& imp, Unit* killer)
    {
        if (_stage != Stage::Defending || spirit.GetGUID() != _spirit)
            return;

        auto entry = _imps.find(imp.GetGUID());
        if (entry != _imps.end())
        {
            if (IsEligibleKiller(killer))
                entry->second = true;
            else
                _timeout = 0;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage != Stage::Idle)
        {
            auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
            bool const continuing = owner && owner->IsAlive() && owner->HasPhaseId(2550) &&
                owner->IsWithinDistInMap(me, RitualRange) && !_receipt->load() &&
                owner->GetQuestStatus(SpeakerForTheDead) == QUEST_STATUS_INCOMPLETE;
            if (_timeout <= diff || (_stage != Stage::Closing && !continuing))
                EndRitual();
            else
            {
                _timeout -= diff;
                if (_stage == Stage::Fighting)
                {
                    _openingSpeech = diff < _openingSpeech ? _openingSpeech - diff : 0;
                    if (!_openingSpeech && _shrakunDefeated)
                    {
                        _stage = Stage::Defending;
                        SmartAI::SetData(2, 2);
                    }
                }
                if (_stage == Stage::Defending && _spiritFinished && _imps.size() == _expectedImps &&
                    std::all_of(_imps.begin(), _imps.end(), [](auto const& imp) { return imp.second; }))
                {
                    _stage = Stage::Closing;
                    _timeout = 22500;
                    SmartAI::SetData(3, 3);
                    CreditRitual(*owner, DefendSpiritCredit);
                }
            }
        }
        SmartAI::UpdateAI(diff);
    }

private:
    enum class Stage { Idle, Opening, Fighting, Defending, Closing };

    bool IsEligibleKiller(Unit const* killer) const
    {
        Player const* actor = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        Player const* owner = ObjectAccessor::GetPlayer(*me, _owner);
        return actor && owner && actor->IsAlive() && actor->IsWithinDistInMap(me, RitualRange) &&
            (actor == owner || (owner->GetGroup() && owner->GetGroup() == actor->GetGroup()));
    }

    void CreditRitual(Player& owner, uint32 credit) const
    {
        auto giveCredit = [&](Player& member)
        {
            if (member.GetQuestStatus(SpeakerForTheDead) == QUEST_STATUS_INCOMPLETE &&
                (credit == BeginRitualCredit || member.GetQuestObjectiveData(SpeakerForTheDead, BeginRitualCredit)))
                member.TalkedToCreature(credit, me->GetGUID());
        };

        // Creature-sourced RewardPlayerAndGroupAtEvent stops after its first
        // successful talk objective; every eligible participant needs this receipt.
        giveCredit(owner);
        if (Group* party = owner.GetGroup())
            for (auto* ref = party->GetFirstMember(); ref; ref = ref->next())
                if (auto* member = ref->getSource(); member && member != &owner && member->IsInWorld() &&
                    member->InSamePhase(me) && member->IsAtGroupRewardDistance(me) && (member->IsAlive() || !member->GetCorpse()))
                    giveCredit(*member);
    }

    void EndRitual()
    {
        _stage = Stage::Idle;
        SmartScriptHolder emptyList;
        GetScript()->SetScript9(emptyList, 0);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->RemoveFlag(OBJECT_FIELD_DYNAMIC_FLAGS, 256);
        me->RemoveAurasDueToSpell(RitualChannel);
        if (auto* nyami = ObjectAccessor::GetCreature(*me, _nyami))
            nyami->RemoveAurasDueToSpell(RitualChannel);

        for (auto const& imp : _imps)
            if (auto* creature = ObjectAccessor::GetCreature(*me, imp.first))
                creature->DespawnOrUnsummon();
        for (ObjectGuid const& guid : {_shrakun, _spirit})
            if (auto* creature = ObjectAccessor::GetCreature(*me, guid))
                creature->DespawnOrUnsummon();

        _imps.clear();
        _receipt.reset();
        _owner.Clear();
        _shrakun.Clear();
        _spirit.Clear();
        _nyami.Clear();
        _shrakunDefeated = _spiritFinished = false;
    }

    Stage _stage = Stage::Idle;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    ObjectGuid _owner, _nyami, _shrakun, _spirit;
    std::map<ObjectGuid, bool> _imps;
    size_t _expectedImps = 0;
    uint32 _timeout = 0, _openingSpeech = 0;
    bool _shrakunDefeated = false, _spiritFinished = false;
};

struct npc_elodor_ritual_hataaru : SmartAI
{
    explicit npc_elodor_ritual_hataaru(Creature* creature) : SmartAI(creature) { }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (auto* ritual = FindRitual())
            ritual->ObserveImp(*me, *summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (auto* ritual = FindRitual())
            ritual->ObserveImpDeath(*me, *summon, killer);
    }

private:
    npc_elodor_ritual_maladaar* FindRitual() const
    {
        auto* spirit = me->ToTempSummon();
        auto* summoner = spirit ? spirit->GetSummoner() : nullptr;
        auto* maladaar = summoner ? summoner->ToCreature() : nullptr;
        return maladaar ? dynamic_cast<npc_elodor_ritual_maladaar*>(maladaar->AI()) : nullptr;
    }
};
}

void AddSC_elodor_spirit_ritual()
{
    RegisterCreatureAI(npc_elodor_ritual_maladaar);
    RegisterCreatureAI(npc_elodor_ritual_hataaru);
}

namespace
{
constexpr uint32 FriendOfTheExarchs = 34788;
constexpr uint32 ExarchFollowerChoiceCredit = 83451;
constexpr uint64 ExarchFollowerNaielleSpawn = 353349;

struct ExarchFollowerCandidate
{
    uint32 Entry, Menu, SelectionSpell, ChoiceQuest, RewardSpell, Follower;
    uint64 Spawn;
};

constexpr ExarchFollowerCandidate ExarchFollowerCandidates[] = {
    {82489, 16745, 171656, 35626, 166130, 184, 353351}, // Andren
    {82491, 16741, 171655, 35628, 166135, 185, 353350}, // Chel
    {82492, 16744, 171657, 35629, 166136, 186, 353352}  // Onaala
};

ExarchFollowerCandidate const* GetExarchFollowerChoice(Player const& player)
{
    ExarchFollowerCandidate const* chosen = nullptr;
    for (auto const& candidate : ExarchFollowerCandidates)
    {
        if (!player.GetQuestRewardStatus(candidate.ChoiceQuest))
            continue;
        if (chosen)
            return nullptr;
        chosen = &candidate;
    }
    return chosen;
}

void RecruitChosenExarchFollower(Player& player)
{
    if (player.GetTeam() != ALLIANCE || !player.GetQuestRewardStatus(FriendOfTheExarchs))
        return;

    auto const* candidate = GetExarchFollowerChoice(player);
    auto* garrison = player.GetGarrisonPtr();
    if (!candidate || !garrison || !garrison->HasGarrison(GARRISON_TYPE_GARRISON))
        return;

    auto const& followers = garrison->GetFollowers(GARRISON_TYPE_GARRISON);
    if (std::none_of(followers.begin(), followers.end(), [candidate](auto const& follower)
        { return follower.second.PacketInfo.GarrFollowerID == candidate->Follower; }))
        player.CastSpell(&player, candidate->RewardSpell, true);
}

struct npc_exarch_follower_candidate : ScriptedAI
{
    explicit npc_exarch_follower_candidate(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto candidate = std::find_if(std::begin(ExarchFollowerCandidates), std::end(ExarchFollowerCandidates),
            [this, menu](auto const& entry)
            {
                return entry.Entry == me->GetEntry() && entry.Spawn == me->GetDBTableGUIDLow() && entry.Menu == menu;
            });
        if (candidate == std::end(ExarchFollowerCandidates) || option > 1 || me->GetMapId() != DraenorMap)
            return;

        player->PlayerTalkClass->SendCloseGossip();
        if (option != 0 || !player->IsAlive() || player->GetTeam() != ALLIANCE || !player->InSamePhase(me) ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me) ||
            player->GetQuestStatus(FriendOfTheExarchs) != QUEST_STATUS_INCOMPLETE ||
            std::any_of(std::begin(ExarchFollowerCandidates), std::end(ExarchFollowerCandidates),
                [player](auto const& entry) { return player->GetQuestRewardStatus(entry.ChoiceQuest); }))
            return;

        // The native spell records this applicant's tracking quest and credit.
        player->CastSpell(player, candidate->SelectionSpell, true);
    }
};

struct npc_exarch_follower_naielle : ScriptedAI
{
    explicit npc_exarch_follower_naielle(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == FriendOfTheExarchs && me->GetDBTableGUIDLow() == ExarchFollowerNaielleSpawn &&
            GetExarchFollowerChoice(*player))
            player->KilledMonsterCredit(ExarchFollowerChoiceCredit);
    }
};

class spell_exarch_finalize_follower_choice : public SpellScript
{
    PrepareSpellScript(spell_exarch_finalize_follower_choice);

    bool Validate(SpellInfo const* info) override
    {
        auto const* effect = info->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_SCRIPT_EFFECT &&
            effect->TargetA.GetTarget() == TARGET_UNIT_CASTER &&
            ValidateSpellInfo({166130, 166135, 166136, 171655, 171656, 171657});
    }

    void Finalize(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (auto* player = GetHitPlayer(); player && player == GetCaster())
            RecruitChosenExarchFollower(*player);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_exarch_finalize_follower_choice::Finalize, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class player_exarch_follower_recovery : public PlayerScript
{
public:
    player_exarch_follower_recovery() : PlayerScript("player_exarch_follower_recovery") { }

    void OnLogin(Player* player) override { RecruitChosenExarchFollower(*player); }
};
}

void AddSC_exarch_follower_choice()
{
    RegisterCreatureAI(npc_exarch_follower_candidate);
    RegisterCreatureAI(npc_exarch_follower_naielle);
    RegisterSpellScript(spell_exarch_finalize_follower_choice);
    new player_exarch_follower_recovery();
}

namespace LunarfallPortal
{
constexpr uint32 Banner = 230280;
constexpr uint32 BannerSpawn = 131831;
constexpr uint32 PlantBannerCredit = 169455;
constexpr uint32 OpenPortalCredit = 178588;
constexpr uint32 KhadgarSpawn = 351622;
constexpr uint32 BarosSpawn = 351649;
constexpr uint32 ArrivalPoint = 1;

bool NeedsPortal(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetTeam() == ALLIANCE && !player.IsSpectator() &&
        !player.HasPendingTeleport() && player.GetMapId() == DraenorMap && player.IsActiveQuest(QuestId) &&
        !player.GetQuestObjectiveData(QuestId, PortalCredit);
}

TempSummon* SummonActor(Player& player, uint32 spellId, Position const& position, Milliseconds lifetime = 45s)
{
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
    auto const* effect = spell ? spell->GetEffect(EFFECT_0) : nullptr;
    if (!effect || effect->Effect != SPELL_EFFECT_SUMMON)
        return nullptr;

    auto const* properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
    if (!properties)
        return nullptr;

    if (auto* actor = player.GetMap()->SummonCreature(effect->MiscValue, position, properties, uint32(lifetime.count()), &player,
        player.GetGUID(), spellId, 0, player.GetGUID()))
    {
        player.BindQuestObject(QuestId, actor);
        actor->SetReactState(REACT_PASSIVE);
        return actor;
    }
    return nullptr;
}

Position AtSpawn(CreatureData const& placement)
{
    return {placement.posX, placement.posY, placement.posZ, placement.orientation};
}

struct npc_lunarfall_portal_khadgar : ScriptedAI
{
    explicit npc_lunarfall_portal_khadgar(Creature* khadgar) : ScriptedAI(khadgar) { }

    void UpdateLifecycle(uint32 diff) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 165242)
            return;

        auto* owner = summon->GetSummoner();
        auto* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || !NeedsPortal(*player) || !me->HasQuestObjectScope() || me->IsQuestObjectExpired() ||
            !me->IsWithinDistInMap(player, 45.0f))
        {
            TC_LOG_DEBUG("scripts.ai", "Lunarfall portal: Khadgar lost the eligible player or quest scope");
            me->DespawnOrUnsummon();
            return;
        }
        if (!_greeted)
        {
            sCreatureTextMgr->SendChat(me, 3, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            _greeted = true;
        }
        if (_opened || _remaining > diff)
        {
            if (!_opened)
                _remaining -= diff;
            return;
        }
        _opened = true;
        auto const* barosForm = sObjectMgr->GetCreatureData(BarosSpawn);
        if (!barosForm || barosForm->mapid != DraenorMap)
        {
            TC_LOG_DEBUG("scripts.ai", "Lunarfall portal: the camp placement for Baros is missing");
            me->DespawnOrUnsummon();
            return;
        }

        Position const destination = AtSpawn(*barosForm);
        // The film places the portal between Khadgar and Baros's camp position.
        // Use the two captured camp anchors and project the midpoint onto the local terrain.
        Position portal((me->GetPositionX() + destination.GetPositionX()) * 0.5f,
            (me->GetPositionY() + destination.GetPositionY()) * 0.5f, me->GetPositionZ());
        float const ground = player->GetHeight(portal.GetPositionX(), portal.GetPositionY(), portal.GetPositionZ() + 2.0f, true, 6.0f);
        if (ground <= INVALID_HEIGHT || std::abs(ground - portal.GetPositionZ()) > 4.0f)
        {
            TC_LOG_DEBUG("scripts.ai", "Lunarfall portal: invalid terrain height %.2f near camp height %.2f", ground, portal.GetPositionZ());
            me->DespawnOrUnsummon();
            return;
        }
        portal.Relocate(portal.GetPositionX(), portal.GetPositionY(), ground, portal.GetAngle(&destination));

        auto* effect = SummonActor(*player, 160429, portal, 15s);
        if (!effect)
        {
            TC_LOG_DEBUG("scripts.ai", "Lunarfall portal: the Stormwind portal actor could not be summoned");
            me->DespawnOrUnsummon();
            return;
        }
        effect->SetDisplayId(55085); // This model is the original Stormwind portal on template 79429.

        if (auto* foreman = SummonActor(*player, 160417, portal))
        {
            sCreatureTextMgr->SendChat(foreman, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            foreman->GetMotionMaster()->MovePoint(ArrivalPoint, destination);
        }
        if (auto* baros = SummonActor(*player, 160419, portal))
            baros->GetMotionMaster()->MovePoint(ArrivalPoint, destination);
        else
        {
            TC_LOG_DEBUG("scripts.ai", "Lunarfall portal: Baros could not be summoned");
            effect->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
        }
    }

private:
    uint32 _remaining = 4500;
    bool _greeted = false;
    bool _opened = false;
};

struct npc_lunarfall_portal_baros : ScriptedAI
{
    explicit npc_lunarfall_portal_baros(Creature* baros) : ScriptedAI(baros) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != ArrivalPoint || !me->HasQuestObjectScope() || me->IsQuestObjectExpired() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 160419)
            return;

        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        auto* player = owner ? owner->ToPlayer() : nullptr;
        auto const* destination = sObjectMgr->GetCreatureData(BarosSpawn);
        if (!player || !NeedsPortal(*player) || !player->GetQuestObjectiveData(QuestId, BannerCredit) || !destination ||
            me->GetExactDist(AtSpawn(*destination)) > 2.0f || !me->IsWithinDistInMap(player, 45.0f))
            return;

        sCreatureTextMgr->SendChat(me, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        player->CastSpell(player, OpenPortalCredit, true);
        player->UpdateForQuestWorldObjects();
        me->DespawnOrUnsummon(1s);
    }
};

struct go_lunarfall_portal_banner : GameObjectAI
{
    explicit go_lunarfall_portal_banner(GameObject* banner) : GameObjectAI(banner) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (go->GetMapId() != DraenorMap || go->GetEntry() != Banner || go->GetDBTableGUIDLow() != BannerSpawn)
            return false;
        if (!player || !NeedsPortal(*player) || !go->isSpawned() || !player->canSeeOrDetect(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player))
            return true;

        // A saved banner-only quest from an older server can already be COMPLETE.
        if (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
            player->IncompleteQuest(QuestId);

        for (auto const& guid : *player->GetSummonList(82125))
            if (auto* khadgar = player->GetMap()->GetCreature(guid); khadgar && khadgar->HasQuestObjectScope() && !khadgar->IsDespawn())
                return true;

        if (!player->GetQuestObjectiveData(QuestId, BannerCredit))
            player->CastSpell(player, PlantBannerCredit, true);
        auto const* khadgarForm = sObjectMgr->GetCreatureData(KhadgarSpawn);
        if (khadgarForm && khadgarForm->mapid == DraenorMap && player->GetQuestObjectiveData(QuestId, BannerCredit))
            SummonActor(*player, 165242, AtSpawn(*khadgarForm));
        return true;
    }
};
}

void AddSC_lunarfall_portal()
{
    using namespace LunarfallPortal;
    RegisterGameObjectAI(go_lunarfall_portal_banner);
    RegisterCreatureAI(npc_lunarfall_portal_khadgar);
    RegisterCreatureAI(npc_lunarfall_portal_baros);
}

namespace
{
struct npc_draenor_naval_foreman : ScriptedAI
{
    explicit npc_draenor_naval_foreman(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        ScriptedAI::MoveInLineOfSight(who);
        auto* player = who->ToPlayer();
        if (!player || !DraenorShipwright::AtFirstTransportDock(*player))
            return;

        auto const& tutorial = DraenorShipwright::NavalTutorialForPlayer(*player);
        if (me->GetEntry() == tutorial.Foreman && me->GetDBTableGUIDLow() == tutorial.ForemanSpawn &&
            player->GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(tutorial.Quest, tutorial.MeetCredit) &&
            me->IsWithinDistInMap(player, 8.f) && me->IsWithinLOSInMap(player))
            player->KilledMonsterCredit(tutorial.MeetCredit);
    }
};

class npc_draenor_fleet_command_table : public CreatureScript
{
public:
    npc_draenor_fleet_command_table() : CreatureScript("npc_draenor_fleet_command_table") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
        open.NpcGUID = creature->GetGUID();
        open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
        player->GetSession()->HandleGarrisonOpenMissionNpc(open);
        return true;
    }
};

class npc_draenor_naval_equipment_specialist : public CreatureScript
{
public:
    npc_draenor_naval_equipment_specialist() : CreatureScript("npc_draenor_naval_equipment_specialist") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto const& tutorial = DraenorNavalEquipment::ForPlayer(*player);
        if (!CanSpeak(*player, *creature, tutorial.Quest))
            return false;

        player->PrepareGossipMenu(creature, creature->GetCreatureTemplate()->GossipMenuId, true);
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        auto const locale = player->GetSession()->GetSessionDbLocaleIndex();
        if (std::none_of(menu.GetMenuItems().begin(), menu.GetMenuItems().end(),
            [](auto const& item) { return item.second.OptionNpc == GossipOptionNpc::Vendor; }))
            if (auto const* text = sBroadcastTextStore.LookupEntry(DraenorNavalEquipment::VendorText))
                menu.AddMenuItem(-1, GossipOptionNpc::Vendor, DB2Manager::GetBroadcastTextValue(text, locale),
                    0, AsUnderlyingType(GossipOptionNpc::Vendor), {}, 0);

        if (player->GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(tutorial.Quest, DraenorNavalEquipment::MeetCredit))
            if (auto const* text = sBroadcastTextStore.LookupEntry(DraenorNavalEquipment::MeetText))
                menu.AddMenuItem(-1, GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(text, locale),
                    creature->GetGUIDLow(), DraenorNavalEquipment::MeetCredit, {}, 0);
        player->SendPreparedGossip(creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (action != DraenorNavalEquipment::MeetCredit || sender != creature->GetGUIDLow())
            return false;

        auto const& tutorial = DraenorNavalEquipment::ForPlayer(*player);
        if (CanSpeak(*player, *creature, tutorial.Quest) && player->GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(tutorial.Quest, DraenorNavalEquipment::MeetCredit))
        {
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->SendCloseGossip();
            player->KilledMonsterCredit(DraenorNavalEquipment::MeetCredit);
            if (auto* garrison = player->GetGarrisonPtr())
                garrison->RefreshNavalEquipmentBlueprint();
        }
        return true;
    }

private:
    static bool CanSpeak(Player& player, Creature& creature, uint32 quest)
    {
        return DraenorNavalEquipment::IsSpecialist(player, creature, quest) && player.GetUnitBeingMoved() == &player &&
            !player.IsSpectator() && !player.HasPendingTeleport() &&
            player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &creature && player.IsWithinLOSInMap(&creature);
    }
};

class spell_draenor_first_destroyer_blueprint : public SpellScript
{
    PrepareSpellScript(spell_draenor_first_destroyer_blueprint);

    bool learned = false;

    SpellCastResult CheckBlueprint()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* blueprint = GetCastItem();
        if (!player || !blueprint || blueprint->GetEntry() != DraenorShipwright::DestroyerBlueprint ||
            blueprint->GetOwnerGUID() != player->GetGUID() || !player->GetItemByGuid(blueprint->GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;

        auto const& tutorial = DraenorShipwright::DestroyerTutorialForPlayer(*player);
        auto const* garrison = player->GetGarrisonPtr();
        if (!garrison || !garrison->HasActiveShipyard() || player->GetQuestStatus(tutorial.Quest) != QUEST_STATUS_INCOMPLETE ||
            garrison->HasLearnedDestroyerBlueprint())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void Learn(SpellEffIndex)
    {
        if (auto* player = GetHitPlayer(); player && player == GetCaster())
            if (auto* garrison = player->GetGarrisonPtr())
                learned = garrison->LearnDestroyerBlueprint();
    }

    void SaveBlueprint()
    {
        // The native item charge has been consumed by this point.
        if (learned)
            if (auto* player = GetCaster()->ToPlayer())
                if (auto* garrison = player->GetGarrisonPtr())
                    garrison->SaveDestroyerTutorialProgress();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_draenor_first_destroyer_blueprint::CheckBlueprint);
        OnEffectHitTarget += SpellEffectFn(spell_draenor_first_destroyer_blueprint::Learn, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_draenor_first_destroyer_blueprint::SaveBlueprint);
    }
};

class spell_draenor_collect_replacement_destroyer : public SpellScript
{
    PrepareSpellScript(spell_draenor_collect_replacement_destroyer);

    SpellCastResult CheckPickup()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* garrison = player ? player->GetGarrisonPtr() : nullptr;
        if (!garrison || (GetExplTargetUnit() && GetExplTargetUnit() != player) || !DraenorShipwright::AtFirstTransportDock(*player))
            return SPELL_FAILED_BAD_TARGETS;
        auto const& tutorial = DraenorShipwright::ReplacementDestroyerForPlayer(*player);
        return player->GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && garrison->HasCollectedDestroyer(tutorial) ?
            SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_draenor_collect_replacement_destroyer::CheckPickup);
    }
};
}

void AddDraenorNavalTutorialScripts()
{
    RegisterCreatureAI(npc_draenor_naval_foreman);
    new npc_draenor_fleet_command_table();
}

void AddDraenorDestroyerTutorialScripts()
{
    RegisterSpellScript(spell_draenor_first_destroyer_blueprint);
}

void AddDraenorReplacementDestroyerScripts()
{
    RegisterSpellScript(spell_draenor_collect_replacement_destroyer);
}

void AddDraenorNavalEquipmentScripts()
{
    new npc_draenor_naval_equipment_specialist();
}

void AddSC_wod_shadowmoon_valley()
{
    new npc_starfall_khadgar();
    new player_watchers_den();
    RegisterCreatureAI(npc_watchers_den_eye);
    RegisterCreatureAI(npc_starfall_captive);
    RegisterCreatureAI(npc_starfall_compulsion);
    RegisterSpellScript(spell_starfall_compulsion_action);
    new scene_starfall_portents();
    RegisterSpellScript(RighteousMarch::flight_spell);
    RegisterAuraScript(RighteousMarch::flight_aura);
    new RighteousMarch::flight_scene();
    new player_starfall_portents();
    RegisterCreatureAI(npc_gulvar_shadow_guldan);
    RegisterCreatureAI(npc_gulvar_shadow_razuun);
    RegisterSpellScript(spell_gulvar_shadow_trap);
    RegisterAuraScript(aura_gulvar_shadow_trap);
    RegisterAreaTriggerAI(at_gulvar_shadow_repulsor);
    AddSC_lunarfall_rose();
    AddSC_garrison_where_there_is_smoke();
    AddSC_garrison_stolen_heart();
    AddSC_embaari_yrel();
    AddSC_circle_the_wagon();
    AddSC_invisible_ramparts();
    AddSC_elodor_defense_witness();
    AddSC_umbrafen_gather_spore();
    AddSC_elodor_fel_tracking();
    AddSC_elodor_spirit_ritual();
    AddSC_exarch_follower_choice();
    AddSC_lunarfall_portal();
    AddDraenorNavalTutorialScripts();
    AddDraenorDestroyerTutorialScripts();
    AddDraenorReplacementDestroyerScripts();
    AddDraenorNavalEquipmentScripts();
    KaraborVision::Register();
    KaraborDefense::Register();
    DenOfSecrets::Register();
}
