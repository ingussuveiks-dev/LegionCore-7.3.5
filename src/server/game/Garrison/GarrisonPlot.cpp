
#include "GarrisonPlot.h"
#include "DraenorGemBoutique.h"
#include "DraenorInnGuests.h"
#include "DraenorTormmok.h"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "ObjectMgr.h"
#include "GarrisonMgr.h"
#include <G3D/Quat.h>

#define RESP_GO_LOOT (12 * HOUR * MINUTE)

namespace
{
Position FindBuildingFloor(GameObject& building, Map& map, float forward, float side)
{
    float z = 4.0f;
    building.CalculatePassengerPosition(forward, side, z);
    float floor = map.GetHeight(forward, side, z, true, 8.0f);
    if (building.m_model)
        floor = std::max(floor, building.m_model->getHeight(forward, side, z, 8.0f, building.GetPhases(), false));

    return Position(forward, side, floor, building.GetOrientation());
}

void PlaceMageTowerActors(Plot& plot, Map& map, GameObject& building, GarrisonFactionIndex faction)
{
    bool const horde = faction == GARRISON_FACTION_INDEX_HORDE;
    auto& spawns = plot.BuildingInfo.Spawns;
    auto const alreadyPlaced = [&spawns](uint32 entry)
    {
        return std::any_of(spawns.begin(), spawns.end(), [entry](ObjectGuid const& guid) { return guid.GetEntry() == entry; });
    };

    // Keep the existing Gez'la and order pickup when this plot already supplies them.
    uint32 const questGiver = horde ? 79836 : 77367;
    uint32 const worker = horde ? 91577 : 91582;
    for (uint32 entry : {questGiver, worker})
    {
        if (alreadyPlaced(entry))
            continue;

        bool const isWorker = entry == worker;
        Position const stand = FindBuildingFloor(building, map, isWorker ? 16.0f : 6.4f, isWorker ? 2.8f : 0.0f);
        if (!std::isfinite(stand.GetPositionZ()) || std::abs(stand.GetPositionZ() - building.GetPositionZ()) > 4.0f)
            continue;

        auto creature = std::make_unique<Creature>();
        if (creature->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), &map, 1, entry, 0, 0,
            stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), stand.GetOrientation()) &&
            creature->IsPositionValid() && map.AddToMap(creature.get()))
            spawns.insert(creature.release()->GetGUID());
    }

    uint32 const shipmentChest = horde ? 240601 : 240602;
    if (alreadyPlaced(shipmentChest))
        return;

    Position const stand = FindBuildingFloor(building, map, 16.0f, 6.8f);
    if (!std::isfinite(stand.GetPositionZ()) || std::abs(stand.GetPositionZ() - building.GetPositionZ()) > 4.0f)
        return;

    auto chest = std::make_unique<GameObject>();
    float const halfOrientation = stand.GetOrientation() * 0.5f;
    G3D::Quat const rotation(0.0f, 0.0f, std::sin(halfOrientation), std::cos(halfOrientation));
    if (chest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), shipmentChest, &map, 1,
        stand, rotation, 255, GO_STATE_READY) && chest->IsPositionValid())
    {
        chest->garrBuildingType = GARR_BTYPE_MAGETOWER;
        chest->SetRespawnDelayTime(RESP_GO_LOOT);
        if (map.AddToMap(chest.get()))
            spawns.insert(chest.release()->GetGUID());
    }
}
}

bool Building::CanActivate() const
{
    if (PacketInfo && PacketInfo->TimeBuilt + sGarrBuildingStore.AssertEntry(PacketInfo->GarrBuildingID)->BuildSeconds <= GameTime::GetGameTime())
        return true;

    return false;
}

//! Only for GARR_BTYPE_TRADING_POST
void Plot::getRandTrader(uint32 & entry)
{
    const uint32 __data[2][5] =
    {
        { 87200, 87201, 87203, 87202, 87204 },
        { 86779, 86778, 86776, 86777, 86683 }
    };

    auto isHorde = false;

    switch (entry)
    {
        //Horde
    case 86779:
    case 86778:
    case 86776:
    case 86777:
    case 86683:
        isHorde = true;
        break;
        //Alliance
    case 87200:
    case 87201:
    case 87203:
    case 87202:
    case 87204:
        break;
    default:
        return;
    }

    entry = __data[isHorde][urand(0, 4)];

    for (ObjectGuid const& guid : BuildingInfo.Spawns)
        if (guid.GetEntry() == entry)
            getRandTrader(entry);
}

bool isSpecialSpawnEntry(uint32 entry)
{
    switch (entry)
    {
        //GARR_BTYPE_WORKSHOP lvl1
    case 233900:
    case 234146:
    case 235078:
    case 234095:
        //GARR_BTYPE_WORKSHOP lvl2
    case 233901:
    case 234017:
    case 233899:
    case 235126:
    case 234018:
    case 234019:
        return true;
    }

    return false;
}

void getRandSpecialEntry(uint32 buildingTypeID, uint32 lvl, uint32 &entry)
{
    uint32  const workshop[10] = { 233900, 234146, 235078, 234095, 233901, 234017, 233899, 235126, 234018, 234019 };
    switch (buildingTypeID)
    {
    case GARR_BTYPE_WORKSHOP:
        entry = workshop[urand(0, lvl > 1 ? 10 : 4)];
        break;
    default:
        break;
    }
}

//GARR_BTYPE_WORKSHOP
GameObject* Plot::CreateGameObject(Map* map, GarrisonFactionIndex faction, Garrison* garrison)
{
    if (GarrisonConst::Globals::isClassHallMap(map->GetId()) || PacketInfo.GarrPlotInstanceID == GarrisonConst::Globals::ShipyardPlotID)
        return nullptr;

    auto entry = EmptyGameObjectId;
    GarrBuildingEntry const* buildingEtry = nullptr;
    if (BuildingInfo.PacketInfo)
    {
        auto plotEntry = sGarrPlotStore.AssertEntry(sGarrPlotInstanceStore.AssertEntry(PacketInfo.GarrPlotInstanceID)->GarrPlotID);
        buildingEtry = sGarrBuildingStore.AssertEntry(BuildingInfo.PacketInfo->GarrBuildingID);
        entry = faction == GARRISON_FACTION_INDEX_HORDE ? plotEntry->HordeConstructObjID : plotEntry->AllianceConstructObjID;
        if (BuildingInfo.PacketInfo->Active || !entry)
            entry = faction == GARRISON_FACTION_INDEX_HORDE ? buildingEtry->HordeGameObjectID : buildingEtry->AllianceGameObjectID;
    }

    if (!sObjectMgr->GetGameObjectTemplate(entry))
    {
        TC_LOG_ERROR("entities.player", "Garrison attempted to spawn gameobject whose template doesn't exist (%u)", entry);
        return nullptr;
    }

    Position const& pos = PacketInfo.PlotPos;
    GameObject* building = sObjectMgr->IsStaticTransport(entry) ? new StaticTransport : new GameObject;
    if (!building->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map, 1, pos, G3D::Quat(RotationX, RotationY, RotationZ, RotationW), 255, GO_STATE_READY))
    {
        delete building;
        return nullptr;
    }

    if ((building->GetGoType() == GAMEOBJECT_TYPE_GARRISON_BUILDING || building->GetGoType() == GAMEOBJECT_TYPE_GARRISON_PLOT)/* && building->GetGOInfo()->garrisonBuilding.mapID*/)
    {
        if (auto goList = sGarrisonMgr.GetGoSpawnBuilding(PacketInfo.GarrPlotInstanceID, BuildingInfo.PacketInfo && BuildingInfo.PacketInfo->Active ? BuildingInfo.PacketInfo->GarrBuildingID : 0))
        {
            for (auto const& data : *goList)
            {
                if (GarrisonMgr::getFirstMap(map->GetId()) != data.mapid)
                    continue;

                if (data.building && !BuildingInfo.PacketInfo || (BuildingInfo.PacketInfo && BuildingInfo.PacketInfo->Active == data.building))
                    continue;

                entry = data.id;
                bool const specSpawn = isSpecialSpawnEntry(entry);
                if (specSpawn)
                    getRandSpecialEntry(buildingEtry->BuildingType, buildingEtry->UpgradeLevel, entry);

                GameObject* linkGO = sObjectMgr->IsStaticTransport(entry) ? new StaticTransport : new GameObject;
                if (!linkGO->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map, 1, Position(data.posX, data.posY, data.posZ, data.orientation), data.rotation, 255, GO_STATE_READY) || !linkGO->IsPositionValid() || !map->AddToMap(linkGO))
                {
                    delete linkGO;
                    continue;
                }

                if (buildingEtry)
                    linkGO->garrBuildingType = buildingEtry->BuildingType;

                if (specSpawn && buildingEtry)
                {
                    if (auto specTime = garrison->GetSpecialSpawnBuildingTime(buildingEtry->BuildingType))
                    {
                        // fix this? this is probably incorrect as GetSpecialSpawnBuildingTime already returns a diff
                        int32 d = specTime - GameTime::GetGameTime();
                        if (d > 0)
                            linkGO->SetRespawnTime(d);
                    }
                }

                linkGO->SetRespawnDelayTime(RESP_GO_LOOT);
                BuildingInfo.Spawns.insert(linkGO->GetGUID());
            }
        }

        if (auto npcList = sGarrisonMgr.GetNpcSpawnBuilding(PacketInfo.GarrPlotInstanceID, BuildingInfo.PacketInfo && BuildingInfo.PacketInfo->Active ? BuildingInfo.PacketInfo->GarrBuildingID : 0))
        {
            for (auto const& data : *npcList)
            {
                if (data.id == DraenorInn::Millhouse || GarrisonMgr::getFirstMap(map->GetId()) != data.mapid)
                    continue;

                if (data.building && !BuildingInfo.PacketInfo || (BuildingInfo.PacketInfo && BuildingInfo.PacketInfo->Active == data.building))
                    continue;

                entry = data.id;

                //rand npc check.
                if (buildingEtry && buildingEtry->BuildingType == GARR_BTYPE_TRADING_POST)
                    getRandTrader(entry);

                auto linkNPC = new Creature();
                if (!linkNPC->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, 1, entry, 0, 0, data.posX, data.posY, data.posZ, data.orientation) || !linkNPC->IsPositionValid() || !map->AddToMap(linkNPC))
                {
                    delete linkNPC;
                    continue;
                }

                if (data.building)
                    linkNPC->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, urand(0, 1) ? 173 : 69);

                BuildingInfo.Spawns.insert(linkNPC->GetGUID());
            }
        }
    }

    if (buildingEtry && buildingEtry->BuildingType == GARR_BTYPE_MAGETOWER && BuildingInfo.PacketInfo->Active)
        PlaceMageTowerActors(*this, *map, *building, faction);

    BuildingInfo.Guid = building->GetGUID();
    return building;
}

void Plot::DeleteGameObject(Map* map)
{
    if (BuildingInfo.Guid.IsEmpty())
        return;

    for (ObjectGuid const& guid : BuildingInfo.Spawns)
    {
        WorldObject* object = nullptr;
        switch (guid.GetHigh())
        {
        case HighGuid::Creature:
            object = map->GetCreature(guid);
            break;
        case HighGuid::GameObject:
            object = map->GetGameObject(guid);
            break;
        default:
            continue;
        }

        if (object)
            object->AddObjectToRemoveList();
    }

    BuildingInfo.Spawns.clear();

    if (GameObject* oldBuilding = map->GetGameObject(BuildingInfo.Guid))
        oldBuilding->Delete();

    BuildingInfo.Guid.Clear();
}

bool Plot::HasActiveInn(uint8 minimumLevel) const
{
    if (!BuildingInfo.PacketInfo || !BuildingInfo.PacketInfo->Active)
        return false;

    auto const* building = sGarrBuildingStore.LookupEntry(BuildingInfo.PacketInfo->GarrBuildingID);
    return building && building->GarrTypeID == GARRISON_TYPE_GARRISON && building->BuildingType == GARR_BTYPE_TAVERN &&
        building->UpgradeLevel >= minimumLevel;
}

void Plot::RefreshInnGuests(Player& owner, uint32 dailyGuest)
{
    if (!HasActiveInn())
        return;

    Map* map = owner.GetMap();
    GameObject* building = map->GetGameObject(BuildingInfo.Guid);
    if (!building || !building->IsInWorld() || !building->m_model)
        return;

    for (auto const& guest : DraenorInn::Guests)
    {
        bool const millhouse = guest.Entry == DraenorInn::Millhouse;
        bool const wanted = (!millhouse || HasActiveInn(2)) && (DraenorInn::IsScheduled(guest, dailyGuest) ||
            (guest.IntroQuest && owner.GetQuestStatus(guest.IntroQuest) == QUEST_STATUS_COMPLETE) ||
            (guest.DailyQuest && owner.GetQuestStatus(guest.DailyQuest) == QUEST_STATUS_COMPLETE));
        auto current = std::find_if(BuildingInfo.Spawns.begin(), BuildingInfo.Spawns.end(),
            [&guest](ObjectGuid const& guid) { return guid.IsCreature() && guid.GetEntry() == guest.Entry; });
        if (current != BuildingInfo.Spawns.end())
        {
            if (Creature* actor = map->GetCreature(*current))
            {
                if (wanted)
                    continue;
                actor->AddObjectToRemoveList();
            }
            BuildingInfo.Spawns.erase(current);
        }
        if (!wanted)
            continue;

        // The guests use distinct positions on the entrance floor of each inn model.
        bool const ranger = guest.Entry == DraenorInn::Guests.front().Entry;
        float x = owner.GetTeam() == HORDE ? (ranger ? 4.0f : 3.0f) : (ranger ? 4.0f : 2.0f);
        float y = owner.GetTeam() == HORDE ? (ranger ? 3.0f : -4.0f) : (ranger ? -4.0f : 3.0f);
        if (guest.Entry == DraenorInn::Maximillian)
        {
            x = 4.0f;
            y = 0.0f;
        }
        else if (guest.Entry == DraenorInn::Leonid)
        {
            x = 4.0f;
            y = -2.0f;
        }
        else if (guest.Entry == DraenorInn::Lilian)
        {
            x = 4.0f;
            y = 1.5f;
        }
        else if (guest.Entry == DraenorInn::Johnny)
        {
            x = 2.5f;
            y = -1.0f;
        }
        else if (guest.Entry == DraenorInn::Lunk)
        {
            x = 2.5f;
            y = 1.25f;
        }
        else if (guest.Entry == DraenorInn::Budd)
        {
            x = 3.0f;
            y = -2.7f;
        }
        else if (guest.Entry == DraenorInn::Taoshi)
        {
            x = 3.0f;
            y = 2.5f;
        }
        else if (guest.Entry == DraenorInn::Oralius)
        {
            x = 2.0f;
            y = 0.25f;
        }
        else if (guest.Entry == DraenorInn::Impsy)
        {
            x = 2.0f;
            y = -3.75f;
        }
        else if (guest.Entry == DraenorInn::Mylune)
        {
            x = 1.0f;
            y = 1.7f;
        }
        else if (guest.Entry == DraenorInn::Keeshan)
        {
            x = 1.0f;
            y = -1.95f;
        }
        if (guest.InnX || guest.InnY)
        {
            x = guest.InnX;
            y = guest.InnY;
        }
        float z = 2.5f;
        CreatureData const* original = nullptr;
        if (millhouse)
        {
            if (auto const* npcs = sGarrisonMgr.GetNpcSpawnBuilding(PacketInfo.GarrPlotInstanceID, BuildingInfo.PacketInfo->GarrBuildingID))
                for (auto const& data : *npcs)
                    if (data.id == guest.Entry && data.mapid == map->GetId())
                    {
                        original = &data;
                        break;
                    }

            bool const horde = owner.GetTeam() == HORDE;
            x = horde ? -8.45f : 2.25f;
            y = horde ? -3.8f : 3.1f;
            z = horde ? 10.6f : 7.8f;
        }
        if (original)
        {
            x = original->posX;
            y = original->posY;
            z = original->posZ + 0.75f;
        }
        else
            building->CalculatePassengerPosition(x, y, z);
        z = building->m_model->getHeight(x, y, z, 3.0f, building->GetPhases(), false);
        if (!std::isfinite(z))
            continue;

        auto actor = std::make_unique<Creature>();
        float const facing = original ? original->orientation : std::atan2(building->GetPositionY() - y, building->GetPositionX() - x);
        if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, 1, guest.Entry, 0, 0,
            x, y, z, facing))
            continue;

        actor->SetHomePosition(x, y, z, facing);
        actor->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
        if (map->AddToMap(actor.get()))
            BuildingInfo.Spawns.insert(actor.release()->GetGUID());
    }
}

void Plot::RefreshBarracksBodyguard(Player& owner, bool wanted)
{
    Map* map = owner.GetMap();
    auto spawn = std::find_if(BuildingInfo.Spawns.begin(), BuildingInfo.Spawns.end(), [](ObjectGuid const& guid)
    {
        return guid.IsCreature() && guid.GetEntry() == DraenorTormmok::BarracksActor;
    });
    if (spawn != BuildingInfo.Spawns.end())
    {
        if (auto* actor = map->GetCreature(*spawn))
        {
            if (wanted && actor->IsAlive() && !actor->IsDespawn())
                return;
            actor->AddObjectToRemoveList();
        }
        BuildingInfo.Spawns.erase(spawn);
    }
    if (!wanted)
        return;

    auto* building = map->GetGameObject(BuildingInfo.Guid);
    if (!building || !building->IsInWorld() || !building->m_model)
        return;

    // Sample the approaches to the current Barracks model in its own orientation.
    constexpr std::array<std::pair<float, float>, 4> approaches{{{10.f, 3.f}, {10.f, -3.f}, {-10.f, 3.f}, {-10.f, -3.f}}};
    for (auto const& [forward, side] : approaches)
    {
        Position const stand = FindBuildingFloor(*building, *map, forward, side);
        if (!stand.IsPositionValid() || std::abs(stand.GetPositionZ() - building->GetPositionZ()) > 4.f)
            continue;

        auto actor = std::make_unique<Creature>();
        if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, 1, DraenorTormmok::BarracksActor,
            0, 0, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), stand.GetOrientation()))
            return;
        actor->SetHomePosition(stand);
        actor->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
        if (map->AddToMap(actor.get()))
            BuildingInfo.Spawns.insert(actor.release()->GetGUID());
        return;
    }
}

bool Plot::HasActiveGemBoutique() const
{
    return BuildingInfo.PacketInfo && BuildingInfo.PacketInfo->Active &&
        DraenorGemBoutique::IsWorkroom(BuildingInfo.PacketInfo->GarrBuildingID);
}

void Plot::RefreshGemBoutiqueWorker(Player& owner, uint32 entry, bool wanted)
{
    Map* map = owner.GetMap();
    auto spawn = std::find_if(BuildingInfo.Spawns.begin(), BuildingInfo.Spawns.end(),
        [entry](ObjectGuid const& guid) { return guid.IsCreature() && guid.GetEntry() == entry; });
    if (spawn != BuildingInfo.Spawns.end())
    {
        if (auto* worker = map->GetCreature(*spawn))
        {
            if (wanted)
                return;
            worker->AddObjectToRemoveList();
        }
        BuildingInfo.Spawns.erase(spawn);
    }
    if (!wanted)
        return;

    auto* building = map->GetGameObject(BuildingInfo.Guid);
    if (!building || !building->IsInWorld() || !building->m_model)
        return;

    // Sample the floor beside the workbench on the active building, accounting for plot rotation.
    constexpr std::array<std::pair<float, float>, 4> stands{{{2.f, -2.f}, {2.f, 2.f}, {0.f, -2.f}, {0.f, 2.f}}};
    for (auto [x, y] : stands)
    {
        float z = 2.5f;
        building->CalculatePassengerPosition(x, y, z);
        z = building->m_model->getHeight(x, y, z, 3.0f, building->GetPhases(), false);
        if (!std::isfinite(z))
            continue;

        auto worker = std::make_unique<Creature>();
        float const facing = std::atan2(building->GetPositionY() - y, building->GetPositionX() - x);
        if (!worker->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, 1, entry, 0, 0,
            x, y, z, facing))
            return;
        worker->SetHomePosition(x, y, z, facing);
        worker->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
        if (map->AddToMap(worker.get()))
            BuildingInfo.Spawns.insert(worker.release()->GetGUID());
        return;
    }
}

void Plot::ClearBuildingInfo(Player* owner)
{
    WorldPackets::Garrison::GarrisonPlotPlaced plotPlaced;
    plotPlaced.GarrTypeID = GARRISON_TYPE_GARRISON;
    plotPlaced.PlotInfo = &PacketInfo;
    owner->SendDirectMessage(plotPlaced.Write());

    BuildingInfo.PacketInfo = std::nullopt;
    db_state_building = DB_STATE_REMOVED;
}

void Plot::SetBuildingInfo(WorldPackets::Garrison::GarrisonBuildingInfo const& buildingInfo, Player* owner)
{
    if (!BuildingInfo.PacketInfo)
    {
        WorldPackets::Garrison::GarrisonPlotRemoved plotRemoved;
        plotRemoved.GarrPlotInstanceID = PacketInfo.GarrPlotInstanceID;
        owner->SendDirectMessage(plotRemoved.Write());
    }
    db_state_building = DB_STATE_CHANGED;
    BuildingInfo.PacketInfo = buildingInfo;
}
