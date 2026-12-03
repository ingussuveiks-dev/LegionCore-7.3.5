#include "ScriptedEscortAI.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SunsongRanchTutorial.h"
#include "TemporarySummon.h"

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
        if (!quest && !needsMarshLily)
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
            player->GetQuestStatus(Tending) != QUEST_STATUS_INCOMPLETE)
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

void AddSC_valley_of_the_four_winds()
{
    new mob_bonobos();
    new player_sunsong_ranch_tutorial();
    RegisterSpellScript(spell_sunsong_ranch_till_and_plant);
    RegisterSpellScript(spell_sunsong_ranch_water);
    RegisterSpellScript(spell_sunsong_ranch_harvest);
}
