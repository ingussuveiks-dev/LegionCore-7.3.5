#include "Creature.h"
#include "DB2Stores.h"
#include "GossipDef.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 CatchingHisEye = 33062;
constexpr uint32 DraenorMap = 1116;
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
    new player_starfall_portents();
}
