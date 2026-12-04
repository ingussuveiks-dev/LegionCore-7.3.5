#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 EasternKingdoms = 0, TwilightHighlands = 4922, Menu = 12133;
constexpr uint32 AllianceRide = 27720, HordeRide = 28885, Goldmine = 46243, RidingGoldmine = 46472;
constexpr uint32 MineCart = 46485, RideEnd = 46459, SummonCart = 86625, RideCart = 86626, CartProperties = 827;
constexpr uint32 CartVisual = 87955;
constexpr uint64 GoldmineSpawn = 192003;
constexpr int8 PassengerSeat = 0, GuideSeat = 1;
constexpr int32 RideSelection = 1, CartLogout = 2;
Position const Boarding{-5274.83f, -4417.14f, 402.82f, 2.37365f};
Position const RailDestination{-5452.8f, -4491.2f, 353.918f};
Position const RailEnd{-5454.4f, -4493.07f, 354.671f};
Position const JumpLanding{-5439.0f, -4515.0f, 341.8f, 5.25f};

uint32 ActiveRide(Player& player)
{
    uint32 const quest = player.GetTeam() == ALLIANCE ? AllianceRide : HordeRide;
    if (!player.IsAlive() || !player.CanContact() || player.IsSpectator() || player.HasPendingTeleport() ||
        player.GetMapId() != EasternKingdoms || player.GetZoneId() != TwilightHighlands ||
        player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player.FindQuestSlot(quest) >= MAX_QUEST_LOG_SIZE)
        return 0;
    return quest;
}

struct npc_elementium_depths_goldmine : ScriptedAI
{
    explicit npc_elementium_depths_goldmine(Creature* guide) : ScriptedAI(guide) { }

    ObjectGuid GetGUID(int32 type) override { return type == RideSelection ? _selection : ObjectGuid::Empty; }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!player || menu != Menu || option != 0 || me->GetDBTableGUIDLow() != GoldmineSpawn || !ActiveRide(*player) ||
            player->GetVehicle() || !player->canSeeOrDetect(me) || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        _selection = player->GetGUID();
        player->CastSpell(player, SummonCart, true);
        _selection.Clear();
        player->PlayerTalkClass->SendCloseGossip();
    }

private:
    ObjectGuid _selection;
};

struct npc_elementium_depths_mine_cart : ScriptedAI
{
    explicit npc_elementium_depths_mine_cart(Creature* cart) : ScriptedAI(cart) { }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        auto cart = me->ToTempSummon();
        if (!cart || !occupant || occupant->GetGUID() != cart->GetSummonerGUID() || seat != PassengerSeat || apply || _stage == Finished)
            return;
        if (_stage == Jump)
            _stage = LandedPending;
        else
        {
            occupant->RemoveAurasDueToSpell(RideCart);
            _stage = Finished;
            me->DespawnOrUnsummon(2000ms);
        }
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (_stage == LandedPending)
            position.Relocate(JumpLanding);
    }

    void DoAction(int32 action) override
    {
        if (action == CartLogout && _stage != Finished)
            if (auto owner = GetOwner())
                Finish(*owner);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_stage == Finished)
            return;
        Player* owner = GetOwner();
        if (!owner || !ActiveRide(*owner) || me->IsQuestObjectExpired() || _time <= diff)
        {
            if (owner)
                Finish(*owner);
            else
                me->DespawnOrUnsummon();
            return;
        }
        _time -= diff;

        Vehicle* seats = me->GetVehicleKit();
        if (_stage == LandedPending)
        {
            if (owner->GetVehicle() || !owner->movespline->Finalized())
                return;
            uint32 const quest = ActiveRide(*owner);
            if (quest && owner->GetExactDist(&JumpLanding) <= 5.0f && owner->GetQuestObjectiveData(quest, RidingGoldmine) == 1)
                owner->KilledMonsterCredit(RideEnd);
            Finish(*owner);
            return;
        }

        auto guide = seats->GetPassenger(GuideSeat);
        if (seats->GetPassenger(PassengerSeat) != owner || !guide || !guide->IsAlive() || guide->GetEntry() != RidingGoldmine ||
            guide->GetQuestObjectScope().lock() != me->GetQuestObjectScope().lock())
        {
            if (_stage != BoardingCart || _time < 81000)
                Finish(*owner);
            return;
        }
        if (_stage == BoardingCart)
        {
            // Use the rider's navigation filter for the mine floor instead of
            // treating the cart as an ordinary walking creature.
            PathGenerator route(owner);
            route.SetPathLengthLimit(310.0f);
            if (!route.CalculatePath(Boarding, RailDestination) || !(route.GetPathType() & (PATHFIND_NORMAL | PATHFIND_INCOMPLETE)) || route.GetTotalLength() < 150.0f ||
                (route.GetActualEndPosition() - G3D::Vector3(RailEnd.GetPositionX(), RailEnd.GetPositionY(), RailEnd.GetPositionZ())).length() > 2.0f)
            {
                Finish(*owner);
                return;
            }
            Movement::MoveSplineInit movement(*me);
            movement.MovebyPath(route.GetPath());
            movement.SetVelocity(13.0f);
            if (!movement.Launch())
            {
                Finish(*owner);
                return;
            }
            _stage = Rolling;
            me->CastSpell(me, CartVisual, true);
            sCreatureTextMgr->SendChat(guide->ToCreature(), 0, owner->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            uint32 const quest = ActiveRide(*owner);
            if (quest && !owner->GetQuestObjectiveData(quest, RidingGoldmine))
                owner->KilledMonsterCredit(RidingGoldmine);
            return;
        }
        if (_stage == Rolling)
        {
            if (_line < 3 && me->GetPositionX() < -5327.0f - 43.0f * _line)
            {
                ++_line;
                sCreatureTextMgr->SendChat(guide->ToCreature(), _line, owner->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            }
            if (!me->movespline->Finalized())
                return;
            if (me->GetExactDist(&RailEnd) > 2.0f ||
                !me->IsWithinLOS(JumpLanding.GetPositionX(), JumpLanding.GetPositionY(), JumpLanding.GetPositionZ() + 1.1f))
            {
                Finish(*owner);
                return;
            }
            _stage = Jump;
            _jumpWindow = 3500;
            sCreatureTextMgr->SendChat(guide->ToCreature(), 4, owner->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            return;
        }
        if (_jumpWindow > diff)
        {
            _jumpWindow -= diff;
            return;
        }
        owner->ExitVehicle();
    }

private:
    enum Stage : uint8 { BoardingCart, Rolling, Jump, LandedPending, Finished };

    Player* GetOwner() const
    {
        auto cart = me->ToTempSummon();
        return cart ? ObjectAccessor::GetPlayer(*me, cart->GetSummonerGUID()) : nullptr;
    }

    void Finish(Player& owner)
    {
        _stage = Finished;
        if (owner.GetVehicleBase() == me)
            owner.ExitVehicle();
        owner.RemoveAurasDueToSpell(RideCart);
        me->DespawnOrUnsummon(300ms);
    }

    Stage _stage = BoardingCart;
    uint32 _time = 90000;
    uint32 _jumpWindow = 0;
    uint8 _line = 0;
};

class spell_elementium_depths_summon_cart : public SpellScript
{
    PrepareSpellScript(spell_elementium_depths_summon_cart);

    SpellCastResult CheckSelection()
    {
        auto player = GetCaster()->ToPlayer();
        if (!player || !ActiveRide(*player) || player->GetVehicle())
            return SPELL_FAILED_BAD_TARGETS;
        auto guide = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Goldmine, GoldmineSpawn));
        if (!guide || !guide->AI() || guide->AI()->GetGUID(RideSelection) != player->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& guid : *player->GetSummonList(MineCart))
            if (auto cart = player->GetMap()->GetCreature(guid); cart && !cart->IsQuestObjectExpired() && !cart->IsDespawn())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Board(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckSelection() != SPELL_CAST_OK)
            return;
        auto player = GetCaster()->ToPlayer();
        auto properties = sSummonPropertiesStore.LookupEntry(CartProperties);
        if (!properties)
            return;
        Map* map = player->GetMap();
        auto cart = std::make_unique<TempSummon>(properties, player, false);
        if (!cart->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), MineCart, 0,
                player->GetTeam(), Boarding.GetPositionX(), Boarding.GetPositionY(), Boarding.GetPositionZ(), Boarding.GetOrientation()) || !cart->GetVehicleKit())
            return;
        cart->SetHomePosition(Boarding);
        cart->SetPhaseId(player->GetPhases(), false);
        cart->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        player->BindQuestObject(ActiveRide(*player), cart.get());
        if (!cart->HasQuestObjectScope())
            return;
        cart->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonCart);
        cart->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        cart->SetReactState(REACT_PASSIVE);
        cart->setFaction(player->getFaction());
        cart->setActive(true);
        cart->InitStats(90000);
        cart->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(cart.get())))
            return;
        auto summoned = cart.release();
        summoned->InitSummon();
        player->CastCustomSpell(RideCart, SPELLVALUE_BASE_POINT0, PassengerSeat + 1, summoned, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_elementium_depths_summon_cart::CheckSelection);
        OnEffectHit += SpellEffectFn(spell_elementium_depths_summon_cart::Board, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class elementium_depths_cart_logout : public PlayerScript
{
public:
    elementium_depths_cart_logout() : PlayerScript("elementium_depths_cart_logout") { }

    void OnBeforeLogout(Player* passenger) override
    {
        Unit* base = passenger->GetVehicleBase();
        auto cart = base ? base->ToTempSummon() : nullptr;
        if (cart && cart->GetEntry() == MineCart && cart->GetSummonerGUID() == passenger->GetGUID() &&
            cart->HasQuestObjectScope() && cart->AI())
            cart->AI()->DoAction(CartLogout);
    }
};
}

void AddSC_elementium_depths_goldmine()
{
    RegisterCreatureAI(npc_elementium_depths_goldmine);
    RegisterCreatureAI(npc_elementium_depths_mine_cart);
    RegisterSpellScript(spell_elementium_depths_summon_cart);
    new elementium_depths_cart_logout();
}
