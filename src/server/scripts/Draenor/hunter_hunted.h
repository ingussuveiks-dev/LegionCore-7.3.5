#ifndef DRAENOR_HUNTER_HUNTED_H
#define DRAENOR_HUNTER_HUNTED_H

namespace HunterHunted
{
constexpr uint32 MapId = KhadgarTask::TowerMap;
constexpr uint32 Quest = KhadgarTask::HunterHunted;
constexpr uint32 FindTrail = 84938, TrackGarona = 84939, CornerGarona = 84940, DefeatGarona = 84941, CaptureGarona = 84942;
constexpr uint32 FelFire = 85132, Garona = 85134;
constexpr uint32 FelFlames = 170047, Poison = 171149, CombatPoison = 176091, Fade = 171435;
constexpr uint32 DefeatSpell = 178041, CaptureSpell = 170076;
constexpr uint32 ConclusionSpell = KhadgarTask::HunterConclusionSpell;
constexpr uint32 CapturePrompt = 24617, CaptureOption = 86652;
constexpr uint32 Surrendered = 1, CapturePending = 2;
constexpr uint32 FleePoint = 1;
constexpr uint32 ActorLifetime = 300000;
std::array<Position, 3> const Trail{{
    {3212.82f, 777.13f, 80.28f, 0.f},
    {3135.f, 633.f, -0.376f, 0.f},
    {3129.34f, 604.23f, -0.379f, 0.f}
}};
Position const Entrance{3296.29f, 812.9f, 1.24f, 0.f};
Position const Cave{3236.67f, 818.87f, -0.69f, 0.f};

bool Has(Player const& player, uint32 objective)
{
    return player.GetQuestObjectiveData(Quest, objective) != 0;
}

bool CanHunt(Player const& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

bool Near(Player const& player, Position const& location, float distance, float height = 4.f)
{
    return player.GetExactDist2d(&location) <= distance && std::abs(player.GetPositionZ() - location.GetPositionZ()) <= height;
}

bool Owns(Player& player, Creature const& actor, uint32 marker)
{
    auto const* summon = actor.ToTempSummon();
    auto const scope = actor.GetQuestObjectScope().lock();
    return summon && summon->GetSummonerGUID() == player.GetGUID() && actor.IsAlive() && !actor.IsDespawn() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == marker && scope && !actor.IsQuestObjectExpired() &&
        scope->Owner == player.GetGUID() && scope->CancellationReceipt() == player.GetQuestCancellationReceipt(Quest);
}

Creature* FindActor(Player& player, uint32 entry, uint32 marker)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && Owns(player, *actor, marker))
            return actor;
    return nullptr;
}

bool CanReach(Player& player, Creature& actor, float distance)
{
    return !player.IsFlying() && !player.IsFalling() && !player.GetVehicle() &&
        player.IsWithinDistInMap(&actor, distance) && player.IsWithinLOSInMap(&actor);
}

Creature* PublishTrail(Player& player, uint32 point)
{
    auto* actor = KhadgarTask::PublishTowerActor(player, FelFire, Trail[point], FelFlames, ActorLifetime, Quest);
    if (!actor)
        return nullptr;
    if (!actor->HasAura(FelFlames) && !actor->AddAura(FelFlames, actor))
    {
        actor->DespawnOrUnsummon();
        return nullptr;
    }
    actor->SetCustomData(point);
    return actor;
}

struct npc_talador_hunted_garona : ScriptedAI
{
    explicit npc_talador_hunted_garona(Creature* creature) : ScriptedAI(creature) { }

    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        return owner && Owns(*owner, *me, DefeatSpell) ? owner : nullptr;
    }

    void Surrender(bool restored)
    {
        _surrendered = true;
        me->AttackStop();
        me->CombatStop(true);
        me->InterruptNonMeleeSpells(false);
        me->GetMotionMaster()->MoveIdle();
        me->SetReactState(REACT_PASSIVE);
        me->setFaction(35);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        if (!restored)
        {
            me->SetHealth(std::max<uint64>(1, me->CountPctFromMaxHealth(10)));
            if (auto* player = Owner())
                SendTaladorLine(*player, *me, 87052, CHAT_MSG_MONSTER_SAY);
            _defeatCasts = 3;
            TryDefeatCredit();
        }
    }

    bool CanAIAttack(Unit const* target) const override
    {
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != DefeatSpell)
            return true;
        auto* player = Owner();
        return player && !_surrendered && CanHunt(*player) && target && target->GetCharmerOrOwnerPlayerOrPlayerItself() == player;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != DefeatSpell)
            return;
        auto* player = Owner();
        if (!player || !CanHunt(*player) || !Has(*player, CornerGarona) || _surrendered || !attacker ||
            attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != player || !CanReach(*player, *me, 35.f))
        {
            damage = 0;
            return;
        }
        if (me->HealthBelowPctDamaged(10, damage) || damage >= me->GetHealth())
        {
            damage = 0;
            Surrender(false);
        }
    }

    void EnterCombat(Unit* /*target*/) override
    {
        _poisonTimer = 6000;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == FleePoint && me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Poison)
        {
            me->CastSpell(me, Fade, true);
            me->DespawnOrUnsummon(1000);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_captureWindow)
            _captureWindow = diff >= _captureWindow ? 0 : _captureWindow - diff;
        if (_surrendered)
        {
            if (_defeatCasts && _defeatTimer <= diff)
                TryDefeatCredit();
            else if (_defeatCasts)
                _defeatTimer -= diff;
            return;
        }
        if (!UpdateVictim())
            return;
        if (auto* player = Owner(); player && CanHunt(*player) && !_surrendered)
        {
            if (_poisonTimer <= diff)
            {
                if (!player->HasAura(Poison) && !player->HasAura(CombatPoison))
                    me->CastSpell(player, CombatPoison, false);
                _poisonTimer = 10000;
            }
            else
                _poisonTimer -= diff;
        }
        DoMeleeAttackIfReady();
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == Surrendered)
            return _surrendered;
        return type == CapturePending && _captureWindow != 0;
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == Surrendered && value && !_surrendered)
            Surrender(true);
        if (type == CapturePending)
            _captureWindow = value ? 12000 : 0;
    }

private:
    void TryDefeatCredit()
    {
        auto* player = Owner();
        if (!player || !CanHunt(*player) || Has(*player, DefeatGarona))
        {
            _defeatCasts = 0;
            return;
        }
        --_defeatCasts;
        _defeatTimer = 1000;
        if (CanReach(*player, *me, 35.f))
            me->CastSpell(me, DefeatSpell, true);
        if (!_defeatCasts && !Has(*player, DefeatGarona))
            me->DespawnOrUnsummon();
    }

    uint32 _captureWindow = 0;
    uint32 _poisonTimer = 6000;
    uint32 _defeatTimer = 0;
    uint8 _defeatCasts = 0;
    bool _surrendered = false;
};

bool CanCapture(Player& player, Creature& actor)
{
    return CanHunt(player) && Has(player, DefeatGarona) && !Has(player, CaptureGarona) &&
        Owns(player, actor, DefeatSpell) && actor.AI() && actor.AI()->GetData(Surrendered) && CanReach(player, actor, 6.f);
}

class HunterGaronaScript : public CreatureScript
{
public:
    HunterGaronaScript() : CreatureScript("npc_talador_hunted_garona") { }

    CreatureAI* GetAI(Creature* creature) const override { return new npc_talador_hunted_garona(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanCapture(*player, *creature))
            return false;
        auto const* text = sBroadcastTextStore.LookupEntry(CaptureOption);
        if (!text)
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(0);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, sDB2Manager.GetBroadcastTextValue(text, player->GetSession()->GetSessionDbLocaleIndex()),
            GOSSIP_SENDER_MAIN, CaptureOption);
        player->SEND_GOSSIP_MENU(CapturePrompt, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != CaptureOption || !CanCapture(*player, *creature))
            return false;
        player->CLOSE_GOSSIP_MENU();
        creature->AI()->SetData(CapturePending, 1);
        player->CastSpell(player, CaptureSpell, false);
        return true;
    }
};

class spell_talador_hunter_defeat : public SpellScript
{
    PrepareSpellScript(spell_talador_hunter_defeat);

    void SelectOwner(std::list<WorldObject*>& targets)
    {
        auto* actor = GetCaster()->ToCreature();
        auto* summon = actor ? actor->ToTempSummon() : nullptr;
        auto* owner = summon ? ObjectAccessor::GetPlayer(*actor, summon->GetSummonerGUID()) : nullptr;
        if (!owner || !CanHunt(*owner) || !Has(*owner, CornerGarona) || !Owns(*owner, *actor, DefeatSpell) ||
            !actor->AI() || !actor->AI()->GetData(Surrendered))
        {
            targets.clear();
            return;
        }
        targets.remove_if([owner](WorldObject const* target) { return target != owner; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_hunter_defeat::SelectOwner, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_hunter_defeat::SelectOwner, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_hunter_defeat::SelectOwner, EFFECT_2, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_talador_hunter_capture : public SpellScript
{
    PrepareSpellScript(spell_talador_hunter_capture);

    SpellCastResult CheckCapture()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* actor = player && CanHunt(*player) ? FindActor(*player, Garona, DefeatSpell) : nullptr;
        if (!actor || !CanCapture(*player, *actor) || !actor->AI()->GetData(CapturePending))
            return SPELL_FAILED_BAD_TARGETS;
        _garona = actor->GetGUID();
        return SPELL_CAST_OK;
    }

    void Captured()
    {
        if (auto* player = GetCaster()->ToPlayer(); player && Has(*player, CaptureGarona))
            if (auto* actor = player->GetMap()->GetCreature(_garona); actor && Owns(*player, *actor, DefeatSpell))
            {
                actor->AI()->SetData(CapturePending, 0);
                actor->DespawnOrUnsummon();
            }
    }

    void SelectGarona(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* target) { return !target || target->GetGUID() != _garona; });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_talador_hunter_capture::CheckCapture);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_hunter_capture::SelectGarona, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_talador_hunter_capture::Captured);
    }

    ObjectGuid _garona;
};

void UpdateTrail(Player& player)
{
    uint32 const first = Has(player, FindTrail) ? 1 : 0;
    auto* fire = FindActor(player, FelFire, FelFlames);
    if (!fire && Near(player, Trail[first], 48.f, 20.f))
    {
        fire = PublishTrail(player, first);
        if (fire && first == 0)
            if (auto* cordana = KhadgarTask::FindScryingActor(player, KhadgarTask::Cordana))
                SendTaladorLine(player, *cordana, 87042, CHAT_MSG_MONSTER_SAY);
    }
    if (!fire || !CanReach(player, *fire, 5.f))
        return;

    uint32 const point = fire->GetCustomData();
    if (point < Trail.size() - 1)
    {
        if (!PublishTrail(player, point + 1))
            return;
        if (point == 0 && !Has(player, FindTrail))
        {
            player.KilledMonsterCredit(FindTrail);
            if (auto* zooti = player.FindNearestCreature(86949, 40.f))
                SendTaladorLine(player, *zooti, 86610, CHAT_MSG_MONSTER_SAY);
        }
        fire->DespawnOrUnsummon();
        return;
    }

    auto* ambusher = FindActor(player, Garona, Poison);
    if (!ambusher)
    {
        ambusher = KhadgarTask::PublishTowerActor(player, Garona, Trail.back(), Poison, 15000, Quest);
        if (!ambusher)
            return;
        SendTaladorLine(player, *ambusher, 87047, CHAT_MSG_MONSTER_SAY);
        ambusher->SetFacingToObject(&player);
        ambusher->CastSpell(&player, Poison, true);
    }
    if (player.HasAura(Poison, ambusher->GetGUID()))
    {
        player.KilledMonsterCredit(TrackGarona);
        SendTaladorLine(player, *ambusher, 87048, CHAT_MSG_MONSTER_SAY);
        ambusher->GetMotionMaster()->MovePoint(FleePoint, Trail[1]);
        fire->DespawnOrUnsummon();
    }
}

void UpdateCave(Player& player)
{
    bool const cornered = Has(player, CornerGarona);
    if (!(cornered ? Near(player, Cave, 45.f) : Near(player, Entrance, 8.f)) ||
        player.IsFlying() || player.IsFalling() || player.GetVehicle())
        return;

    auto* actor = FindActor(player, Garona, DefeatSpell);
    if (!actor)
    {
        actor = KhadgarTask::PublishTowerActor(player, Garona, Cave, DefeatSpell, ActorLifetime, Quest);
        if (!actor || !actor->AI())
            return;
        actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        if (Has(player, DefeatGarona))
            actor->AI()->SetData(Surrendered, 1);
        else
        {
            actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            actor->SetReactState(REACT_AGGRESSIVE);
        }
    }
    if (!cornered)
        player.KilledMonsterCredit(CornerGarona);
}

class player_talador_hunter_hunted : public PlayerScript
{
public:
    player_talador_hunter_hunted() : PlayerScript("player_talador_hunter_hunted") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (CanHunt(*player))
        {
            if (!Has(*player, TrackGarona))
                UpdateTrail(*player);
            else if (!Has(*player, CaptureGarona))
                UpdateCave(*player);
        }
        else if (player->GetMapId() == MapId && player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE &&
            player->IsAlive() && !player->HasPendingTeleport() && Has(*player, CaptureGarona))
        {
            auto* cordana = KhadgarTask::FindScryingActor(*player, KhadgarTask::Cordana);
            if (cordana && !cordana->GetCustomData() && CanReach(*player, *cordana, 15.f))
            {
                if (player->CastSpell(player, ConclusionSpell, true) == SPELL_CAST_OK && player->HasAura(ConclusionSpell))
                {
                    cordana->SetCustomData(ConclusionSpell);
                    SendTaladorLine(*player, *cordana, 87054, CHAT_MSG_MONSTER_SAY);
                    if (auto* wounded = KhadgarTask::FindScryingActor(*player, KhadgarTask::Archmage))
                        wounded->DespawnOrUnsummon();
                }
            }
        }
        else if (player->GetMapId() == MapId && player->GetQuestStatus(Quest) == QUEST_STATUS_NONE)
            ClearPoison(*player);
    }

    void OnLogin(Player* player) override { ClearPoison(*player); }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != MapId)
            ClearPoison(*player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->GetMapId() != MapId)
            return;
        for (auto const& [entry, marker] : {std::pair{FelFire, FelFlames}, std::pair{Garona, Poison}, std::pair{Garona, DefeatSpell}})
            if (auto* actor = FindActor(*player, entry, marker))
                actor->DespawnOrUnsummon();
        ClearPoison(*player);
        player->RemoveAurasDueToSpell(ConclusionSpell);
    }

private:
    static void ClearPoison(Player& player)
    {
        player.RemoveAurasDueToSpell(Poison);
        player.RemoveAurasDueToSpell(CombatPoison);
    }
};

void AddSC_talador_hunter_hunted()
{
    new HunterGaronaScript();
    RegisterSpellScript(spell_talador_hunter_defeat);
    RegisterSpellScript(spell_talador_hunter_capture);
    new player_talador_hunter_hunted();
}
}

#endif
