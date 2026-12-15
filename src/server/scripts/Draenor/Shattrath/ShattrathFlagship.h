#pragma once

#include "DynamicTree.h"
#include "GameObject.h"
#include "QuestObjectScope.h"
#include "ShattrathIronStarSteering.h"
#include "ShattrathReturnRoute.h"
#include "ShattrathShipFlight.h"

namespace ShattrathFlagship
{
    constexpr uint32 Step = 5;
    constexpr uint32 BoardEvent = 42038;
    constexpr uint32 SurviveEvent = 40688;
    constexpr uint32 Blackhand = 77256;
    constexpr uint32 Khadgar = 77195;
    constexpr uint32 IronStar = 84170;
    constexpr uint32 Cylinder = 233789;
    constexpr uint32 CollisionAura = 168218;
    constexpr uint32 CollisionSpell = 168217;
    constexpr uint32 MarkedForDeath = 168261;
    constexpr uint32 MarkVisual = 168347;
    constexpr uint32 ThrowVisual = 168269;
    constexpr uint32 ImpalingThrow = 168273;
    constexpr uint32 Eruption = 169045;
    constexpr uint32 MovieSpell = 176320;
    constexpr uint32 PortalEntry = 231620;
    inline Position const Landing{3696.30f, 3076.92f, 18.0655f, 3.775f};
    inline Position const PortalPosition{3598.40f, 3058.71f, 1.94938f, 5.82349f};

    class Finale
    {
    public:
        Finale(Map& map, ObjectGuid const& blackhand, ObjectGuid const& khadgar)
            : _map(map), _blackhand(blackhand), _khadgar(khadgar) {}

        bool BindCover(Creature& cover, size_t slot)
        {
            if (slot >= _cover.size() || _cover[slot] || cover.GetEntry() != IronStar || cover.GetMap() != &_map ||
                std::find(_cover.begin(), _cover.end(), cover.GetGUID()) != _cover.end())
                return false;
            if (!cover.HasAura(CollisionAura, cover.GetGUID()))
                cover.CastSpell(&cover, CollisionAura, true);
            if (auto* object = cover.GetGameObject(CollisionSpell); object && object->GetEntry() == Cylinder &&
                object->GetOwnerGUID() == cover.GetGUID() && object->IsInWorld())
            {
                _cover[slot] = cover.GetGUID();
                return true;
            }
            return false;
        }

        bool CanBeginTransfer(Player& player, Creature const& khadgar) const
        {
            auto* scenario = GetScenario();
            if (!scenario || (scenario->GetCurrentStep() != Step &&
                (!scenario->IsCompleted(false) || !player.HasPendingShattrathReturn() || IsBoarded(player))))
                return false;

            return HasActiveQuest(player) && khadgar.GetGUID() == _khadgar && khadgar.GetEntry() == Khadgar &&
                khadgar.GetMap() == &_map && khadgar.IsAlive() && player.InSamePhase(&khadgar) &&
                player.IsWithinDistInMap(&khadgar, INTERACTION_DISTANCE) && _transfers.CanBegin(player);
        }

        bool BeginTransfer(Player& player, Creature const& khadgar)
        {
            return CanBeginTransfer(player, khadgar) && _transfers.Begin(player, QuestFor(player));
        }

        bool FinishTransfer(Player& player, uint32 diff = 0)
        {
            auto receipt = _transfers.Update(player, diff);
            auto* scenario = GetScenario();
            if (!scenario || (scenario->GetCurrentStep() != Step && !scenario->IsCompleted(false)) ||
                !receipt || !HasActiveQuest(player) || !StillAccepted(player, receipt))
                return false;
            _boarded.insert_or_assign(player.GetGUID(), std::move(receipt));
            // Victory can arrive while a group member is in flight. Accept their own landing for the outro.
            if (scenario->GetCurrentStep() == Step)
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, BoardEvent, 1, 0, &player, &player);
            return true;
        }

        void CancelTransfer(Player& player, bool loggingOut)
        {
            _transfers.Cancel(player, loggingOut, loggingOut);
        }

        bool BeginMark(Creature& blackhand, Player& target)
        {
            if (_marked || _erupting || _broken.all() || !ActiveStep() || !CanMark(blackhand, target) ||
                std::any_of(_cover.begin(), _cover.end(), [](ObjectGuid const& guid) { return !guid; }))
                return false;
            if (blackhand.CastSpell(&target, MarkedForDeath, true) != SPELL_CAST_OK ||
                !target.HasAura(MarkedForDeath, blackhand.GetGUID()))
                return false;
            _marked = target.GetGUID();
            blackhand.AddAura(MarkVisual, &target);
            return true;
        }

        void RemoveMark(Creature& blackhand, Player& target, bool expired)
        {
            if (blackhand.GetGUID() != _blackhand || target.GetGUID() != _marked)
                return;
            _marked.Clear();
            target.RemoveAurasDueToSpell(MarkVisual, blackhand.GetGUID());
            auto* scenario = ActiveStep();
            if (!expired || !scenario || !CanMark(blackhand, target))
                return;

            Creature* blocker = FirstCover(blackhand, target);
            Unit* impact = blocker ? static_cast<Unit*>(blocker) : &target;
            blackhand.CastSpell(impact, ThrowVisual, true);
            if (!blocker)
            {
                blackhand.CastSpell(&target, ImpalingThrow, true);
                return;
            }
            if (blocker->CastSpell(blocker, Eruption, true) != SPELL_CAST_OK)
                return;
            _erupting = blocker->GetGUID();
            _eruptionRemaining = 2000;
        }

        void Update(uint32 diff)
        {
            auto* scenario = ActiveStep();
            if (!scenario)
            {
                _erupting.Clear();
                return;
            }
            if (_broken.all())
            {
                ReportSurvival(*scenario);
                return;
            }
            if (!_erupting)
                return;
            auto* blocker = _map.GetCreature(_erupting);
            if (!blocker)
            {
                _erupting.Clear();
                return;
            }
            if (!blocker->HasAura(Eruption) || blocker->HasAura(CollisionAura, blocker->GetGUID()) ||
                blocker->GetGameObject(CollisionSpell))
            {
                if (_eruptionRemaining > diff)
                    _eruptionRemaining -= diff;
                else
                {
                    TC_LOG_ERROR("scripts", "Shattrath: eruption did not remove the collision for cover %u", blocker->GetGUIDLow());
                    _erupting.Clear();
                }
                return;
            }
            auto const slot = std::find(_cover.begin(), _cover.end(), _erupting) - _cover.begin();
            _erupting.Clear();
            _broken.set(slot);
            if (_broken.all())
                ReportSurvival(*scenario);
        }

        bool IsBoarded(Player& player) const
        {
            return GetBoardingReceipt(player);
        }

        ShattrathShipFlight::Transfers::Receipt const* GetBoardingReceipt(Player& player) const
        {
            auto found = _boarded.find(player.GetGUID());
            return found != _boarded.end() && StillAccepted(player, found->second) ? &found->second : nullptr;
        }

        bool BeginMovie(Player& player)
        {
            auto* scenario = GetScenario();
            // Scenario completion queues the native quest credit separately. A fast skip must not move its owner away first.
            if (!scenario || !scenario->IsCompleted(false) || !_broken.all() ||
                !HasActiveQuest(player) || !IsBoarded(player) || !player.HasPendingShattrathReturn() ||
                player.isWatchingMovie() || player.HasPendingTeleport() ||
                _movie.count(player.GetGUID()) || _finishedMovie.count(player.GetGUID()))
                return false;
            if (player.CastSpell(&player, MovieSpell, true) != SPELL_CAST_OK || !player.isWatchingMovie())
                return false;
            _movie.insert(player.GetGUID());
            return true;
        }

        void InterruptMovieForLogout(Player& player)
        {
            // The new connection must receive its own copy of an unfinished movie.
            if (player.isWatchingMovie())
                _movie.erase(player.GetGUID());
        }

        bool FinishMovie(Player& player)
        {
            if (player.isWatchingMovie() || !HasActiveQuest(player) || !IsBoarded(player) ||
                !_movie.erase(player.GetGUID()))
                return false;
            _finishedMovie.insert(player.GetGUID());
            return true;
        }

        bool CanUseExit(Player& player, GameObject const& portal) const
        {
            auto* scenario = GetScenario();
            return scenario && scenario->IsCompleted(false) && HasActiveQuest(player) && IsBoarded(player) &&
                _finishedMovie.count(player.GetGUID()) && !player.isWatchingMovie() && !player.HasPendingTeleport() &&
                portal.GetMap() == &_map && portal.GetEntry() == PortalEntry && portal.GetExactDist(&PortalPosition) < 1.f &&
                portal.isSpawned() && player.IsWithinDistInMap(&portal, portal.GetInteractionDistance()) &&
                player.InSamePhase(&portal) && player.IsWithinLOSInMap(&portal);
        }

        bool UseExit(Player& player, GameObject const& portal)
        {
            if (!CanUseExit(player, portal))
                return false;
            Position const& destination = ShattrathReturnRoute::Destination(player.GetTeam());
            return player.TeleportTo(ShattrathReturnRoute::Talador, &destination) && player.IsBeingTeleportedFar();
        }

    private:
        static uint32 QuestFor(Player const& player) { return player.GetTeam() == HORDE ? 33731 : 34099; }

        bool HasActiveQuest(Player& player) const
        {
            auto status = player.GetQuestStatus(QuestFor(player));
            return player.IsInWorld() && player.GetMap() == &_map && player.IsAlive() && player.CanContact() &&
                !player.IsSpectator() && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
        }

        static bool StillAccepted(Player& player, std::shared_ptr<QuestCancellationReceipt const> const& receipt)
        {
            return receipt && !receipt->load(std::memory_order_acquire) && receipt == player.GetQuestCancellationReceipt(QuestFor(player));
        }

        bool CanMark(Creature& blackhand, Player& target) const
        {
            return blackhand.GetGUID() == _blackhand && blackhand.GetEntry() == Blackhand && blackhand.GetMap() == &_map &&
                blackhand.IsAlive() && HasActiveQuest(target) && IsBoarded(target) && !target.HasPendingTeleport() &&
                blackhand.InSamePhase(&target) && blackhand.GetExactDist(&target) < 45.f;
        }

        void ReportSurvival(Scenario& scenario)
        {
            // The fourth eruption is irreversible. Keep its result until a boarded player can witness it.
            if (auto* blackhand = _map.GetCreature(_blackhand))
                for (auto const& ref : _map.GetPlayers())
                    if (auto* witness = ref.getSource(); witness && CanMark(*blackhand, *witness))
                    {
                        scenario.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, SurviveEvent, 1, 0, blackhand, witness);
                        return;
                    }
        }

        Creature* FirstCover(Creature& blackhand, Player& target) const
        {
            std::array<ObjectGuid, 4> cylinders{};
            for (size_t slot = 0; slot < _cover.size(); ++slot)
                if (!_broken.test(slot))
                    if (auto* star = _map.GetCreature(_cover[slot]); star && star->IsAlive())
                        if (auto* object = star->GetGameObject(CollisionSpell); object && object->IsInWorld() &&
                            object->GetEntry() == Cylinder && object->GetOwnerGUID() == star->GetGUID())
                            cylinders[slot] = object->GetGUID();

            DynamicTreeCallback query;
            query.filter = [&](GameObject const* object)
            {
                return object && std::find(cylinders.begin(), cylinders.end(), object->GetGUID()) != cylinders.end();
            };
            Position from = blackhand.GetPosition(), to = target.GetPosition();
            from.m_positionZ += target.GetCollisionHeight();
            to.m_positionZ += target.GetCollisionHeight();
            if (!_map.getObjectHitPos(target.GetPhases(), true, from, to, 0.f, &query, &target) || !query.go)
                return nullptr;
            auto const hit = std::find(cylinders.begin(), cylinders.end(), query.go->GetGUID());
            return hit != cylinders.end() ? _map.GetCreature(_cover[hit - cylinders.begin()]) : nullptr;
        }

        Scenario* GetScenario() const
        {
            if (_map.GetId() != ShattrathIronStarSteering::MapId)
                return nullptr;
            auto* scenario = sScenarioMgr->GetScenario(_map.GetInstanceId());
            return scenario && scenario->GetScenarioId() == ShattrathIronStarSteering::ScenarioId ? scenario : nullptr;
        }

        Scenario* ActiveStep() const
        {
            auto* scenario = GetScenario();
            return scenario && scenario->GetCurrentStep() == Step ? scenario : nullptr;
        }

        Map& _map;
        ObjectGuid _blackhand;
        ObjectGuid _khadgar;
        ObjectGuid _marked;
        ObjectGuid _erupting;
        uint32 _eruptionRemaining = 0;
        std::array<ObjectGuid, 4> _cover{};
        std::bitset<4> _broken;
        ShattrathShipFlight::Transfers _transfers{ShattrathShipFlight::Ship::Flagship, Landing};
        std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _boarded;
        std::unordered_set<ObjectGuid> _movie;
        std::unordered_set<ObjectGuid> _finishedMovie;
    };
}
