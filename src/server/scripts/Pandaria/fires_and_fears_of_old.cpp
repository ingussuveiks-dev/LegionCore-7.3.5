#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Item.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>

namespace
{
constexpr uint32 Pandaria = 870;
constexpr uint32 BindTheGlamour = 31084;
constexpr uint32 Fires = 31085;
constexpr uint32 Amber = 31086;
constexpr uint64 VillageLyaSpawn = 92031085;
constexpr uint32 Landslide = 212738;
constexpr uint64 LandslideSpawn = 90963;
constexpr uint32 Support = 122153;
constexpr uint32 Incantation = 123270;
constexpr uint32 UseFork = 123226;
constexpr uint32 Iyyokuk = 62773;
constexpr uint64 IyyokukSpawn = 239414;
constexpr uint32 Mama = 62778;
constexpr uint64 MamaSpawn = 239413;
constexpr uint32 Chen = 36912;
constexpr uint32 Fork = 84771;
constexpr uint32 ForkCredit = 63107;
constexpr uint32 EscapeCredit = 63108;
constexpr uint32 AmberState = 122945;
constexpr uint32 MindControl = 123220;
constexpr uint32 AdjunctVisual = 40228;
constexpr uint32 Lifetime = 180000;

struct Adjunct
{
    uint32 Entry;
    Position Home;
    uint32 Ability;
};

std::array<Adjunct, 3> const Adjuncts{{
    {63102, {208.0f, 4397.0f, 155.007f, 4.7f}, 128346},
    {63103, {217.0f, 4395.0f, 155.177f, 3.5f}, 128046},
    {63104, {201.0f, 4393.0f, 154.906f, 6.0f}, 0}
}};
Position const ChamberFloor{207.64f, 4390.36f, 154.906f};
Position const IyyokukExit{232.122f, 4430.18f, 157.677f};
Position const ChenEntrance{216.404f, 4406.35f, 156.07f};
Position const ChenExit{241.55f, 4442.02f, 157.677f};
Position const MamaExit{236.09f, 4439.42f, 157.677f};

bool AtHibernal(Player& player)
{
    return player.GetMapId() == Pandaria && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.isInFlight();
}

bool CanOpen(Player& player, GameObject const& rock)
{
    return AtHibernal(player) && (player.GetQuestStatus(Fires) == QUEST_STATUS_INCOMPLETE ||
        player.GetQuestStatus(Fires) == QUEST_STATUS_COMPLETE ||
        player.GetQuestStatus(Amber) == QUEST_STATUS_INCOMPLETE) && rock.isSpawned() &&
        player.InSamePhase(&rock) && player.IsWithinDistInMap(&rock, rock.GetInteractionDistance()) &&
        player.canSeeOrDetect(&rock);
}

struct LandslideAI : GameObjectAI
{
    explicit LandslideAI(GameObject* rock) : GameObjectAI(rock) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (go->getLootState() == GO_READY && CanOpen(*player, *go))
            player->CastSpell(go, Incantation, false);
        return true;
    }
};

GameObject* HibernalRock(GameObject* rock)
{
    return rock && rock->GetEntry() == Landslide && rock->GetDBTableGUIDLow() == LandslideSpawn &&
        rock->GetMapId() == Pandaria ? rock : nullptr;
}

class go_hibernal_landslide : public GameObjectScript
{
public:
    go_hibernal_landslide() : GameObjectScript("go_hibernal_landslide") { }

    GameObjectAI* GetAI(GameObject* rock) const override
    {
        return HibernalRock(rock) ? new LandslideAI(rock) : nullptr;
    }

    void OnLootStateChanged(GameObject* rock, uint32 state, Unit* actor) override
    {
        if (!HibernalRock(rock))
            return;
        // Keep the closed rock available after its native auto-close. The
        // generic deactivation branch otherwise despawns it for two minutes.
        if (state == GO_JUST_DEACTIVATED && rock->GetGoState() == GO_STATE_READY)
            rock->SetLootState(GO_READY);
        else if (state == GO_ACTIVATED && actor && actor->IsPlayer())
            actor->CastSpell(actor, Support, true);
    }
};

class spell_hibernal_incantation : public SpellScript
{
    PrepareSpellScript(spell_hibernal_incantation);

    SpellCastResult Check()
    {
        auto const* rock = HibernalRock(GetExplTargetGObj());
        auto* player = GetCaster()->ToPlayer();
        return !rock || (player && CanOpen(*player, *rock)) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Animate(SpellEffIndex effect)
    {
        if (auto* rock = HibernalRock(GetHitGObj()))
        {
            // Effect 1 opens the native lock. Effect 0 only plays its animation.
            PreventHitDefaultEffect(effect);
            if (auto* player = GetCaster()->ToPlayer())
                if (CanOpen(*player, *rock) && rock->getLootState() == GO_READY)
                    rock->SetAnimKitId(GetSpellInfo()->Effects[EFFECT_0]->MiscValueB, true);
        }
    }

    void Open(SpellEffIndex effect)
    {
        if (auto const* rock = HibernalRock(GetHitGObj()))
        {
            auto* player = GetCaster()->ToPlayer();
            if (!player || !CanOpen(*player, *rock) || rock->getLootState() != GO_READY)
                PreventHitDefaultEffect(effect);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hibernal_incantation::Check);
        OnEffectHitTarget += SpellEffectFn(spell_hibernal_incantation::Animate, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        OnEffectHitTarget += SpellEffectFn(spell_hibernal_incantation::Open, EFFECT_1, SPELL_EFFECT_OPEN_LOCK);
    }
};

bool NeedsRescue(Player& player)
{
    return AtHibernal(player) && player.GetQuestStatus(Fires) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(Fires, EscapeCredit);
}

bool IsRescueActor(Creature const& actor)
{
    return actor.HasQuestObjectScope() && actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == UseFork &&
        actor.GetMapId() == Pandaria;
}

Creature* FindStatic(WorldObject& source, uint32 entry, uint64 spawn)
{
    std::list<Creature*> candidates;
    source.GetCreatureListWithEntryInGrid(candidates, entry, 24.0f);
    for (auto* creature : candidates)
        if (creature->GetDBTableGUIDLow() == spawn && creature->IsAlive())
            return creature;
    return nullptr;
}

void Speak(Creature& speaker, Player& player, uint8 group)
{
    sCreatureTextMgr->SendChat(&speaker, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

TempSummon* MakeActor(Player& owner, uint32 entry, Position const& home, bool friendly)
{
    auto actor = std::make_unique<TempSummon>(nullptr, &owner, false);
    auto* map = owner.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
            entry, 0, owner.GetTeam(), home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), home.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetHomePosition(home);
    actor->SetCreatorGUID(owner.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, UseFork);
    owner.BindQuestObject(Fires, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetReactState(friendly ? REACT_PASSIVE : REACT_AGGRESSIVE);
    if (friendly)
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    if (entry == Iyyokuk)
        actor->SetDisableGravity(true);
    actor->setActive(true);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* published = actor.release();
    published->InitSummon();
    return published;
}

bool WalkTo(Creature& actor, Position const& destination)
{
    PathGenerator path(&actor);
    path.SetPathLengthLimit(65.0f);
    if (!path.CalculatePath(destination) || path.GetPathType() != PATHFIND_NORMAL || path.GetPath().size() < 2)
        return false;
    Movement::MoveSplineInit movement(actor);
    movement.MovebyPath(path.GetPath());
    movement.SetWalk(true);
    return movement.Launch() > 0;
}

struct AdjunctAI : ScriptedAI
{
    explicit AdjunctAI(Creature* actor) : ScriptedAI(actor) { }

    bool CanAIAttack(Unit const* attacker) const override
    {
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        auto const* summon = me->ToTempSummon();
        return player && summon && player->GetGUID() == summon->GetSummonerGUID() &&
            NeedsRescue(*player) && player->InSamePhase(me);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
    }

    void EnterCombat(Unit*) override { Engaged = true; }
    void JustDied(Unit* killer) override { Defeated = CanAIAttack(killer); }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (Ability && AbilityDelay <= diff)
        {
            if (me->CastSpell(me, Ability, false) == SPELL_CAST_OK)
                AbilityDelay = 16000;
        }
        else if (Ability)
            AbilityDelay -= diff;

        DoMeleeAttackIfReady();
    }

    uint32 Ability = 0;
    uint32 AbilityDelay = 6000;
    bool Engaged = false;
    bool Defeated = false;
};

struct HibernalRescueAI : ScriptedAI
{
    explicit HibernalRescueAI(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->CastSpell(me, AmberState, true);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        return !HasPrivateActor(viewer->GetGUID(), Iyyokuk);
    }

    bool HasPrivateActor(ObjectGuid const& owner, uint32 entry) const
    {
        auto const found = _rescues.find(owner);
        if (found == _rescues.end())
            return false;
        auto const* actor = me->GetMap()->GetCreature(entry == Mama ? found->second.Mama : found->second.Iyyokuk);
        return actor && !actor->IsDespawn() && !actor->IsQuestObjectExpired();
    }

    bool CanStart(Player& player) const
    {
        return NeedsRescue(player) && me->IsAlive() && !me->IsDespawn() && me->HasAura(AmberState) &&
            !_rescues.count(player.GetGUID()) &&
            player.IsWithinDistInMap(me, 18.0f) && player.InSamePhase(me) &&
            player.IsWithinLOSInMap(me) && player.canSeeOrDetect(me);
    }

    void Start(Player& player)
    {
        if (!CanStart(player))
            return;
        auto* mama = FindMama();
        if (!mama)
            return;

        Rescue rescue;
        auto* captive = MakeActor(player, Iyyokuk, me->GetPosition(), true);
        auto* privateMama = MakeActor(player, Mama, mama->GetPosition(), true);
        if (captive)
            rescue.Iyyokuk = captive->GetGUID();
        if (privateMama)
            rescue.Mama = privateMama->GetGUID();
        if (!captive || !privateMama)
        {
            RemoveActors(rescue);
            return;
        }
        captive->CastSpell(captive, AmberState, true);
        captive->CastSpell(privateMama, MindControl, true);

        for (size_t i = 0; i < Adjuncts.size(); ++i)
        {
            auto const& definition = Adjuncts[i];
            auto* enemy = MakeActor(player, definition.Entry, definition.Home, false);
            if (enemy)
                rescue.Enemies[i] = enemy->GetGUID();
            auto* ai = enemy ? dynamic_cast<AdjunctAI*>(enemy->AI()) : nullptr;
            if (!ai)
            {
                RemoveActors(rescue);
                return;
            }
            ai->Ability = definition.Ability;
            enemy->CastSpell(captive, AdjunctVisual, true);
        }

        _rescues.emplace(player.GetGUID(), std::move(rescue));
        if (!me->isActiveObject())
        {
            _madeActive = true;
            me->setActive(true);
        }
        player.UpdateVisibilityOf(me);
        player.UpdateVisibilityOf(mama);
        if (!player.GetQuestObjectiveData(Fires, ForkCredit))
            player.KilledMonsterCredit(ForkCredit);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        for (auto current = _rescues.begin(); current != _rescues.end();)
        {
            auto* player = ObjectAccessor::GetPlayer(*me, current->first);
            auto& rescue = current->second;
            if (player && Advance(*player, rescue, diff))
            {
                ++current;
                continue;
            }

            RemoveActors(rescue);
            current = _rescues.erase(current);
            if (player)
            {
                player->UpdateVisibilityOf(me);
                if (auto* mama = FindMama())
                    player->UpdateVisibilityOf(mama);
            }
        }
        if (_madeActive && _rescues.empty())
        {
            me->setActive(false);
            _madeActive = false;
        }
    }

private:
    enum class Stage { Fight, Landing, IyyokukSpeaks, Escape, Reunion, Leave };

    struct Rescue
    {
        ObjectGuid Iyyokuk;
        ObjectGuid Mama;
        ObjectGuid Chen;
        std::array<ObjectGuid, Adjuncts.size()> Enemies{};
        std::array<bool, Adjuncts.size()> Spoken{};
        std::array<bool, Adjuncts.size()> Defeated{};
        Stage Current = Stage::Fight;
        uint32 Remaining = Lifetime;
        uint32 Wait = 0;
        uint8 Line = 0;
    };

    Creature* FindMama() const
    {
        return FindStatic(*me, Mama, MamaSpawn);
    }

    void RemoveActors(Rescue const& rescue)
    {
        auto remove = [this](ObjectGuid const& guid) {
            if (auto* actor = me->GetMap()->GetCreature(guid))
                if (!actor->IsDespawn())
                    actor->DespawnOrUnsummon();
        };
        remove(rescue.Iyyokuk);
        remove(rescue.Mama);
        remove(rescue.Chen);
        for (auto const& enemy : rescue.Enemies)
            remove(enemy);
    }

    bool Advance(Player& player, Rescue& rescue, uint32 diff) const
    {
        auto* map = me->GetMap();
        auto* captive = map->GetCreature(rescue.Iyyokuk);
        auto* mama = map->GetCreature(rescue.Mama);
        if (!captive || !mama || captive->IsQuestObjectExpired() || rescue.Remaining <= diff ||
            !AtHibernal(player) || !player.InSamePhase(me) || !player.IsWithinDistInMap(me, 85.0f))
            return false;
        rescue.Remaining -= diff;
        if (rescue.Current < Stage::Reunion && !NeedsRescue(player))
            return false;

        switch (rescue.Current)
        {
            case Stage::Fight:
                return AdvanceFight(player, *captive, *mama, rescue);
            case Stage::Landing:
                if (!captive->movespline->Finalized())
                    return true;
                if (captive->GetExactDist(ChamberFloor) > 2.0f)
                    return false;
                captive->SetDisableGravity(false);
                rescue.Current = Stage::IyyokukSpeaks;
                rescue.Wait = 1000;
                return true;
            case Stage::IyyokukSpeaks:
                if (rescue.Wait > diff)
                {
                    rescue.Wait -= diff;
                    return true;
                }
                if (rescue.Line < 3)
                {
                    Speak(*captive, player, rescue.Line++);
                    rescue.Wait = 2400;
                    return true;
                }
                rescue.Current = Stage::Escape;
                return WalkTo(*captive, IyyokukExit);
            case Stage::Escape:
                if (!captive->movespline->Finalized())
                    return true;
                if (captive->GetExactDist(IyyokukExit) > 2.5f || !player.IsWithinDistInMap(captive, 55.0f))
                    return false;
                player.KilledMonsterCredit(EscapeCredit);
                captive->DestroyForPlayer(&player);
                captive->AddToHideList(player.GetGUID());
                if (auto* chen = MakeActor(player, Chen, ChenEntrance, true))
                {
                    rescue.Chen = chen->GetGUID();
                    rescue.Current = Stage::Reunion;
                    rescue.Line = 0;
                    rescue.Wait = 1000;
                    return true;
                }
                return false;
            case Stage::Reunion:
                return AdvanceReunion(player, *mama, rescue, diff);
            case Stage::Leave:
                if (auto* chen = map->GetCreature(rescue.Chen))
                    return !mama->movespline->Finalized() || !chen->movespline->Finalized();
                return false;
        }
        return false;
    }

    bool AdvanceFight(Player& player, Creature& captive, Creature& mama, Rescue& rescue) const
    {
        uint8 defeated = 0;
        for (size_t i = 0; i < rescue.Enemies.size(); ++i)
        {
            if (rescue.Defeated[i])
            {
                ++defeated;
                continue;
            }
            auto* enemy = me->GetMap()->GetCreature(rescue.Enemies[i]);
            auto* ai = enemy ? dynamic_cast<AdjunctAI*>(enemy->AI()) : nullptr;
            if (!ai || enemy->IsDespawn())
                return false;
            if ((ai->Engaged || ai->Defeated) && !rescue.Spoken[i])
            {
                Speak(mama, player, i);
                rescue.Spoken[i] = true;
            }
            if (!enemy->IsAlive())
            {
                if (!ai->Defeated)
                    return false;
                rescue.Defeated[i] = true;
                ++defeated;
            }
        }
        if (defeated != rescue.Enemies.size())
            return true;

        captive.InterruptNonMeleeSpells(false, MindControl);
        captive.RemoveAurasDueToSpell(AmberState);
        mama.RemoveAurasDueToSpell(MindControl, captive.GetGUID());
        rescue.Current = Stage::Landing;
        Movement::MoveSplineInit movement(captive);
        movement.MoveTo(ChamberFloor.GetPositionX(), ChamberFloor.GetPositionY(), ChamberFloor.GetPositionZ(), false);
        return movement.Launch() > 0;
    }

    bool AdvanceReunion(Player& player, Creature& mama, Rescue& rescue, uint32 diff) const
    {
        auto* chen = me->GetMap()->GetCreature(rescue.Chen);
        if (!chen || chen->IsQuestObjectExpired())
            return false;
        if (rescue.Wait > diff)
        {
            rescue.Wait -= diff;
            return true;
        }
        if (rescue.Line < 6)
        {
            if (rescue.Line % 2 == 0)
                Speak(mama, player, 3 + rescue.Line / 2);
            else
                Speak(*chen, player, rescue.Line / 2);
            ++rescue.Line;
            rescue.Wait = 2600;
            return true;
        }
        rescue.Current = Stage::Leave;
        bool const mamaLeft = WalkTo(mama, MamaExit);
        bool const chenLeft = WalkTo(*chen, ChenExit);
        return mamaLeft || chenLeft;
    }

    std::unordered_map<ObjectGuid, Rescue> _rescues;
    bool _madeActive = false;
};

struct HibernalMamaAI : ScriptedAI
{
    explicit HibernalMamaAI(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto* captive = me->GetMap()->GetCreature(_captive);
        auto* ai = captive ? dynamic_cast<HibernalRescueAI*>(captive->AI()) : nullptr;
        return !ai || !ai->HasPrivateActor(viewer->GetGUID(), Mama);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_beamDelay > diff)
        {
            _beamDelay -= diff;
            return;
        }
        _beamDelay = 2000;
        auto* captive = FindStatic(*me, Iyyokuk, IyyokukSpawn);
        if (!captive)
            return;
        _captive = captive->GetGUID();
        if (!me->HasAura(MindControl, captive->GetGUID()) && !captive->FindCurrentSpellBySpellId(MindControl))
            captive->CastSpell(me, MindControl, true);
    }

private:
    ObjectGuid _captive;
    uint32 _beamDelay = 0;
};

struct VillageLyaAI : ScriptedAI
{
    explicit VillageLyaAI(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override
    {
        me->setFaction(35);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer->ToPlayer();
        return player && player->GetQuestRewardStatus(BindTheGlamour) && !player->GetQuestRewardStatus(Fires);
    }
};

class npc_hibernal_chamber : public CreatureScript
{
public:
    npc_hibernal_chamber() : CreatureScript("npc_hibernal_chamber") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (IsRescueActor(*actor))
        {
            if (actor->GetEntry() >= Adjuncts.front().Entry && actor->GetEntry() <= Adjuncts.back().Entry)
                return new AdjunctAI(actor);
            return new ScriptedAI(actor);
        }
        if (actor->GetMapId() == Pandaria)
        {
            if (actor->GetDBTableGUIDLow() == IyyokukSpawn)
                return new HibernalRescueAI(actor);
            if (actor->GetDBTableGUIDLow() == MamaSpawn)
                return new HibernalMamaAI(actor);
            if (actor->GetDBTableGUIDLow() == VillageLyaSpawn)
                return new VillageLyaAI(actor);
        }
        if (actor->GetEntry() == 63055)
            return new ScriptedAI(actor);
        return new SmartAI(actor);
    }
};

class spell_hibernal_ruining_fork : public SpellScript
{
    PrepareSpellScript(spell_hibernal_ruining_fork);

    Creature* ResolveCaptive(Player& player)
    {
        auto const guid = GetOriginalTargetGUID();
        return guid.IsEmpty() ? FindStatic(player, Iyyokuk, IyyokukSpawn) : player.GetMap()->GetCreature(guid);
    }

    HibernalRescueAI* GetRescue(Player* player, Unit* target)
    {
        auto* actor = target ? target->ToCreature() : nullptr;
        auto* fork = GetCastItem();
        if (!player || !actor || actor->GetDBTableGUIDLow() != IyyokukSpawn || actor->GetEntry() != Iyyokuk ||
            !fork || fork->GetEntry() != Fork || fork->GetOwnerGUID() != player->GetGUID() ||
            !Player::IsInventoryPos(fork->GetBagSlot(), fork->GetSlot()))
            return nullptr;
        auto* ai = dynamic_cast<HibernalRescueAI*>(actor->AI());
        return ai && ai->CanStart(*player) ? ai : nullptr;
    }

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        return player && GetRescue(player, ResolveCaptive(*player)) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Select(WorldObject*& target)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* captive = player ? ResolveCaptive(*player) : nullptr;
        target = GetRescue(player, captive) ? captive : nullptr;
    }

    void Hit(SpellEffIndex)
    {
        auto* player = GetCaster()->ToPlayer();
        if (auto* ai = GetRescue(player, GetHitUnit()))
            ai->Start(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hibernal_ruining_fork::Check);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_hibernal_ruining_fork::Select, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_hibernal_ruining_fork::Hit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_hibernal_mind_control : public SpellScript
{
    PrepareSpellScript(spell_hibernal_mind_control);

    void Select(WorldObject*& target)
    {
        auto* caster = GetCaster()->ToCreature();
        if (!caster || caster->GetEntry() != Iyyokuk || caster->GetMapId() != Pandaria)
            return;

        auto* victim = caster->GetMap()->GetCreature(GetOriginalTargetGUID());
        target = nullptr;
        if (!victim || victim->GetEntry() != Mama || !victim->IsAlive() || !caster->InSamePhase(victim) ||
            !caster->IsWithinDistInMap(victim, 25.0f) || !caster->IsWithinLOSInMap(victim))
            return;
        if (IsRescueActor(*caster))
        {
            if (!IsRescueActor(*victim) || caster->IsQuestObjectExpired() || victim->IsQuestObjectExpired() ||
                caster->GetQuestObjectScope().lock() != victim->GetQuestObjectScope().lock())
                return;
        }
        else if (caster->GetDBTableGUIDLow() != IyyokukSpawn || victim->GetDBTableGUIDLow() != MamaSpawn)
            return;
        target = victim;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_hibernal_mind_control::Select, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};
}

void AddSC_fires_and_fears_of_old()
{
    new go_hibernal_landslide();
    new npc_hibernal_chamber();
    RegisterSpellScript(spell_hibernal_incantation);
    RegisterSpellScript(spell_hibernal_mind_control);
    RegisterSpellScript(spell_hibernal_ruining_fork);
}
