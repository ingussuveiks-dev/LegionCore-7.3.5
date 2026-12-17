#include "ScriptedEscortAI.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "HalfhillEllaBrew.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "QuestObjectScope.h"
#include "SpellInfo.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include "SunsongRanchTutorial.h"
#include "TemporarySummon.h"
#include "World.h"

#include <mutex>
#include <unordered_map>

namespace SunsongRanch
{
bool IsTutorialCrop(TempSummon const& crop, Player const& player, Stage stage)
{
    return crop.GetSummonerGUID() == player.GetGUID() && crop.HasQuestObjectScope() &&
        !crop.IsQuestObjectExpired() && crop.CanTargetQuestObject(&player) && crop.GetEntry() == Crops[stage].Entry &&
        crop.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Crops[stage].Summon && PlotIndex(crop) < Plots.size();
}

TempSummon* FindCrop(Player& player, ObjectGuid guid, Stage stage)
{
    Creature* creature = ObjectAccessor::GetCreature(player, guid);
    TempSummon* crop = creature ? creature->ToTempSummon() : nullptr;
    if (crop && crop->IsAlive() && !crop->IsDespawn() && IsTutorialCrop(*crop, player, stage))
        return crop;
    return nullptr;
}

TempSummon* SpawnPlot(Player& player, std::size_t plot, Stage stage)
{
    return player.GetMap()->SummonCreature(Crops[stage].Entry, Plots[plot], sSummonPropertiesStore.LookupEntry(SummonProperties),
        Lifetime, &player, ObjectGuid::Empty, Crops[stage].Summon, 0, player.GetGUID());
}

void RefreshPlots(Player& player, uint32 quest)
{
    auto remaining = DesiredCrops(quest, player.GetQuestObjectiveData(Tilling, Crops[Untilled].Entry),
        player.GetQuestObjectiveData(Tilling, Crops[Tilled].Entry), player.GetQuestObjectiveData(Tending, Crops[Parched].Entry),
        player.GetItemCount(Cabbage));
    std::array<bool, Plots.size()> occupied{};
    for (uint8 stage = 0; stage < NoCrop; ++stage)
    {
        GuidList const summons = *player.GetSummonList(Crops[stage].Entry);
        for (ObjectGuid guid : summons)
        {
            TempSummon* crop = FindCrop(player, guid, Stage(stage));
            if (!crop)
                continue;
            std::size_t const plot = PlotIndex(*crop);
            if (!remaining[stage] || occupied[plot])
            {
                crop->UnSummon();
                continue;
            }
            occupied[plot] = true;
            --remaining[stage];
            crop->AddDuration(Lifetime - std::min(crop->GetTimer(), Lifetime));
        }
    }

    for (uint8 stage = 0; stage < NoCrop; ++stage)
        for (std::size_t plot = 0; remaining[stage] && plot < Plots.size(); ++plot)
            if (!occupied[plot] && SpawnPlot(player, plot, Stage(stage)))
            {
                occupied[plot] = true;
                --remaining[stage];
            }
}

TempSummon* CanWorkPlot(Player* player, Unit* target, uint32 quest, Stage stage)
{
    if (!player || !target || !AtRanch(*player) || player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE ||
        ActiveQuest(*player) != quest || !target->IsAlive() || !player->InSamePhase(target) || !player->IsWithinLOSInMap(target))
        return nullptr;
    TempSummon* crop = target->ToTempSummon();
    return crop && !crop->IsDespawn() && IsTutorialCrop(*crop, *player, stage) ? crop : nullptr;
}

void WorkPlot(Player& player, TempSummon& crop, uint32 quest, Stage next)
{
    uint32 const entry = crop.GetEntry();
    int32 const before = player.GetQuestObjectiveData(quest, entry);
    player.KilledMonsterCredit(entry, crop.GetGUID());
    if (player.GetQuestObjectiveData(quest, entry) <= before)
        return;
    std::size_t const plot = PlotIndex(crop);
    crop.UnSummon();
    SpawnPlot(player, plot, next);
}

TempSummon* ScallionCrop(Player& player, Unit* target, ScallionStage stage)
{
    auto crop = target ? target->ToTempSummon() : nullptr;
    if (!crop || !crop->IsAlive() || crop->IsDespawn() || crop->IsQuestObjectExpired() ||
        crop->GetSummonerGUID() != player.GetGUID() || !crop->IsInPersonnalVisibilityList(player.GetGUID()) ||
        !crop->CanTargetQuestObject(&player) || !player.InSamePhase(crop) || crop->GetEntry() != ScallionCrops[stage].Entry ||
        crop->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != ScallionCrops[stage].Summon)
        return nullptr;
    std::size_t const plot = PlotIndex(*crop);
    return plot == DailyScallionBed || (plot == GinaBed && crop->HasQuestObjectScope()) ? crop : nullptr;
}

TempSummon* FindScallionCrop(Player& player, std::size_t plot, ScallionStage stage)
{
    for (ObjectGuid guid : *player.GetSummonList(ScallionCrops[stage].Entry))
        if (auto crop = ScallionCrop(player, ObjectAccessor::GetCreature(player, guid), stage); crop && PlotIndex(*crop) == plot)
            return crop;
    return nullptr;
}

void SetScallionProgress(Player& player, std::size_t plot, uint32 progress)
{
    if (plot == GinaBed)
        player.SetScallionBedProgress(progress);
    else
        player.SetDailyScallionBedProgress(progress);
}

void RefreshScallionBed(Player& player, std::size_t plot)
{
    ScallionStage const desired = ScallionBedStage(player, plot);
    TempSummon* plant = nullptr;
    for (uint8 stage = 0; stage < NoScallionBed; ++stage)
        if (auto crop = FindScallionCrop(player, plot, ScallionStage(stage)))
        {
            if (stage == desired)
                plant = crop;
            else
                crop->UnSummon();
        }

    if (plant)
        plant->AddDuration(Lifetime - std::min(plant->GetTimer(), Lifetime));
    else if (desired < NoScallionBed)
        player.GetMap()->SummonCreature(ScallionCrops[desired].Entry, Plots[plot], sSummonPropertiesStore.LookupEntry(SummonProperties),
            Lifetime, &player, ObjectGuid::Empty, ScallionCrops[desired].Summon, 0, player.GetGUID());
}
}

class player_sunsong_ranch_tutorial : public PlayerScript
{
public:
    player_sunsong_ranch_tutorial() : PlayerScript("player_sunsong_ranch_tutorial") { }

    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace SunsongRanch;
        uint32 const quest = AtRanch(*player) ? ActiveQuest(*player) : 0;
        bool const needsMarshLily = NeedsMarshLily(*player);
        bool const needsGinaBed = HasScallionBed(*player, GinaBed);
        bool const needsDailyBed = HasScallionBed(*player, DailyScallionBed);
        if (!quest && !needsMarshLily && !needsGinaBed && !needsDailyBed)
            return;
        {
            std::lock_guard<std::mutex> lock(_mutex);
            uint32& elapsed = _elapsed[player->GetGUID()];
            elapsed += diff;
            if (elapsed < 1000)
                return;
            elapsed = 0;
        }
        if (quest)
            RefreshPlots(*player, quest);
        if (needsGinaBed)
            RefreshScallionBed(*player, GinaBed);
        if (needsDailyBed)
            RefreshScallionBed(*player, DailyScallionBed);
        if (needsMarshLily)
        {
            GameObject const* soil = player->GetGameObject(SummonMarshLily);
            if (!soil || !soil->IsInWorld() || soil->IsQuestObjectExpired())
                player->CastSpell(player, SummonMarshLily, true);
        }
    }

    void OnMapChanged(Player* player) override { Forget(player); }
    void OnLogout(Player* player) override { Forget(player); }
    void OnUpdateZone(Player* player, uint32, uint32 area) override
    {
        if (player->GetMapId() == SunsongRanch::MapId && area != SunsongRanch::Area)
            Forget(player);
    }

private:
    void Forget(Player* player)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _elapsed.erase(player->GetGUID());
    }

    std::mutex _mutex;
    std::unordered_map<ObjectGuid, uint32> _elapsed;
};

class spell_sunsong_ranch_till_and_plant : public SpellScript
{
    PrepareSpellScript(spell_sunsong_ranch_till_and_plant);

    SpellCastResult CheckPlot()
    {
        using namespace SunsongRanch;
        bool const planting = GetSpellInfo()->Id == Plant;
        if (planting && (!GetCastItem() || GetCastItem()->GetEntry() != Seeds))
            return SPELL_FAILED_BAD_TARGETS;
        Player* player = GetCaster()->ToPlayer();
        TempSummon* crop = CanWorkPlot(player, GetExplTargetUnit(), Tilling, planting ? Tilled : Untilled);
        return crop && player->IsWithinDistInMap(crop, INTERACTION_DISTANCE) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void HitPlot(SpellEffIndex)
    {
        using namespace SunsongRanch;
        bool const planting = GetSpellInfo()->Id == Plant;
        Player* player = GetCaster()->ToPlayer();
        if (TempSummon* crop = CanWorkPlot(player, GetHitUnit(), Tilling, planting ? Tilled : Untilled))
            WorkPlot(*player, *crop, Tilling, planting ? Parched : Tilled);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_sunsong_ranch_till_and_plant::CheckPlot);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_ranch_till_and_plant::HitPlot, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_sunsong_ranch_water : public SpellScript
{
    PrepareSpellScript(spell_sunsong_ranch_water);

    Player* GetGardener()
    {
        using namespace SunsongRanch;
        Player* player = GetCaster()->ToPlayer();
        if (!player || !GetCastItem() || GetCastItem()->GetEntry() != WateringCan || !AtRanch(*player) ||
            (player->GetQuestStatus(Tending) != QUEST_STATUS_INCOMPLETE &&
                !HasScallionBed(*player, GinaBed) && !HasScallionBed(*player, DailyScallionBed)))
            return nullptr;
        return player;
    }

    void SelectPlots(std::list<WorldObject*>& targets)
    {
        using namespace SunsongRanch;
        Player* player = GetGardener();
        if (!player)
            return;
        auto const* info = GetSpellInfo();
        float const radius = info->GetEffect(EFFECT_0)->CalcRadius(player);
        float const angle = info->TargetRestrictions.ConeAngle ? float(info->TargetRestrictions.ConeAngle) : 180.0f;
        for (auto plot : {GinaBed, DailyScallionBed})
            if (HasScallionBed(*player, plot) && ScallionBedStage(*player, plot) == ScallionParched)
                if (TempSummon* crop = FindScallionCrop(*player, plot, ScallionParched); crop && player->IsWithinDistInMap(crop, radius) &&
                    player->HasInArc(angle * float(M_PI) / 180.0f, crop) && player->IsWithinLOSInMap(crop) &&
                    std::find(targets.begin(), targets.end(), crop) == targets.end())
                    targets.push_back(crop);

        for (ObjectGuid guid : *player->GetSummonList(Crops[Parched].Entry))
            if (TempSummon* crop = FindCrop(*player, guid, Parched))
                if (CanWorkPlot(player, crop, Tending, Parched) && player->IsWithinDistInMap(crop, radius) &&
                    player->HasInArc(angle * float(M_PI) / 180.0f, crop) && std::find(targets.begin(), targets.end(), crop) == targets.end())
                    targets.push_back(crop);
    }

    void HitPlot(SpellEffIndex)
    {
        using namespace SunsongRanch;
        Player* player = GetGardener();
        if (TempSummon* crop = CanWorkPlot(player, GetHitUnit(), Tending, Parched))
            WorkPlot(*player, *crop, Tending, Ripe);
        if (player)
            if (auto crop = ScallionCrop(*player, GetHitUnit(), ScallionParched); crop && player->IsWithinLOSInMap(crop))
            {
                std::size_t const plot = PlotIndex(*crop);
                if (!HasScallionBed(*player, plot) || ScallionBedStage(*player, plot) != ScallionParched)
                    return;
                time_t const reset = sWorld->GetNextDailyQuestsResetTime();
                if (reset > GameTime::GetGameTime())
                {
                    // Store the realm reset minute so unloading or restarting cannot ripen the bed early.
                    SetScallionProgress(*player, plot, uint32((reset + MINUTE - 1) / MINUTE) + FirstGrowthMinute);
                    crop->UnSummon();
                    RefreshScallionBed(*player, plot);
                }
            }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sunsong_ranch_water::SelectPlots, EFFECT_0, TARGET_UNIT_CONE_ENEMY_110);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_ranch_water::HitPlot, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_sunsong_ranch_harvest : public SpellScript
{
    PrepareSpellScript(spell_sunsong_ranch_harvest);

    SpellCastResult CheckPlot()
    {
        using namespace SunsongRanch;
        Player* player = GetCaster()->ToPlayer();
        TempSummon* crop = CanWorkPlot(player, GetExplTargetUnit(), Harvesting, Ripe);
        return crop && player->IsWithinDistInMap(crop, INTERACTION_DISTANCE) && player->GetItemCount(Cabbage) < Plots.size() ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void CheckLoot(SpellEffIndex effect)
    {
        using namespace SunsongRanch;
        Player* player = GetCaster()->ToPlayer();
        if (GetHitUnit() != player || CheckPlot() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(effect);
            return;
        }
        _crop = GetExplTargetUnit()->GetGUID();
        _before = player->GetItemCount(Cabbage);
    }

    void FinishLoot()
    {
        using namespace SunsongRanch;
        Player* player = GetCaster()->ToPlayer();
        if (_crop.IsEmpty() || GetHitUnit() != player || player->GetItemCount(Cabbage) <= _before)
            return;
        if (TempSummon* crop = FindCrop(*player, _crop, Ripe))
            crop->UnSummon();
        _crop.Clear();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_sunsong_ranch_harvest::CheckPlot);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_ranch_harvest::CheckLoot, EFFECT_0, SPELL_EFFECT_CREATE_RANDOM_ITEM);
        AfterHit += SpellHitFn(spell_sunsong_ranch_harvest::FinishLoot);
    }

    ObjectGuid _crop;
    uint32 _before = 0;
};

class spell_sunsong_scallion_bed : public SpellScript
{
    PrepareSpellScript(spell_sunsong_scallion_bed);

    TempSummon* FindSeedBed(Player& player)
    {
        using namespace SunsongRanch;
        TempSummon* closest = nullptr;
        float distance = GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(&player);
        for (auto plot : {GinaBed, DailyScallionBed})
            if (HasScallionBed(player, plot) && ScallionBedStage(player, plot) == ScallionTilled)
                if (auto bed = FindScallionCrop(player, plot, ScallionTilled); bed && player.IsWithinDistInMap(bed, distance) &&
                    player.IsWithinLOSInMap(bed))
                {
                    distance = player.GetDistance(bed);
                    closest = bed;
                }
        return closest;
    }

    SpellCastResult CheckBed()
    {
        using namespace SunsongRanch;
        auto player = GetCaster()->ToPlayer();
        if (!player || player->GetVehicle() || player->HasPendingTeleport())
            return SPELL_FAILED_BAD_TARGETS;

        uint32 const spell = GetSpellInfo()->Id;
        auto const required = spell == TillScallionBed ? ScallionSoil : ScallionTilled;

        auto item = GetCastItem();
        if (spell == PlantScallions && (!item || item->GetEntry() != ScallionSeeds))
            return SPELL_FAILED_BAD_TARGETS;
        if (spell == ThrowScallionSeeds && (!item || (item->GetEntry() != ScallionSeedBag && item->GetEntry() != ScallionSeedPouch)))
            return SPELL_FAILED_BAD_TARGETS;

        auto crop = spell == ThrowScallionSeeds ? FindSeedBed(*player) : ScallionCrop(*player, GetOriginalTarget(), required);
        if (!crop || !HasScallionBed(*player, PlotIndex(*crop)) || ScallionBedStage(*player, PlotIndex(*crop)) != required)
            return SPELL_FAILED_BAD_TARGETS;
        float const radius = spell == ThrowScallionSeeds ? GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(player) : INTERACTION_DISTANCE;
        return player->IsWithinDistInMap(crop, radius) && player->IsWithinLOSInMap(crop) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectBed(std::list<WorldObject*>& targets)
    {
        auto player = GetCaster()->ToPlayer();
        if (!player || CheckBed() != SPELL_CAST_OK)
        {
            targets.clear();
            return;
        }
        auto crop = FindSeedBed(*player);
        targets.clear();
        if (crop)
            targets.push_back(crop);
    }

    void WorkBed(SpellEffIndex effect)
    {
        using namespace SunsongRanch;
        PreventHitDefaultEffect(effect);
        if (CheckBed() != SPELL_CAST_OK)
            return;
        auto player = GetCaster()->ToPlayer();
        bool const tilling = GetSpellInfo()->Id == TillScallionBed;
        if (auto crop = ScallionCrop(*player, GetHitUnit(), tilling ? ScallionSoil : ScallionTilled))
        {
            std::size_t const plot = PlotIndex(*crop);
            SetScallionProgress(*player, plot, tilling ? ScallionTilled : ScallionParched);
            if (!tilling)
                player->KilledMonsterCredit(ScallionPlanted);
            crop->UnSummon();
            RefreshScallionBed(*player, plot);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_sunsong_scallion_bed::CheckBed);
        if (m_scriptSpellId == SunsongRanch::ThrowScallionSeeds)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sunsong_scallion_bed::SelectBed, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_scallion_bed::WorkBed, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_sunsong_harvest_scallions : public SpellScript
{
    PrepareSpellScript(spell_sunsong_harvest_scallions);

    SpellCastResult CheckBed()
    {
        using namespace SunsongRanch;
        auto player = GetCaster()->ToPlayer();
        if (!player || player->HasPendingTeleport() || player->GetVehicle())
            return SPELL_FAILED_BAD_TARGETS;
        auto crop = ScallionCrop(*player, GetOriginalTarget(), ScallionRipe);
        return crop && HasScallionBed(*player, PlotIndex(*crop)) && ScallionBedStage(*player, PlotIndex(*crop)) == ScallionRipe &&
            player->IsWithinDistInMap(crop, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(crop) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void CheckLoot(SpellEffIndex effect)
    {
        auto player = GetCaster()->ToPlayer();
        if (GetHitUnit() != player || CheckBed() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(effect);
            return;
        }
        _crop = GetOriginalTargetGUID();
        _before = player->GetItemCount(SunsongRanch::Scallions, false);
    }

    void PreventEarlyCredit(SpellEffIndex effect) { PreventHitDefaultEffect(effect); }

    void FinishLoot()
    {
        using namespace SunsongRanch;
        auto player = GetCaster()->ToPlayer();
        if (_crop.IsEmpty() || GetHitUnit() != player || player->GetItemCount(Scallions, false) < _before + ScallionHarvestAmount)
            return;
        if (auto crop = ScallionCrop(*player, ObjectAccessor::GetCreature(*player, _crop), ScallionRipe))
        {
            if (PlotIndex(*crop) == GinaBed)
            {
                player->SetScallionBedProgress(HarvestedBed);
                player->KilledMonsterCredit(ScallionHarvested);
            }
            else
                player->SetDailyScallionBedProgress(0);
            crop->UnSummon();
        }
        _crop.Clear();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_sunsong_harvest_scallions::CheckBed);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_harvest_scallions::CheckLoot, EFFECT_1, SPELL_EFFECT_CREATE_RANDOM_ITEM);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_harvest_scallions::PreventEarlyCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHitTarget += SpellEffectFn(spell_sunsong_harvest_scallions::PreventEarlyCredit, EFFECT_3, SPELL_EFFECT_SCRIPT_EFFECT);
        AfterHit += SpellHitFn(spell_sunsong_harvest_scallions::FinishLoot);
    }

    ObjectGuid _crop;
    uint32 _before = 0;
};

enum eBonobosSpells
{
    SPELL_GOING_BANANAS     = 125363,
    SPELL_BANANARANG        = 125311,
    SPELL_TOSS_FILTH        = 125365,
};

enum eBonobosEvents
{
    EVENT_GOING_BANANAS         = 1,
    EVENT_BANANARANG            = 2,
    EVENT_TOSS_FILTH            = 3,
};

class mob_bonobos : public CreatureScript
{
    public:
        mob_bonobos() : CreatureScript("mob_bonobos") 
        { 
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_bonobosAI(creature);
        }

        struct mob_bonobosAI : public ScriptedAI
        {
            mob_bonobosAI(Creature* creature) : ScriptedAI(creature)
            {
            }

            EventMap events;

            void Reset()
            {
                events.Reset();
                
                events.RescheduleEvent(EVENT_GOING_BANANAS,        12000);
                events.RescheduleEvent(EVENT_BANANARANG,             8000);
                events.RescheduleEvent(EVENT_TOSS_FILTH,            15000);
            }

            void JustDied(Unit* /*killer*/)
            {
            }

            void UpdateAI(uint32 diff)
            {
                if (!UpdateVictim())
                    return;
                
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                events.Update(diff);
                

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_GOING_BANANAS:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_GOING_BANANAS, false);
                            events.RescheduleEvent(EVENT_GOING_BANANAS,      10000);
                            break;
                        case EVENT_BANANARANG:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_BANANARANG, false);
                            events.RescheduleEvent(EVENT_BANANARANG, 20000);
                            break;
                        case EVENT_TOSS_FILTH:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_TOSS_FILTH, false);
                            events.RescheduleEvent(EVENT_TOSS_FILTH, 15000);
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }
        };
};

namespace
{
namespace CatchAndCarry
{
constexpr uint32 MapId = 870;
constexpr uint32 Valley = 5805;
constexpr uint32 Granary = 5982;
constexpr uint32 QuestId = 33022;
constexpr uint32 Bag = 102372;
constexpr uint32 CarryingGrain = 146357;
constexpr uint32 DeliveryCredit = 72900;
constexpr uint32 Thrower = 66205;
constexpr uint32 ThrowerSpawn = 206640;
constexpr uint32 Receiver = 73309;
constexpr uint32 ReceiverSpawn = 207128;
constexpr uint32 Wagon = 213756;
constexpr uint32 WagonSpawn = 76180;
constexpr uint32 SackVisual = 27768;
constexpr uint32 SackVisualSpell = 130207;
constexpr uint8 MaxSacks = 5;
constexpr uint32 FlightTime = 2400;
constexpr uint32 ThrowInterval = 1800;
Position const CatchPoints[] =
{
    {-559.395f, 633.704f, 138.228f},
    {-561.402f, 629.966f, 138.197f},
    {-565.913f, 638.007f, 138.722f}
};

bool OnFoot(Player const& player)
{
    ShapeshiftForm const form = player.GetShapeshiftForm();
    return player.IsAlive() && !player.IsMounted() && !player.IsFlying() && !player.GetVehicle() &&
        form != FORM_FLIGHT && form != FORM_FLIGHT_EPIC;
}

Creature* FindActor(Player& player, uint32 entry, uint32 spawn)
{
    Creature* actor = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    if (actor && actor->GetEntry() == entry && actor->GetDBTableGUIDLow() == spawn &&
        actor->IsInWorld() && actor->IsAlive() && actor->InSamePhase(&player))
        return actor;
    return nullptr;
}

bool IsAtWagon(Player& player)
{
    Creature* receiver = FindActor(player, Receiver, ReceiverSpawn);
    if (!receiver || player.GetExactDist2d(receiver) > 2.2f ||
        std::abs(player.GetPositionZ() - receiver->GetPositionZ()) > 1.1f || !player.IsWithinLOSInMap(receiver))
        return false;

    GameObject* wagon = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Wagon, WagonSpawn));
    return wagon && wagon->GetEntry() == Wagon && wagon->GetDBTableGUIDLow() == WagonSpawn &&
        wagon->IsInWorld() && wagon->isSpawned() && wagon->InSamePhase(&player);
}
}

class spell_halfhill_catch_grain : public AuraScript
{
    PrepareAuraScript(spell_halfhill_catch_grain);

    bool Validate(SpellInfo const*) override
    {
        using namespace CatchAndCarry;
        if (!ValidateSpellInfo({CarryingGrain, SackVisualSpell}))
            return false;

        // The server loads the spell's visual binding, while the client plays the missile.
        uint32 const loadedVisual = sSpellMgr->GetSpellInfo(SackVisualSpell)->GetSpellVisual();
        if (loadedVisual != SackVisual)
        {
            TC_LOG_ERROR("scripts", "Catch and Carry: spell %u has visual %u, expected %u", SackVisualSpell, loadedVisual, SackVisual);
            return false;
        }

        return true;
    }

    bool Load() override { return GetUnitOwner()->IsPlayer(); }

    void BindBag(AuraEffect const*, AuraEffectHandleModes)
    {
        using namespace CatchAndCarry;
        Player* player = GetTarget()->ToPlayer();
        if (!player || GetCaster() != player || player->GetMapId() != MapId || player->GetZoneId() != Valley ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !OnFoot(*player))
            return;

        _bag = GetAura()->GetCastItemGUID();
        Item* item = player->GetItemByGuid(_bag);
        if (item && item->GetEntry() == Bag && Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            _attempt = player->GetQuestCancellationReceipt(QuestId);
    }

    void Update(uint32 diff)
    {
        using namespace CatchAndCarry;
        Player* player = GetUnitOwner()->ToPlayer();
        if (!player->IsInWorld())
            return;

        Item* item = player->GetItemByGuid(_bag);
        if (!_attempt || _attempt->load(std::memory_order_acquire) || !item ||
            !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) ||
            player->GetMapId() != MapId || player->GetZoneId() != Valley || !OnFoot(*player) ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            GetAura()->Remove(AURA_REMOVE_BY_CANCEL);
            return;
        }

        if (player->GetAreaId() != Granary)
        {
            player->RemoveAurasDueToSpell(CarryingGrain);
            _inFlight = false;
            _timer = 0;
            return;
        }

        Aura* carrying = player->GetAura(CarryingGrain, player->GetGUID());
        if (carrying && IsAtWagon(*player))
        {
            uint8 const sacks = carrying->GetStackAmount();
            carrying->Remove();
            _inFlight = false;
            for (uint8 i = 0; i < sacks && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; ++i)
                player->KilledMonsterCredit(DeliveryCredit);
            return;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        Creature* thrower = FindActor(*player, Thrower, ThrowerSpawn);
        if (!thrower || thrower->isInCombat() || !player->IsWithinDistInMap(thrower, 32.f) ||
            !player->HaveAtClient(thrower) || (carrying && carrying->GetStackAmount() >= MaxSacks))
        {
            _inFlight = false;
            _timer = 500;
            return;
        }

        Position const& landing = CatchPoints[_point];
        if (_inFlight)
        {
            _inFlight = false;
            _timer = ThrowInterval;
            _point = (_point + 1) % std::size(CatchPoints);
            if (player->GetExactDist2d(landing) <= 2.6f &&
                std::abs(player->GetPositionZ() - landing.GetPositionZ()) <= 1.6f &&
                player->IsWithinLOS(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ() + 1.f))
                player->CastSpell(player, CarryingGrain, true);
            return;
        }

        WorldPackets::Spells::PlaySpellVisual sack;
        sack.Source = thrower->GetGUID();
        sack.TargetPosition = landing;
        sack.SpellVisualID = SackVisual;
        sack.SpeedAsTime = true;
        sack.TravelSpeed = FlightTime / 1000.f;
        player->SendDirectMessage(sack.Write());
        _inFlight = true;
        _timer = FlightTime;
    }

    void SpillGrain(AuraEffect const*, ProcEventInfo& eventInfo)
    {
        if (DamageInfo const* damage = eventInfo.GetDamageInfo(); damage && (damage->GetDamage() || damage->GetAbsorb()))
            GetTarget()->RemoveAurasDueToSpell(CatchAndCarry::CarryingGrain);
    }

    void RemoveBag(AuraEffect const*, AuraEffectHandleModes)
    {
        GetTarget()->RemoveAurasDueToSpell(CatchAndCarry::CarryingGrain);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_halfhill_catch_grain::BindBag, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_halfhill_catch_grain::RemoveBag, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnAuraUpdate += AuraUpdateFn(spell_halfhill_catch_grain::Update);
        OnEffectProc += AuraEffectProcFn(spell_halfhill_catch_grain::SpillGrain, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _bag;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _timer = 0;
    std::size_t _point = 0;
    bool _inFlight = false;
};
}

namespace
{
class npc_halfhill_ella_chen : public CreatureScript
{
public:
    npc_halfhill_ella_chen() : CreatureScript("npc_halfhill_ella_chen") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* actor) : ScriptedAI(actor) { }

        void Reset() override { me->SetStandState(UNIT_STAND_STATE_SIT_CHAIR); }

        bool CanBeVisibleFor(WorldObject const* seer) const override
        {
            if (!seer)
                return ScriptedAI::CanBeVisibleFor(seer);
            auto unit = seer->ToUnit();
            auto player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            return player && player->IsActiveQuest(HalfhillEllaBrew::QuestId) && ScriptedAI::CanBeVisibleFor(seer);
        }
    };

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (actor->GetMapId() == HalfhillEllaBrew::MapId && actor->GetDBTableGUIDLow() == HalfhillEllaBrew::ChenSpawn)
            return new AI(actor);
        return new ScriptedAI(actor);
    }
};

class spell_halfhill_ella_brew : public SpellScript
{
    PrepareSpellScript(spell_halfhill_ella_brew);

    bool CanOffer(Player const* player, Creature const* chen)
    {
        using namespace HalfhillEllaBrew;
        auto item = GetCastItem();
        return player && player->IsAlive() && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            item && item->GetEntry() == Brew && item->GetOwnerGUID() == player->GetGUID() &&
            Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()) &&
            chen && chen->IsAlive() && !chen->IsDespawn() && chen->GetEntry() == Chen &&
            chen->GetMapId() == MapId && chen->GetDBTableGUIDLow() == ChenSpawn &&
            player->canSeeOrDetect(chen) && player->IsWithinLOSInMap(chen);
    }

    SpellCastResult CheckOffer()
    {
        return CanOffer(GetCaster()->ToPlayer(), GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr)
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Taste(SpellEffIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* chen = GetHitCreature();
        if (!CanOffer(player, chen))
            return;

        player->KilledMonsterCredit(HalfhillEllaBrew::Credit);
        if (player->GetQuestStatus(HalfhillEllaBrew::QuestId) == QUEST_STATUS_COMPLETE && chen->IsAIEnabled)
            chen->AI()->Talk(0, player->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_halfhill_ella_brew::CheckOffer);
        OnEffectHitTarget += SpellEffectFn(spell_halfhill_ella_brew::Taste, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_valley_of_the_four_winds()
{
    new mob_bonobos();
    new player_sunsong_ranch_tutorial();
    RegisterSpellScript(spell_sunsong_ranch_till_and_plant);
    RegisterSpellScript(spell_sunsong_ranch_water);
    RegisterSpellScript(spell_sunsong_ranch_harvest);
    RegisterSpellScript(spell_sunsong_scallion_bed);
    RegisterSpellScript(spell_sunsong_harvest_scallions);
    RegisterAuraScript(spell_halfhill_catch_grain);
    new npc_halfhill_ella_chen();
    RegisterSpellScript(spell_halfhill_ella_brew);
}
