#pragma once

#include "QuestObjectScope.h"
#include "ShattrathIronStarSteering.h"
#include "ShattrathShipFlight.h"
#include "MoveSpline.h"
#include "Vehicle.h"
#include <bitset>

namespace ShattrathBattleship
{
    constexpr uint32 WeaponStep = 4;
    constexpr uint32 ConfrontationTree = 37500;
    constexpr uint32 ReachBattleshipEvent = 40692;
    constexpr uint32 DefeatMachinistEvent = 39193;
    constexpr uint32 KhadgarEntry = 77195;
    constexpr uint32 CannonEntry = 84229;
    constexpr uint32 MachinistEntry = 80962;
    constexpr uint32 VanguardEntry = 77202;
    constexpr uint32 GrenadierEntry = 84630;
    constexpr uint32 DeckBombEntry = 79443;
    constexpr uint32 CarryBomb = 169014;
    constexpr uint32 AimBomb = 169013;
    constexpr uint32 PlayerBombEntry = 84092;
    constexpr uint32 PlayerBombSummon = 168112;
    constexpr uint32 MachinistBomb = 84206;
    constexpr uint32 BombExplosion = 168118;
    constexpr uint32 NapalmBurn = 168126;
    constexpr uint32 NapalmThrower = 168127;
    constexpr uint32 BombFrenzy = 168367;
    constexpr uint32 SummonMachinistBomb = 168370;
    constexpr uint32 BombFuse = 168373;
    constexpr uint32 LobBomb = 168386;
    constexpr uint32 BombSummonProperties = 64;
    constexpr uint32 LockedFlags = UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE;
    inline Position const DeckLanding{3912.f, 2858.f, 19.0521f, 1.253f};
    inline Position const MachinistLanding{3918.f, 2952.f, 18.963f, 3.343f};
    inline Position const GuideOnDeck{3917.37f, 2941.37f, 18.963f, 5.015f};

    // Lifetime belongs to the instance. Its actor lifetimes stay with Map.
    class Encounter
    {
    public:
        Encounter(Map& map, ObjectGuid const& guide, ObjectGuid const& cannon)
            : _map(map), _guide(guide), _cannon(cannon) {}

        bool BindGuard(Creature const& guard, size_t slot)
        {
            if (slot >= _guards.size() || _guards[slot] || guard.GetMap() != &_map ||
                guard.GetEntry() != (slot % 2 ? GrenadierEntry : VanguardEntry) ||
                std::find(_guards.begin(), _guards.end(), guard.GetGUID()) != _guards.end())
                return false;
            _guards[slot] = guard.GetGUID();
            return true;
        }

        bool CanBeginTransfer(Player& rider, Creature const& guide, ObjectGuid const& pierGuide) const
        {
            auto* scenario = GetScenario();
            if (!scenario)
                return false;

            bool const weapons = scenario->GetCurrentStep() == WeaponStep;
            auto const* confrontation = sAchievementMgr->GetCriteriaTree(ConfrontationTree);
            return confrontation && scenario->GetAchievementMgr().IsCompletedCriteriaTree(confrontation) &&
                guide.GetMap() == &_map && guide.GetEntry() == KhadgarEntry && guide.GetGUID() == (weapons ? _guide : pierGuide) &&
                guide.IsAlive() && rider.InSamePhase(&guide) && rider.IsWithinDistInMap(&guide, INTERACTION_DISTANCE) &&
                (weapons ? IsEligible(rider) : CanCatchUp(rider, *scenario)) && _transfers.CanBegin(rider);
        }

        bool CanCatchUp(Player& rider, Scenario const& scenario) const
        {
            if (!_defeated || scenario.GetCurrentStep() <= WeaponStep || !IsPresent(rider))
                return false;

            return scenario.IsCompleted(false) ? rider.HasPendingShattrathReturn() : ShattrathIronStarSteering::HasBattleQuest(rider);
        }

        bool IsBoarded(Player& player) const
        {
            return GetWeaponStep() && IsEligible(player) && !player.HasPendingTeleport() && GetBoardingReceipt(player);
        }

        ShattrathShipFlight::Transfers::Receipt const* GetBoardingReceipt(Player& player) const
        {
            auto const boarded = _boarded.find(player.GetGUID());
            return boarded != _boarded.end() && StillAccepted(player, boarded->second) ? &boarded->second : nullptr;
        }

        bool BeginTransfer(Player& rider, Creature const& guide, ObjectGuid const& pierGuide)
        {
            return CanBeginTransfer(rider, guide, pierGuide) && _transfers.Begin(rider, QuestFor(rider));
        }

        bool FinishTransfer(Player& rider, uint32 diff = 0)
        {
            auto receipt = _transfers.Update(rider, diff);
            if (!receipt || !StillAccepted(rider, receipt))
                return false;

            auto* scenario = GetScenario();
            if (!scenario)
                return false;

            bool const weapons = scenario->GetCurrentStep() == WeaponStep;
            if (!(weapons ? IsEligible(rider) : CanCatchUp(rider, *scenario)))
                return false;

            _boarded.insert_or_assign(rider.GetGUID(), std::move(receipt));
            if (weapons)
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, ReachBattleshipEvent, 1, 0, &rider, &rider);
            return true;
        }

        void CancelTransfer(Player& rider, bool loggingOut)
        {
            _transfers.Cancel(rider, loggingOut, loggingOut);
        }

        void OnDeath(Creature& actor, Unit* killer)
        {
            auto* scenario = GetWeaponStep();
            auto* player = EligibleKiller(killer);
            if (!scenario || !player || actor.GetMap() != &_map || actor.IsAlive() ||
                !IsEligible(*player) || !player->InSamePhase(&actor) || !player->IsWithinDistInMap(&actor, 100.f))
                return;

            if (!IsBoarded(*player))
                return;

            if (actor.GetGUID() == _fighter && _landed && !_defeated)
            {
                _defeated = true;
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, DefeatMachinistEvent, 1, 0, &actor, player);
                if (auto* guide = _map.GetCreature(_guide); guide && guide->IsAlive())
                {
                    guide->SetHomePosition(GuideOnDeck);
                    guide->NearTeleportTo(GuideOnDeck);
                }
                return;
            }

            auto guard = std::find(_guards.begin(), _guards.end(), actor.GetGUID());
            if (guard != _guards.end())
                _guardDeaths.set(guard - _guards.begin());
        }

        TempSummon* TryLaunchMachinist()
        {
            if (_fighter || !_guardDeaths.all() || !GetWeaponStep())
                return nullptr;

            auto* cannon = _map.GetCreature(_cannon);
            auto* vehicle = cannon ? cannon->GetVehicleKit() : nullptr;
            auto* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
            if (!cannon || cannon->GetEntry() != CannonEntry || !passenger || !passenger->IsAlive() ||
                passenger->GetEntry() != MachinistEntry || !passenger->HasUnitTypeMask(UNIT_MASK_ACCESSORY))
                return nullptr;

            // The cannon supplies the jump origin. The fighter must resolve
            // combat with his own level and hit chance after leaving it.
            auto* fighter = _map.SummonCreature(MachinistEntry, passenger->GetPosition(), nullptr, 60000);
            if (!fighter)
                return nullptr;

            fighter->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
            fighter->SetFlag(UNIT_FIELD_FLAGS, LockedFlags);
            fighter->SetReactState(REACT_PASSIVE);
            _fighter = fighter->GetGUID();
            passenger->ExitVehicle();
            fighter->SetHomePosition(MachinistLanding);
            fighter->GetMotionMaster()->MoveJump(MachinistLanding.GetPositionX(), MachinistLanding.GetPositionY(),
                MachinistLanding.GetPositionZ(), 14.f, 8.f);
            return fighter;
        }

        bool FinishJump(Creature& fighter)
        {
            if (_landed || fighter.GetGUID() != _fighter || fighter.GetMap() != &_map || !fighter.IsAlive() ||
                !GetWeaponStep() || !fighter.movespline->Finalized() || fighter.GetExactDist(&MachinistLanding) > 1.f)
                return false;

            _landed = true;
            fighter.RemoveFlag(UNIT_FIELD_FLAGS, LockedFlags);
            fighter.SetReactState(REACT_AGGRESSIVE);
            return true;
        }

        bool IsMachinistFighting(Creature const& fighter) const
        {
            return _landed && !_defeated && fighter.GetGUID() == _fighter && fighter.GetMap() == &_map &&
                fighter.IsAlive() && fighter.isInCombat() && GetWeaponStep();
        }

        void UpdateMachinist(Creature& fighter, uint32 diff)
        {
            auto* victim = fighter.getVictim();
            if (!IsMachinistFighting(fighter) || !victim || !IsMachinistTarget(fighter, *victim))
            {
                if (_machinistEngaged)
                {
                    _machinistEngaged = false;
                    if (auto* target = ObjectAccessor::GetUnit(fighter, _frenzyTarget))
                        target->RemoveAurasDueToSpell(BombFrenzy, fighter.GetGUID());
                    _frenzyTarget.Clear();
                    ClearMachinistBombs();
                }
                return;
            }

            if (!_machinistEngaged)
            {
                _machinistEngaged = true;
                _napalmTimer = 6000;
                _bombTimer = 10000;
                _frenzyRetry = 0;
            }
            std::erase_if(_machinistBombs, [this](ObjectGuid const& guid) { return !_map.GetCreature(guid); });
            _napalmTimer -= std::min(_napalmTimer, diff);
            _bombTimer -= std::min(_bombTimer, diff);
            _frenzyRetry -= std::min(_frenzyRetry, diff);
            if (fighter.HasUnitState(UNIT_STATE_CASTING))
                return;

            if (!_frenzyTarget && !_frenzyRetry && fighter.HealthBelowPct(20))
            {
                if (fighter.CastSpell(victim, BombFrenzy, false) == SPELL_CAST_OK)
                {
                    _frenzyTarget = victim->GetGUID();
                    fighter.AI()->Talk(4);
                    return;
                }
                _frenzyRetry = 1000;
            }

            if (!_napalmTimer && fighter.GetExactDist(victim) <= sSpellMgr->GetSpellInfo(NapalmBurn)->GetEffect(EFFECT_0)->CalcRadius(&fighter))
            {
                fighter.StopMoving();
                fighter.SetFacingTo(victim);
                if (fighter.CastSpell(&fighter, NapalmThrower, false) == SPELL_CAST_OK)
                {
                    _napalmTimer = 15000;
                    return;
                }
                _napalmTimer = 1000;
            }
            if (!_bombTimer)
                _bombTimer = LobAt(fighter, *victim) ? urand(10000, 12000) : 1000;
        }

        bool LobAt(Creature& fighter, Unit& victim, bool triggered = false) const
        {
            if (!IsMachinistFighting(fighter) || !IsMachinistTarget(fighter, victim) ||
                !fighter.IsWithinDistInMap(&victim, 40.f) || !fighter.IsWithinLOSInMap(&victim))
                return false;
            return fighter.CastSpell(victim.GetPosition(), LobBomb, triggered) == SPELL_CAST_OK;
        }

        void ArmBomb(Creature& fighter, Position const& impact)
        {
            if (!IsMachinistFighting(fighter) || !_machinistEngaged)
                return;

            auto const* properties = sSummonPropertiesStore.LookupEntry(BombSummonProperties);
            auto* bomb = properties ? _map.SummonCreature(MachinistBomb, impact, properties, 8000, &fighter,
                ObjectGuid::Empty, SummonMachinistBomb) : nullptr;
            if (!bomb)
                return;

            bomb->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            bomb->SetReactState(REACT_PASSIVE);
            _machinistBombs.insert(bomb->GetGUID());
            // The lob has already landed. Apply the fuse to the resulting actor,
            // instead of launching the projectile spell again at the bomb itself.
            if (!bomb->AddAura(BombFuse, bomb))
            {
                _machinistBombs.erase(bomb->GetGUID());
                bomb->DespawnOrUnsummon();
                return;
            }
            bomb->SetFlag(UNIT_FIELD_FLAGS, LockedFlags);
        }

        bool IsArmedBomb(Creature const& bomb) const
        {
            auto* fighter = _map.GetCreature(_fighter);
            return fighter && IsMachinistFighting(*fighter) && _machinistEngaged &&
                bomb.GetMap() == &_map && _machinistBombs.contains(bomb.GetGUID());
        }

        bool IsMachinistTarget(WorldObject const& source, Unit& target) const
        {
            auto* owner = target.GetCharmerOrOwnerPlayerOrPlayerItself();
            return target.IsAlive() && owner && IsBoarded(*owner) && source.InSamePhase(&target);
        }

        void ClearMachinistBombs()
        {
            for (auto const& guid : _machinistBombs)
                if (auto* bomb = _map.GetCreature(guid))
                    bomb->DespawnOrUnsummon();
            _machinistBombs.clear();
        }

    private:
        static Player* EligibleKiller(Unit* killer)
        {
            if (!killer)
                return nullptr;
            if (auto* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                return player;

            auto* bomb = killer->ToTempSummon();
            if (!bomb || bomb->GetEntry() != PlayerBombEntry ||
                bomb->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != PlayerBombSummon)
                return nullptr;
            auto* summoner = bomb->GetSummoner();
            return summoner ? summoner->ToPlayer() : nullptr;
        }

        static uint32 QuestFor(Player const& player)
        {
            return player.GetTeam() == HORDE ? 33731 : 34099;
        }

        bool StillAccepted(Player& player, std::shared_ptr<QuestCancellationReceipt const> const& receipt) const
        {
            return receipt && !receipt->load(std::memory_order_acquire) && receipt == player.GetQuestCancellationReceipt(QuestFor(player));
        }

        bool IsPresent(Player& player) const
        {
            return player.IsInWorld() && player.GetMap() == &_map && player.IsAlive() && player.CanContact() &&
                !player.IsSpectator();
        }

        bool IsEligible(Player& player) const
        {
            return IsPresent(player) && ShattrathIronStarSteering::HasBattleQuest(player);
        }

        Scenario* GetScenario() const
        {
            if (_map.GetId() != ShattrathIronStarSteering::MapId)
                return nullptr;
            auto* scenario = sScenarioMgr->GetScenario(_map.GetInstanceId());
            return scenario && scenario->GetMap() == &_map && scenario->GetScenarioId() == ShattrathIronStarSteering::ScenarioId ? scenario : nullptr;
        }

        Scenario* GetWeaponStep() const
        {
            auto* scenario = GetScenario();
            return scenario && scenario->GetCurrentStep() == WeaponStep ? scenario : nullptr;
        }

        Map& _map;
        ObjectGuid _guide;
        ObjectGuid _cannon;
        ObjectGuid _fighter;
        std::array<ObjectGuid, 6> _guards{};
        std::bitset<6> _guardDeaths;
        ShattrathShipFlight::Transfers _transfers{ShattrathShipFlight::Ship::Outer, DeckLanding};
        std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _boarded;
        std::unordered_set<ObjectGuid> _machinistBombs;
        uint32 _napalmTimer = 0;
        uint32 _bombTimer = 0;
        uint32 _frenzyRetry = 0;
        bool _machinistEngaged = false;
        ObjectGuid _frenzyTarget;
        bool _landed = false;
        bool _defeated = false;
    };
}
