#pragma once

#include "CreatureTextMgr.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ShattrathBattleship.h"

namespace ShattrathConfrontation
{
    constexpr uint32 Event = 41842;
    constexpr uint32 Blackhand = 77256;
    constexpr uint32 Orgrim = 77257;
    constexpr uint32 Yrel = 77197;
    constexpr uint32 Maraad = 77196;
    constexpr uint32 Durotan = 77193;
    constexpr uint32 Khadgar = ShattrathBattleship::KhadgarEntry;
    constexpr uint32 TeleportVisual = 41232;
    inline Position const Pier{3598.40f, 3058.71f, 1.94938f, 5.82349f};
    inline Position const BlackhandAtBow{3650.51f, 3044.71f, 18.146f, 1.14975f};
    inline Position const OrgrimAtBow{3650.67f, 3051.10f, 18.146f, 4.77531f};
    inline Position const RecoilLanding{3650.79f, 3055.90f, 18.146f, 4.77531f};
    inline std::array<Position, 3> const HeroesOnDeck = {{
        {3665.01f, 3060.40f, 17.87f, 5.869f}, {3671.16f, 3052.03f, 17.87f, 1.680f},
        {3665.66f, 3054.44f, 17.87f, 0.633f}
    }};

    // The scenario owns the exchange; every actor and the witness are resolved in its map on each update.
    class Exchange
    {
    public:
        Exchange(Map& map, Creature const& guide, Creature const& blackhand, Creature const& orgrim,
            Creature const& yrel, Creature const& maraad, Creature const& durotan)
            : _map(map), _guide(guide.GetGUID()), _blackhand(blackhand.GetGUID()), _orgrim(orgrim.GetGUID()),
              _heroes{yrel.GetGUID(), maraad.GetGUID(), durotan.GetGUID()},
              _heroesAtPier{yrel.GetPosition(), maraad.GetPosition(), durotan.GetPosition()} {}

        bool Start(Player& witness)
        {
            if (_step != Step::Waiting || !Eligible(witness))
                return false;

            auto receipt = witness.GetQuestCancellationReceipt(QuestFor(witness));
            auto* orgrim = Actor(_orgrim, Orgrim, witness);
            auto* blackhand = Actor(_blackhand, Blackhand, witness);
            if (!receipt || receipt->load(std::memory_order_acquire) || !orgrim || !blackhand ||
                !Actor(_guide, Khadgar, witness) || !Hero(0, witness) || !Hero(1, witness) || !Hero(2, witness) ||
                orgrim->GetExactDist(&OrgrimAtBow) > 1.f || blackhand->GetExactDist(&BlackhandAtBow) > 1.f)
                return false;

            _witness = witness.GetGUID();
            _receipt = std::move(receipt);
            Talk(*orgrim, 10);
            Advance(Step::BlackhandReplies, 4000);
            return true;
        }

        void Update(uint32 diff)
        {
            if (_step == Step::Waiting || _step == Step::Finished)
                return;

            auto* witness = ObjectAccessor::FindPlayer(&_map, _witness);
            if (!witness || !Eligible(*witness) || _receipt->load(std::memory_order_acquire) ||
                _receipt != witness->GetQuestCancellationReceipt(QuestFor(*witness)))
            {
                Reset();
                return;
            }
            if (diff < _delay)
            {
                _delay -= diff;
                return;
            }

            auto* orgrim = Actor(_orgrim, Orgrim, *witness);
            auto* blackhand = Actor(_blackhand, Blackhand, *witness);
            auto* khadgar = Actor(_guide, Khadgar, *witness);
            std::array<Creature*, 3> const heroes{Hero(0, *witness), Hero(1, *witness), Hero(2, *witness)};
            if (!orgrim || !blackhand || !khadgar || !heroes[0] || !heroes[1] || !heroes[2])
            {
                Reset();
                return;
            }

            switch (_step)
            {
                case Step::BlackhandReplies:
                    Talk(*blackhand, 10);
                    Advance(Step::OrgrimObjects, 3000);
                    break;
                case Step::OrgrimObjects:
                    Talk(*orgrim, 11);
                    Advance(Step::BlackhandThreatens, 6000);
                    break;
                case Step::BlackhandThreatens:
                    Talk(*blackhand, 11);
                    Advance(Step::Swing, 4500);
                    break;
                case Step::Swing:
                    blackhand->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                    orgrim->GetMotionMaster()->MoveJump(RecoilLanding, 7.f, 4.f);
                    Advance(Step::Rally, 2000);
                    break;
                case Step::Rally:
                    if (!orgrim->movespline->Finalized() || orgrim->GetExactDist(&RecoilLanding) > 1.f)
                    {
                        Reset();
                        return;
                    }
                    Talk(*heroes[0], 10);
                    for (size_t i = 0; i < heroes.size(); ++i)
                    {
                        khadgar->CastSpell(heroes[i], TeleportVisual, true);
                        heroes[i]->NearTeleportTo(HeroesOnDeck[i]);
                    }
                    Advance(Step::HeroesAboard, 3000);
                    break;
                case Step::HeroesAboard:
                    for (size_t i = 0; i < heroes.size(); ++i)
                        if (heroes[i]->GetExactDist(&HeroesOnDeck[i]) > 1.f)
                        {
                            Reset();
                            return;
                        }
                    Talk(*khadgar, 10);
                    Advance(Step::Finished, 0);
                    _receipt.reset();
                    ScenarioAtWeapon()->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2,
                        Event, 1, 0, blackhand, witness);
                    break;
                default:
                    break;
            }
        }

    private:
        enum class Step { Waiting, BlackhandReplies, OrgrimObjects, BlackhandThreatens, Swing, Rally, HeroesAboard, Finished };

        static uint32 QuestFor(Player const& player) { return player.GetTeam() == HORDE ? 33731 : 34099; }
        static void Talk(Creature& speaker, uint8 group) { sCreatureTextMgr->SendChat(&speaker, group); }

        Scenario* ScenarioAtWeapon() const
        {
            auto* scenario = sScenarioMgr->GetScenario(_map.GetInstanceId());
            return scenario && scenario->GetMap() == &_map && scenario->GetScenarioId() == 331 &&
                scenario->GetCurrentStep() == ShattrathBattleship::WeaponStep ? scenario : nullptr;
        }

        bool Eligible(Player const& witness) const
        {
            return _map.GetId() == 1207 && ScenarioAtWeapon() && witness.IsAlive() && witness.IsInWorld() &&
                witness.GetMap() == &_map && !witness.HasPendingTeleport() && witness.GetExactDist(&Pier) <= 35.f &&
                ShattrathIronStarSteering::HasBattleQuest(witness);
        }

        Creature* Actor(ObjectGuid const& guid, uint32 entry, Player const& witness) const
        {
            auto* actor = _map.GetCreature(guid);
            return actor && actor->GetEntry() == entry && actor->IsInWorld() && actor->IsAlive() &&
                witness.InSamePhase(actor) ? actor : nullptr;
        }

        Creature* Hero(size_t i, Player const& witness) const
        {
            constexpr std::array<uint32, 3> entries{Yrel, Maraad, Durotan};
            return Actor(_heroes[i], entries[i], witness);
        }

        void Advance(Step step, uint32 delay)
        {
            _step = step;
            _delay = delay;
        }

        void Reset()
        {
            if (_step == Step::Rally || _step == Step::HeroesAboard)
                if (auto* orgrim = _map.GetCreature(_orgrim); orgrim && orgrim->IsAlive())
                    orgrim->NearTeleportTo(OrgrimAtBow);
            if (_step == Step::HeroesAboard)
                for (size_t i = 0; i < _heroes.size(); ++i)
                    if (auto* hero = _map.GetCreature(_heroes[i]); hero && hero->IsAlive())
                        hero->NearTeleportTo(_heroesAtPier[i]);

            _witness.Clear();
            _receipt.reset();
            Advance(Step::Waiting, 0);
        }

        Map& _map;
        ObjectGuid const _guide, _blackhand, _orgrim;
        std::array<ObjectGuid, 3> const _heroes;
        std::array<Position, 3> const _heroesAtPier;
        ObjectGuid _witness;
        std::shared_ptr<QuestCancellationReceipt const> _receipt;
        Step _step = Step::Waiting;
        uint32 _delay = 0;
    };
}
