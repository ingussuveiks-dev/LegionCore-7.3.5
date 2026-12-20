#include "Creature.h"
#include "GossipDef.h"
#include "Log.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 LostIsles = 648, WildMineCartRide = 25184, CartCredit = 39335;
constexpr uint32 QuestCart = 39341, RideCart = 39329, QuestCartSpawn = 242666;
constexpr uint32 StartRide = 73759, SummonCart = 73746, BoardCart = 73747, FinishRide = 73755, RideCleanup = 73766;
constexpr uint32 CartVisual = 88223, CartProperties = 827, RideVehicle = 1193;
constexpr uint32 RideLifetime = 45000, BoardingTime = 5000;
constexpr uint32 RetrySender = 1, RetryAction = 1;
constexpr int8 PassengerSeat = 0;

Position const Boarding{2058.64f, 1841.99f, 139.985f, 0.314159f};
Position const Landing{2359.14f, 1930.90f, 24.06f, 0.32f};

// Reconstructed from the 7.3.5 Top, Bottom and Straight rail collision meshes.
// At the gap, the spline follows the observed jump between the two track sections.
G3D::Vector3 const Rail[] = {
    {2058.64f, 1841.99f, 140.20f}, {2065.0f, 1843.99f, 139.06f}, {2075.0f, 1846.95f, 138.27f},
    {2085.0f, 1849.91f, 136.26f}, {2095.0f, 1852.87f, 132.54f}, {2105.0f, 1855.83f, 129.54f},
    {2115.0f, 1858.79f, 127.24f}, {2125.0f, 1861.75f, 126.73f}, {2135.0f, 1864.71f, 126.93f},
    {2145.0f, 1867.67f, 127.16f}, {2150.0f, 1869.15f, 128.00f}, {2160.0f, 1872.11f, 125.10f},
    {2170.0f, 1875.07f, 118.25f}, {2180.0f, 1878.03f, 107.49f}, {2190.0f, 1880.99f, 96.11f},
    {2200.0f, 1883.95f, 85.23f}, {2210.0f, 1886.91f, 74.10f}, {2220.0f, 1889.87f, 67.56f},
    {2230.0f, 1892.83f, 62.61f}, {2240.0f, 1895.79f, 58.66f}, {2250.0f, 1898.75f, 54.40f},
    {2260.0f, 1901.71f, 48.91f}, {2270.0f, 1904.67f, 43.24f}, {2280.0f, 1907.63f, 38.29f},
    {2290.0f, 1910.59f, 35.49f}, {2300.0f, 1913.55f, 33.88f}, {2310.0f, 1916.51f, 32.15f},
    {2320.0f, 1919.47f, 30.57f}, {2330.0f, 1922.43f, 28.97f}, {2340.0f, 1925.39f, 27.40f},
    {2350.0f, 1928.35f, 25.93f}, {2359.14f, 1930.90f, 24.30f}
};

bool NeedsRide(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.GetMapId() == LostIsles && player.GetQuestStatus(WildMineCartRide) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(WildMineCartRide) < MAX_QUEST_LOG_SIZE;
}

bool CanBoard(Player& player, Creature const& offer)
{
    return NeedsRide(player) && !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        offer.GetEntry() == QuestCart && offer.GetDBTableGUIDLow() == QuestCartSpawn && offer.IsAlive() &&
        player.IsWithinDistInMap(&offer, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&offer) && player.canSeeOrDetect(&offer);
}

void ReturnToBoarding(Player& player)
{
    if (player.IsAlive() && player.GetMapId() == LostIsles && !player.GetVehicle() && !player.HasPendingTeleport())
        player.NearTeleportTo(Boarding);
}

struct MineCartOfferAI : ScriptedAI
{
    explicit MineCartOfferAI(Creature* creature) : ScriptedAI(creature) { }

    bool IsStarting(Player& player) const { return _starting == player.GetGUID() && CanBoard(player, *me); }

    void Start(Player& player)
    {
        if (!CanBoard(player, *me) || !_starting.IsEmpty())
            return;
        _starting = player.GetGUID();
        me->CastSpell(&player, StartRide, true);
        _starting.Clear();
    }

private:
    ObjectGuid _starting;
};

class npc_lost_isles_mine_cart_offer : public CreatureScript
{
public:
    npc_lost_isles_mine_cart_offer() : CreatureScript("npc_lost_isles_mine_cart_offer") { }

    CreatureAI* GetAI(Creature* creature) const override { return new MineCartOfferAI(creature); }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() != WildMineCartRide)
            return false;
        if (auto* ai = CAST_AI(MineCartOfferAI, creature->AI()))
            ai->Start(*player);
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanBoard(*player, *creature))
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(0, GossipOptionNpc::None, "Ride the mine cart.", RetrySender, RetryAction, "", 0);
        player->PlayerTalkClass->SendGossipMenu(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != RetrySender || action != RetryAction || !CanBoard(*player, *creature))
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        if (auto* ai = CAST_AI(MineCartOfferAI, creature->AI()))
            ai->Start(*player);
        return true;
    }
};

struct npc_lost_isles_mine_cart : ScriptedAI
{
    explicit npc_lost_isles_mine_cart(Creature* creature) : ScriptedAI(creature) { }

    bool CanCredit(Player const& passenger) const
    {
        auto* cart = me->ToTempSummon();
        auto* vehicle = me->GetVehicleKit();
        return _stage == Stage::Arrived && cart && cart->GetSummonerGUID() == passenger.GetGUID() &&
            me->HasQuestObjectScope() && !me->IsQuestObjectExpired() && me->GetExactDist(&Landing) < 3.0f &&
            passenger.IsAlive() && passenger.GetVehicleBase() == me && vehicle && vehicle->GetPassenger(PassengerSeat) == &passenger;
    }

    void Finish(Player& passenger, bool arrived)
    {
        _stage = Stage::Finished;
        _arrived = arrived;
        if (passenger.GetVehicleBase() == me)
            passenger.ExitVehicle();
        passenger.RemoveAurasDueToSpell(RideCleanup, passenger.GetGUID());
        if (!arrived)
            ReturnToBoarding(passenger);
        me->DespawnOrUnsummon(300ms);
    }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        auto* cart = me->ToTempSummon();
        auto* passenger = occupant ? occupant->ToPlayer() : nullptr;
        if (apply || !cart || !passenger || seat != PassengerSeat || cart->GetSummonerGUID() != passenger->GetGUID() ||
            _stage == Stage::Finished)
            return;

        // Scope cancellation also comes through native vehicle removal. Wait until exit has cleared the mover.
        _stage = Stage::Finished;
        passenger->AddDelayedEvent(1, [passenger, exit = me->GetPosition()]
        {
            if (passenger->GetExactDist(&exit) < 20.0f)
                ReturnToBoarding(*passenger);
        });
        if (!me->IsDespawn())
            me->DespawnOrUnsummon(300ms);
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (_arrived)
            position.Relocate(Landing);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        auto* cart = me->ToTempSummon();
        if (!cart || _stage == Stage::Finished || !me->HasQuestObjectScope())
            return;
        auto* passenger = ObjectAccessor::GetPlayer(*me, cart->GetSummonerGUID());
        if (!passenger)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!NeedsRide(*passenger) || me->IsQuestObjectExpired() || _time <= diff)
        {
            Finish(*passenger, false);
            return;
        }
        _time -= diff;

        auto* vehicle = me->GetVehicleKit();
        if (passenger->GetVehicleBase() != me || !vehicle || vehicle->GetPassenger(PassengerSeat) != passenger)
        {
            if (_stage != Stage::Boarding || _time <= RideLifetime - BoardingTime)
                Finish(*passenger, false);
            return;
        }
        if (_stage == Stage::Boarding)
        {
            Movement::MoveSplineInit movement(*me);
            movement.MovebyPath(Movement::PointsArray(std::begin(Rail), std::end(Rail)));
            movement.SetVelocity(20.0f);
            movement.SetSmooth();
            movement.SetUncompressed();
            if (!movement.Launch())
            {
                Finish(*passenger, false);
                return;
            }
            _stage = Stage::Rolling;
            me->CastSpell(me, CartVisual, true);
            return;
        }
        if (_stage != Stage::Rolling || !me->movespline->Finalized())
            return;
        if (me->GetExactDist(&Landing) < 3.0f)
        {
            _stage = Stage::Arrived;
            me->CastSpell(passenger, FinishRide, true);
        }
        if (_stage != Stage::Finished)
            Finish(*passenger, false);
    }

private:
    enum class Stage : uint8 { Boarding, Rolling, Arrived, Finished };
    Stage _stage = Stage::Boarding;
    uint32 _time = RideLifetime;
    bool _arrived = false;
};

class spell_lost_isles_summon_mine_cart : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_summon_mine_cart);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({StartRide, BoardCart, CartVisual}) && sSummonPropertiesStore.LookupEntry(CartProperties) &&
            sVehicleStore.LookupEntry(RideVehicle);
    }

    SpellCastResult CheckSelection()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || player->GetMapId() != LostIsles)
            return SPELL_FAILED_BAD_TARGETS;
        auto* offer = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(LostIsles, QuestCart, QuestCartSpawn));
        auto* ai = offer && offer->AI() ? CAST_AI(MineCartOfferAI, offer->AI()) : nullptr;
        if (!ai || !ai->IsStarting(*player))
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& guid : *player->GetSummonList(RideCart))
            if (auto* cart = player->GetMap()->GetCreature(guid); cart && !cart->IsQuestObjectExpired() && !cart->IsDespawn())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Summon(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckSelection() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        auto const* properties = sSummonPropertiesStore.LookupEntry(CartProperties);
        if (!properties)
            return;
        Map* map = player->GetMap();
        auto cart = std::make_unique<TempSummon>(properties, player, false);
        if (!cart->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), RideCart, RideVehicle,
                player->GetTeam(), Boarding.GetPositionX(), Boarding.GetPositionY(), Boarding.GetPositionZ(), Boarding.GetOrientation()) || !cart->GetVehicleKit())
        {
            TC_LOG_ERROR("scripts", "Wild Mine Cart Ride: native cart %u could not be created with vehicle %u", RideCart, RideVehicle);
            return;
        }
        cart->SetHomePosition(Boarding);
        cart->SetPhaseId(player->GetPhases(), false);
        cart->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        player->BindQuestObject(WildMineCartRide, cart.get());
        if (!cart->HasQuestObjectScope())
            return;
        cart->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonCart);
        cart->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_REMOVE_CLIENT_CONTROL);
        cart->SetReactState(REACT_PASSIVE);
        cart->setFaction(player->getFaction());
        cart->setActive(true);
        cart->InitStats(RideLifetime);
        cart->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(cart.get())))
        {
            TC_LOG_ERROR("scripts", "Wild Mine Cart Ride: native cart %u could not enter map %u", RideCart, LostIsles);
            return;
        }
        auto* summoned = cart.release();
        summoned->InitSummon();
        player->CastCustomSpell(BoardCart, SPELLVALUE_BASE_POINT0, PassengerSeat + 1, summoned, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_summon_mine_cart::CheckSelection);
        OnEffectHit += SpellEffectFn(spell_lost_isles_summon_mine_cart::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_lost_isles_mine_cart_exit : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_mine_cart_exit);

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({RideCleanup}); }

    npc_lost_isles_mine_cart* GetCart() const
    {
        auto* cart = GetCaster()->ToCreature();
        return cart && cart->GetEntry() == RideCart && cart->AI() ? CAST_AI(npc_lost_isles_mine_cart, cart->AI()) : nullptr;
    }

    SpellCastResult CheckPassenger()
    {
        auto* target = GetExplTargetUnit();
        auto* passenger = target ? target->ToPlayer() : nullptr;
        auto* cart = GetCart();
        return passenger && cart && NeedsRide(*passenger) && cart->CanCredit(*passenger) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void GuardCredit(SpellEffIndex effect)
    {
        auto* hit = GetHitUnit();
        auto* passenger = hit ? hit->ToPlayer() : nullptr;
        auto* cart = GetCart();
        if (!passenger || !cart || !cart->CanCredit(*passenger))
            PreventHitDefaultEffect(effect);
    }

    void Dismount()
    {
        auto* hit = GetHitUnit();
        auto* passenger = hit ? hit->ToPlayer() : nullptr;
        auto* cart = GetCart();
        if (passenger && cart && cart->CanCredit(*passenger) && passenger->GetQuestObjectiveData(WildMineCartRide, CartCredit) == 1)
            cart->Finish(*passenger, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lost_isles_mine_cart_exit::CheckPassenger);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_mine_cart_exit::GuardCredit, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_mine_cart_exit::GuardCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_mine_cart_exit::GuardCredit, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
        AfterHit += SpellHitFn(spell_lost_isles_mine_cart_exit::Dismount);
    }
};

class lost_isles_mine_cart_logout : public PlayerScript
{
public:
    lost_isles_mine_cart_logout() : PlayerScript("lost_isles_mine_cart_logout") { }

    void OnBeforeLogout(Player* passenger) override
    {
        auto* base = passenger->GetVehicleBase();
        auto* cart = base ? base->ToTempSummon() : nullptr;
        if (cart && cart->GetEntry() == RideCart && cart->GetSummonerGUID() == passenger->GetGUID() && cart->HasQuestObjectScope())
            if (auto* ai = CAST_AI(npc_lost_isles_mine_cart, cart->AI()))
                ai->Finish(*passenger, false);
    }
};
}

void AddSC_lost_isles_mine_cart()
{
    new npc_lost_isles_mine_cart_offer();
    RegisterCreatureAI(npc_lost_isles_mine_cart);
    RegisterSpellScript(spell_lost_isles_summon_mine_cart);
    RegisterSpellScript(spell_lost_isles_mine_cart_exit);
    new lost_isles_mine_cart_logout();
}
