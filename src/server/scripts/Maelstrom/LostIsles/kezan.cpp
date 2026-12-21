/*
Phases:
start q14113/14153 spell phase(59073) phase 2.
start q14115 spell phase(59074) phase 4.
start q14116 spell - 59087 phase 8
 */

#include "ScriptPCH.h"
#include "ScriptedEscortAI.h"
#include "SpellMgr.h"
#include "Player.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "KezanBankHeist.h"
#include "KezanFootbomb.h"
#include "KezanInsurance.h"
#include "KezanLifeSavings.h"
#include "KezanRobbingHoods.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "Vehicle.h"
#include "QuestData.h"

enum Kezan_quests
{
    QUEST_ROLLING_WITH_MY_HOMIES       = 14071,  //Rolling with my Homies
    QUEST_GOOD_HELP_IS_HARD_TO_FIND    = 14069,
    QUEST_NECESSARY_ROUGHNESS          = 24502,
    QUEST_LIBERATE_KAJAMITE            = 14124,
    QUEST_ROBBING_HOODS                = KezanRobbingHoods::Quest,
};

// npc_deffiant_troll
enum NPC_DeffiantTroll
{
    DEFFIANT_KILL_CREDIT               = 34830,
    SPELL_LIGHTNING_VISUAL             = 66306,
    GO_DEPOSIT                         = 195489,
};

enum TrollSpell
{
    SPELL_NOT_WORK = 45111,
    SPELL_SLEEP    = 62248,
};

enum DefiantSay
{
    SAY_WORK_1 = 0,
    SAY_WORK_2,
    SAY_WORK_3,
    SAY_WORK_4,
    SAY_WORK_5,
    SAY_WORK_6,
    SAY_WORK_7,
    SAY_WORK_8
};

#define WORK_TIMER 20000

class npc_defiant_troll : public CreatureScript
{
    public:
    npc_defiant_troll() : CreatureScript("npc_deffiant_troll") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_defiant_trollAI(creature);
    }

    struct npc_defiant_trollAI : public ScriptedAI
    {
        npc_defiant_trollAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 workTimer;
        bool work;

        void Reset () override
        {
            workTimer = 0;
            SetNotWork();
        }

        void SetNotWork()
        {
            work = false;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_15 | UNIT_FLAG_NOT_SELECTABLE);
            me->CastSpell(me, SPELL_NOT_WORK, true);
            SetEquipmentSlots(false, 0);
            switch(urand(0, 2))
            {
                case 0:
                    me->CastSpell(me, SPELL_SLEEP, true);
                    break;
                case 1:
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 412);
                    break;
                default:
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 10);
                    break;
            }
        }

        void JustReachedHome() override
        {
            SetNotWork();
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_LIGHTNING_VISUAL && caster->GetTypeId() == TYPEID_PLAYER
                && caster->ToPlayer()->GetQuestStatus(QUEST_GOOD_HELP_IS_HARD_TO_FIND) == QUEST_STATUS_INCOMPLETE && work == false)
            {
                caster->ToPlayer()->KilledMonsterCredit(DEFFIANT_KILL_CREDIT, me->GetGUID());
                sCreatureTextMgr->SendChat(me, urand(0, 7), caster->GetGUID());
                me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
                me->RemoveAllAuras();
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_15 | UNIT_FLAG_NOT_SELECTABLE);
                if (GameObject* Deposit = me->FindNearestGameObject(GO_DEPOSIT, 20))
                    me->GetMotionMaster()->MovePoint(1, Deposit->GetPositionX()-1, Deposit->GetPositionY(), Deposit->GetPositionZ());

                work = true;
                workTimer = WORK_TIMER;

                // set working animation
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 467);
                SetEquipmentSlots(false, urand(0, 1) == 0 ? 2202 : 2704);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            //If work send working animation
            if (work)
            {
                if (workTimer)
                {
                    if (workTimer > diff)
                        workTimer -= diff;
                    else
                    {
                        workTimer = 0;
                        me->GetMotionMaster()->MoveTargetedHome();
                    }
                }
                return;
            }

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};


enum Rod_Enum
{
    RADIO_MUSIC                     = 23406,
    GOBLIN_ZONE_MUSIC               = 15962,

    NPC_HIRED_LOOTER                = KezanRobbingHoods::Looter,
    ITEM_STOLEN_LOOT                = KezanRobbingHoods::Item,
    SPELL_ADD_STOLEN_ITEM           = KezanRobbingHoods::TransferLoot,
    SPELL_HIRED_LOOTER_DEATH        = 3240,

    SPELL_RADIO                     = 66299,
    SPELL_STOP_RADIO                = 90247,
    SPELL_KNOCKBACK                 = 66301,

    SPELL_KEY_HOT_ROD               = 91551,  // area spell
    SPELL_EXIT_HOT_ROD              = 66611,

    SPELL_RESUMMON_IZZY             = 66646,
    SPELL_RESUMMON_ACE              = 66644,
    SPELL_RESUMMON_GOBER            = 66645,

    EVENT_KNOCK_BACK                = 1,
};

int QuestTemplateData [4][4] = {
    //entry     visibility   resumon seatID
    {0, 0, 0},
    {34959, INVISIBILITY_UNK9, 66646, 3},   // IZZY
    {34957, INVISIBILITY_UNK7, 66644, 1},   // ACE
    {34958, INVISIBILITY_UNK8, 66645, 2}    // GOBER
};

// Hot Rod
class npc_hot_rod : public CreatureScript
{
    public:
        npc_hot_rod() : CreatureScript("npc_hot_rod") { }

    struct npc_hot_rodAI : public ScriptedAI
    {
        npc_hot_rodAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override
        { 
            events.Reset();
            events.ScheduleEvent(EVENT_KNOCK_BACK, 500);
        }

        EventMap events;

        void SpellHitTarget(Unit* target, SpellInfo const* spell) override
        {
            if (spell->Id != SPELL_KNOCKBACK)
                return;

            if(target->GetEntry() == NPC_HIRED_LOOTER)
            {
                if(!me->GetVehicleKit())
                    return;

                Unit* passanger = me->GetVehicleKit()->GetPassenger(0);
                if (!passanger)
                    return;

                Player* player = passanger->ToPlayer();
                if (!player)
                    return;

                if (player->GetQuestStatus(QUEST_ROBBING_HOODS) != QUEST_STATUS_INCOMPLETE)
                    return;

                player->AddItem(ITEM_STOLEN_LOOT, 1);
                //target->CastSpell(player, SPELL_ADD_STOLEN_ITEM, true);
                target->CastSpell(target, SPELL_HIRED_LOOTER_DEATH, false);
                
            }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    // emotes only when in vehicle.
                    case EVENT_KNOCK_BACK:
                        DoCast(me, SPELL_KNOCKBACK);
                        events.ScheduleEvent(EVENT_KNOCK_BACK, 500);
                        break;
                }
            }
        }
        void OnCharmed(bool apply) override
        {
            //AI should work all time. in original mode id't disabled
        }

        void SetVisibilityDetect(Unit* target, InvisibilityType type, bool apply)
        {
            if (apply)
                target->m_invisibilityDetect.AddFlag(type);
            else
                target->m_invisibilityDetect.DelFlag(type);
            target->m_invisibilityDetect.AddValue(type, apply ? 1 : -1);
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (Player* player = who->ToPlayer())
            {
                Quest const* qInfo = sQuestDataStore->GetQuestTemplate(QUEST_ROLLING_WITH_MY_HOMIES);
                ASSERT(qInfo);

                // Enable radio. As our veh not yet has passanger we do it a little hacky.
                if (apply)
                {
                    // enable radio
                    player->PlayDistanceSound(RADIO_MUSIC, player);

                    // update visibility for QUEST_ROLLING_WITH_MY_HOMIES
                    QuestStatusData* status = player->getQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES);
                    if (status)
                    //if (itr->second.Status == QUEST_STATUS_INCOMPLETE)
                    {
                        std::list<Creature*> Minions;
                        for(int j = 1; j < 4; ++j)
                        {
                            //if we not complite we should add visibility state for finding them
                            if (!player->GetQuestObjectiveData(qInfo, j))
                            {
                                SetVisibilityDetect(player, (InvisibilityType)QuestTemplateData[j][1], true);
                                SetVisibilityDetect(me, (InvisibilityType)QuestTemplateData[j][1], true);
                            }else
                            {
                                //TMP.
                                //Minions.clear();
                                //player->GetAllMinionsByEntry(Minions, QuestTemplateData[j][0]);
                                //if(Minions.empty())
                                //    player->CastSpell(player, QuestTemplateData[j][2], true);
                                //else
                                //{
                                //    if(Creature* guard = *Minions.begin())
                                //    {
                                //        if(me->GetVehicleKit()->HasEmptySeat(QuestTemplateData[j][3]))
                                //            guard->EnterVehicle(me, QuestTemplateData[j][3]);
                                //    }
                                //}
                            }
                        }
                    }
                }else
                {
                    //remove radio music
                    DoCast(who, SPELL_STOP_RADIO);

                    //remove visibility for QUEST_ROLLING_WITH_MY_HOMIES
                    for(int32 i = INVISIBILITY_UNK7; i < INVISIBILITY_UNK10; ++i)
                        SetVisibilityDetect(player, InvisibilityType(i), false);

                    //check for resumon guards
                    QuestStatusData* status = player->getQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES);
                    if (status)
                    //if (itr->second.Status == QUEST_STATUS_INCOMPLETE)
                    {
                        for(int j = 1; j < 4; ++j)
                        {
                            //if we not complite we should add visibility state for finding them
                            if (player->GetQuestObjectiveData(qInfo, j))
                            {
                                //player->RemoveAllMinionsByFilter(QuestTemplateData[j][0]);
                                //TMP. In some cases call crash http://pastebin.com/vcnGS701
                                //player->CastSpell(player, QuestTemplateData[j][2], true);
                            }
                        }
                    }
                }

            }else if (!apply)
            {
                //remove all passangers
                who->ToCreature()->DespawnOrUnsummon();
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_hot_rodAI(creature);
    }
};

enum Friends
{
    NPC_IZZY        = 34890,
    NPC_ACE         = 34892,
    NPC_GOBER       = 34954,

    SPELL_SUMMON_IZZY               = 66600, // q.14071 sum.34959 orig.34890
    SPELL_SUMMON_ACE                = 66597, // q.14071 sum.34957 orig.34892
    SPELL_SUMMON_GOBER              = 66599, // q.14071 sum.34958 orig.34954

    //by 46598 they sit to veh
};

namespace
{
constexpr uint32 HotRod = KezanRobbingHoods::HotRod;
constexpr uint32 HotRodKeys = 46856;
constexpr uint32 SummonHotRod = KezanRobbingHoods::SummonVehicle;
constexpr uint32 HotRodKeysCredit = 48323;
constexpr float HotRodLooterContact = 3.5f;
constexpr uint32 HotRodContactInterval = 100;

struct HomiePickup
{
    uint32 Friend;
    uint32 Spawn;
    uint32 Passenger;
    uint32 PickupSpell;
    uint32 ResummonSpell;
    InvisibilityType Detection;
    int8 Seat;
};

constexpr HomiePickup Homies[] =
{
    {NPC_ACE, 240082, 34957, SPELL_SUMMON_ACE, SPELL_RESUMMON_ACE, INVISIBILITY_UNK7, 1},
    {NPC_GOBER, 240081, 34958, SPELL_SUMMON_GOBER, SPELL_RESUMMON_GOBER, INVISIBILITY_UNK8, 2},
    {NPC_IZZY, 240080, 34959, SPELL_SUMMON_IZZY, SPELL_RESUMMON_IZZY, INVISIBILITY_UNK9, 3}
};

HomiePickup const* FindHomie(uint32 entry)
{
    for (HomiePickup const& homie : Homies)
        if (entry == homie.Friend || entry == homie.Passenger)
            return &homie;
    return nullptr;
}

Player* HotRodDriver(Unit* vehicle)
{
    Creature* rod = vehicle ? vehicle->ToCreature() : nullptr;
    TempSummon* summoned = rod ? rod->ToTempSummon() : nullptr;
    if (!summoned || summoned->GetEntry() != HotRod || summoned->GetMapId() != 648 ||
        summoned->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonHotRod || !summoned->GetVehicleKit())
        return nullptr;
    Unit* owner = summoned->GetSummoner();
    return owner && owner->IsAlive() && summoned->GetVehicleKit()->GetPassenger(0) == owner ? owner->ToPlayer() : nullptr;
}

void ChangeHomieDetection(Unit& detector, InvisibilityType type, bool apply)
{
    if (apply)
        detector.m_invisibilityDetect.AddFlag(type);
    detector.m_invisibilityDetect.AddValue(type, apply ? 1 : -1);
    if (!apply && detector.m_invisibilityDetect.GetValue(type) <= 0)
        detector.m_invisibilityDetect.DelFlag(type);
}

struct npc_kezan_hot_rod : SmartAI
{
    explicit npc_kezan_hot_rod(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        SmartAI::IsSummonedBy(summoner);
        if (Player* owner = summoner->ToPlayer(); owner && owner->HasItemCount(HotRodKeys, 1, false) &&
            owner->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES) == QUEST_STATUS_INCOMPLETE)
            _attempt = owner->GetQuestCancellationReceipt(QUEST_ROLLING_WITH_MY_HOMIES);
    }

    bool HasAcceptedRide(Player& driver) const
    {
        return _attempt && !_attempt->load(std::memory_order_acquire) &&
            driver.GetQuestCancellationReceipt(QUEST_ROLLING_WITH_MY_HOMIES) == _attempt &&
            driver.GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES) == QUEST_STATUS_INCOMPLETE;
    }

    void RequestCrew(Player& driver, HomiePickup const& homie, bool firstPickup)
    {
        if (_requestedCrew || !me->GetVehicleKit()->HasEmptySeat(homie.Seat))
            return;
        if (firstPickup)
            if (Creature* pending = me->GetMap()->GetCreature(_pickupPassengers[homie.Seat - 1]);
                pending && pending->IsAlive() && !pending->IsDespawn())
                return;
        _requestedCrew = homie.Passenger;
        _requestIsPickup = firstPickup;
        driver.CastSpell(&driver, firstPickup ? homie.PickupSpell : homie.ResummonSpell, true);
        _requestedCrew = 0;
        _requestIsPickup = false;
    }

    bool AdmitCrew(Player& driver, Creature& crew, HomiePickup const& homie)
    {
        if (!me->GetVehicleKit()->HasEmptySeat(homie.Seat))
            return false;
        if (_requestedCrew == homie.Passenger && _requestIsPickup && HasAcceptedRide(driver))
        {
            _pickupPassengers[homie.Seat - 1] = crew.GetGUID();
            return true;
        }
        return CanBoardCrew(driver, crew, homie);
    }

    bool CanBoardCrew(Player& driver, Creature& crew, HomiePickup const& homie) const
    {
        return (HasAcceptedRide(driver) && _pickupPassengers[homie.Seat - 1] == crew.GetGUID()) ||
            driver.GetQuestRewardStatus(QUEST_ROLLING_WITH_MY_HOMIES) ||
            driver.GetQuestObjectiveData(QUEST_ROLLING_WITH_MY_HOMIES, homie.Passenger) > 0;
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        SmartAI::PassengerBoarded(passenger, seat, apply);
        if (!apply)
        {
            if (seat == 0)
                if (Player* driver = passenger->ToPlayer(); driver && driver->GetGUID() == _driver)
                    RemoveDetection(*driver);
            return;
        }
        Player* driver = HotRodDriver(me);
        if (!driver)
            return;

        if (seat == 0 && passenger == driver)
        {
            _driver = driver->GetGUID();
            bool const accepted = HasAcceptedRide(*driver);
            bool const rewarded = driver->GetQuestRewardStatus(QUEST_ROLLING_WITH_MY_HOMIES);
            if (accepted)
                driver->KilledMonsterCredit(HotRodKeysCredit, ObjectGuid::Empty);
            for (HomiePickup const& homie : Homies)
            {
                if (rewarded || driver->GetQuestObjectiveData(QUEST_ROLLING_WITH_MY_HOMIES, homie.Passenger))
                    RequestCrew(*driver, homie, false);
                else if (accepted)
                    SetDetection(*driver, homie, true);
            }
            return;
        }
        if (!HasAcceptedRide(*driver))
            return;
        HomiePickup const* homie = FindHomie(passenger->GetEntry());
        Creature* crew = passenger->ToCreature();
        TempSummon* summoned = crew ? crew->ToTempSummon() : nullptr;
        if (!homie || !summoned || homie->Passenger != summoned->GetEntry() || homie->Seat != seat ||
            summoned->GetSummonerGUID() != driver->GetGUID() || _pickupPassengers[seat - 1] != summoned->GetGUID())
            return;

        _pickupPassengers[seat - 1].Clear();
        SetDetection(*driver, *homie, false);
        driver->KilledMonsterCredit(homie->Passenger, ObjectGuid::Empty);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt && _attempt->load(std::memory_order_acquire) && !_driver.IsEmpty())
            if (Player* driver = HotRodDriver(me); driver && driver->GetGUID() == _driver)
                RemoveDetection(*driver);
        SmartAI::UpdateAI(diff);

        if (_contactTimer > diff)
        {
            _contactTimer -= diff;
            return;
        }

        _contactTimer = HotRodContactInterval;
        if (GetRobbingHoodsDriver())
        {
            std::list<Creature*> looters;
            me->GetCreatureListWithEntryInGrid(looters, NPC_HIRED_LOOTER, HotRodLooterContact);
            if (std::any_of(looters.begin(), looters.end(), [this](Creature const* looter)
                { return IsRobbingHoodsTarget(looter); }))
                me->CastSpell(me, SPELL_KNOCKBACK, true);
        }
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        SmartAI::SpellHitTarget(target, spell);
        if (spell->Id != SPELL_KNOCKBACK || target->GetEntry() != NPC_HIRED_LOOTER)
            return;

        Player* driver = GetRobbingHoodsDriver();
        Creature* looter = target->ToCreature();
        if (!driver || !IsRobbingHoodsTarget(looter))
            return;

        ItemPosCountVec destinations;
        if (driver->CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, ITEM_STOLEN_LOOT, 1) != EQUIP_ERR_OK)
            return;

        // A self-inflicted death leaves no combat tap or duplicate quest loot for this collision.
        looter->CastSpell(looter, SPELL_HIRED_LOOTER_DEATH, true);
        if (!looter->isDead())
            return;

        _contactTarget = looter->GetGUID();
        looter->CastSpell(driver, SPELL_ADD_STOLEN_ITEM, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DONT_REPORT_CAST_ERROR));
        _contactTarget.Clear();
    }

    ObjectGuid GetGUID(int32 id) override
    {
        if (id == KezanRobbingHoods::ContactTarget)
            return _contactTarget;

        return SmartAI::GetGUID(id);
    }

private:
    bool IsRobbingHoodsTarget(Creature const* looter) const
    {
        return looter && looter->IsAlive() && looter->IsInWorld() && !looter->IsDespawn() &&
            looter->GetDBTableGUIDLow() && !looter->hasLootRecipient() && me->IsInMap(looter) &&
            me->InSamePhase(looter) && me->GetExactDist(looter) <= HotRodLooterContact &&
            me->isInFront(looter) && me->IsWithinLOSInMap(looter);
    }

    Player* GetRobbingHoodsDriver() const
    {
        Player* driver = HotRodDriver(me);
        return driver && me->isMoving() && !driver->HasPendingTeleport() && !driver->IsSpectator() &&
            driver->GetQuestStatus(QUEST_ROBBING_HOODS) == QUEST_STATUS_INCOMPLETE &&
            !driver->HasItemCount(ITEM_STOLEN_LOOT, 12) ? driver : nullptr;
    }

    void SetDetection(Player& driver, HomiePickup const& homie, bool apply)
    {
        bool& added = _detected[homie.Seat - 1];
        if (added == apply)
            return;
        ChangeHomieDetection(driver, homie.Detection, apply);
        ChangeHomieDetection(*me, homie.Detection, apply);
        added = apply;
    }

    void RemoveDetection(Player& driver)
    {
        for (HomiePickup const& homie : Homies)
            SetDetection(driver, homie, false);
        for (ObjectGuid& pending : _pickupPassengers)
            pending.Clear();
        _driver.Clear();
    }

    ObjectGuid _driver;
    ObjectGuid _contactTarget;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    std::array<bool, 3> _detected{};
    std::array<ObjectGuid, 3> _pickupPassengers{};
    uint32 _requestedCrew = 0;
    uint32 _contactTimer = 0;
    bool _requestIsPickup = false;
};

class spell_kezan_stolen_loot : public SpellScript
{
    PrepareSpellScript(spell_kezan_stolen_loot);

    SpellCastResult CheckLootTransfer()
    {
        auto* target = GetExplTargetUnit();
        auto* driver = target ? target->ToPlayer() : nullptr;
        if (!driver || !KezanRobbingHoods::CanDeliverStolenLoot(GetCaster(), driver))
            return SPELL_FAILED_BAD_TARGETS;

        _driver = driver->GetGUID();
        _attempt = driver->GetQuestCancellationReceipt(KezanRobbingHoods::Quest);
        return _attempt ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void DeliverLoot(SpellEffIndex index)
    {
        using namespace KezanRobbingHoods;
        auto* driver = GetHitPlayer();
        // The native item spell can arrive after the driver's accepted quest has been removed.
        if (!driver || driver->GetGUID() != _driver || !driver->IsAlive() || driver->IsSpectator() ||
            driver->GetMapId() != MapId || driver->HasPendingTeleport() ||
            driver->GetQuestStatus(KezanRobbingHoods::Quest) != QUEST_STATUS_INCOMPLETE ||
            !_attempt || _attempt->load(std::memory_order_acquire) || driver->GetQuestCancellationReceipt(KezanRobbingHoods::Quest) != _attempt ||
            driver->HasItemCount(KezanRobbingHoods::Item, 12))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kezan_stolen_loot::CheckLootTransfer);
        OnEffectHitTarget += SpellEffectFn(spell_kezan_stolen_loot::DeliverLoot, EFFECT_0, SPELL_EFFECT_CREATE_ITEM);
    }

    ObjectGuid _driver;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

class npc_roling_friends : public CreatureScript
{
    public:
        npc_roling_friends() : CreatureScript("npc_roling_friends") { }

    struct npc_roling_friendsAI : public ScriptedAI
    {
        npc_roling_friendsAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}

        void MoveInLineOfSight(Unit* who) override
        {
            HomiePickup const* homie = FindHomie(me->GetEntry());
            if (!homie || homie->Spawn != me->GetDBTableGUIDLow() || !me->IsWithinDistInMap(who, 10.0f) ||
                !me->InSamePhase(who) || !me->IsWithinLOSInMap(who))
                return;

            Player* driver = HotRodDriver(who);
            auto controller = driver ? CAST_AI(npc_kezan_hot_rod, who->ToCreature()->AI()) : nullptr;
            if (!controller || !controller->HasAcceptedRide(*driver) ||
                driver->GetQuestObjectiveData(QUEST_ROLLING_WITH_MY_HOMIES, homie->Passenger) ||
                !who->GetVehicleKit()->HasEmptySeat(homie->Seat))
                return;

            controller->RequestCrew(*driver, *homie, true);
        }

        void UpdateAI(uint32 diff) override
        {

        }
 
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_roling_friendsAI(creature);
    }
};

enum FriendsGuard
{
    NPC_IZZY_GUARD        = 34959,  //Seat 3
    NPC_ACE_GUARD         = 34957,  //Seat 1
    NPC_GOBER_GUARD       = 34958,  //Seat 2

    EVENT_EMOTE           = 1,

    TEXT_KILL             = 0,
    TEXT_AGGRO            = 1,

};

int EmoteData [6] = { 273, 274, 11, 5, 25, 1 };
int GoberGuardEmote [6] = { 463, 20, 15, 1, 11, 440 };

class npc_roling_friends_guard : public CreatureScript
{
    public:
        npc_roling_friends_guard() : CreatureScript("npc_roling_friends_guard") { }

    struct npc_roling_friends_guardAI : public ScriptedAI
    {
        npc_roling_friends_guardAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;

        void Reset() override { events.Reset(); }

        void OnCharmed(bool apply) override
        {
            //AI should work all time. in original mode id't disabled
        }

        void EnterCombat(Unit* /*victim*/) override
        {
            sCreatureTextMgr->SendChat(me, TEXT_AGGRO);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType dmgType) override
        {
            // God mode.
            damage = 0;
        }

        void EnterEvadeMode() override
        {
            //should send when our group kill someone. so do it on evade.
            if(me->isInCombat() && me->IsAlive())
                sCreatureTextMgr->SendChat(me, TEXT_KILL);
            ScriptedAI::EnterEvadeMode();
        }

        void IsSummonedBy(Unit* summoner) override
        {
            me->SetReactState(REACT_AGGRESSIVE);

            Player* player = summoner->ToPlayer();
            HomiePickup const* homie = FindHomie(me->GetEntry());
            if (!player || !homie)
                return;

            Unit* vehicle = player->GetVehicleBase();
            auto controller = HotRodDriver(vehicle) == player ? CAST_AI(npc_kezan_hot_rod, vehicle->ToCreature()->AI()) : nullptr;
            bool alreadyPickedUp = player->GetQuestObjectiveData(QUEST_ROLLING_WITH_MY_HOMIES, homie->Passenger) > 0 ||
                player->GetQuestRewardStatus(QUEST_ROLLING_WITH_MY_HOMIES);
            if (controller && controller->AdmitCrew(*player, *me, *homie))
            {
                // The native minipet summon runs an initial evade after this
                // callback. Its event cleanup would cancel an immediate join.
                me->AddDelayedEvent(1, [this, homie, owner = player->GetGUID(), rod = vehicle->GetGUID()]
                {
                    Creature* base = me->GetMap()->GetCreature(rod);
                    Player* driver = HotRodDriver(base);
                    auto ride = driver ? CAST_AI(npc_kezan_hot_rod, base->AI()) : nullptr;
                    if (!ride || driver->GetGUID() != owner || !base->GetVehicleKit()->HasEmptySeat(homie->Seat) ||
                        !ride->CanBoardCrew(*driver, *me, *homie))
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }
                    me->EnterVehicle(base, homie->Seat, true);
                    events.ScheduleEvent(EVENT_EMOTE, urand(1000, 5000));
                    me->AddDelayedEvent(1000, [passenger = me, rod]
                    {
                        Unit* boarded = passenger->GetVehicleBase();
                        if (!boarded || boarded->GetGUID() != rod)
                            passenger->DespawnOrUnsummon();
                    });
                });
            }
            else if (controller || !alreadyPickedUp)
                me->DespawnOrUnsummon(100);
        }

        uint32 GenerateEmote()
        {
            switch(me->GetEntry())
            {
                case NPC_IZZY_GUARD:
                case NPC_ACE_GUARD:
                    return EmoteData[urand(0,5)];
                case NPC_GOBER_GUARD:
                    return GoberGuardEmote[urand(0,5)];
                default:
                    return 0;
            }
            return 0;
        }

        void UpdateAI(uint32 diff) override
        {
             events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    // emotes only when in vehicle.
                    case EVENT_EMOTE:
                        me->HandleEmoteCommand(GenerateEmote());
                        events.ScheduleEvent(EVENT_EMOTE, urand(4000, 8000));
                        break;
                }
            }

            if (!UpdateVictim())
                return;
            DoMeleeAttackIfReady();
        }
 
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_roling_friends_guardAI(creature);
    }
};

/*
    Quest Necessary Roughness id=24502
    Vehicle Bilgewater Buccaneer id=37179 q.24502
*/

enum NecessaryRoughness
{
    NPC_VEH_PHASE_1                 = 37179,    //q24502

    TEXT_VEH_ANNOUNCE               = 0,

    EVENT_START_SHARK               = 1,
    EVENT_PLAY_SOUND                = 2,
    EVENT_FAIL                      = 3,
    EVENT_COMPLETE                  = 4,

    SOUND_START                     = 17466,

    SPELL_SUMMON                    = 69971,    //summon sharks 1. -8288.62 Y: 1479.97 Z: 43.8908
    SPELL_SUMMON_2                  = 69976,    //summon sharks 2. -8273.75 Y: 1484.46 Z: 42.9395
    SPELL_SUMMON_3                  = 69977,    //summon sharks 3. -8288.08 Y: 1487.72 Z: 43.8463
    SPELL_SUMMON_4                  = 69978,    //summon sharks 4. -8281.04 Y: 1477.49 Z: 43.3046
    SPELL_SUMMON_5                  = 69979,    //summon sharks 5. -8281.33 Y: 1490.41 Z: 43.4756
    SPELL_SUMMON_6                  = 69980,    //summon sharks 6. -8295.1 Y: 1484.91 Z: 44.3231
    SPELL_SUMMON_7                  = 69981,    //-8294.66 Y: 1474.68 Z: 44.2946
    SPELL_SUMMON_8                  = 69982,    //-8294.61 Y: 1493.67 Z: 44.6239
    SPELL_DESPAWN_SHARKS            = 69987,

    WAIPOINTS_SUMMON_1              = 371140,
    WAIPOINTS_SUMMON_2              = 371141,
    WAIPOINTS_SUMMON_3              = 371142,
    WAIPOINTS_SUMMON_4              = 371143,
    WAIPOINTS_SUMMON_5              = 371144,
    WAIPOINTS_SUMMON_6              = 371145,
    WAIPOINTS_SUMMON_7              = 371146,
    WAIPOINTS_SUMMON_8              = 371147,

    MAX_SPELL_ENUM                  = 8,
};

int citizen_emotes[6] = {1, 274, 92, 15, 94, 25};
int spell_summon[8] = {SPELL_SUMMON, SPELL_SUMMON_2, SPELL_SUMMON_3, SPELL_SUMMON_4, SPELL_SUMMON_5, SPELL_SUMMON_6, SPELL_SUMMON_7, SPELL_SUMMON_8};
float spawn_coods[8][3] =
{
    {-8288.62f, 1479.97f, 43.8908f},
    {-8273.75f, 1484.46f, 42.9395f},
    {-8288.08f, 1487.72f, 43.8463f},
    {-8281.04f, 1477.49f, 43.3046f},
    {-8281.33f, 1490.41f, 43.4756f},
    {-8295.1f,  1484.91f, 44.3231f},
    {-8294.66f, 1474.68f, 44.2946f},
    {-8294.61f, 1493.67f, 44.6239f},
};

//48526
class npc_bilgewater_buccaneer_click : public CreatureScript
{
    public:
        npc_bilgewater_buccaneer_click() : CreatureScript("npc_bilgewater_buccaneer_click") {}

        struct npc_bilgewater_buccaneer_clickAI : public CreatureAI
        {
            npc_bilgewater_buccaneer_clickAI(Creature* creature) : CreatureAI(creature)
            {
                me->SetReactState(REACT_PASSIVE);
            }

            void Reset() override {}
            
            void OnSpellClick(Unit* clicker) override
            {
                if (auto* player = clicker->ToPlayer())
                {
                    using namespace KezanFootbomb;
                    auto const status = player->GetQuestStatus(Roughness);
                    if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
                    {
                        if (status == QUEST_STATUS_COMPLETE && !HasRoughnessObjectives(*player) &&
                            me->GetDBTableGUIDLow() == LauncherSpawn && player->IsAlive() &&
                            me->IsWithinDistInMap(player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(player))
                            player->SetQuestStatus(Roughness, QUEST_STATUS_INCOMPLETE);

                        if (CanLaunchRoughness(player, me))
                            player->CastSpell(me, SummonBuccaneer, true);
                    }
                    else if (CanUseLauncher(player, me))
                    {
                        for (uint32 quest : {FourthAndGoal, LegacyFourthAndGoal})
                            if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !player->GetQuestObjectiveData(quest, GoalTarget))
                                player->SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);

                        if (GetGoalQuest(*player))
                            player->CastSpell(me, SummonGoalBuccaneer, true);
                    }
                }
            }
            
            void EnterCombat(Unit* who) override {}

            void UpdateAI(uint32 diff) override {}
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_bilgewater_buccaneer_clickAI(creature);
        }
};

class npc_bilgewater_buccaneer : public CreatureScript
{
    public:
        npc_bilgewater_buccaneer() : CreatureScript("npc_bilgewater_buccaneer") {}

    struct npc_bilgewater_buccaneerAI : public ScriptedAI
    {
        npc_bilgewater_buccaneerAI(Creature* creature) : ScriptedAI(creature), summons(creature)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
        }

        EventMap events;
        SummonList summons;
        bool boarded = false;

        void Reset() override
        { 
            events.Reset();
        }

        Player * GetPassenger()
        {
            if(me->GetVehicleKit())
                if(Unit* passanger = me->GetVehicleKit()->GetPassenger(0))
                    return passanger->ToPlayer();
            return NULL;
        }

        void JustSummoned(Creature* summon) override
        {
            if (summon->GetEntry() == KezanFootbomb::Shark && me->CanTargetQuestObject(summon))
                summons.Summon(summon);
        }

        void SummonedCreatureDespawn(Creature* summon) override
        {
            summons.Despawn(summon);
        }

        void DoAction(int32 const param) override
        {
            if (param == EVENT_COMPLETE || param == EVENT_FAIL)
            {
                events.Reset();
                events.ScheduleEvent(EVENT_COMPLETE, 1);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            auto* passenger = GetPassenger();
            if (boarded && (!passenger || !passenger->IsAlive() ||
                passenger->GetQuestStatus(KezanFootbomb::Roughness) != QUEST_STATUS_INCOMPLETE))
                DoAction(EVENT_COMPLETE);

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_PLAY_SOUND:
                        if (Player* plr = GetPassenger())
                        {
                            plr->PlayDirectSound(SOUND_START, plr);
                            events.ScheduleEvent(EVENT_PLAY_SOUND, 1000);
                        }
                        break;
                    case EVENT_START_SHARK:
                    {
                        if (passenger)
                            for (int i = 0; i < MAX_SPELL_ENUM; ++i)
                                me->CastSpell(spawn_coods[i][0], spawn_coods[i][1], spawn_coods[i][2], spell_summon[i], true);
                        break;
                    }
                    case EVENT_COMPLETE:
                        FinishRun();
                        return;
                    default:
                        break;
                }
            }
        }

        void OnCharmed(bool apply) override
        {
            //AI should work all time. in original mode id't disabled
        }

        void FinishRun()
        {
            events.Reset();
            summons.DespawnAll();
            me->DespawnOrUnsummon();
        }

        void IsSummonedBy(Unit*) override
        {
            // An unsuccessful vehicle join has no gameplay effects and must allow a retry.
            events.ScheduleEvent(EVENT_COMPLETE, 5000);
        }

        void PassengerBoarded(Unit* who, int8 seatId, bool apply) override
        {
            using namespace KezanFootbomb;
            auto* player = who->ToPlayer();
            auto const* ride = me->ToTempSummon();
            if (seatId != 0 || !player || !ride || ride->GetSummonerGUID() != player->GetGUID())
                return;

            if (!apply)
            {
                DoAction(EVENT_COMPLETE);
                return;
            }
            if (boarded || !IsRoughnessBuccaneer(me) || !player->IsAlive() || player->GetQuestStatus(Roughness) != QUEST_STATUS_INCOMPLETE)
                return;

            boarded = true;
            events.Reset();
            if (!player->GetQuestObjectiveData(Roughness, BoardingCredit))
                player->KilledMonsterCredit(BoardingCredit, ObjectGuid::Empty, BoardBuccaneer);
            sCreatureTextMgr->SendChat(me, TEXT_VEH_ANNOUNCE, player->GetGUID());
            events.ScheduleEvent(EVENT_START_SHARK, 5000);
            events.ScheduleEvent(EVENT_PLAY_SOUND, 1000);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_bilgewater_buccaneerAI(creature);
    }
};

enum GoalVehicleEvent
{
    EVENT_BOARD_GOAL_RIDE = 1,
    EVENT_END_GOAL_RIDE,
    ACTION_GOAL_IMPACT
};

class npc_bilgewater_buccaneer_2 : public CreatureScript
{
public:
    npc_bilgewater_buccaneer_2() : CreatureScript("npc_bilgewater_buccaneer_2") { }

    struct npc_bilgewater_buccaneer_2_AI : public ScriptedAI
    {
        npc_bilgewater_buccaneer_2_AI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
        }

        void IsSummonedBy(Unit* summoner) override
        {
            if (KezanFootbomb::IsGoalRideOwner(me, summoner->ToPlayer()))
                _events.ScheduleEvent(EVENT_BOARD_GOAL_RIDE, 200);
            _events.ScheduleEvent(EVENT_END_GOAL_RIDE, 5000);
        }

        void UpdateAI(uint32 diff) override
        {
            using namespace KezanFootbomb;
            auto* ride = me->ToTempSummon();
            auto* owner = ride ? ride->GetSummoner() : nullptr;
            auto* player = owner ? owner->ToPlayer() : nullptr;

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
            {
                if (eventId == EVENT_END_GOAL_RIDE || !IsGoalRideOwner(me, player))
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                if (!GetGoalQuest(*player) || player->GetVehicle())
                    continue;

                if (me->IsWithinDistInMap(player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(player))
                    player->CastSpell(me, BoardGoalBuccaneer, true);
                if (!_boarded)
                    _events.ScheduleEvent(EVENT_BOARD_GOAL_RIDE, 500);
            }
        }

        void OnCharmed(bool) override { }

        void PassengerBoarded(Unit* who, int8 seatId, bool apply) override
        {
            using namespace KezanFootbomb;
            auto* player = who->ToPlayer();
            auto const* ride = me->ToTempSummon();
            if (seatId != 0 || !player || !ride || ride->GetSummonerGUID() != player->GetGUID())
                return;

            if (!apply)
            {
                if (_appliedSight)
                    player->RemoveAura(GoalSight, player->GetGUID());
                player->RemoveAura(BoardGoalBuccaneer, player->GetGUID());
                _events.Reset();
                _events.ScheduleEvent(EVENT_END_GOAL_RIDE, 1);
                return;
            }

            if (_boarded || !IsGoalDriver(me, player) || !GetGoalQuest(*player))
                return;

            _boarded = true;
            _events.Reset();
            _events.ScheduleEvent(EVENT_END_GOAL_RIDE, 180000);
            sCreatureTextMgr->SendChat(me, TEXT_VEH_ANNOUNCE, player->GetGUID(),
                CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            if (!player->HasAura(GoalSight))
            {
                _appliedSight = true;
                player->CastSpell(player, GoalSight, true);
            }
            if (auto* target = me->FindNearestCreature(GoalTarget, 200.0f, true); IsGoalTarget(target))
                me->SetFacingToObject(target);
        }

        void DoAction(int32 const action, Creature* target) override
        {
            using namespace KezanFootbomb;
            if (action != ACTION_GOAL_IMPACT || !_boarded || !_scene.IsEmpty() || !IsGoalTarget(target))
                return;

            auto* passenger = me->GetVehicleKit()->GetPassenger(0);
            auto* player = passenger ? passenger->ToPlayer() : nullptr;
            if (!IsGoalDriver(me, player) || !GetGoalQuest(*player))
                return;

            // Start the retained seven-waypoint scene at its original spawn.
            if (auto* scene = me->SummonCreature(GoalScene, {-8261.16f, 1486.31f, 63.6325f, 2.945f}, TEMPSUMMON_TIMED_DESPAWN, 120000))
            {
                _scene = scene->GetGUID();
                player->KilledMonsterCredit(GoalTarget, target->GetGUID(), GoalImpact);
                _events.RescheduleEvent(EVENT_END_GOAL_RIDE, 121000);
            }
        }

        void SummonedCreatureDespawn(Creature* summon) override
        {
            if (summon->GetGUID() == _scene)
                _events.RescheduleEvent(EVENT_END_GOAL_RIDE, 1);
        }

    private:
        EventMap _events;
        ObjectGuid _scene;
        bool _boarded = false;
        bool _appliedSight = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_bilgewater_buccaneer_2_AI(creature);
    }
};

class spell_kezan_goal_impact : public SpellScript
{
    PrepareSpellScript(spell_kezan_goal_impact);

    void ScoreGoal(SpellEffIndex)
    {
        using namespace KezanFootbomb;
        auto* ride = GetCaster()->ToCreature();
        if (!IsGoalBuccaneer(ride) || !IsGoalTarget(GetHitCreature()) ||
            GetSpell()->m_castGuid[0].GetSubType() != SPELL_CAST_TYPE_MISSILE ||
            GetSpell()->m_castGuid[1].GetEntry() != KickFootbomb)
            return;

        if (auto* ai = ride->AI())
            ai->DoAction(ACTION_GOAL_IMPACT, GetHitCreature());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_goal_impact::ScoreGoal, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

int wp_steamwheedle_shark[8] = { WAIPOINTS_SUMMON_1, WAIPOINTS_SUMMON_2, WAIPOINTS_SUMMON_3, WAIPOINTS_SUMMON_4, WAIPOINTS_SUMMON_5, WAIPOINTS_SUMMON_6, WAIPOINTS_SUMMON_7, WAIPOINTS_SUMMON_8 };
int final_point[8] = { 4, 3, 4, 4, 4, 5, 5, 5 };

enum
{
    SPELL_BALL_HIT      = 69993,
    SPELL_DEATH         = 29266,
};

class spell_kezan_footbomb_impact : public SpellScript
{
    PrepareSpellScript(spell_kezan_footbomb_impact);

    void SelectSharks(std::list<WorldObject*>& targets)
    {
        auto* vehicle = GetCaster()->ToCreature();
        auto const original = targets.size();
        targets.remove_if([vehicle](WorldObject const* target) { return !KezanFootbomb::IsFootbombShark(target->ToCreature(), vehicle); });
        if (auto const* destination = GetExplTargetDest())
            TC_LOG_DEBUG("spells", "Kezan Footbomb impact %.2f %.2f %.2f, %zu selected, %zu in the driver's run",
                destination->GetPositionX(), destination->GetPositionY(), destination->GetPositionZ(), original, targets.size());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kezan_footbomb_impact::SelectSharks, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_kezan_buccaneer_boarding : public SpellScript
{
    PrepareSpellScript(spell_kezan_buccaneer_boarding);

    void DeferBoardingCredit(SpellEffIndex index)
    {
        // PassengerBoarded issues this objective after the seat-zero join succeeds.
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_buccaneer_boarding::DeferBoardingCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

// Steamwheedle Shark
class npc_steamwheedle_shark : public CreatureScript
{
    public:
        npc_steamwheedle_shark() : CreatureScript("npc_steamwheedle_shark") { }

        struct npc_steamwheedle_sharkAI : public npc_escortAI
    {
        npc_steamwheedle_sharkAI(Creature* creature) : npc_escortAI(creature) {}

        uint8 _ID = 0;
        bool _hit = false;
        EventMap events;

        void IsSummonedBy(Unit* summoner) override
        {
            if (summoner && KezanFootbomb::IsFootbombShark(me, summoner->ToCreature()))
                events.ScheduleEvent(EVENT_START_SHARK, 1000);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            auto* vehicle = caster->ToCreature();
            if (spell->Id != SPELL_BALL_HIT || _hit || !KezanFootbomb::IsFootbombShark(me, vehicle) || !vehicle->GetVehicleKit())
                return;

            auto* rider = vehicle->GetVehicleKit()->GetPassenger(0);
            auto* player = rider ? rider->ToPlayer() : nullptr;
            auto const* ride = vehicle->ToTempSummon();
            if (!player || !ride || ride->GetSummonerGUID() != player->GetGUID() || !player->IsAlive() ||
                player->GetQuestStatus(KezanFootbomb::Roughness) != QUEST_STATUS_INCOMPLETE)
                return;

            _hit = true;
            events.Reset();
            me->CastSpell(me, SPELL_DEATH, true);
            me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PREVENT_EMOTES);
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveIdle();
            player->KilledMonsterCredit(me->GetEntry(), me->GetGUID(), KezanFootbomb::FootbombImpact);
            me->DespawnOrUnsummon(1000);
            if (player->GetQuestStatus(KezanFootbomb::Roughness) == QUEST_STATUS_COMPLETE && vehicle->AI())
                vehicle->AI()->DoAction(EVENT_COMPLETE);
        }

        void WaypointReached(uint32 id) override
        {
            if (!_hit && final_point[_ID] == id)
            {
                //quest event failed
                if (TempSummon* summon = me->ToTempSummon())
                {
                    if (Unit* summoner = summon->GetSummoner())
                        if (summoner->ToCreature() && summoner->IsAIEnabled)
                            summoner->ToCreature()->AI()->DoAction(EVENT_FAIL);
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_START_SHARK:
                    {
                        switch(me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL))
                        {
                            case SPELL_SUMMON:
                                _ID = 0;
                                AddWaypoint(0, -8289.612f, 1479.857f, 43.79533f, 0);
                                AddWaypoint(1, -8288.619f, 1479.970f, 43.79533f, 5000);
                                AddWaypoint(2, -8278.678f, 1481.103f, 43.17033f, 5000);
                                AddWaypoint(3, -8268.736f, 1482.235f, 42.54533f, 5000);
                                AddWaypoint(4, -8260.878f, 1483.131f, 42.17003f, 5000);
                                break;
                            case SPELL_SUMMON_2:
                                _ID = 1;
                                AddWaypoint(0, -8274.75f, 1484.469f, 42.92033f, 0);
                                AddWaypoint(1, -8273.75f, 1484.46f, 42.92033f, 5000);
                                AddWaypoint(2, -8264.75f, 1484.381f, 42.3981f, 5000);
                                AddWaypoint(3, -8260.942f, 1484.347f, 42.1601f, 10000);
                                break;
                            case SPELL_SUMMON_3:
                                _ID = 2;
                                AddWaypoint(0, -8289.076f, 1487.813f, 43.92033f, 0);
                                AddWaypoint(1, -8288.08f, 1487.72f, 43.92033f, 5000);
                                AddWaypoint(2, -8281.107f, 1487.07f, 43.29533f, 5000);
                                AddWaypoint(3, -8269.154f, 1485.957f, 42.67033f, 5000);
                                AddWaypoint(4, -8261.186f, 1485.215f, 42.1481f, 5000);
                                break;
                            case SPELL_SUMMON_4:
                                _ID = 3;
                                AddWaypoint(0, -8282.017f, 1477.271f, 43.29533f, 0);
                                AddWaypoint(1, -8281.041f, 1477.49f, 43.29533f, 5000);
                                AddWaypoint(2, -8270.32f, 1479.907f, 42.67033f, 5000);
                                AddWaypoint(3, -8261.549f, 1481.885f, 42.1481f, 5000);
                                AddWaypoint(4, -8260.705f, 1482.075f, 42.1481f, 5000);
                                break;
                            case SPELL_SUMMON_5:
                                _ID = 4;
                                AddWaypoint(0, -8282.311f, 1490.609f, 43.54533f, 0);
                                AddWaypoint(1, -8281.33f, 1490.41f, 43.54533f, 5000);
                                AddWaypoint(2, -8273.486f, 1488.824f, 42.92033f, 5000);
                                AddWaypoint(3, -8264.662f, 1487.04f, 42.3981f, 5000);
                                AddWaypoint(4, -8260.743f, 1486.248f, 42.14829f, 5000);
                                break;
                            case SPELL_SUMMON_6:
                                _ID = 5;
                                AddWaypoint(0, -8296.1f, 1484.925f, 44.29533f, 0);
                                AddWaypoint(1, -8295.1f, 1484.91f, 44.29533f, 5000);
                                AddWaypoint(2, -8284.1f, 1484.749f, 43.54533f, 5000);
                                AddWaypoint(3, -8274.1f, 1484.603f, 42.92033f, 5000);
                                AddWaypoint(4, -8265.1f, 1484.471f, 42.3981f, 5000);
                                AddWaypoint(5, -8260.942f, 1484.41f, 42.1481f, 5000);
                                break;
                            case SPELL_SUMMON_7:
                                _ID = 6;
                                AddWaypoint(0, -8295.637f, 1474.465f, 44.17033f, 0);
                                AddWaypoint(1, -8294.66f, 1474.68f, 44.17033f, 5000);
                                AddWaypoint(2, -8284.895f, 1476.818f, 43.54533f, 5000);
                                AddWaypoint(3, -8274.152f, 1479.171f, 42.92033f, 5000);
                                AddWaypoint(4, -8266.34f, 1480.882f, 42.3981f, 5000);
                                AddWaypoint(5, -8260.713f, 1482.114f, 42.1481f, 5000);
                                break;
                            case SPELL_SUMMON_8:
                                _ID = 7;
                                AddWaypoint(0, -8295.589f, 1493.881f, 44.29533f, 0);
                                AddWaypoint(1, -8294.611f, 1493.67f, 44.29533f, 5000);
                                AddWaypoint(2, -8284.846f, 1491.561f, 43.67033f, 5000);
                                AddWaypoint(3, -8275.08f, 1489.451f, 43.04533f, 5000);
                                AddWaypoint(4, -8266.291f, 1487.553f, 42.5231f, 5000);
                                AddWaypoint(5, -8260.721f, 1486.349f, 42.16659f, 5000);
                                break;
                            default:
                                return;
                        }
                        Start(false, false);
                        break;
                    }
                    default:
                        break;
                }
            }
        }
 
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->HasQuestObjectScope() && creature->GetMapId() == KezanFootbomb::MapId)
            return new npc_steamwheedle_sharkAI(creature);
        return new SmartAI(creature);
    }
};

class spell_gen_stop_playing_current_music : public SpellScriptLoader
{
public:
    spell_gen_stop_playing_current_music() : SpellScriptLoader("spell_gen_stop_playing_current_music") { }

    class spell_gen_stop_playing_current_music_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_gen_stop_playing_current_music_SpellScript);
              
        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            if (Unit* owner =  GetCaster()->GetOwner())
            {
                if (Player* player = owner->ToPlayer())
                    player->PlayDistanceSound(GOBLIN_ZONE_MUSIC, player);
            }
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_gen_stop_playing_current_music_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_gen_stop_playing_current_music_SpellScript();
    }
};

class spell_gen_radio : public SpellScriptLoader
{
public:
    spell_gen_radio() : SpellScriptLoader("spell_gen_radio") { }

    class spell_gen_radio_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_gen_radio_SpellScript);

        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            if (Unit* owner =  GetCaster()->GetOwner())
            {
                if (Player* player = owner->ToPlayer())
                    player->PlayDistanceSound(RADIO_MUSIC, player);
            }
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_gen_radio_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_gen_radio_SpellScript();
    }
};

enum event_hacking
{
    EVENT_BANK_INTRO    = 1,
    EVENT_BANK_INTRO_2  = 2,
    EVENT_BANK_INTRO_3  = 3,
    EVENT_BANK_GENERATE = 4,
    EVENT_TIMEOUT       = 5,
    EVENT_BANK_REWARD   = 6,
};

enum bank_text
{
    TEXT_INTRO_1        = 0,
    TEXT_INTRO_2        = 1,
    TEXT_INTRO_3        = 2,

    TEXT_TIMEOUT        = 4,
    TEXT_RIGHT          = 7,
    TEXT_WRONG          = 10,
    TEXT_WIN            = 11,

    TEXT_REQ_SPELL_1    = 3,
    TEXT_REQ_SPELL_2    = 5,
    TEXT_REQ_SPELL_3    = 6,
    TEXT_REQ_SPELL_4    = 9,
    TEXT_REQ_SPELL_5    = 8,

};

enum bank_data
{
    DATA_BANK_ROUND         = 1,
    SPELL_TIMER             = 67502,
    SPELL_POWER_CORRECT     = 67493, //The Great Bank Heist: Power Correct
    SPELL_POWER_INCORRECT   = 67494,
    SPELL_VAULT_CRACKED     = 67492,
    SPELL_VAULT_EXIT        = 67579,
};

struct go_kezan_bank_vault : GameObjectAI
{
    explicit go_kezan_bank_vault(GameObject* object) : GameObjectAI(object) {}

    bool GossipUse(Player* player) override
    {
        if (KezanBankHeist::CanStartAt(go, player))
        {
            if (player->NeedDismount())
                player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            player->CastSpell(go, KezanBankHeist::Interact, true);
        }
        return true;
    }
};

// The Great Bank Heist: Vault Interact
class spell_great_bank_heist : public SpellScriptLoader
{
public:
    spell_great_bank_heist() : SpellScriptLoader("spell_great_bank_heist") { }

    class spell_great_bank_heist_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_great_bank_heist_SpellScript);

        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            auto* player = GetCaster()->ToPlayer();
            if (!player || GetHitUnit() != player)
                return;

            auto* vault = player->GetMap()->GetGameObject(GetOriginalTargetGUID());
            if (KezanBankHeist::CanStartAt(vault, player))
                player->CastSpell(vault, KezanBankHeist::Summon, true);
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_great_bank_heist_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_great_bank_heist_SpellScript();
    }
};

//hacking bank spells
class spell_gen_bank_hacking_spell : public SpellScriptLoader
{
public:
    spell_gen_bank_hacking_spell() : SpellScriptLoader("spell_bank_hacking_spells") { }

    class spell_gen_bank_hacking_spell_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_gen_bank_hacking_spell_SpellScript);

        TempSummon* GetController() const
        {
            Player* player = GetCaster()->ToPlayer();
            Creature* vehicle = player ? player->GetVehicleCreatureBase() : nullptr;
            auto* summon = vehicle ? vehicle->ToTempSummon() : nullptr;
            if (!summon || summon->GetEntry() != KezanBankHeist::Controller ||
                summon->GetSummonerGUID() != player->GetGUID() || !summon->IsAIEnabled)
                return nullptr;
            return summon;
        }

        void RememberRound()
        {
            if (auto* controller = GetController())
            {
                _controller = controller->GetGUID();
                _round = controller->AI()->GetData(DATA_BANK_ROUND);
            }
        }

        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            auto* controller = GetController();
            if (!_round || !controller || GetHitUnit() != controller || controller->GetGUID() != _controller)
                return;

            controller->AI()->SetData(m_scriptSpellId, _round);
        }

        void Register() override
        {
            BeforeCast += SpellCastFn(spell_gen_bank_hacking_spell_SpellScript::RememberRound);
            OnEffectHitTarget += SpellEffectFn(spell_gen_bank_hacking_spell_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
        }

        ObjectGuid _controller;
        uint32 _round = 0;
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_gen_bank_hacking_spell_SpellScript();
    }
};

struct BankTool
{
    uint32 Spell;
    uint32 PromptAura;
    uint8 Text;
};

constexpr std::array<BankTool, 5> BankTools{{
    {67526, 67499, TEXT_REQ_SPELL_1},
    {67508, 67496, TEXT_REQ_SPELL_2},
    {67524, 67497, TEXT_REQ_SPELL_3},
    {67525, 67498, TEXT_REQ_SPELL_4},
    {67522, 67495, TEXT_REQ_SPELL_5},
}};

class npc_hack_bank_controller : public CreatureScript
{
    public:
        npc_hack_bank_controller() : CreatureScript("npc_hack_bank_controller") { }

    struct npc_hack_bank_controllerAI : public ScriptedAI
    {
        explicit npc_hack_bank_controllerAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override
        {
            _events.Reset();
            _owner.Clear();
            _tool = nullptr;
            _rewardTime = 0;
            _awaitingSeat = 5000;
            me->SetPowerType(POWER_MANA);
            me->SetMaxPower(POWER_MANA, 100);
            me->SetPower(POWER_MANA, 0);
            me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
            me->SetReactState(REACT_PASSIVE);
        }

        uint32 GetData(uint32 id) const override
        {
            return id == DATA_BANK_ROUND && _tool ? _round : 0;
        }

        void SetData(uint32 spell, uint32 round) override
        {
            Player* player = SeatedOwner();
            if (!_tool || round != _round || !player || std::none_of(BankTools.begin(), BankTools.end(),
                [spell](BankTool const& tool) { return tool.Spell == spell; }))
                return;

            bool const correct = _tool->Spell == spell;
            ClearPrompt(player);
            _events.CancelEvent(EVENT_TIMEOUT);
            me->CastSpell(me, correct ? SPELL_POWER_CORRECT : SPELL_POWER_INCORRECT, true);
            if (correct && me->GetPower(POWER_MANA) >= 100)
            {
                _rewardTime = 20000;
                Award(*player, true);
                return;
            }

            SayToOwner(correct ? TEXT_RIGHT : TEXT_WRONG);
            _events.ScheduleEvent(EVENT_BANK_GENERATE, correct ? urand(1000, 5000) : 5000);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_owner.IsEmpty())
            {
                if (_awaitingSeat)
                {
                    if (_awaitingSeat <= diff)
                        Finish(nullptr);
                    else
                        _awaitingSeat -= diff;
                }
                return;
            }
            Player* player = SeatedOwner();
            if (!player)
            {
                Finish(ObjectAccessor::GetPlayer(*me, _owner));
                return;
            }
            if (_rewardTime)
            {
                if (_rewardTime <= diff)
                {
                    Finish(player);
                    return;
                }
                _rewardTime -= diff;
            }
            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_BANK_INTRO:
                        SayToOwner(TEXT_INTRO_1);
                        _events.ScheduleEvent(EVENT_BANK_INTRO_2, 10000);
                        break;
                    case EVENT_BANK_INTRO_2:
                        SayToOwner(TEXT_INTRO_2);
                        _events.ScheduleEvent(EVENT_BANK_INTRO_3, 10000);
                        break;
                    case EVENT_BANK_INTRO_3:
                        SayToOwner(TEXT_INTRO_3);
                        if (!player->GetQuestObjectiveData(KezanBankHeist::Quest, KezanBankHeist::Controller))
                            player->KilledMonsterCredit(KezanBankHeist::Controller, me->GetGUID());
                        _events.ScheduleEvent(EVENT_BANK_GENERATE, 1000);
                        break;
                    case EVENT_BANK_GENERATE:
                        _tool = &BankTools[urand(0, BankTools.size() - 1)];
                        ++_round;
                        me->CastSpell(me, _tool->PromptAura, true);
                        me->CastSpell(me, SPELL_TIMER, true);
                        SayToOwner(_tool->Text);
                        _events.ScheduleEvent(EVENT_TIMEOUT, 5000);
                        break;
                    case EVENT_TIMEOUT:
                        SayToOwner(TEXT_TIMEOUT);
                        Finish(player);
                        return;
                    case EVENT_BANK_REWARD:
                        Award(*player, false);
                        return;
                    default:
                        break;
                }
            }
        }

        void OnCharmed(bool apply) override
        {
            //AI should work all time. in original mode id't disabled
        }

        void IsSummonedBy(Unit* summoner) override
        {
            if (!summoner || !summoner->IsPlayer() || !me->HasQuestObjectScope())
                me->DespawnOrUnsummon();
        }

        void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
        {
            auto const* summon = me->ToTempSummon();
            Player* player = passenger->ToPlayer();
            if (!summon || !player || seat != 0 || summon->GetSummonerGUID() != player->GetGUID())
                return;
            if (!apply)
            {
                if (_owner == player->GetGUID())
                    Finish(player);
                return;
            }
            if (_owner.IsEmpty())
            {
                _owner = player->GetGUID();
                _awaitingSeat = 0;
                _events.ScheduleEvent(EVENT_BANK_INTRO, 1000);
            }
        }

    private:
        Player* SeatedOwner() const
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            auto const scope = me->GetQuestObjectScope().lock();
            if (!player || !player->IsAlive() || player->HasPendingTeleport() || player->GetVehicleBase() != me ||
                !me->GetVehicleKit() || me->GetVehicleKit()->GetPassenger(0) != player || !scope ||
                scope->Cancelled || scope->Owner != _owner || player->GetQuestStatus(KezanBankHeist::Quest) != QUEST_STATUS_INCOMPLETE ||
                scope->CancellationReceipt() != player->GetQuestCancellationReceipt(KezanBankHeist::Quest))
                return nullptr;
            return player;
        }

        void SayToOwner(uint8 text) const
        {
            sCreatureTextMgr->SendChat(me, text, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }

        void ClearPrompt(Player* player)
        {
            if (_tool)
                me->RemoveAura(_tool->PromptAura);
            _tool = nullptr;
            me->RemoveAura(SPELL_TIMER);
            if (player)
                player->RemoveAura(SPELL_TIMER, me->GetGUID());
        }

        void Award(Player& player, bool firstCheck)
        {
            ItemPosCountVec destinations;
            InventoryResult const storage = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, KezanBankHeist::Riches, 1);
            if (storage == EQUIP_ERR_OK)
            {
                me->CastSpell(me, SPELL_VAULT_CRACKED, true);
                if (player.HasItemCount(KezanBankHeist::Riches))
                {
                    SayToOwner(TEXT_WIN);
                    Finish(&player);
                    return;
                }
            }
            else if (firstCheck)
                player.SendEquipError(storage);

            _events.ScheduleEvent(EVENT_BANK_REWARD, 1000);
        }

        void Finish(Player* player)
        {
            ClearPrompt(player);
            _events.Reset();
            _owner.Clear();
            _rewardTime = 0;
            _awaitingSeat = 0;
            if (player && player->GetVehicleBase() == me)
            {
                me->CastSpell(me, SPELL_VAULT_EXIT, true);
                if (player->GetVehicleBase() == me)
                    player->ExitVehicle();
            }
            me->DespawnOrUnsummon();
        }

        EventMap _events;
        ObjectGuid _owner;
        BankTool const* _tool = nullptr;
        uint32 _round = 0;
        uint32 _rewardTime = 0;
        uint32 _awaitingSeat = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_hack_bank_controllerAI(creature);
    }
};

//67502 - ����������� |cFFFF2222����������� �����-���������!|r$B|TInterface\Icons\INV_Misc_EngGizmos_20.blp:64|t
//67020 - sound - 847 - 16381 - spell 67494
//67502 -67496 ����������� |cFFFF2222�������������!|r$B|TInterface\Icons\INV_Misc_Bomb_07.blp:64|t

namespace
{
constexpr uint32 KajamiteDeposit = 195488;
constexpr uint32 KajamiteChunk = 195492;
constexpr uint32 KajamiteBomb = 48768;
constexpr uint32 KajamiteChunkLifetimeSeconds = 30;

class go_kajamite_deposit : public GameObjectScript
{
public:
    go_kajamite_deposit() : GameObjectScript("go_kajamite_deposit") {}

    bool OnGossipHello(Player*, GameObject*) override { return true; }
};

class spell_kezan_kajamite_bomb : public SpellScript
{
    PrepareSpellScript(spell_kezan_kajamite_bomb);

    Player* GetMiner()
    {
        auto* miner = GetCaster()->ToPlayer();
        auto const* bomb = GetCastItem();
        if (!miner || !miner->IsAlive() || !miner->CanContact() || miner->IsSpectator() || miner->HasPendingTeleport() ||
            miner->GetMapId() != 648 || miner->GetQuestStatus(QUEST_LIBERATE_KAJAMITE) != QUEST_STATUS_INCOMPLETE ||
            !bomb || bomb->GetEntry() != KajamiteBomb || miner->GetItemByGuid(bomb->GetGUID()) != bomb ||
            !Player::IsInventoryPos(bomb->GetBagSlot(), bomb->GetSlot()))
            return nullptr;

        return miner;
    }

    SpellCastResult CheckBomb()
    {
        auto* miner = GetMiner();
        if (!miner)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto const attempt = miner->GetQuestCancellationReceipt(QUEST_LIBERATE_KAJAMITE);
        if (!attempt || (_attempt && _attempt != attempt))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        _attempt = attempt;
        return SPELL_CAST_OK;
    }

    void LiberateChunks(SpellEffIndex effect)
    {
        // The generic Open action invokes Use immediately and queues another activation.
        PreventHitDefaultEffect(effect);
        auto* miner = GetMiner();
        auto* deposit = GetHitGObj();
        if (!miner || !_attempt || _attempt->load(std::memory_order_acquire) ||
            miner->GetQuestCancellationReceipt(QUEST_LIBERATE_KAJAMITE) != _attempt ||
            !deposit || deposit->GetEntry() != KajamiteDeposit || !deposit->GetDBTableGUIDLow() ||
            !deposit->isSpawned() || deposit->getLootState() != GO_READY || !deposit->InSamePhase(miner))
            return;

        bool released = false;
        for (uint32 remaining = urand(1, 4); remaining; --remaining)
        {
            Position pos;
            deposit->GetRandomPoint(*deposit, 5.0f, pos);
            if (auto* fragment = deposit->SummonGameObject(KajamiteChunk, pos, 0, 0, 0, 0, 1, KajamiteChunkLifetimeSeconds))
            {
                released = true;
                GetSpell()->ExecuteLogEffectSummonObject(effect, fragment);
            }
        }

        if (released)
        {
            deposit->SendCustomAnim(0);
            deposit->SetLootState(GO_JUST_DEACTIVATED, miner);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kezan_kajamite_bomb::CheckBomb);
        OnEffectHitTarget += SpellEffectFn(spell_kezan_kajamite_bomb::LiberateChunks, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

namespace
{
using namespace KezanInsurance;

// The navigation mesh reaches the ground floor just past the front stairs.
Position const IgnitionPoint{-8426.67f, 1362.93f, 104.675f};

struct go_kezan_447_appliance : GameObjectAI
{
    explicit go_kezan_447_appliance(GameObject* object) : GameObjectAI(object) {}

    void OnStateChanged(uint32 state, Unit* activator) override
    {
        Player* player = activator ? activator->ToPlayer() : nullptr;
        if (state != GO_ACTIVATED || !player || go->GetMapId() != KezanInsurance::Map ||
            go->GetGOInfo()->goober.questID != KezanInsurance::Quest)
            return;

        for (Appliance const& appliance : Appliances)
            if (go->GetEntry() == appliance.Entry && go->GetDBTableGUIDLow() == appliance.Spawn)
            {
                if (auto* actor = go->GetMap()->SummonCreature(appliance.Actor, go->GetPosition(),
                    sSummonPropertiesStore.LookupEntry(Properties), 45000, player, go->GetGUID(), appliance.Summon))
                    actor->CastSpell(actor, appliance.Visual, true);
                return;
            }
    }
};

struct go_kezan_447_panel : GameObjectAI
{
    explicit go_kezan_447_panel(GameObject* object) : GameObjectAI(object) {}

    bool GossipUse(Player* player) override
    {
        if (go->GetMapId() != KezanInsurance::Map || go->GetZoneId() != Zone || go->GetEntry() != Panel ||
            go->GetDBTableGUIDLow() != PanelSpawn || go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER ||
            go->GetGOInfo()->spellCaster.spell != PanelSpell || !go->isSpawned() || !player->IsAlive() ||
            player->HasPendingTeleport() || player->IsSpectator() || !player->InSamePhase(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go))
            return true;

        RestoreLegacyProgress(*player);
        if (player->GetQuestStatus(KezanInsurance::Quest) != QUEST_STATUS_INCOMPLETE || !Prepared(*player) ||
            HasGasbotReceipt(*player))
            return true;

        float const bearing = go->GetAngle(&IgnitionPoint) - go->GetOrientation();
        Position const start = go->GetNearPosition(1.65f, bearing);
        if (go->GetMap()->SummonCreature(Gasbot, start, sSummonPropertiesStore.LookupEntry(Properties), 45000,
            player, go->GetGUID(), GasbotSummon))
        {
            if (player->NeedDismount())
                player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            go->CastSpell(player, PanelSpell);
        }
        return true;
    }
};

struct npc_kezan_447_gasbot : ScriptedAI
{
    explicit npc_kezan_447_gasbot(Creature* creature) : ScriptedAI(creature) {}

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !OwnerOnAttempt() || !Prepared(*player))
        {
            me->DespawnOrUnsummon();
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        PathGenerator path(me);
        auto const& end = IgnitionPoint;
        if (!path.CalculatePath(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ()) ||
            !(path.GetPathType() & PATHFIND_NORMAL) ||
            !end.IsInDist(path.GetActualEndPosition().x, path.GetActualEndPosition().y, path.GetActualEndPosition().z, 2.0f))
        {
            me->DespawnOrUnsummon();
            return;
        }

        me->CastSpell(me, GasbotMaster, true);
        me->CastSpell(me, GasStream, true);
        _moving = true;
        // The scene moves the bot along a scripted spline while its native
        // gas-stream channel is active. The path comes from the map's mesh.
        Movement::MoveSplineInit motion(*me);
        motion.MovebyPath(path.GetPath());
        motion.SetVelocity(2.6f);
        me->GetMotionMaster()->LaunchMoveSpline(std::move(motion), 1);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != EFFECT_MOTION_TYPE || point != 1 || !_moving || me->GetExactDist(&IgnitionPoint) > 2.0f)
            return;
        _moving = false;
        _ignition = 2000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_moving && !_ignition)
            return;

        Player* player = OwnerOnAttempt();
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!_ignition)
            return;
        if (_ignition > diff)
        {
            _ignition -= diff;
            return;
        }
        _ignition = 0;
        if (auto* channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL); channel && channel->GetSpellInfo()->Id == GasStream)
            me->InterruptSpell(CURRENT_CHANNELED_SPELL);

        if (me->CastSpell(me, Burst, true) != SPELL_CAST_OK ||
            me->CastSpell(me, KezanInsurance::Fire, true) != SPELL_CAST_OK || !me->HasAura(KezanInsurance::Fire))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _reporting = true;
        me->CastSpell(player, ReportFire, true);
        me->DespawnOrUnsummon(8000);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (!_reporting || spell->Id != ReportFire || !me->HasAura(KezanInsurance::Fire))
            return;
        Player* player = OwnerOnAttempt();
        if (target != player || !player || !Prepared(*player) || HasGasbotReceipt(*player))
            return;

        _reporting = false;
        auto* attempt = player->getQuestStatus(KezanInsurance::Quest);
        attempt->SavedScriptData |= GasbotFinished;
        player->KilledMonsterCredit(Gasbot, me->GetGUID());
    }

private:
    Player* OwnerOnAttempt()
    {
        auto* summon = me->ToTempSummon();
        auto* player = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        auto const scope = me->GetQuestObjectScope().lock();
        if (!player || !player->IsAlive() || player->HasPendingTeleport() || !player->InSamePhase(me) ||
            !me->IsWithinDistInMap(player, 100.0f) || !scope || scope->Cancelled || scope->Owner != player->GetGUID() ||
            player->GetQuestStatus(KezanInsurance::Quest) != QUEST_STATUS_INCOMPLETE ||
            scope->CancellationReceipt() != player->GetQuestCancellationReceipt(KezanInsurance::Quest))
            return nullptr;
        return player;
    }

    uint32 _ignition = 0;
    bool _moving = false;
    bool _reporting = false;
};
}

void AddSC_kezan_insurance()
{
    RegisterGameObjectAI(go_kezan_447_appliance);
    RegisterGameObjectAI(go_kezan_447_panel);
    RegisterCreatureAI(npc_kezan_447_gasbot);
}

void AddSC_kezan_bank()
{
    new spell_great_bank_heist();
    new spell_gen_bank_hacking_spell();
    new npc_hack_bank_controller();
    RegisterGameObjectAI(go_kezan_bank_vault);
}

namespace
{
struct go_kezan_yacht_boarding : GameObjectAI
{
    explicit go_kezan_yacht_boarding(GameObject* object) : GameObjectAI(object) {}

    bool GossipUse(Player* player) override
    {
        if (!KezanLifeSavings::CanBoard(*player, *go))
            return true;
        if (!player->GetVehicle())
        {
            player->CastSpell(go, go->GetGOInfo()->spellCaster.spell, true);
            return true;
        }

        auto const attempt = player->GetQuestCancellationReceipt(KezanLifeSavings::Quest);
        Position const departure = player->GetPosition();
        player->ExitVehicle(&departure);
        player->AddDelayedEvent(250, [player, attempt, guid = go->GetGUID()]
        {
            if (!player->IsInWorld() || !attempt || player->GetQuestCancellationReceipt(KezanLifeSavings::Quest) != attempt ||
                player->GetVehicle())
                return;
            if (auto* mortar = player->GetMap()->GetGameObject(guid); mortar && KezanLifeSavings::CanBoard(*player, *mortar))
                player->CastSpell(mortar, KezanLifeSavings::MortarCover, true);
        });
        return true;
    }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        return GossipUse(player);
    }
};

struct spell_kezan_yacht_boarding : SpellScript
{
    PrepareSpellScript(spell_kezan_yacht_boarding);

    void Board(SpellEffIndex /*effect*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || GetHitUnit() != player)
            return;

        auto* source = player->GetMap()->GetGameObject(GetOriginalTargetGUID());
        if (!source || player->GetVehicle() || !KezanLifeSavings::CanBoard(*player, *source) ||
            source->GetGOInfo()->spellCaster.spell != GetSpellInfo()->Id)
            return;

        uint32 const jump = source->GetEntry() == KezanLifeSavings::Mortar ? KezanLifeSavings::MortarJump : KezanLifeSavings::LadderJump;
        player->CastSpell(source, jump, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_yacht_boarding::Board, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class kezan_life_savings_login : public PlayerScript
{
public:
    kezan_life_savings_login() : PlayerScript("kezan_life_savings_login") {}

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        KezanLifeSavings::ResumeDeparture(*player);
    }
};
}

void AddSC_kezan_life_savings()
{
    RegisterGameObjectAI(go_kezan_yacht_boarding);
    RegisterSpellScript(spell_kezan_yacht_boarding);
    new kezan_life_savings_login();
}

void AddSC_kezan_footbomb()
{
    new npc_bilgewater_buccaneer_click();
    new npc_bilgewater_buccaneer();
    new npc_bilgewater_buccaneer_2();
    new npc_steamwheedle_shark();
    RegisterSpellScript(spell_kezan_footbomb_impact);
    RegisterSpellScript(spell_kezan_buccaneer_boarding);
    RegisterSpellScript(spell_kezan_goal_impact);
}

void AddSC_kezan_hot_rod()
{
    RegisterCreatureAI(npc_kezan_hot_rod);
    new npc_roling_friends();
    new npc_roling_friends_guard();
    RegisterSpellScript(spell_kezan_stolen_loot);
}

void AddSC_kezan_kajamite()
{
    new go_kajamite_deposit();
    RegisterSpellScript(spell_kezan_kajamite_bomb);
}

void AddSC_kezan()
{
    new npc_defiant_troll;
    AddSC_kezan_hot_rod();
    AddSC_kezan_footbomb();
    new spell_gen_stop_playing_current_music();
    new spell_gen_radio();
    AddSC_kezan_bank();
    AddSC_kezan_kajamite();
    AddSC_kezan_insurance();
    AddSC_kezan_life_savings();
}
