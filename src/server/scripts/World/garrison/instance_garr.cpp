/*
*/

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "CreatureTextMgr.h"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "ObjectAccessor.h"

enum data
{
    Q_BUILD_BARRACKS_H   = 34461,
    Q_BUILD_BARRACKS_A   = 34587,

    GAR_BARRACK_BUILD   = 26,

    NPC_GAZLO           = 78466,
    NPC_BAROS           = 77209,
};

namespace
{
class FrostwallBarracks : public InstanceScript
{
public:
    FrostwallBarracks(InstanceMap* map, uint64 gazloweSpawn) : InstanceScript(map), _gazloweSpawn(gazloweSpawn) { }

    void OnPlaceBuilding(Player* player, Garrison*, uint32 buildingId, uint32 plotId, time_t& time) override
    {
        if (buildingId == GAR_BARRACK_BUILD && player->GetMap() == instance &&
            player->GetGUIDLow() == instance->GetInstanceId() &&
            player->GetQuestStatus(Q_BUILD_BARRACKS_H) == QUEST_STATUS_INCOMPLETE &&
            sGarrisonMgr.GetPlotFinalizeGOInfo(plotId))
            time -= 3540; // The tutorial Barracks takes one minute.
    }

    void OnCreatureCreate(Creature* creature) override
    {
        if (creature->GetEntry() == NPC_GAZLO && creature->GetDBTableGUIDLow() == _gazloweSpawn)
        {
            _gazlowe = creature->GetGUID();
            _plot = 0;
            _attempts = 0;
        }

        if (creature->GetEntry() == 76411 && instance->GetId() == 1152)
        {
            uint32 const spells[] = {163066, 163071, 163069};
            creature->CastSpell(creature, spells[urand(0, 2)]);
        }
    }

    void Update(uint32 diff) override
    {
        if (diff < _updateTimer)
        {
            _updateTimer -= diff;
            return;
        }
        _updateTimer = 500;

        auto* gazlowe = instance->GetCreature(_gazlowe);
        if (!gazlowe || !gazlowe->IsAlive())
            return;

        // A Draenor garrison instance is keyed by its actual owner's player GUID.
        auto* owner = ObjectAccessor::FindPlayer(instance, ObjectGuid::Create<HighGuid::Player>(instance->GetInstanceId()));
        QuestStatus const status = owner ? owner->GetQuestStatus(Q_BUILD_BARRACKS_H) : QUEST_STATUS_NONE;
        auto* garrison = owner && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
            ? owner->GetGarrison() : nullptr;
        auto* plot = garrison ? garrison->GetPlotWithBuildingType(GARR_BTYPE_BARRACKS) : nullptr;
        auto const* site = plot ? sGarrisonMgr.GetPlotFinalizeGOInfo(plot->PacketInfo.GarrPlotInstanceID) : nullptr;
        if (!site)
        {
            if (_plot)
            {
                _plot = 0;
                _attempts = 0;
                gazlowe->GetMotionMaster()->MovePoint(2, gazlowe->GetHomePosition());
            }
            return;
        }

        if (status != QUEST_STATUS_INCOMPLETE || !owner->IsAlive() || owner->GetQuestObjectiveData(Q_BUILD_BARRACKS_H, NPC_GAZLO))
            return;

        Position const& finalizer = site->FactionInfo[garrison->GetFaction()].Pos;
        Position arrival;
        float z = finalizer.GetPositionZ();
        finalizer.SimplePosXYRelocationByAngle(arrival, 2.5f, finalizer.GetAngle(gazlowe->GetHomePosition()), true);
        gazlowe->UpdateGroundPositionZ(arrival.GetPositionX(), arrival.GetPositionY(), z);
        arrival.Relocate(arrival.GetPositionX(), arrival.GetPositionY(), z);

        if (gazlowe->GetPosition().GetExactDist(arrival) < 1.5f && gazlowe->IsStopped())
        {
            if (owner->IsWithinDistInMap(gazlowe, 8.0f) && owner->IsWithinLOSInMap(gazlowe))
                owner->KilledMonsterCredit(NPC_GAZLO, gazlowe->GetGUID());
            return;
        }

        uint32 const plotId = plot->PacketInfo.GarrPlotInstanceID;
        if (_plot == plotId && (gazlowe->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE || _attempts >= 3))
            return;

        if (_plot != plotId)
        {
            _plot = plotId;
            _attempts = 0;
            gazlowe->SetWalk(true);
            sCreatureTextMgr->SendChat(gazlowe, TEXT_GENERIC_3, owner->GetGUID());
        }
        ++_attempts;
        gazlowe->GetMotionMaster()->MovePoint(1, arrival);
    }

private:
    uint64 const _gazloweSpawn;
    ObjectGuid _gazlowe;
    uint32 _updateTimer = 500;
    uint32 _plot = 0;
    uint8 _attempts = 0;
};

class FrostwallGarrisonScript : public InstanceMapScript
{
public:
    FrostwallGarrisonScript(char const* name, uint32 map, uint64 gazloweSpawn) : InstanceMapScript(name, map), _gazloweSpawn(gazloweSpawn) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new FrostwallBarracks(map, _gazloweSpawn);
    }

private:
    uint64 const _gazloweSpawn;
};
}
class wod_garrisone_alliance_lvl1 : public InstanceMapScript
{
public:
    wod_garrisone_alliance_lvl1() : InstanceMapScript("wod_garrisone_alliance_lvl1", 1158) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new wod_garrisone_alliance_lvl1_InstanceMapScript(map);
    }

    struct wod_garrisone_alliance_lvl1_InstanceMapScript : public InstanceScript
    {
        wod_garrisone_alliance_lvl1_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        void Initialize() override
        {

        }

        void OnPlaceBuilding(Player* player, Garrison* garrison, uint32 garrBuildingId, uint32 garrPlotInstanceId, time_t &time) override
        {
            if (garrBuildingId == GAR_BARRACK_BUILD)
            {
                if (player->GetQuestStatus(Q_BUILD_BARRACKS_A) != QUEST_STATUS_INCOMPLETE)
                    return;

                if (Creature *baros = player->FindNearestCreature(NPC_BAROS, 100.0f))
                {
                    //ToDo: event 60 sec len
                    sCreatureTextMgr->SendChat(baros, TEXT_GENERIC_4, player->GetGUID());
                    sCreatureTextMgr->SendChat(baros, TEXT_GENERIC_5, player->GetGUID());
                    sCreatureTextMgr->SendChat(baros, TEXT_GENERIC_6, player->GetGUID());
                    sCreatureTextMgr->SendChat(baros, TEXT_GENERIC_7, player->GetGUID());
                    time -= 3540;
                    //if (Garrison::Plot* plot = garrison->GetPlot(garrPlotInstanceId))
                    //    plot->BuildingInfo.PacketInfo->TimeBuilt -= 3540;
                }
            }
        };

        void Update(uint32 diff) override
        {

        }
    };
};

void AddSC_garrison_instance()
{
    new FrostwallGarrisonScript("wod_garrisone_horde_lvl1", 1152, 344918);
    new FrostwallGarrisonScript("wod_garrisone_horde_lvl2", 1330, 347863);
    new FrostwallGarrisonScript("wod_garrisone_horde_lvl3", 1153, 261233);
    new wod_garrisone_alliance_lvl1();
}
