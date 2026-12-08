#include "ScriptMgr.h"
#include "AreaTriggerAI.h"
#include "Creature.h"
#include "Player.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ObjectAccessor.h"

// Two overlapping native Spirit Winds boxes share a corridor. Only remove a
// force owned by this box; an exit must not clear the other box's force.
struct at_titanstrike_spirit_winds : AreaTriggerAI
{
    explicit at_titanstrike_spirit_winds(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    static constexpr uint64 PaladinLower = 382199;
    static constexpr uint64 PaladinUpper = 382200;
    uint64 emitter = 0;

    bool Active() const
    {
        auto progress = at->GetMapId() == 1495 ? sScenarioMgr->GetScenario(at->GetInstanceId()) : nullptr;
        if (!progress || progress->GetCurrentStep() != 1)
            return false;

        return progress->GetScenarioId() == 1068 ||
            (progress->GetScenarioId() == 1082 && (emitter == PaladinLower || emitter == PaladinUpper));
    }

    void CalculateDuration(int32& /*duration*/) override
    {
        auto* caster = at->GetCaster();
        auto* helper = caster ? caster->ToCreature() : nullptr;
        if (!helper)
            return;

        emitter = helper->GetDBTableGUIDLow();
        if (!Active())
            return;

        // Each native kit58494 is the entire corridor, not one force box.
        // The extra copy extends past the tornado endpoints onto the stairs.
        if (emitter == 365439 || emitter == PaladinLower)
        {
            at->SetUInt32Value(AREATRIGGER_FIELD_SPELL_FOR_VISUALS, 0);
            at->SetUInt32Value(AREATRIGGER_FIELD_SPELL_XSPELL_VISUAL_ID, 0);
        }

        if (emitter == PaladinUpper)
        {
            float const x = at->GetPositionX();
            float const y = at->GetPositionY();
            float const floor = helper->GetHeight(x, y, at->GetPositionZ() + 2.0f, true, 6.0f);
            if (std::isfinite(floor) && floor > INVALID_HEIGHT)
                at->Relocate(x, y, floor, at->GetOrientation());
        }
    }

    bool CreateUnitList(std::list<Unit*>& units) override
    {
        for (auto const& ref : at->GetMap()->GetPlayers())
            if (auto player = ref.getSource())
                if (at->InSamePhaseId(player) && player->IsAlive())
                    units.push_back(player);
        return true; // native IsInArea still checks the oriented box
    }

    void Remove(Unit* unit)
    {
        if (auto player = unit->ToPlayer())
            if (player->GetForceGUID() == at->GetGUID())
                player->SendMovementForce(at);
    }

    void Apply(Unit* unit)
    {
        auto player = unit->ToPlayer();
        if (!player)
            return;
        if (!Active() || !player->IsAlive() || player->GetVehicle() || player->isInFlight() ||
            player->HasAuraType(SPELL_AURA_DISABLE_MOVEMENT_FORCE) || player->HasAura(210942))
        {
            Remove(player);
            return;
        }
        if (player->GetForceGUID().IsEmpty())
        {
            auto data = at->GetAreaTriggerInfo();
            player->SendMovementForce(at, Position(data.windX, data.windY, data.windZ), data.windSpeed, data.windType, true);
        }
    }

    void OnUnitEnter(Unit* unit) override { Apply(unit); }
    void OnUnitExit(Unit* unit) override { Remove(unit); }
    void BeforeRemove(Unit* unit) override { Remove(unit); }
    void OnUpdate(uint32 /*diff*/) override
    {
        for (auto guid : *at->GetAffectedPlayers())
            if (auto unit = ObjectAccessor::GetUnit(*at, guid))
                Apply(unit); // retry after leaving a tornado or an overlapping box
    }
};

void AddSC_titanstrike_storms()
{
    RegisterAreaTriggerAI(at_titanstrike_spirit_winds);
}
