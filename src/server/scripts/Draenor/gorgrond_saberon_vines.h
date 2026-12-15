#ifndef LEGIONCORE_GORGROND_SABERON_VINES_H
#define LEGIONCORE_GORGROND_SABERON_VINES_H

namespace GorgrondSaberon
{
constexpr uint32 MapId = 1116;
constexpr uint32 HordeQuest = 33663;
constexpr uint32 AllianceQuest = 36439;
constexpr uint32 Altauur = 85431;
constexpr uint32 Vine = 235381;
constexpr uint32 Shredder = 85275;
constexpr uint32 RideCheck = 170688;
constexpr uint32 Ride = 167608;
constexpr uint32 RequestCut = 170026;
constexpr uint32 Cut = 170025;
constexpr uint32 Breach = 82369;
constexpr uint32 LumberVehicle = 3887;
Position const Barrier{6937.3f, 793.913f, 149.373f, 5.97981f};
Position const Camp{6921.21f, 789.775f, 155.946f, 1.87658f};

uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
}

bool Eligible(Player const& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.IsActiveQuest(QuestFor(player)) && player.GetQuestStatus(QuestFor(player)) == QUEST_STATUS_INCOMPLETE;
}

bool Owns(Player& player, WorldObject const& object)
{
    return GorgrondBeatface::Owns(player, object, QuestFor(player));
}

GameObject* FindBarrier(Player& player)
{
    std::list<GameObject*> barriers;
    player.GetGameObjectListWithEntryInGrid(barriers, Vine, 40.0f);
    for (auto* object : barriers)
        if (Owns(player, *object) && object->isSpawned())
            return object;
    return nullptr;
}

bool IsQuestShredder(Unit const& unit)
{
    return unit.GetEntry() == Shredder && unit.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == RideCheck;
}

Creature* FindShredder(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Shredder))
        if (auto* shredder = player.GetMap()->GetCreature(guid); shredder && IsQuestShredder(*shredder) &&
            shredder->IsAlive() && !shredder->IsDespawn() && Owns(player, *shredder))
            return shredder;
    return nullptr;
}

void PublishBarrier(Player& player)
{
    auto barrier = std::make_unique<GameObject>();
    auto* map = player.GetMap();
    if (!barrier->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Vine, map, player.GetPhaseMask(),
        Barrier, G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY))
        return;
    barrier->SetPhaseId(player.GetPhases(), false);
    barrier->SetRespawnTime(0);
    player.BindQuestObject(QuestFor(player), barrier.get());
    if (!barrier->EnableQuestScopedCollision() || !map->AddToMap(barrier.get()))
    {
        barrier->CleanupsBeforeDelete();
        return;
    }
    barrier.release();
}

void EnsureAltauur(Player& player)
{
    if (player.GetTeam() != ALLIANCE || !player.GetPosition().IsInDist(&Camp, 16.0f))
        return;

    bool const ready = player.GetQuestStatus(AllianceQuest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(AllianceQuest, Breach);
    if (!ready && !player.GetQuestRewardStatus(AllianceQuest))
        return;

    std::list<Creature*> receivers;
    player.GetCreatureListWithEntryInGrid(receivers, Altauur, 20.0f);
    for (auto* receiver : receivers)
        if (auto* summon = receiver->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() &&
            summon->IsAlive() && !summon->IsDespawn() && player.canSeeOrDetect(summon))
            return;

    if (auto* receiver = player.SummonCreature(Altauur, Camp, TEMPSUMMON_TIMED_DESPAWN, 120000, 0, player.GetGUID()); receiver && ready)
        player.BindQuestObject(AllianceQuest, receiver);
}

class player_gorgrond_saberon_vines : public PlayerScript
{
public:
    player_gorgrond_saberon_vines() : PlayerScript("player_gorgrond_saberon_vines") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->GetMapId() != MapId || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            !player->GetPosition().IsInDist(&Barrier, 36.0f))
            return;
        if (!Eligible(*player))
        {
            EnsureAltauur(*player);
            return;
        }
        if (auto* barrier = FindBarrier(*player))
        {
            if (barrier->GetCustomData() == Cut && !player->GetVehicle() &&
                player->GetPosition().IsInDist(&Camp, 10.0f))
            {
                player->KilledMonsterCredit(Breach);
                if (player->GetQuestObjectiveData(QuestFor(*player), Breach))
                    barrier->Delete();
            }
            return;
        }
        PublishBarrier(*player);
    }
};

struct go_gorgrond_saberon_vines : GameObjectAI
{
    explicit go_gorgrond_saberon_vines(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (!go->HasQuestObjectScope())
            return false;
        if (!_pending && go->GetCustomData() != Cut && Eligible(*player) && Owns(*player, *go) &&
            !player->GetVehicle() && !FindShredder(*player) &&
            player->IsWithinDistInMap(go, go->GetInteractionDistance()))
        {
            // The interactable vine mesh lies on the ray to its own hit point.
            // Keep the remaining world and player-scoped collision in the query.
            DynamicTreeCallback contact;
            contact.filter = [this](GameObject const* obstacle) { return obstacle != go; };
            Position const hit = go->GetHitSpherePointFor(player->GetPosition());
            if (!go->GetMap()->isInLineOfSight(player->GetPositionX(), player->GetPositionY(),
                player->GetPositionZ() + 2.0f, hit.GetPositionX(), hit.GetPositionY(), hit.GetPositionZ() + 2.0f,
                player->GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &contact, player))
                return true;
            _pending = 3000;
            if (player->CastSpell(player, RideCheck, true) != SPELL_CAST_OK)
                _pending = 0;
        }
        return true;
    }

    uint32 GetData(uint32 type) override { return type == RideCheck && _pending; }
    void SetData(uint32 type, uint32 value) override { if (type == RideCheck && !value) _pending = 0; }
    void UpdateAI(uint32 diff) override { _pending -= std::min(diff, _pending); }

private:
    uint32 _pending = 0;
};

class vehicle_gorgrond_saberon_shredder : public VehicleScript
{
public:
    vehicle_gorgrond_saberon_shredder() : VehicleScript("vehicle_gorgrond_saberon_shredder") { }

    void OnAddPassenger(Vehicle* vehicle, Unit* passenger, int8 seat) override
    {
        auto* player = passenger->ToPlayer();
        auto* shredder = vehicle->GetBase();
        if (player && seat == 0 && IsQuestShredder(*shredder) && Owns(*player, *shredder) && Eligible(*player))
            player->CastSpell(player, RequestCut, true);
    }

};

class spell_gorgrond_saberon_shredder : public SpellScript
{
    PrepareSpellScript(spell_gorgrond_saberon_shredder);

    void Board(SpellEffIndex)
    {
        auto* player = GetHitUnit() ? GetHitUnit()->ToPlayer() : nullptr;
        if (!player || player != GetCaster() || !Eligible(*player) || player->GetVehicle() || FindShredder(*player))
            return;
        auto* barrier = FindBarrier(*player);
        auto const* properties = sSummonPropertiesStore.LookupEntry(488);
        if (!barrier || !barrier->AI()->GetData(RideCheck) || !player->IsWithinDistInMap(barrier, 6.0f) || !properties)
            return;
        barrier->AI()->SetData(RideCheck, 0);

        auto* shredder = player->GetMap()->SummonCreature(Shredder, player->GetPosition(), properties, 8000, player,
            player->GetGUID(), RideCheck, LumberVehicle, player->GetGUID());
        if (!shredder)
            return;
        player->BindQuestObject(QuestFor(*player), shredder);
        shredder->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        player->CastSpell(shredder, Ride, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_gorgrond_saberon_shredder::Board, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_gorgrond_saberon_request_cut : public SpellScript
{
    PrepareSpellScript(spell_gorgrond_saberon_request_cut);

    void Dispatch(SpellEffIndex index)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* shredder = GetHitUnit();
        if (!player || !shredder || !IsQuestShredder(*shredder))
            return;
        PreventHitDefaultEffect(index);
        auto* kit = shredder->GetVehicleKit();
        if (kit && kit->GetPassenger(0) == player && Eligible(*player) && Owns(*player, *shredder) &&
            GetSpellInfo()->GetEffect(index)->TriggerSpell == Cut)
            shredder->CastSpell(player, Cut, true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_gorgrond_saberon_request_cut::Dispatch, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL_4);
    }
};

class spell_gorgrond_saberon_cut : public SpellScript
{
    PrepareSpellScript(spell_gorgrond_saberon_cut);

    void BreakVines(SpellEffIndex index)
    {
        auto* actor = GetCaster()->ToCreature();
        if (!actor || !IsQuestShredder(*actor))
            return;
        PreventHitDefaultEffect(index);
        auto* rider = actor->GetVehicleKit() ? actor->GetVehicleKit()->GetPassenger(0) : nullptr;
        auto* player = rider ? rider->ToPlayer() : nullptr;
        auto* barrier = GetHitGObj();
        if (!player || !barrier || barrier->GetEntry() != Vine || !Eligible(*player) || !Owns(*player, *actor) ||
            !Owns(*player, *barrier) || !actor->IsWithinDistInMap(barrier, 6.0f) || barrier->GetCustomData() == Cut)
            return;
        barrier->SetCustomData(Cut);
        barrier->SetGoState(GO_STATE_ACTIVE);
        barrier->EnableCollision(false);
        barrier->SetVisible(false);
        ObjectGuid const shredderGuid = actor->GetGUID();
        player->AddQuestDelayedEvent(QuestFor(*player), 1200, [player, shredderGuid]()
        {
            if (auto* vehicle = player->GetVehicleBase(); vehicle && vehicle->GetGUID() == shredderGuid)
                player->ExitVehicle();
        });
    }

    void DeferCredit(SpellEffIndex index)
    {
        if (IsQuestShredder(*GetCaster()))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_gorgrond_saberon_cut::BreakVines, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        OnEffectHitTarget += SpellEffectFn(spell_gorgrond_saberon_cut::DeferCredit, EFFECT_3, SPELL_EFFECT_KILL_CREDIT2);
    }
};
}

void AddSC_gorgrond_saberon_vines()
{
    using namespace GorgrondSaberon;
    new player_gorgrond_saberon_vines();
    RegisterGameObjectAI(go_gorgrond_saberon_vines);
    new vehicle_gorgrond_saberon_shredder();
    RegisterSpellScript(spell_gorgrond_saberon_shredder);
    RegisterSpellScript(spell_gorgrond_saberon_request_cut);
    RegisterSpellScript(spell_gorgrond_saberon_cut);
}

#endif
