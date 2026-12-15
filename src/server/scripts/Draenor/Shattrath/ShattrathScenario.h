#pragma once

#include "GameObjectAI.h"
#include "GossipDef.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "ShattrathConfrontation.h"
#include "ShattrathEntry.h"
#include "ShattrathFlagship.h"
#include "SpellScript.h"
#include "Vehicle.h"

namespace BattleForShattrath
{
using namespace ShattrathIronStarSteering;

constexpr uint32 Thaelin = 77192;
constexpr uint32 Gazlowe = 77191;
constexpr uint32 TimeStop = 167264;
constexpr uint32 TimeStopEvent = 41623;
constexpr uint32 TimeStopStep = 3;
constexpr uint32 ThaelinMenu = 17094;
constexpr uint32 HarborMenu = 16850;
constexpr uint32 BattleshipMenu = 65013;
constexpr uint32 FlagshipMenu = 65014;
constexpr uint32 KillingBlow = 177698;
inline Position const StarOrigin{3040.50f, 2826.12f, 67.1028f, 1.57181f};
inline Position const ThaelinOrigin{3042.79f, 2823.98f, 67.1028f, 2.39338f};
inline Position const GazloweOrigin{3038.81f, 2823.f, 67.1969f, 0.91941f};
inline Position const HarborGuide{3451.319f, 3126.357f, 20.2411f, 0.f};
inline Position const DefenseGuide{3507.f, 3128.f, 1.80f, 0.f};
inline Position const CannonPosition{3910.99f, 2966.78f, 18.51f, 3.343f};

class Instance : public InstanceScript
{
public:
    explicit Instance(InstanceMap* map) : InstanceScript(map) {}

    void OnPlayerEnter(Player* player) override
    {
        // The Scenario constructor consumes this selector for the first arrival only.
        if (player->GetScenarioId() == ScenarioId && GetBattle())
            player->SetScenarioId(0);

        auto savedBoarding = _boardedLogouts.extract(player->GetGUID());
        if (savedBoarding && player->GetSession()->PlayerLoading() && player->GetScenarioLoginInstance() == instance->GetInstanceId())
            player->AdoptQuestCancellationReceipt(player->GetTeam() == HORDE ? ShattrathEntry::HordeQuest : ShattrathEntry::AllianceQuest,
                savedBoarding.mapped());
    }

    void OnPlayerLeave(Player* player) override
    {
        CancelShipTransfer(*player, false);
        ClearBombAuras(*player);
    }

    void CancelShipTransfer(Player& player, bool loggingOut)
    {
        if (_battleship)
            _battleship->CancelTransfer(player, loggingOut);
        if (_finale)
            _finale->CancelTransfer(player, loggingOut);
    }

    void BeforeLogout(Player& player)
    {
        CancelShipTransfer(player, true);
        if (player.HasPendingTeleport())
        {
            // SaveToDB drops the instance ID of a pending teleport. Keep the ship
            // position and issue the already earned quay transfer after login.
            if (!player.IsBeingTeleportedNear() || !_returnToPier.contains(player.GetGUID()) ||
                player.GetTeleportDest().GetMapId() != MapId ||
                player.GetTeleportDest().GetExactDist(&ShattrathFlagship::PortalPosition) >= 0.1f)
                return;
            player.SetSemaphoreTeleportNear(false);
        }

        // A live instance can retain boarding while the saved player loses transient quest objects.
        auto const* receipt = _finale ? _finale->GetBoardingReceipt(player) : nullptr;
        if (!receipt && _battleship)
            receipt = _battleship->GetBoardingReceipt(player);
        if (receipt)
            _boardedLogouts.insert_or_assign(player.GetGUID(), *receipt);
        if (_finale && _finale->IsBoarded(player) && player.HasPendingShattrathReturn())
        {
            _finale->InterruptMovieForLogout(player);
            player.RecordScenarioEntrance();
        }
    }

    void Update(uint32 diff) override
    {
        auto* scenario = GetBattle();
        if (!scenario)
            return;

        if (_battleship || _finale)
            for (auto const& ref : instance->GetPlayers())
                if (auto* player = ref.getSource())
                {
                    if (_battleship)
                        _battleship->FinishTransfer(*player, diff);
                    if (_finale)
                        _finale->FinishTransfer(*player, diff);
                }

        auto const step = scenario->GetCurrentStep();
        if (step <= HarborStep)
            UpdateRide(*scenario);
        if (step == TimeStopStep)
            UpdateDefense(diff);
        if (step == ShattrathBattleship::WeaponStep)
            UpdateBattleship(diff);
        if (step >= ShattrathFlagship::Step)
            UpdateFlagship(*scenario, diff);
        if (!scenario->IsCompleted(false) && (step > HarborStep || (step == HarborStep && HarborReached(*scenario))))
            BringWaitingPlayersToGroup(step);
    }

    void ProcessEvent(WorldObject* source, uint32 event) override
    {
        auto* scenario = GetBattle();
        auto* guide = source ? source->ToCreature() : nullptr;
        if (event != TimeStopEvent || !guide || guide->GetGUID() != _khadgar || guide->GetMap() != instance ||
            !scenario || scenario->GetCurrentStep() != TimeStopStep || !_timeStopStarted)
            return;

        auto* witness = FindAdmittedNear(*guide, 70.f);
        if (!witness)
            return;

        _timeStopStarted = false;
        for (auto const& guid : _attackers)
            if (auto* creature = instance->GetCreature(guid))
                creature->DespawnOrUnsummon();
        _attackers.clear();
        scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, event, 1, 0, guide, witness);
    }

    void CreatureDies(Creature* creature, Unit* killer) override
    {
        if (_battleship && creature)
            _battleship->OnDeath(*creature, killer);
    }

    uint32 MenuFor(Player& player, Creature const& guide) const
    {
        auto* scenario = GetBattle();
        if (!scenario || !guide.IsAlive() || player.HasPendingTeleport() ||
            !player.InSamePhase(&guide) || !player.IsWithinDistInMap(&guide, INTERACTION_DISTANCE) ||
            !player.IsWithinLOSInMap(&guide))
            return 0;

        if (_battleship && _battleship->CanBeginTransfer(player, guide, _pierGuide))
            return BattleshipMenu;
        if (scenario->IsCompleted(false))
            return _finale && _finale->CanBeginTransfer(player, guide) ? FlagshipMenu : 0;
        if (!Admitted(player))
            return 0;

        auto const step = scenario->GetCurrentStep();
        if (guide.GetGUID() == _thaelin)
            return step == 0 ? ThaelinMenu : 0;
        if (guide.GetGUID() != _khadgar)
            return 0;
        if (step == HarborStep && HarborReached(*scenario))
            return HarborMenu;
        if (_finale && _finale->CanBeginTransfer(player, guide))
            return FlagshipMenu;
        return 0;
    }

    void SelectMenu(Player& player, Creature& guide, uint32 menu)
    {
        if (!menu || menu != MenuFor(player, guide))
            return;

        auto* scenario = GetBattle();
        switch (menu)
        {
            case ThaelinMenu:
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 42809, 1, 0, &guide, &player);
                break;
            case HarborMenu:
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 42109, 1, 0, &guide, &player);
                break;
            case BattleshipMenu:
                _battleship->BeginTransfer(player, guide, _pierGuide);
                break;
            case FlagshipMenu:
                _finale->BeginTransfer(player, guide);
                break;
            default:
                return;
        }
        player.PlayerTalkClass->ClearMenus();
        player.PlayerTalkClass->SendCloseGossip();
    }

    void RemoveMark(Creature& blackhand, Player& target, bool expired)
    {
        if (_finale)
            _finale->RemoveMark(blackhand, target, expired);
    }

    bool CanPickUpBomb(Creature const& bomb, Player& player) const
    {
        return _battleship && _battleship->IsBoarded(player) && IsDeckBomb(bomb) &&
            bomb.IsAlive() && bomb.IsInWorld() && bomb.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
            !player.HasAura(ShattrathBattleship::CarryBomb) && !player.HasAura(ShattrathBattleship::AimBomb) &&
            player.InSamePhase(&bomb) && player.IsWithinDistInMap(&bomb, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&bomb);
    }

    void PickUpBomb(Creature& bomb, Player& player)
    {
        if (!CanPickUpBomb(bomb, player))
            return;
        auto const result = player.CastSpell(&player, ShattrathBattleship::CarryBomb, true);
        if (result == SPELL_CAST_OK && player.HasAura(ShattrathBattleship::CarryBomb))
        {
            bomb.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }
    }

    bool CanThrowBomb(Player& player) const
    {
        return _battleship && _battleship->IsBoarded(player) &&
            player.HasAura(ShattrathBattleship::CarryBomb) && player.HasAura(ShattrathBattleship::AimBomb);
    }

    ShattrathBattleship::Encounter* GetBattleship() const { return _battleship.get(); }

    static void ClearBombAuras(Player& player)
    {
        player.RemoveAurasDueToSpell(ShattrathBattleship::CarryBomb);
        player.RemoveAurasDueToSpell(ShattrathBattleship::AimBomb);
    }

    Creature* KillingBlowTarget(Unit const& caster) const
    {
        if (_flagshipIntro != FlagshipIntro::Casting || caster.GetGUID() != _blackhand)
            return nullptr;
        auto* orgrim = instance->GetCreature(_orgrim);
        return orgrim && orgrim->IsAlive() && caster.InSamePhase(orgrim) ? orgrim : nullptr;
    }

    void KillingBlowLanded(Unit const& caster, Unit& target)
    {
        if (KillingBlowTarget(caster) == &target && !target.movespline->Finalized())
            _flagshipIntro = FlagshipIntro::KnockedBack;
    }

    bool UsePortal(Player& player, GameObject const& portal)
    {
        return _finale && portal.GetGUID() == _portal && _finale->UseExit(player, portal);
    }

private:
    enum class FlagshipIntro { Waiting, Warned, Casting, KnockedBack, Finished, Failed };

    bool IsDeckBomb(Creature const& bomb) const
    {
        return bomb.GetMap() == instance && bomb.GetEntry() == ShattrathBattleship::DeckBombEntry &&
            std::find(_deckBombs.begin(), _deckBombs.end(), bomb.GetGUID()) != _deckBombs.end();
    }

    void BringWaitingPlayersToGroup(uint32 step)
    {
        // The party uses a single Iron Star. Once it has landed, players still at the
        // entrance can join the group without replaying or receiving any shared criteria.
        Position const& checkpoint = step >= ShattrathFlagship::Step ? ShattrathBattleship::DeckLanding : HarborLanding;
        for (auto const& ref : instance->GetPlayers())
            if (auto* player = ref.getSource(); player && Admitted(*player) && !player->HasPendingTeleport() &&
                player->GetUnitBeingMoved() == player && !player->GetVehicle() && !player->GetTransport() &&
                player->GetExactDist(&StarOrigin) < 30.f)
                player->TeleportTo(MapId, &checkpoint);
    }

    Scenario* GetBattle() const
    {
        auto* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
        return scenario && scenario->GetMap() == instance && scenario->GetScenarioId() == ScenarioId ? scenario : nullptr;
    }

    bool Admitted(Player& player) const
    {
        return player.GetMap() == instance && player.IsInWorld() && player.IsAlive() && !player.IsSpectator() &&
            player.CanContact() && HasBattleQuest(player);
    }

    Player* FindAdmittedNear(WorldObject const& object, float range) const
    {
        for (auto const& ref : instance->GetPlayers())
            if (auto* player = ref.getSource(); player && Admitted(*player) && !player->HasPendingTeleport() &&
                player->InSamePhase(&object) && player->IsWithinDistInMap(&object, range))
                return player;
        return nullptr;
    }

    Creature* Publish(ObjectGuid& guid, uint32 entry, Position const& location, bool passive = true)
    {
        if (auto* actor = instance->GetCreature(guid))
            return actor;
        instance->LoadGrid(location.GetPositionX(), location.GetPositionY());
        auto* actor = instance->SummonCreature(entry, location);
        if (!actor)
            return nullptr;
        guid = actor->GetGUID();
        actor->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
        actor->SetHomePosition(location);
        actor->setActive(true);
        if (passive)
            actor->SetReactState(REACT_PASSIVE);
        return actor;
    }

    void UpdateRide(Scenario& scenario)
    {
        uint32 const step = scenario.GetCurrentStep();
        if (step == 0)
        {
            Publish(_thaelin, Thaelin, ThaelinOrigin);
            Publish(_gazlowe, Gazlowe, GazloweOrigin);
        }
        if (step < HarborStep || !HarborReached(scenario))
        {
            auto* source = Publish(_starSource, SourceEntry, StarOrigin);
            if (source && step >= EntryStep)
                UpdateStar(*source);
        }
        if (step == HarborStep && HarborReached(scenario))
            Publish(_khadgar, ShattrathBattleship::KhadgarEntry, HarborGuide);
    }

    void UpdateStar(Creature& source)
    {
        if (_landingRider)
        {
            if (auto* rider = ObjectAccessor::FindPlayer(instance, _landingRider))
            {
                if (rider->HasPendingTeleport())
                    return;
                _arrival.Finish(*rider);
            }
            _landingRider.Clear();
            _arrival = {};
            return;
        }

        if (_starRider)
        {
            auto* rider = ObjectAccessor::FindPlayer(instance, _starRider);
            auto* creature = instance->GetCreature(_riddenStar);
            auto* star = creature ? creature->ToTempSummon() : nullptr;
            if (!rider || !star || !Admitted(*rider) || rider->GetCharmGUID() != _riddenStar)
            {
                if (rider && star)
                    End(*rider, source, *star);
                source.RemoveAurasDueToSpell(Controller, _starRider);
                _starRider.Clear();
                _riddenStar.Clear();
            }
            else if (_arrival.Start(*rider, source, *star))
            {
                _landingRider = _starRider;
                _starRider.Clear();
                _riddenStar.Clear();
            }
            return;
        }

        auto const* stars = source.GetSummonList(ControlledEntry);
        if (!stars || stars->empty())
            return;
        for (auto const& ref : instance->GetPlayers())
        {
            auto* rider = ref.getSource();
            if (!rider || !source.HasAura(Controller, rider->GetGUID()))
                continue;
            for (auto const& guid : *stars)
            {
                auto* creature = instance->GetCreature(guid);
                if (auto* star = creature ? creature->ToTempSummon() : nullptr; star && Begin(*rider, source, *star))
                {
                    _starRider = rider->GetGUID();
                    _riddenStar = star->GetGUID();
                    return;
                }
            }
            source.RemoveAurasDueToSpell(Controller, rider->GetGUID());
            return;
        }
    }

    void UpdateDefense(uint32 diff)
    {
        auto* guide = Publish(_khadgar, ShattrathBattleship::KhadgarEntry, HarborGuide);
        auto* witness = guide ? FindAdmittedNear(*guide, 70.f) : nullptr;
        if (!witness)
        {
            if (guide && _timeStopStarted)
                guide->CastStop();
            _timeStopStarted = false;
            return;
        }

        if (guide->GetExactDist(&DefenseGuide) > 3.f)
        {
            if (guide->movespline->Finalized())
            {
                guide->SetHomePosition(DefenseGuide);
                guide->GetMotionMaster()->MovePoint(1, DefenseGuide);
            }
            return;
        }
        if (guide->FindCurrentSpellBySpellId(TimeStop))
        {
            UpdateAttackers(*witness, diff);
            return;
        }
        if (_defenseRetry > diff)
        {
            _defenseRetry -= diff;
            return;
        }
        _defenseRetry = 3000;
        _timeStopStarted = guide->CastSpell(guide, TimeStop, false) == SPELL_CAST_OK;
    }

    void UpdateAttackers(Player& target, uint32 diff)
    {
        if (_nextWave > diff)
        {
            _nextWave -= diff;
            return;
        }
        _nextWave = 16000;
        std::erase_if(_attackers, [&](ObjectGuid const& guid) { return !instance->GetCreature(guid); });
        if (_attackers.size() >= 9)
            return;
        static std::array<std::pair<uint32, Position>, 3> const wave{{
            {83805, {3551.82f, 3137.43f, 2.03268f, 3.36754f}},
            {83806, {3546.32f, 3132.17f, 2.03266f, 3.21308f}},
            {83807, {3550.47f, 3125.58f, 2.03267f, 3.36453f}}
        }};
        for (auto const& [entry, start] : wave)
        {
            instance->LoadGrid(start.GetPositionX(), start.GetPositionY());
            if (auto* creature = instance->SummonCreature(entry, start, nullptr, 10000))
            {
                creature->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                _attackers.push_back(creature->GetGUID());
                creature->AI()->AttackStart(&target);
            }
        }
    }

    void UpdateBattleship(uint32 diff)
    {
        using namespace ShattrathConfrontation;
        auto* guide = Publish(_khadgar, ShattrathBattleship::KhadgarEntry, HarborGuide);
        if (!guide)
            return;
        if (!_exchange)
        {
            if (guide->GetExactDist(&Pier) > 3.f)
            {
                if (_pierRetry > diff)
                    _pierRetry -= diff;
                else if (guide->movespline->Finalized())
                {
                    _pierRetry = 5000;
                    instance->LoadGrid(Pier.GetPositionX(), Pier.GetPositionY());
                    guide->GetMotionMaster()->MovePoint(1, Pier);
                }
                return;
            }

            auto* blackhand = Publish(_blackhand, Blackhand, BlackhandAtBow);
            auto* orgrim = Publish(_orgrim, Orgrim, OrgrimAtBow);
            auto* yrel = Publish(_yrel, Yrel, {3603.48f, 3049.06f, 1.95f, 0.243f});
            auto* maraad = Publish(_maraad, Maraad, {3604.44f, 3045.18f, 1.97f, 0.243f});
            auto* durotan = Publish(_durotan, Durotan, {3601.56f, 3056.82f, 1.95f, 0.243f});
            if (!blackhand || !orgrim || !yrel || !maraad || !durotan)
                return;
            _exchange = std::make_unique<Exchange>(*instance, *guide, *blackhand, *orgrim, *yrel, *maraad, *durotan);
        }
        if (auto* witness = FindAdmittedNear(*guide, 35.f))
            _exchange->Start(*witness);
        _exchange->Update(diff);

        auto const* confrontation = sAchievementMgr->GetCriteriaTree(ShattrathBattleship::ConfrontationTree);
        if (!confrontation || !GetBattle()->GetAchievementMgr().IsCompletedCriteriaTree(confrontation))
            return;
        if (!_battleship)
        {
            auto* cannon = Publish(_cannon, ShattrathBattleship::CannonEntry, CannonPosition);
            if (!cannon || !cannon->GetVehicleKit() || !cannon->GetVehicleKit()->GetPassenger(0))
                return;
            _battleship = std::make_unique<ShattrathBattleship::Encounter>(*instance, _khadgar, _cannon);
        }
        PublishDeckBombs();
        PublishDeckGuards();
        if (!_fighter)
            if (auto* fighter = _battleship->TryLaunchMachinist())
                _fighter = fighter->GetGUID();
        if (auto* fighter = instance->GetCreature(_fighter))
        {
            _battleship->FinishJump(*fighter);
            _battleship->UpdateMachinist(*fighter, diff);
        }
    }

    void PublishDeckBombs()
    {
        static std::array<Position, 9> const positions{{
            {3920.92f, 2874.69f, 21.691f, 0.f}, {3908.14f, 2902.05f, 19.2355f, 5.21494f},
            {3905.92f, 2924.09f, 18.7794f, 5.21494f}, {3933.95f, 2930.09f, 19.2051f, 5.21494f},
            {3921.05f, 2877.67f, 18.7825f, 5.21494f}, {3935.16f, 2916.70f, 19.8329f, 5.21494f},
            {3942.24f, 2880.23f, 19.9324f, 5.21494f}, {3940.39f, 2883.12f, 18.7794f, 0.f},
            {3944.70f, 2910.12f, 18.7794f, 5.21494f}
        }};
        for (size_t i = 0; i < positions.size(); ++i)
            if (!_deckBombs[i])
                Publish(_deckBombs[i], ShattrathBattleship::DeckBombEntry, positions[i]);
            else if (auto* bomb = instance->GetCreature(_deckBombs[i]); bomb &&
                !bomb->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
                bomb->DespawnOrUnsummon();
    }

    void PublishDeckGuards()
    {
        if (_boundGuards.all())
            return;
        static std::array<Position, 6> const positions{{
            {3917.30f, 2879.10f, 18.70f, 4.f}, {3927.70f, 2894.70f, 18.70f, 4.f},
            {3938.10f, 2905.00f, 18.70f, 4.f}, {3945.10f, 2905.00f, 18.70f, 4.f},
            {3920.30f, 2921.50f, 18.70f, 4.f}, {3927.70f, 2920.70f, 18.70f, 4.f}
        }};
        for (size_t i = 0; i < positions.size(); ++i)
            if (!_boundGuards.test(i))
                if (auto* actor = Publish(_guards[i], i % 2 ? ShattrathBattleship::GrenadierEntry : ShattrathBattleship::VanguardEntry,
                    positions[i], false); actor && _battleship->BindGuard(*actor, i))
                    _boundGuards.set(i);
    }

    void UpdateFlagship(Scenario& scenario, uint32 diff)
    {
        using namespace ShattrathFlagship;
        if (_battleship && !instance->GetCreature(_pierGuide))
            for (auto const& ref : instance->GetPlayers())
                if (auto* player = ref.getSource(); player && player->GetExactDist(&ShattrathConfrontation::Pier) < 20.f &&
                    _battleship->CanCatchUp(*player, scenario))
                {
                    // Keep the first authored flight available after the main guide moves to the outer deck.
                    Publish(_pierGuide, ShattrathBattleship::KhadgarEntry, ShattrathConfrontation::Pier);
                    break;
                }

        auto* blackhand = instance->GetCreature(_blackhand);
        if (!blackhand)
            return;
        if (!_finale)
        {
            if (_battleship)
                _battleship->ClearMachinistBombs();
            for (auto const& guid : _deckBombs)
                if (auto* bomb = instance->GetCreature(guid))
                    bomb->DespawnOrUnsummon();
            for (auto const& ref : instance->GetPlayers())
                if (auto* player = ref.getSource())
                    ClearBombAuras(*player);
            _finale = std::make_unique<Finale>(*instance, _blackhand, _khadgar);
        }
        _finale->Update(diff);
        if (!scenario.IsCompleted(false))
        {
            PublishCovers();
            if (!UpdateFlagshipIntro(*blackhand, diff))
                return;
            if (_markRetry > diff)
                _markRetry -= diff;
            else
            {
                _markRetry = 3000;
                for (auto const& ref : instance->GetPlayers())
                    if (auto* player = ref.getSource(); player && _finale->BeginMark(*blackhand, *player))
                    {
                        _markRetry = 9000;
                        break;
                    }
            }
            return;
        }

        for (auto const& ref : instance->GetPlayers())
            if (auto* player = ref.getSource(); player && player->CanContact() && !player->HasPendingTeleport())
            {
                if (_finale->FinishMovie(*player))
                    _returnToPier.insert(player->GetGUID());
                else
                    _finale->BeginMovie(*player);
                // The authored exit portal is on the quay below the flagship.
                if (auto returning = _returnToPier.find(player->GetGUID()); returning != _returnToPier.end())
                {
                    if (!player->HasPendingShattrathReturn() || !_finale->IsBoarded(*player) || player->GetExactDist(&PortalPosition) < 3.f)
                        _returnToPier.erase(returning);
                    else
                        player->TeleportTo(MapId, &PortalPosition);
                }
            }
        if (!_portal)
        {
            instance->LoadGrid(PortalPosition.GetPositionX(), PortalPosition.GetPositionY());
            float const facing = PortalPosition.GetOrientation();
            if (auto* portal = instance->SummonGameObject(PortalEntry, PortalPosition, facing, 0.f, 0.f,
                std::sin(facing * 0.5f), std::cos(facing * 0.5f), 0))
                _portal = portal->GetGUID();
        }
    }

    bool UpdateFlagshipIntro(Creature& blackhand, uint32 diff)
    {
        if (_flagshipIntro == FlagshipIntro::Finished)
            return true;
        if (_flagshipIntro == FlagshipIntro::Failed)
            return false;

        auto* orgrim = instance->GetCreature(_orgrim);
        auto* durotan = instance->GetCreature(_durotan);
        if (!orgrim || !orgrim->IsAlive() || !durotan || !durotan->IsAlive())
            return false;

        if (_flagshipIntro == FlagshipIntro::Waiting)
        {
            for (auto const& ref : instance->GetPlayers())
                if (auto* player = ref.getSource(); player && Admitted(*player) && _finale->IsBoarded(*player) &&
                    !player->HasPendingTeleport() && player->InSamePhase(&blackhand) && player->GetExactDist(&blackhand) < 70.f)
                {
                    sCreatureTextMgr->SendChat(&blackhand, 12);
                    _flagshipIntro = FlagshipIntro::Warned;
                    _killingBlowDelay = 2200;
                    break;
                }
            return false;
        }

        if (_flagshipIntro == FlagshipIntro::KnockedBack)
        {
            if (!orgrim->movespline->Finalized())
                return false;
            blackhand.Kill(orgrim, false);
            sCreatureTextMgr->SendChat(&blackhand, 13);
            sCreatureTextMgr->SendChat(durotan, 12);
            _flagshipIntro = FlagshipIntro::Finished;
            return true;
        }

        if (_killingBlowDelay > diff)
        {
            _killingBlowDelay -= diff;
            return false;
        }

        _flagshipIntro = FlagshipIntro::Casting;
        blackhand.CastSpell(orgrim, KillingBlow, true);
        if (_flagshipIntro == FlagshipIntro::Casting)
        {
            if (++_killingBlowAttempts < 3)
            {
                _flagshipIntro = FlagshipIntro::Warned;
                _killingBlowDelay = 2000;
            }
            else
            {
                _flagshipIntro = FlagshipIntro::Failed;
                TC_LOG_ERROR("scripts", "Shattrath instance %u: Killing Blow did not move its Orgrim actor", instance->GetInstanceId());
            }
        }
        return false;
    }

    void PublishCovers()
    {
        if (_boundCover.all())
            return;
        static std::array<Position, 4> const positions{{
            {3657.18f, 3063.18f, 18.146f, 0.f}, {3674.37f, 3075.38f, 18.146f, 0.f},
            {3669.17f, 3043.10f, 18.146f, 0.f}, {3687.12f, 3054.93f, 18.146f, 0.f}
        }};
        for (size_t i = 0; i < positions.size(); ++i)
            if (!_boundCover.test(i))
                if (auto* cover = Publish(_covers[i], ShattrathFlagship::IronStar, positions[i]); cover && _finale->BindCover(*cover, i))
                    _boundCover.set(i);
    }

    ObjectGuid _thaelin, _gazlowe, _starSource, _starRider, _riddenStar, _landingRider;
    ObjectGuid _khadgar, _pierGuide, _blackhand, _orgrim, _yrel, _maraad, _durotan, _cannon, _fighter, _portal;
    HarborArrival _arrival;
    std::unique_ptr<ShattrathConfrontation::Exchange> _exchange;
    std::unique_ptr<ShattrathBattleship::Encounter> _battleship;
    std::unique_ptr<ShattrathFlagship::Finale> _finale;
    std::unordered_map<ObjectGuid, ShattrathShipFlight::Transfers::Receipt> _boardedLogouts;
    std::array<ObjectGuid, 6> _guards{};
    std::array<ObjectGuid, 9> _deckBombs{};
    std::array<ObjectGuid, 4> _covers{};
    std::bitset<6> _boundGuards;
    std::bitset<4> _boundCover;
    std::unordered_set<ObjectGuid> _returnToPier;
    std::vector<ObjectGuid> _attackers;
    uint32 _defenseRetry = 0;
    uint32 _nextWave = 6000;
    uint32 _pierRetry = 0;
    uint32 _markRetry = 0;
    uint32 _killingBlowDelay = 0;
    uint8 _killingBlowAttempts = 0;
    FlagshipIntro _flagshipIntro = FlagshipIntro::Waiting;
    bool _timeStopStarted = false;
};

class instance_battle_for_shattrath : public InstanceMapScript
{
public:
    instance_battle_for_shattrath() : InstanceMapScript("instance_battle_for_shattrath", MapId) {}
    InstanceScript* GetInstanceScript(InstanceMap* map) const override { return new Instance(map); }
};

Instance* GetController(WorldObject const& object)
{
    return object.GetMapId() == MapId ? dynamic_cast<Instance*>(object.GetInstanceScript()) : nullptr;
}

struct GuideAI : NullCreatureAI
{
    explicit GuideAI(Creature* creature) : NullCreatureAI(creature) {}

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& shown = player->PlayerTalkClass->GetGossipMenu();
        auto const* item = shown.GetItem(option);
        if (option || !item || shown.GetMenuId() != menu || item->Sender != me->GetGUIDLow() || item->Action != menu)
            return;
        if (auto* controller = GetController(*me))
            controller->SelectMenu(*player, *me, menu);
    }
};

class npc_shattrath_scenario_guide : public CreatureScript
{
public:
    npc_shattrath_scenario_guide() : CreatureScript("npc_shattrath_scenario_guide") {}
    CreatureAI* GetAI(Creature* creature) const override { return new GuideAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto* controller = GetController(*creature);
        if (!controller)
            return false;
        auto const id = controller->MenuFor(*player, *creature);
        auto* talk = player->PlayerTalkClass;
        talk->ClearMenus();
        if (!id)
        {
            talk->SendCloseGossip();
            return true;
        }
        auto& menu = talk->GetGossipMenu();
        uint32 textId = 0;
        switch (id)
        {
            case ThaelinMenu: textId = 88735; break;
            case HarborMenu: textId = 99356; break;
            case BattleshipMenu: textId = 82591; break;
            case FlagshipMenu: textId = 85801; break;
        }
        auto const* text = sBroadcastTextStore.LookupEntry(textId);
        if (text)
        {
            menu.SetMenuId(id);
            menu.AddMenuItem(0, GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(text, menu.GetLocale()),
                creature->GetGUIDLow(), id, "", 0);
            talk->SendGossipMenu(player->GetGossipTextId(creature), creature->GetGUID());
        }
        return true;
    }

    bool OnGossipSelect(Player*, Creature* creature, uint32, uint32) override { return GetController(*creature) != nullptr; }
};

class spell_shattrath_marked_for_death : public AuraScript
{
    PrepareAuraScript(spell_shattrath_marked_for_death);

    void Removed(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* caster = GetCaster();
        auto* blackhand = caster ? caster->ToCreature() : nullptr;
        auto* player = GetTarget()->ToPlayer();
        if (blackhand && player)
            if (auto* controller = GetController(*blackhand))
                controller->RemoveMark(*blackhand, *player, GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_shattrath_marked_for_death::Removed, EFFECT_0,
            SPELL_AURA_MOD_INCREASE_SPEED, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_shattrath_killing_blow : public SpellScript
{
    PrepareSpellScript(spell_shattrath_killing_blow);

    void SelectOrgrim(WorldObject*& target)
    {
        if (auto* controller = GetController(*GetCaster()))
            target = controller->KillingBlowTarget(*GetCaster());
    }

    void ConfirmKnockback()
    {
        if (auto* controller = GetController(*GetCaster()))
            if (auto* target = GetHitUnit())
                controller->KillingBlowLanded(*GetCaster(), *target);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_shattrath_killing_blow::SelectOrgrim, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        AfterHit += SpellHitFn(spell_shattrath_killing_blow::ConfirmKnockback);
    }
};

class spell_shattrath_pick_up_bomb : public SpellScript
{
    PrepareSpellScript(spell_shattrath_pick_up_bomb);

    bool Load() override { return GetCaster()->GetMapId() == MapId; }

    SpellCastResult CheckPickup()
    {
        // The historical click row casts on the prop. The owned click handler
        // applies the aura to the player after checking the actual deck actor.
        return GetCaster()->IsPlayer() ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_shattrath_pick_up_bomb::CheckPickup);
    }
};

struct npc_shattrath_deck_bomb : NullCreatureAI
{
    explicit npc_shattrath_deck_bomb(Creature* creature) : NullCreatureAI(creature) {}

    void OnSpellClick(Unit* clicker) override
    {
        if (auto* player = clicker ? clicker->ToPlayer() : nullptr)
            if (auto* controller = GetController(*me))
                controller->PickUpBomb(*me, *player);
    }
};

class spell_shattrath_throw_bomb : public SpellScript
{
    PrepareSpellScript(spell_shattrath_throw_bomb);

    bool Load() override { return GetCaster()->GetMapId() == MapId; }

    SpellCastResult CheckThrow()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* controller = GetController(*GetCaster());
        return player && controller && GetExplTargetDest() && controller->CanThrowBomb(*player) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Consume()
    {
        if (auto* player = GetCaster()->ToPlayer())
            Instance::ClearBombAuras(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_shattrath_throw_bomb::CheckThrow);
        AfterCast += SpellCastFn(spell_shattrath_throw_bomb::Consume);
    }
};

class spell_shattrath_lob_bomb : public SpellScript
{
    PrepareSpellScript(spell_shattrath_lob_bomb);

    bool Load() override { return GetCaster()->GetMapId() == MapId && GetCaster()->GetEntry() == ShattrathBattleship::MachinistEntry; }

    void Land(SpellEffIndex effect)
    {
        auto* controller = GetController(*GetCaster());
        auto* impact = GetHitDest();
        if (auto* encounter = controller ? controller->GetBattleship() : nullptr; encounter && impact)
        {
            PreventHitDefaultEffect(effect);
            encounter->ArmBomb(*GetCaster()->ToCreature(), *impact);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_shattrath_lob_bomb::Land, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_shattrath_bomb_frenzy : public AuraScript
{
    PrepareAuraScript(spell_shattrath_bomb_frenzy);

    bool Load() override { return GetUnitOwner()->GetMapId() == MapId; }

    void Throw(AuraEffect const*)
    {
        auto* caster = GetCaster();
        auto* fighter = caster ? caster->ToCreature() : nullptr;
        auto* controller = fighter ? GetController(*fighter) : nullptr;
        if (auto* encounter = controller ? controller->GetBattleship() : nullptr)
            encounter->LobAt(*fighter, *GetTarget(), true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_shattrath_bomb_frenzy::Throw, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_shattrath_bomb_fuse : public AuraScript
{
    PrepareAuraScript(spell_shattrath_bomb_fuse);

    bool Load() override { return GetUnitOwner()->GetMapId() == MapId && GetUnitOwner()->GetEntry() == ShattrathBattleship::MachinistBomb; }

    void Detonate(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* bomb = GetTarget()->ToCreature();
        auto* controller = bomb ? GetController(*bomb) : nullptr;
        auto* encounter = controller ? controller->GetBattleship() : nullptr;
        if (encounter && GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE && encounter->IsArmedBomb(*bomb))
        {
            SpellCastTargets targets;
            targets.SetCaster(bomb);
            targets.SetSrc(*bomb);
            bomb->CastSpell(targets, sSpellMgr->GetSpellInfo(ShattrathBattleship::BombExplosion), nullptr,
                TRIGGERED_FULL_MASK);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_shattrath_bomb_fuse::Detonate, EFFECT_0,
            SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_shattrath_machinist_bomb_damage : public SpellScript
{
    PrepareSpellScript(spell_shattrath_machinist_bomb_damage);

    bool Load() override { return GetCaster()->GetMapId() == MapId && GetCaster()->GetEntry() == ShattrathBattleship::MachinistBomb; }

    void Filter(std::list<WorldObject*>& targets)
    {
        auto* bomb = GetCaster()->ToCreature();
        auto* controller = bomb ? GetController(*bomb) : nullptr;
        auto* encounter = controller ? controller->GetBattleship() : nullptr;
        if (!encounter || !encounter->IsArmedBomb(*bomb))
        {
            targets.clear();
            return;
        }
        float const radius = GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(bomb);
        targets.remove_if([encounter, bomb, radius](WorldObject* object)
        {
            auto* target = object->ToUnit();
            return !target || bomb->GetExactDist(target) > radius || !bomb->IsWithinLOSInMap(target) ||
                !encounter->IsMachinistTarget(*bomb, *target);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shattrath_machinist_bomb_damage::Filter,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_shattrath_machinist_napalm : public SpellScript
{
    PrepareSpellScript(spell_shattrath_machinist_napalm);

    bool Load() override { return GetCaster()->GetMapId() == MapId && GetCaster()->GetEntry() == ShattrathBattleship::MachinistEntry; }

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
        auto* fighter = GetCaster()->ToCreature();
        auto* controller = fighter ? GetController(*fighter) : nullptr;
        auto* encounter = controller ? controller->GetBattleship() : nullptr;
        if (!encounter || !encounter->IsMachinistFighting(*fighter))
            return;

        // The generic between-target selector treats ConeDegrees as a yaw
        // offset. The Machinist's flame follows the direction of the nozzle.
        float const radius = GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(fighter);
        float const halfWidth = GetSpellInfo()->TargetRestrictions.Width * 0.5f;
        Position end;
        fighter->GetNearPoint2D(end, radius, 0.f);
        std::list<Unit*> nearby;
        fighter->GetAttackableUnitListInRange(nearby, radius);
        for (auto* target : nearby)
            if (encounter->IsMachinistTarget(*fighter, *target) && fighter->GetExactDist(target) <= radius &&
                target->IsInBetween(fighter, end.GetPositionX(), end.GetPositionY(), halfWidth) &&
                fighter->IsWithinLOSInMap(target))
                targets.push_back(target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shattrath_machinist_napalm::SelectTargets,
            EFFECT_0, TARGET_UNIT_ENEMY_BETWEEN_DEST);
    }
};

struct go_shattrath_talador_portal : GameObjectAI
{
    explicit go_shattrath_talador_portal(GameObject* object) : GameObjectAI(object) {}

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (auto* controller = GetController(*go))
        {
            controller->UsePortal(*player, *go);
            return true;
        }
        return false;
    }
};

class player_shattrath_ship_flight : public PlayerScript
{
public:
    player_shattrath_ship_flight() : PlayerScript("player_shattrath_ship_flight") { }

    void OnBeforeLogout(Player* player) override
    {
        if (player->FindMap() && player->GetMapId() == MapId)
            if (auto* battle = GetController(*player))
                battle->BeforeLogout(*player);
    }
};
}

void AddSC_battle_for_shattrath()
{
    using namespace BattleForShattrath;
    new ShattrathEntry::ArchTrigger();
    new instance_battle_for_shattrath();
    new npc_shattrath_scenario_guide();
    new player_shattrath_ship_flight();
    RegisterAuraScript(spell_shattrath_marked_for_death);
    RegisterSpellScript(spell_shattrath_killing_blow);
    RegisterSpellScript(spell_shattrath_pick_up_bomb);
    RegisterSpellScript(spell_shattrath_throw_bomb);
    RegisterSpellScript(spell_shattrath_lob_bomb);
    RegisterAuraScript(spell_shattrath_bomb_frenzy);
    RegisterAuraScript(spell_shattrath_bomb_fuse);
    RegisterSpellScript(spell_shattrath_machinist_bomb_damage);
    RegisterSpellScript(spell_shattrath_machinist_napalm);
    RegisterCreatureAI(npc_shattrath_deck_bomb);
    RegisterGameObjectAI(go_shattrath_talador_portal);
}
