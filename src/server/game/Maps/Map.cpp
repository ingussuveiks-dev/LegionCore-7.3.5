/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "QuestCollisionQuery.h"

#include "BattlefieldMgr.h"
#include "BattlegroundMgr.h"
#include "BrawlersGuild.h"
#include "CellImpl.h"
#include "Corpse.h"
#include "DisableMgr.h"
#include "AgamandExtraction.h"
#include "CreatureAI.h"
#include "PrimalFury.h"
#include "Dozercism.h"
#include "DraenorShipwright.h"
#include "TanaanFelDefenseCannon.h"
#include "TanaanAssaultBase.h"
#include "HonoringSuccess.h"
#include "DynamicTree.h"
#include "GridInfo.h"
#include "GridMap.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "ProtectorateDemolition.h"
#include "StormwindImposterSniper.h"
#include "QuestItemObjectUse.h"
#include "KrolmirStory.h"
#include "KezanInsurance.h"
#include "KezanFootbomb.h"
#include "VoldruneFlamebringer.h"
#include "KezanBankHeist.h"
#include "BronzebeardFlight.h"
#include "OldFriendsFlight.h"
#include "MarleyFlight.h"
#include "GilneasBatFlight.h"
#include "DarkshoreWildlifeFlight.h"
#include "DesolaceVortexFlight.h"
#include "BrazieBotany.h"
#include "ScorpidVenom.h"
#include "WestfallStew.h"
#include "WestfallVision.h"
#include "PlaguewoodRescue.h"
#include "PlaguelandsCaravan.h"
#include "PirateAccuracy.h"
#include "GameEventMgr.h"
#include "HallowsEndCrate.h"
#include "HillsbradBansheeCapture.h"
#include "HonoringDead.h"
#include "InstancePackets.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "DraenorMythicValor.h"
#include "Map.h"
#include "LakeshoreSurvey.h"
#include "LosingGround.h"
#include "NespirahContact.h"
#include "NespirahEscape.h"
#include "WakeOfDestruction.h"
#include "BrokenPrecipice.h"
#include "GorenTunnels.h"
#include "PeachickRescue.h"
#include "VashjirConfinement.h"
#include "VashjirTorrent.h"
#include "StonecragArchaeology.h"
#include "FelsoulHuntRide.h"
#include "DenOfWolves.h"
#include "SurrenderOrElse.h"
#include "FollowingTheYoungHome.h"
#include "SunsongRanchTutorial.h"
#include "UmbralHallsYrel.h"
#include "EmbaariYrel.h"
#include "CircleTheWagon.h"
#include "CharmingDeception.h"
#include "InvisibleRamparts.h"
#include "TanaanKhadgarEscort.h"
#include "TanaanTankEscort.h"
#include "TanaanAriokEscort.h"
#include "TanaanEyeOfKilrogg.h"
#include "DreamgroveJourney.h"
#include "WolfKodoFable.h"
#include "WardensWatching.h"
#include "SomeLikeItHot.h"
#include "BadlandsCompanions.h"
#include "GameObjectModel.h"
#include "MapDefines.h"
#include "MapInstanced.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "MMapFactory.h"
#include "GameObjectAI.h"
#include "ObjectAccessor.h"
#include "ObjectGridLoader.h"
#include "ObjectMgr.h"
#include "OtaWenUprising.h"
#include "OutdoorPvPMgr.h"
#include "ScenarioMgr.h"
#include "Scenario.h"
#include "BrokenShoreClassRoute.h"
#include "ScriptMgr.h"
#include "StringFormat.h"
#include "Totem.h"
#include "Transport.h"
#include "Vehicle.h"
#include "VMapFactory.h"
#include "WeatherMgr.h"
#include "WildBattlePet.h"
#include "WorldStateMgr.h"
#include "GuildMgr.h"
#include <cmath>

namespace {

#define DEFAULT_GRID_EXPIRY     300
#define MAX_GRID_LOAD_TIME      50
#define MAX_CREATURE_ATTACK_RADIUS  (45.0f * sWorld->getRate(RATE_CREATURE_AGGRO))

typedef void (*GridStateUpdate)(Map &, Map::GridContainerType::iterator, uint32);

void InvalidStateUpdate(Map &, Map::GridContainerType::iterator, uint32) { }

void ActiveStateUpdate(Map &map, Map::GridContainerType::iterator itr, uint32 diff)
{
    auto &grid = itr->second;
    auto &info = grid.getGridInfo();

    // Only check grid activity every (grid_expiry/10) ms, because it's really useless to do it every cycle
    info.UpdateTimeTracker(diff);
    if (!info.getTimeTracker().Passed())
        return;

    if (!grid.GetWorldObjectCountInNGrid<Player>() && !map.ActiveObjectsNearGrid(grid))
    {
        Trinity::ObjectGridStoper worker;
        grid.VisitAllGrids(Trinity::makeGridVisitor(worker));
        grid.SetGridState(GRID_STATE_IDLE);

        TC_LOG_DEBUG("maps", "Grid[%u, %u] on map %u moved to IDLE state",
                     grid.getX(), grid.getY(), map.GetId());
    }
    else
    {
        map.ResetGridExpiry(grid, 0.1f);
    }
}

void IdleStateUpdate(Map &map, Map::GridContainerType::iterator itr, uint32)
{
    auto &grid = itr->second;

    map.ResetGridExpiry(grid);
    grid.SetGridState(GRID_STATE_REMOVAL);
    TC_LOG_DEBUG("maps", "Grid[%u, %u] on map %u moved to REMOVAL state",
                 grid.getX(), grid.getY(), map.GetId());
}

void RemovalStateUpdate(Map &map, Map::GridContainerType::iterator itr, uint32 diff)
{
    auto &grid = itr->second;
    auto &info = grid.getGridInfo();

    if (info.getUnloadLock())
        return;

    info.UpdateTimeTracker(diff);
    if (!info.getTimeTracker().Passed())
        return;

    if (!map.UnloadGrid(itr, false))
    {
        TC_LOG_DEBUG("maps", "Grid[%u, %u] for map %u differed unloading due to players or active objects nearby",
                     grid.getX(), grid.getY(), map.GetId());
        map.ResetGridExpiry(grid);
    }
}

GridStateUpdate si_GridStates[MAX_GRID_STATE] =
{
    &InvalidStateUpdate,
    &ActiveStateUpdate,
    &IdleStateUpdate,
    &RemovalStateUpdate
};

struct CorpseGridReset final
{
    void Visit(CorpseMapType &m)
    {
        while (!m.empty())
            m.back()->RemoveFromGrid();
    }

    template <typename NotInterested>
    void Visit(NotInterested &) { }
};

} // namespace

void Map::VisitNearbyCellsOf(WorldObject* obj)
{
    // Check for valid position
    if (!obj->IsPositionValid())
        return;

    ObjectUpdater objectUpdater;

    // for creature
    auto gridVisitor(Trinity::makeGridVisitor(objectUpdater));
    // for pets
    auto worldVisitor(Trinity::makeWorldVisitor(objectUpdater));

    // Update mobs/objects in ALL visible cells around object!
    CellArea area = Cell::CalculateCellArea(obj->GetPositionX(), obj->GetPositionY(), obj->GetGridActivationRange());

    for (uint32 x = area.low_bound.x_coord; x <= area.high_bound.x_coord; ++x)
    {
        for (uint32 y = area.low_bound.y_coord; y <= area.high_bound.y_coord; ++y)
        {
            // marked cells are those that have been visited
            // don't visit the same cell twice
            uint32 cell_id = (y * TOTAL_NUMBER_OF_CELLS_PER_MAP) + x; // TOTAL_NUMBER_OF_CELLS_PER_MAP = 512
            if (isCellMarked(cell_id))
                continue;

            markCell(cell_id);

            Cell cell(CellCoord(x, y));
            cell.SetNoCreate();

            Visit(cell, gridVisitor);
            Visit(cell, worldVisitor);

            uint32 pullY = y / sWorld->getIntConfig(CONFIG_SIZE_CELL_FOR_PULL); // Max y = MAX_NUMBER_OF_GRIDS - 1
            uint32 pullX = x / sWorld->getIntConfig(CONFIG_SIZE_CELL_FOR_PULL); // Max x = MAX_NUMBER_OF_GRIDS - 1
            // count of pull is TOTAL_NUMBER_OF_CELLS_PER_MAP / CONFIG_SIZE_CELL_FOR_PULL
            uint32 pullId = (pullY * (TOTAL_NUMBER_OF_CELLS_PER_MAP / sWorld->getIntConfig(CONFIG_SIZE_CELL_FOR_PULL))) + pullX;
            std::vector<WorldObject*>& collectObjects = i_objectUpdater[pullY % 2][(pullY + pullX) % 2][pullId];
            for (auto& obj : objectUpdater.i_collectObjects)
                if (i_objectTest.find(obj) == i_objectTest.end())
                {
                    i_objectTest.insert(obj);
                    collectObjects.push_back(obj);
                }
            objectUpdater.i_collectObjects.clear();
        }
    }
}

void Map::updateCollected(std::vector<WorldObject*>& objectsToUpdate, uint32 diff, uint32 _mapId, uint32 _instanceId)
{
    if (b_isMapUnload)
        return;

    if (!objectsToUpdate.empty())
    {
        for (auto& object : objectsToUpdate)
        {
            try
            {
                if (object && object->IsInWorld() && !object->IsDelete() && !object->IsPreDelete())
                {
                    if (b_isMapUnload)
                        return;

                    uint32 _s = getMSTime();
                    object->Update(diff);
                    uint32 _ms = GetMSTimeDiffToNow(_s);
                    if (_ms > 200)
                    {
                        sLog->outDiff("ObjectUpdater::updateCollected: type - %u, e:%u(g:%u). time - %ums diff %u isActiveObject %u visible %f mapId %u i_InstanceId %u",
                            object->GetTypeId(), object->GetEntry(), object->GetGUIDLow(), _ms, diff, object->isActiveObject(), object->GetVisibilityRange(), object->GetMapId(), i_InstanceId);

                        if (Unit* unit = object->ToUnit())
                            sLog->outDiff("ObjectUpdater::updateCollected: e:%u(g:%u) castCount %u targetCount %u eventCount %u functionCount %u",
                                unit->GetEntry(), unit->GetGUIDLow(), unit->_castCount, unit->_targetCount, unit->_eventCount, unit->_functionCount);
                    }
                }
            }
            catch (std::exception& e)
            {
                sLog->outTryCatch("Exception caught in Map::updateCollected %s _mapId %u InstanceId %u guid %s", e.what(), _mapId, _instanceId, object->GetGUID().ToString().c_str());

                object->m_isUpdate = false;
                if (Creature* creature = object->ToCreature())
                    creature->Respawn(true);
                else if (GameObject* gameobject = object->ToGameObject())
                    gameobject->Respawn();
                else
                {
                    object->RemoveFromWorld();
                    object->AddObjectToRemoveList();
                }
            }
        }
        objectsToUpdate.clear();
    }
}

ZoneDynamicInfo::ZoneDynamicInfo()
{ 
    MusicID = 0;
    WeatherID = WEATHER_STATE_FINE;
    WeatherGrade = 0.0f;
    OverrideLightID = 0;
    LightFadeInTime = 0;
    DefaultWeather = nullptr;
}

Map::~Map()
{
    sScriptMgr->OnDestroyMap(this);
    DepopulateBattlePet();
    m_scenarios.clear();

    Map::UnloadAll();

    while (!i_worldObjects.empty())
    {
        auto worldObject = i_worldObjects.begin();
        WorldObject* obj = *worldObject;
        ASSERT(obj->IsWorldObject());
        i_worldObjects.erase(worldObject);
        if (obj->FindMap() != this)
            continue;

        if (obj->IsInWorld())
            obj->RemoveFromWorld();
        if (obj->FindMap() == this)
            obj->ResetMap();
    }

    if (!m_scriptSchedule.empty())
        sMapMgr->DecreaseScheduledScriptCount(m_scriptSchedule.size());

    if (threadPool)
    {
        threadPool->stop();
        delete threadPool;
    }

    MMAP::MMapFactory::createOrGetMMapManager()->unloadMapInstance(GetId(), GetInstanceId());

    b_isMapStop = true;
}

MapEntry const* Map::GetEntry() const
{
    return i_mapEntry;
}

bool Map::CanUnload(uint32 diff)
{
    if (!m_unloadTimer)
        return false;
    if (m_unloadTimer <= diff)
        return true;
    m_unloadTimer -= diff;
    return false;
}

bool Map::ExistMap(uint32 mapid, int gx, int gy)
{
    std::string fileName = Trinity::StringFormat("%smaps/%04u_%02u_%02u.map", sWorld->GetDataPath().c_str(), mapid, gx, gy);

    bool ret = false;
    FILE* pf=fopen(fileName.c_str(), "rb");

    if (!pf)
        TC_LOG_ERROR("maps", "Map file '%s': does not exist!", fileName.c_str());
    else
    {
        map_fileheader header;
        if (fread(&header, sizeof(header), 1, pf) == 1)
        {
            if (header.mapMagic != MapMagic.asUInt || header.versionMagic != MapVersionMagic.asUInt)
                TC_LOG_ERROR("maps", "Map file '%s' is from an incompatible clientversion. Please recreate using the mapextractor.", fileName.c_str());
            else
                ret = true;
        }
        fclose(pf);
    }

    return ret;
}

bool Map::ExistVMap(uint32 mapid, int gx, int gy)
{
    if (VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager())
    {
        if (vmgr->isMapLoadingEnabled())
        {
            VMAP::LoadResult result = vmgr->existsMap((sWorld->GetDataPath()+ "vmaps").c_str(),  mapid, gx, gy);
            std::string name = vmgr->getDirFileName(mapid, gx, gy);
            switch (result)
            {
                case VMAP::LoadResult::Success:
                    break;
                case VMAP::LoadResult::FileNotFound:
                    TC_LOG_ERROR("maps", "VMap file '%s' does not exist", (sWorld->GetDataPath() + "vmaps/" + name).c_str());
                    TC_LOG_ERROR("maps", "Please place VMAP files (*.vmtree and *.vmtile) in the vmap directory (%s), or correct the DataDir setting in your worldserver.conf file.", (sWorld->GetDataPath() + "vmaps/").c_str());
                    return false;
                case VMAP::LoadResult::VersionMismatch:
                    TC_LOG_ERROR("maps", "VMap file '%s' couldn't be loaded", (sWorld->GetDataPath() + "vmaps/" + name).c_str());
                    TC_LOG_ERROR("maps", "This is because the version of the VMap file and the version of this module are different, please re-extract the maps with the tools compiled with this module.");
                    return false;
            }
        }
    }

    return true;
}

Map const* Map::GetParent() const
{
    return m_parentMap;
}

void Map::LoadMMap(int gx, int gy)
{
    if (!DisableMgr::IsPathfindingEnabled(GetId()))
        return;

    bool mmapLoadResult = MMAP::MMapFactory::createOrGetMMapManager()->loadMap(sWorld->GetDataPath(), GetId(), gx, gy);

    if (mmapLoadResult)
        TC_LOG_DEBUG("maps", "MMAP loaded name:%s, id:%d, x:%d, y:%d (mmap rep.: x:%d, y:%d)", GetMapName(), GetId(), gx, gy, gx, gy);
    else
        TC_LOG_DEBUG("maps", "Could not load MMAP name:%s, id:%d, x:%d, y:%d (mmap rep.: x:%d, y:%d)", GetMapName(), GetId(), gx, gy, gx, gy);
}

void Map::LoadVMap(int gx, int gy)
{
    if (!VMAP::VMapFactory::createOrGetVMapManager()->isMapLoadingEnabled())
        return;

    int vmapLoadResult = VMAP::VMapFactory::createOrGetVMapManager()->loadMap((sWorld->GetDataPath()+ "vmaps").c_str(),  GetId(), gx, gy);
    switch (vmapLoadResult)
    {
        case VMAP::VMAP_LOAD_RESULT_OK:
            TC_LOG_DEBUG("maps", "VMAP loaded name:%s, id:%d, x:%d, y:%d (vmap rep.: x:%d, y:%d)", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        case VMAP::VMAP_LOAD_RESULT_ERROR:
            TC_LOG_DEBUG("maps", "Could not load VMAP name:%s, id:%d, x:%d, y:%d (vmap rep.: x:%d, y:%d)", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        case VMAP::VMAP_LOAD_RESULT_IGNORED:
            TC_LOG_DEBUG("maps", "Ignored VMAP name:%s, id:%d, x:%d, y:%d (vmap rep.: x:%d, y:%d)", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        default:
            break;
    }
}

void Map::LoadMap(int gx, int gy, bool reload)
{
    LoadMapImpl(this, gx, gy, reload);
    // for (Map* childBaseMap : *m_childTerrainMaps)
        // childBaseMap->LoadMap(gx, gy, reload);
}

void Map::LoadMapImpl(Map* map, int gx, int gy, bool reload)
{
    // Zone copies can have zone/instance ID 0. Only the actual parent owns
    // terrain and collision tiles; the numeric instance ID is not ownership.
    if (map->m_parentMap != map)
    {
        if (map->GridMaps[gx][gy])
            return;

        // load grid map for base map
        if (!map->m_parentMap->GridMaps[gx][gy])
            map->m_parentMap->EnsureGridCreated_i(GridCoord(63-gx, 63-gy));

        static_cast<MapInstanced*>(map->m_parentMap)->AddGridMapReference(GridCoord(gx, gy));
        map->GridMaps[gx][gy] = map->m_parentMap->GridMaps[gx][gy];
        return;
    }

    if (map->GridMaps[gx][gy] && !reload)
        return;

    //map already load, delete it before reloading (Is it necessary? Do we really need the ability the reload maps during runtime?)
    if (map->GridMaps[gx][gy])
    {
        TC_LOG_DEBUG("maps", "Unloading previously loaded map %u before reloading.", map->GetId());
        sScriptMgr->OnUnloadGridMap(map, map->GridMaps[gx][gy], gx, gy);

        delete (map->GridMaps[gx][gy]);
        map->GridMaps[gx][gy]= nullptr;
    }

    // map file name
    std::string fileName = Trinity::StringFormat("%smaps/%04u_%02u_%02u.map", sWorld->GetDataPath().c_str(), map->GetId(), gx, gy);
    TC_LOG_DEBUG("maps", "Loading map %s gx: %i, gy: %i", fileName.c_str(), gx, gy);
    // loading data
    map->GridMaps[gx][gy] = new GridMap();
    GridMap::LoadResult gridMapLoadResult = map->GridMaps[gx][gy]->loadData(fileName.c_str());

    if (gridMapLoadResult == GridMap::LoadResult::InvalidFile)
        TC_LOG_ERROR("maps", "Error loading map file: %s", fileName.c_str());

    sScriptMgr->OnLoadGridMap(map, map->GridMaps[gx][gy], gx, gy);
}

void Map::UnloadMap(int gx, int gy)
{
    // for (Map* childBaseMap : *m_childTerrainMaps)
        // childBaseMap->UnloadMap(gx, gy);

    UnloadMapImpl(this, gx, gy);
}

void Map::UnloadMapImpl(Map* map, int gx, int gy)
{
    if (map->m_parentMap == map)
    {
        if (map->GridMaps[gx][gy])
        {
            map->GridMaps[gx][gy]->unloadData();
            delete map->GridMaps[gx][gy];
        }
    }
    else
        static_cast<MapInstanced*>(map->m_parentMap)->RemoveGridMapReference(GridCoord(gx, gy));

    map->GridMaps[gx][gy] = nullptr;
}

void Map::UpdateOutdoorPvPScript()
{
    if (!m_parentMap || !CanCreatedZone() || !i_InstanceId)
        return;

    if (!m_parentMap->OutdoorPvPList || m_parentMap->OutdoorPvPList->empty())
    {
        if (!sOutdoorPvPMgr->GetOutdoorPvPMap(m_parentMap->GetId()))
            return;

        auto set = *sOutdoorPvPMgr->GetOutdoorPvPMap(m_parentMap->GetId()); // we need copy it else we do it twice
        for (auto itr : set)
            if (itr && itr->ThisZone(i_InstanceId))
            {
                if (itr->GetMap() && itr->GetMap() != this)
                {
                    if (itr->SizeZones() == 1)
                        itr->SetMap(this);
                    else
                    {
                        itr->RemoveZone(i_InstanceId);
                        auto pvp = sScriptMgr->CreateOutdoorPvP(sOutdoorPvPMgr->GetOutdoorPvPData(OutdoorPvPTypes(itr->GetTypeId())));
                        if (pvp)
                        {
                            sOutdoorPvPMgr->AddOutdoorPvP(pvp);
                            pvp->RegisterZone(i_InstanceId);
                        }
                    }
                }
                else
                    itr->RegisterZone(i_InstanceId);
            }

        OutdoorPvPList = sOutdoorPvPMgr->GetOutdoorPvPMap(m_parentMap->GetId());
    }
    else
    {
        auto set = *(m_parentMap->OutdoorPvPList); // we need copy it else we do it twice
        for (auto itr : set)
            if (itr && itr->ThisZone(i_InstanceId))
            {
                if (itr->SizeZones() > 1)
                {
                    itr->RemoveZone(i_InstanceId);
                    auto pvp = sScriptMgr->CreateOutdoorPvP(sOutdoorPvPMgr->GetOutdoorPvPData(OutdoorPvPTypes(itr->GetTypeId())));
                    if (pvp)
                    {
                        sOutdoorPvPMgr->AddOutdoorPvP(pvp);
                        pvp->RegisterZone(i_InstanceId);
                    }
                }
                else
                {
                    if (itr->GetMap())
                        itr->SetMap(this);
                    else
                        itr->RegisterZone(i_InstanceId);
                }
            }

        OutdoorPvPList = m_parentMap->OutdoorPvPList;
    }
}

void Map::LoadMapAndVMap(int gx, int gy)
{
    LoadMap(gx, gy);
    if (m_parentMap == this)
    {
        LoadVMap(gx, gy);                                   // Only load the data for the base map
        LoadMMap(gx, gy);
    }
}

Map::Map(uint32 id, time_t expiry, uint32 InstanceId, Difficulty difficulty, Map* _parent) :
m_updateTime(0), m_sessionTime(0), m_mapLoopCounter(0),
m_activeNonPlayersIter(m_activeNonPlayers.end()), i_grids(), GridMaps(), _transportsUpdateIter(_transports.end())
{
    i_mapEntry = sMapStore.LookupEntry(id);
    i_difficulty = difficulty;
    i_lootDifficulty = difficulty;
    i_InstanceId = InstanceId;
    m_unloadTimer = 0;
    m_VisibleDistance = DEFAULT_VISIBILITY_DISTANCE;
    m_VisibilityNotifyPeriod = DEFAULT_VISIBILITY_NOTIFY_PERIOD;
    i_gridExpiry = expiry;
    i_scriptLock = false;
    b_isMapUnload = false;
    b_isMapStop = false;
    OutdoorPvPList = nullptr;
    BattlefieldList = nullptr;

    if (IsBattlegroundOrArena())
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_PVP_MAP_UPDATE));
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_PVP_MAP_UPDATE));
    }
    else if (IsDungeon())
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_INSTANCE_UPDATE));
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_INSTANCE_UPDATE));
    }
    else
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_MAPUPDATE));
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_OBJECT_UPDATE));
    }

    i_timer_se.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_MAP_SESSION_UPDATE));
    i_timer_op.SetInterval(1000); // OutdoorPvP timer update
    m_respawnChallenge = 0;

    if (CanCreatedZone() || CanCreatedThread())
    {
        threadPool = new ThreadPoolMap();
        threadPool->start(sWorld->getIntConfig(CONFIG_MAP_NUMTHREADS));
    }
    else
        threadPool = nullptr;

    m_parentMap = (_parent ? _parent : this);

    //lets initialize visibility distance for map
    Map::InitVisibilityDistance();

    _weatherUpdateTimer.SetInterval(time_t(1 * IN_MILLISECONDS));

    MMAP::MMapFactory::createOrGetMMapManager()->loadMapInstance(sWorld->GetDataPath(), GetId(), GetInstanceId());

    sScriptMgr->OnCreateMap(this);

    if(float _distMap = GetVisibleDistance(TYPE_VISIBLE_MAP, id))
        m_VisibleDistance = _distMap;

    _defaultLight = sDB2Manager.GetDefaultMapLight(id);

    // Create brawler guild only for this map
    if (id == 369 || id == 1043)
        m_brawlerGuild = new BrawlersGuild(id == 369 ? ALLIANCE_GUILD : HORDE_GUILD, this);
    else
        m_brawlerGuild = nullptr;

    m_activeEntry = 0;
    m_activeEncounter = 0;

    if (id == 1669) // Argus, temporary hack
    {
        LoadGrid(-2666.37f, 8813.06f);
        LoadGrid(607.212f, 1520.7f);
        LoadGrid(4842.4f, 9889.84f);
    }

    m_currentSession = nullptr;
}

void Map::InitVisibilityDistance()
{
    //init visibility for continents
    m_VisibleDistance = World::GetMaxVisibleDistanceOnContinents();
    m_VisibilityNotifyPeriod = World::GetVisibilityNotifyPeriodOnContinents();
}

float Map::GetVisibilityRange(uint32 zoneId /*= 0*/, uint32 areaId /*= 0*/) const
{
    if (areaId)
        if (float distArea = GetVisibleDistance(TYPE_VISIBLE_AREA, areaId))
            return distArea;

    if (zoneId)
        if (float distZone = GetVisibleDistance(TYPE_VISIBLE_ZONE, zoneId))
            return distZone;

    return m_VisibleDistance;
}

void Map::AddToGrid(Player *obj, Cell const &cell)
{
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ngrid->GetGrid(cell.CellX(), cell.CellY()).AddWorldObject(obj);
}

void Map::AddToGrid(Creature *obj, Cell const &cell)
{
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    if (obj->IsWorldObject())
        ngrid->GetGrid(cell.CellX(), cell.CellY()).AddWorldObject(obj);
    else
        ngrid->GetGrid(cell.CellX(), cell.CellY()).AddGridObject(obj);

    obj->SetCurrentCell(cell);
}

void Map::AddToGrid(GameObject *obj, Cell const &cell)
{
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ngrid->GetGrid(cell.CellX(), cell.CellY()).AddGridObject(obj);

    obj->SetCurrentCell(cell);
}

template<>
void Map::AddToGrid(DynamicObject* obj, Cell const& cell)
{
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ngrid->GetGrid(cell.CellX(), cell.CellY()).AddGridObject(obj);

    obj->SetCurrentCell(cell);
}

template<>
void Map::AddToGrid(AreaTrigger* obj, Cell const& cell)
{
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ngrid->GetGrid(cell.CellX(), cell.CellY()).AddGridObject(obj);

    obj->SetCurrentCell(cell);
}

void Map::SwitchGridContainers(Creature* obj, bool on)
{
    ASSERT(!obj->IsPermanentWorldObject());
    CellCoord p = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    if (!p.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::SwitchGridContainers: Object %s has invalid coordinates X:%f Y:%f grid cell [%u:%u]", obj->GetGUID().ToString().c_str(), obj->GetPositionX(), obj->GetPositionY(), p.x_coord, p.y_coord);
        return;
    }

    Cell cell(p);
    if (!IsGridLoaded(GridCoord(cell.data.Part.grid_x, cell.data.Part.grid_y)))
        return;

    if (sLog->ShouldLog("maps", LOG_LEVEL_DEBUG))
    {
        uint32 const grid_x = cell.data.Part.grid_x;
        uint32 const grid_y = cell.data.Part.grid_y;
        TC_LOG_DEBUG("maps", "Switch object %s from grid[%u, %u] %u", obj->GetGUID().ToString().c_str(), grid_x, grid_y, on);
    }

    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(ngrid != nullptr);

    auto &grid = ngrid->GetGrid(cell.CellX(), cell.CellY());

    if (obj->IsInGrid())
        obj->RemoveFromGrid();

    if (on)
    {
        grid.AddWorldObject(obj);
        AddWorldObject(obj);
    }
    else
    {
        grid.AddGridObject(obj);
        RemoveWorldObject(obj);
    }

    obj->m_isTempWorldObject = on;
}

void Map::SwitchGridContainers(GameObject* obj, bool on)
{
    ASSERT(!obj->IsPermanentWorldObject());
    CellCoord p = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    if (!p.IsCoordValid())
    {
        TC_LOG_DEBUG("maps", "Map::SwitchGridContainers: Object %s has invalid coordinates X:%f Y:%f grid cell [%u:%u]", obj->GetGUID().ToString().c_str(), obj->GetPositionX(), obj->GetPositionY(), p.x_coord, p.y_coord);
        return;
    }

    Cell cell(p);
    if (!IsGridLoaded(GridCoord(cell.data.Part.grid_x, cell.data.Part.grid_y)))
        return;

    if (sLog->ShouldLog("maps", LOG_LEVEL_DEBUG))
    {
        // Extract bitfield values
        uint32 const grid_x = cell.data.Part.grid_x;
        uint32 const grid_y = cell.data.Part.grid_y;

        TC_LOG_DEBUG("maps", "Switch object %s from grid[%u, %u] %u", obj->GetGUID().ToString().c_str(), grid_x, grid_y, on);
    }

    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(ngrid != NULL);

    auto &grid = ngrid->GetGrid(cell.CellX(), cell.CellY());

    if (obj->IsInGrid())
        obj->RemoveFromGrid(); //This step is not really necessary but we want to do ASSERT in remove/add

    grid.AddGridObject(obj);
    // GameObjects stay in the grid container even when requested as active.
}

template<class T>
void Map::DeleteFromWorld(T* obj)
{
    // Note: In case resurrectable corpse and pet its removed from global lists in own destructor
    obj->SetDelete();
    delete obj;
}

template<>
void Map::DeleteFromWorld(Player* player)
{
    sObjectAccessor->RemoveObject(player);
    player->SetDelete();
    // m_Functions.AddFunction([player]() -> void {delete player;}, m_Functions.CalculateTime(120000));
    delete player;
}

template<>
void Map::DeleteFromWorld(Transport* transport)
{
    sObjectAccessor->RemoveObject(transport);
    delete transport;
}

//Create NGrid so the object can be added to it
//But object data is not loaded here
void Map::EnsureGridCreated(const GridCoord &p)
{
    if (!getNGrid(p.x_coord, p.y_coord))
    {
        GridGuardType guard(i_gridLock);
        EnsureGridCreated_i(p);
    }
}

//Create NGrid so the object can be added to it
//But object data is not loaded here
void Map::EnsureGridCreated_i(const GridCoord &p)
{
    if (getNGrid(p.x_coord, p.y_coord))
        return;

    // Such way allows to retrieve hint position for insert, so it
    // will have amortized constant complexity instead of logarithmic
    size_t const key = p.x_coord * MAX_NUMBER_OF_GRIDS + p.y_coord;
    auto lb = i_loadedGrids.lower_bound(key);
    if (lb != i_loadedGrids.end() && !i_loadedGrids.key_comp()(key, lb->first))
        return;

    TC_LOG_DEBUG("maps", "Creating grid[%u, %u] for map %u instance %u", p.x_coord, p.y_coord, GetId(), i_InstanceId);

    auto const itr = i_loadedGrids.emplace_hint(lb,
        std::piecewise_construct,
        std::forward_as_tuple(key),
        std::forward_as_tuple(p.x_coord, p.y_coord, i_gridExpiry, CanUnloadMap()));

    auto &ngrid = itr->second;

    ngrid.SetGridState(GRID_STATE_IDLE);
    setNGrid(&ngrid, p.x_coord, p.y_coord);

    //z coord
    int gx = (MAX_NUMBER_OF_GRIDS - 1) - p.x_coord;
    int gy = (MAX_NUMBER_OF_GRIDS - 1) - p.y_coord;

    if (!GridMaps[gx][gy])
        LoadMapAndVMap(gx, gy);
}

//Load NGrid and make it active
void Map::EnsureGridLoadedForActiveObject(const Cell &cell, WorldObject* object)
{
    EnsureGridLoaded(cell);
    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(ngrid != nullptr);

    // refresh grid state & timer
    if (ngrid->GetGridState() != GRID_STATE_ACTIVE)
    {
        TC_LOG_DEBUG("maps", "Active object " UI64FMTD " triggers loading of grid [%u, %u] on map %u", object->GetGUID().GetCounter(), cell.GridX(), cell.GridY(), GetId());
        ResetGridExpiry(*ngrid, 0.1f);
        ngrid->SetGridState(GRID_STATE_ACTIVE);
    }
}

//Create NGrid and load the object data in it
bool Map::EnsureGridLoaded(const Cell &cell)
{
    EnsureGridCreated(GridCoord(cell.GridX(), cell.GridY()));

    auto const ngrid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(ngrid != nullptr);

    if (ngrid->isGridObjectDataLoaded())
        return false;

    TC_LOG_DEBUG("maps", "Loading grid[%u, %u] for map %u instance %u", cell.GridX(), cell.GridY(), GetId(), i_InstanceId);

    ngrid->setGridObjectDataLoaded(true);

    Trinity::ObjectGridLoader::LoadN(*ngrid, this, cell);

    //Hook for garrisones spawn system
    onEnsureGridLoaded(ngrid, cell);

    // Add resurrectable corpses to world object list in grid
    sObjectAccessor->AddCorpsesToGrid(GridCoord(cell.GridX(), cell.GridY()), ngrid->GetGrid(cell.CellX(), cell.CellY()), this);

    Balance();
    return true;
}

void Map::LoadGrid(float x, float y)
{
    EnsureGridLoaded(Cell(x, y));
}

bool Map::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    CellCoord cellCoord = Trinity::ComputeCellCoord(player->GetPositionX(), player->GetPositionY());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::Add: Player (GUID: %u) has invalid coordinates X:%f Y:%f grid cell [%u:%u]", player->GetGUIDLow(), player->GetPositionX(), player->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false;
    }

    Cell cell(cellCoord);
    EnsureGridLoadedForActiveObject(cell, player);
    AddToGrid(player, cell);

    // Check if we are adding to correct map
    // ASSERT (player->GetMap() == this);
    if (player->GetMap() != this)
        return false;

    player->SetMap(this);
    if (!player->IsInWorld())
        player->AddToWorld();

    if (!player->IsInWorld())
        return false;

    if (initPlayer)
    {
        player->ClearClient();
        SendInitSelf(player);
    }
    else
    {
        // Seamless transfers keep the client-side self object. They still
        // need destination geometry and explicit movement orders, just like
        // a near teleport, and have no loading-screen completion message.
        UpdateData data(GetId());
        BuildPlayerArrivalObjects(player, *player, data, true);
        WorldPacket packet;
        if (data.BuildPacket(&packet))
            player->GetSession()->SendPacket(&packet);
        player->NotifyMapObjectArrivalLoaded(int32(GetId()));
    }

    SendInitTransports(player);

    if (player->IsSpectator() && player->IsSpectateRemoving())
        player->SetSpectate(false);

    player->UpdateObjectVisibility(false);

    sScriptMgr->OnPlayerEnterMap(this, player);
    sOutdoorPvPMgr->HandlePlayerEnterMap(player->GetGUID(), player->GetCurrentZoneID());

    player->RecordScenarioEntrance();

    return true;
}

template<class T>
void Map::InitializeObject(T* /*obj*/)
{
}

template<>
void Map::InitializeObject(Creature* obj)
{
    obj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
}

template<class T>
bool Map::AddToMap(T *obj)
{
    //TODO: Needs clean up. An object should not be added to map twice.
    if (obj->IsInWorld() && obj->IsInGrid())
    {
        ASSERT(obj->IsInGrid());
        obj->UpdateObjectVisibility(true);
        return true;
    }

    CellCoord cellCoord = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    //It will create many problems (including crashes) if an object is not added to grid after creation
    //The correct way to fix it is to make AddToMap return false and delete the object if it is not added to grid
    //But now AddToMap is used in too many places, I will just see how many ASSERT failures it will cause
    ASSERT(cellCoord.IsCoordValid());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::Add: Object " UI64FMTD " has invalid coordinates X:%f Y:%f grid cell [%u:%u]", obj->GetGUID().GetCounter(), obj->GetPositionX(), obj->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false; //Should delete object
    }

    Cell cell(cellCoord);
    if (obj->isActiveObject())
        EnsureGridLoadedForActiveObject(cell, obj);
    else
        EnsureGridCreated(GridCoord(cell.GridX(), cell.GridY()));
    AddToGrid(obj, cell);
    #ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "Object %u enters grid[%u, %u]", obj->GetGUID(), cell.GridX(), cell.GridY());
    #endif

    //Must already be set before AddToMap. Usually during obj->Create.
    //obj->SetMap(this);
    if (!obj->IsInWorld())
        obj->AddToWorld();

    if (GameObject* go = obj->ToGameObject())
        if (StaticTransport* staticTransport = go->ToStaticTransport())
            AddStaticTransport(staticTransport);

    InitializeObject(obj);

    if (obj->isActiveObject())
        AddToActive(obj);

    //something, such as vehicle, needs to be update immediately
    //also, trigger needs to cast spell, if not update, cannot see visual
    obj->UpdateObjectVisibility(true);

    if (Creature* creature = obj->ToCreature())
        AddBattlePet(creature);

    return true;
}

template<>
bool Map::AddToMap(Transport* obj)
{
    //TODO: Needs clean up. An object should not be added to map twice.
    if (obj->IsInWorld())
        return true;

    CellCoord cellCoord = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_DEBUG("maps", "Map::Add: Object %s has invalid coordinates X:%f Y:%f grid cell [%u:%u]", obj->GetGUID().ToString().c_str(), obj->GetPositionX(), obj->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false; //Should delete object
    }

    obj->AddToWorld();
    _transports.insert(obj);

    // Broadcast creation to players
    ApplyOnEveryPlayer([&](Player* player)
    {
        if (player->GetTransport() != obj && player->InSamePhaseId(obj))
        {
            UpdateData data(GetId());
            obj->BuildCreateUpdateBlockForPlayer(&data, player);
            WorldPacket packet;
            if (data.BuildPacket(&packet))
                player->SendDirectMessage(&packet);
        }
    });

    return true;
}

bool Map::IsGridLoaded(const GridCoord &p) const
{
    auto const ngrid = getNGrid(p.x_coord, p.y_coord);
    return ngrid && ngrid->isGridObjectDataLoaded();
}

namespace
{
    thread_local Map const* UpdatingMap = nullptr;

    struct MapUpdateScope
    {
        explicit MapUpdateScope(Map const* map) : Previous(UpdatingMap) { UpdatingMap = map; }
        ~MapUpdateScope() { UpdatingMap = Previous; }
        Map const* Previous;
    };
}

bool Map::IsOnUpdateThread() const
{
    return UpdatingMap == this;
}

void Map::Update(const uint32 t_diff)
{
    MapUpdateScope scope(this);
    if (b_isMapUnload) // Need update if start unload???
        return;

    volatile uint32 _mapId = GetId();
    volatile uint32 _instanceId = GetInstanceId();

    uint32 _s = getMSTime();

    m_Functions.Update(t_diff);

    _dynamicTree.update(t_diff);

    /// update active cells around players and active objects
    resetMarkedCells();

    // update worldsessions for existing players
    for (m_mapRefIter = m_mapRefManager.begin(); m_mapRefIter != m_mapRefManager.end(); ++m_mapRefIter)
    {
        if (b_isMapUnload)
            return;

        if (Player* player = m_mapRefIter->getSource())
        {
            if (player->IsDelete() || player->IsPreDelete()) // If object in delete list or ported don`t update it
                continue;

            WorldSession* session = player->GetSession();
            m_currentSession = session;
            if (!session || session->PlayerLogout())
                continue;

            if (player->IsChangeMap() || player->GetMap() != this || session->GetMap() != this)
                continue;

            try
            {
                // Loading still defers gameplay updates, but must not defer
                // an accepted logout's map removal. A missing final loading
                // notification must not trap an already admitted Player.
                if (!session->PlayerLoading() && player->IsInWorld())
                {
                    uint32 _ss = getMSTime();
                    player->Update(t_diff);
                    uint32 _mssu = GetMSTimeDiffToNow(_ss);
                    VisitNearbyCellsOf(player);
                    uint32 _mss = GetMSTimeDiffToNow(_ss);
                    if (_mss > 250)
                        sLog->outDiff("player->Update: type - player, g:%u castCount %u targetCount %u All %ums player %ums mapId %u diff %u i_InstanceId %u activeEntry %u", player->GetGUIDLow(), player->_castCount, player->_targetCount, _mss, _mssu, GetId(), t_diff, i_InstanceId, m_activeEntry);
                }
                if (player->IsRemoveFromMap())
                {
                    RemovePlayerFromMap(player, false);
                    player->SetRemoveFromMap(false);
                    session->SetCanLogout();
                }
            }
            catch (std::exception& e)
            {
                // sLog->outTryCatch("\n\n//==-----------------------------------------------------------------------------------------------------==//");
                sLog->outTryCatch("Exception caught Player in Map::Update %s _mapId %u InstanceId %u", e.what(), _mapId, _instanceId);

                if (m_currentSession)
                    m_currentSession->KickPlayer();
            }
        }
    }

    m_currentSession = nullptr;

    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("Map::Update Player mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry);

    if (b_isMapUnload)
        return;

    // non-player active objects, increasing iterator in the loop in case of object removal
    for (auto &obj: m_activeNonPlayers)
    {
        if (obj && obj->IsInWorld())
        {
            if (CanCreatedZone())
            {
                if (obj->GetCurrentZoneID() == i_InstanceId)
                    VisitNearbyCellsOf(obj);
            }
            else
                VisitNearbyCellsOf(obj);
        }
    }

    uint32 collectedCount = 0;
    for (auto const _stepY : {0, 1})
    {
        for (auto const _stepX : {0, 1})
        {
            for (auto& collected : i_objectUpdater[_stepY][_stepX])
            {
                if (collected.second.empty())
                    continue;

                collectedCount += collected.second.size();

                if (threadPool)
                {
                    threadPool->schedule([collected, t_diff, this]() mutable {
                    updateCollected(collected.second, t_diff, GetId(), GetInstanceId());
                    });
                }
                else
                    updateCollected(collected.second, t_diff, GetId(), GetInstanceId());
            }

            if (threadPool)
                threadPool->wait();

            i_objectUpdater[_stepY][_stepX].clear();
        }
    }
    i_objectTest.clear();

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 250)
        sLog->outDiff("Map::Update Collected mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u collectedCount %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry, collectedCount);

    // sWorldStateMgr.MapUpdate(this);

    ///- Process necessary scripts
    if (!m_scriptSchedule.empty())
    {
        i_scriptLock = true;
        ScriptsProcess();
        i_scriptLock = false;
    }


    if (_weatherUpdateTimer.Passed())
    {
        for (auto&& zoneInfo : _zoneDynamicInfo)
            if (zoneInfo.second.DefaultWeather && !zoneInfo.second.DefaultWeather->Update(_weatherUpdateTimer.GetInterval()))
                zoneInfo.second.DefaultWeather.reset();

        _weatherUpdateTimer.Reset();
    }

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 250)
        sLog->outDiff("Map::Update ScriptsProcess mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u activeEncounter %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry, m_activeEncounter);

    if (b_isMapUnload)
        return;

    MoveAllCreaturesInMoveList();
    MoveAllGameObjectsInMoveList();
    MoveAllDynamicObjectsInMoveList();
    MoveAllAreaTriggersInMoveList();

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 250)
        sLog->outDiff("Map::Update MoveAll mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u activeEncounter %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry, m_activeEncounter);

    std::set<ObjectGuid> objectsTemp;

    if (!i_objects.empty())
    {
        std::lock_guard<std::recursive_mutex> _lock(i_objectLock);
        std::swap(objectsTemp, i_objects);
    }

    if (b_isMapUnload)
        return;

    for (auto &guid : objectsTemp)
    {
        if (Object* obj = ObjectAccessor::GetObject(this, guid))
        {
            if (threadPool)
            {
                threadPool->schedule([obj] 
                {
                    UpdateDataMapType update_players;
                    obj->BuildUpdate(update_players);

                    WorldPacket packet;
                    for (auto& updatePlayer : update_players)
                    {
                        if (updatePlayer.second.BuildPacket(&packet))
                            updatePlayer.first->SendDirectMessage(&packet);
                        packet.clear();
                    }}
                );
            }
            else
            {
                UpdateDataMapType update_players;
                obj->BuildUpdate(update_players);

                WorldPacket packet;
                for (auto& updatePlayer : update_players)
                {
                    if (updatePlayer.second.BuildPacket(&packet))
                        updatePlayer.first->SendDirectMessage(&packet);
                    packet.clear();
                }
            }
        }
    }
    objectsTemp.clear();

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 250)
        sLog->outDiff("Map::Update UpdateDataMap mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u activeEncounter %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry, m_activeEncounter);

    std::set<Object*> objectsAddTemp;
    if (!i_objectsAddToMap.empty())
    {
        std::lock_guard<std::recursive_mutex> _objectsAddToMap_lock(m_objectsAddToMap_lock);
        std::swap(objectsAddTemp, i_objectsAddToMap);
    }
    for (auto& _object : objectsAddTemp)
    {
        if (_object->IsCreature())
            AddToMap(_object->ToCreature());
        if (_object->IsGameObject())
            AddToMap(_object->ToGameObject());
    }
    objectsAddTemp.clear();

    for (auto& scenario : m_scenarios)
        scenario->Update(t_diff);

    if (threadPool)
        threadPool->wait();

    if (m_brawlerGuild)
        m_brawlerGuild->Update(t_diff);

    i_timer_op.Update(t_diff);
    if (i_timer_op.Passed())
    {
        UpdateOutdoorPvP(uint32(i_timer_op.GetCurrent()));
        i_timer_op.SetCurrent(0);
    }

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 500) // Only lags
        sLog->outDiff("Map::Update mapId %u Update time - %ums diff %u Players online: %u i_InstanceId %u activeEntry %u activeEncounter %u", GetId(), _ms, t_diff, m_sessions.size(), i_InstanceId, m_activeEntry, m_activeEncounter);
}

void Map::UpdateSessions(uint32 diff)
{
    MapUpdateScope scope(this);
    volatile uint32 _mapId = GetId();
    volatile uint32 _instanceId = GetInstanceId();

    uint32 _s = getMSTime();

    WorldSessionPtr sess = nullptr;
    while (addSessQueue.next(sess))
        AddSession_(sess);

    // update worldsessions for existing players
    for (SessionMap::iterator itr = m_sessions.begin(), next; itr != m_sessions.end(); itr = next)
    {
        next = itr;
        ++next;

        ///- and remove not active sessions from the list
        WorldSessionPtr pSession = itr->second;
        m_currentSession = &*pSession;
        if (!pSession || pSession->GetMap() != this)
        {
            m_sessions.erase(itr);
            continue;
        }

        if (Player* sPlayer = pSession->GetPlayer())
        {
            if (pSession->GetPlayer()->IsChangeMap())
            {
                pSession->m_Functions.Update(diff);
                continue;
            }

            sPlayer->HandleSpellInQueue();
        }

        if (!pSession->Update(diff, this))    // As interval = 0
        {
            pSession->LogoutPlayer(true);
            pSession->SetMap(nullptr);
            m_sessions.erase(itr);
        }
    }
    m_currentSession = nullptr;

    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 500)
        sLog->outDiff("Map::UpdateSessions mapId %u Update time - %ums diff %u", GetId(), _ms, diff);
}

void Map::UpdateOutdoorPvP(uint32 diff)
{
    if (b_isMapUnload)
        return;

    uint32 _s = getMSTime();

    if (OutdoorPvPList && !OutdoorPvPList->empty())
        for (auto itr : *OutdoorPvPList)
            if (itr && itr->GetMap() == this)
                itr->Update(diff);

    if (BattlefieldList && !BattlefieldList->empty())
        for (auto itr : *BattlefieldList)
            if (itr && itr->GetMap() == this)
                if (itr->IsEnabled())
                    itr->Update(diff);

    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 500)
        sLog->outDiff("Map::UpdateOutdoorPvP mapId %u Update time - %ums diff %u", GetId(), _ms, diff);
}

uint32 Map::GetCurrentDiff() const
{
    return i_timer.GetCurrent();
}

void Map::RemovePlayerFromMap(Player* player, bool remove)
{
    sOutdoorPvPMgr->HandlePlayerLeaveMap(player->GetGUID(), player->GetCurrentZoneID());

    if (InstanceScript* data_s = player->GetInstanceScript())
    {
        // Instance cleanup needs the departing player and its original map,
        // including ordinary teleports and logout, before world removal.
        data_s->OnPlayerLeave(player);
        data_s->OnPlayerLeaveForScript(player);
    }

    sScriptMgr->OnPlayerLeaveMap(this, player);
    player->RemoveFromWorld();
    if (!remove)
        SendRemoveTransports(player);

    player->UpdateObjectVisibility(true);
    if (player->IsInGrid())
        player->RemoveFromGrid();

    if (remove)
    {
        player->SetPreDelete();
        DeleteFromWorld(player);
    }
}

template<class T>
void Map::RemoveFromMap(T *obj, bool remove)
{
    if (Creature* creature = obj->ToCreature())
        RemoveBattlePet(creature);

    obj->RemoveFromWorld();
    if (obj->isActiveObject())
        RemoveFromActive(obj);

    obj->UpdateObjectVisibility(true);
    if (obj->IsInGrid())
        obj->RemoveFromGrid();

    if (GameObject* go = obj->ToGameObject())
        if (StaticTransport* staticTransport = go->ToStaticTransport())
            RemoveStaticTransport(staticTransport);

    obj->ResetMap();

    if (remove)
    {
        // if option set then object already saved at this moment
        if (!sWorld->getBoolConfig(CONFIG_SAVE_RESPAWN_TIME_IMMEDIATELY))
            obj->SaveRespawnTime();
        DeleteFromWorld(obj);
    }
}

template<>
void Map::RemoveFromMap(Transport* obj, bool remove)
{
    obj->RemoveFromWorld();

    UpdateData data(GetId());
    obj->BuildOutOfRangeUpdateBlock(&data);
    WorldPacket packet;
    if (data.BuildPacket(&packet))
    {
        ApplyOnEveryPlayer([&](Player* player)
        {
            if (player->GetTransport() != obj)
                player->SendDirectMessage(&packet);
        });
    }

    if (_transportsUpdateIter != _transports.end())
    {
        TransportsContainer::iterator itr = _transports.find(obj);
        if (itr == _transports.end())
            return;
        if (itr == _transportsUpdateIter)
            ++_transportsUpdateIter;
        _transports.erase(itr);
    }
    else
        _transports.erase(obj);

    obj->ResetMap();

    if (remove)
    {
        // if option set then object already saved at this moment
        if (!sWorld->getBoolConfig(CONFIG_SAVE_RESPAWN_TIME_IMMEDIATELY))
            obj->SaveRespawnTime();
        DeleteFromWorld(obj);
    }
}

void Map::PlayerRelocation(Player* player, float x, float y, float z, float orientation)
{
    ASSERT(player);

    Cell old_cell(player->GetPositionX(), player->GetPositionY());
    Cell new_cell(x, y);

    player->Relocate(x, y, z, orientation);
    player->m_movementInfo.Pos.Relocate(x, y, z, orientation);

    if (player->IsVehicle())
        player->GetVehicleKit()->RelocatePassengers();

    if (old_cell.DiffGrid(new_cell) || old_cell.DiffCell(new_cell))
    {
        TC_LOG_DEBUG("maps", "Player %s relocation grid[%u, %u]cell[%u, %u]->grid[%u, %u]cell[%u, %u]", player->GetName(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());

        player->RemoveFromGrid();

        if (old_cell.DiffGrid(new_cell))
            EnsureGridLoadedForActiveObject(new_cell, player);

        AddToGrid(player, new_cell);
    }

    player->UpdateObjectVisibility(false);
}

void Map::CreatureRelocation(Creature* creature, float x, float y, float z, float ang, bool respawnRelocationOnFail)
{
    Cell const old_cell(creature->GetCurrentCell());
    Cell new_cell(x, y);

    if (!respawnRelocationOnFail && !getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    // delay creature move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
        #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) added to moving list from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", creature->GetGUIDLow(), creature->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif
        AddCreatureToMoveList(creature, x, y, z, ang);
        // in diffcell/diffgrid case notifiers called at finishing move creature in Map::MoveAllCreaturesInMoveList
    }
    else
    {
        creature->Relocate(x, y, z, ang);
        if (creature->IsVehicle())
            creature->GetVehicleKit()->RelocatePassengers();
        RemoveCreatureFromMoveList(creature);
        creature->OnRelocated();
    }
}

void Map::GameObjectRelocation(GameObject* go, float x, float y, float z, float orientation, bool respawnRelocationOnFail)
{
    Cell const old_cell(go->GetCurrentCell());
    Cell new_cell(x, y);

    if (!respawnRelocationOnFail && !getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    // delay go move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) added to moving list from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif
        AddGameObjectToMoveList(go, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move go in Map::MoveAllGameObjectsInMoveList
    }
    else
    {
        go->Relocate(x, y, z, orientation);
        go->UpdateModelPosition(true);
        go->UpdateObjectVisibility(false);
        RemoveGameObjectFromMoveList(go);
    }
}

void Map::DynamicObjectRelocation(DynamicObject* dynObj, float x, float y, float z, float orientation)
{
    Cell const old_cell(dynObj->GetCurrentCell());
    Cell new_cell(x, y);

    if (!getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    // delay creature move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "GameObject (%s) added to moving list from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", dynObj->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif
        AddDynamicObjectToMoveList(dynObj, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move dynObj in Map::MoveAllGameObjectsInMoveList
    }
    else
    {
        dynObj->Relocate(x, y, z, orientation);
        dynObj->UpdateObjectVisibility(false);
        RemoveDynamicObjectFromMoveList(dynObj);
    }
}

void Map::AreaTriggerRelocation(AreaTrigger* at, float x, float y, float z, float orientation)
{
    Cell const old_cell(at->GetCurrentCell());
    Cell new_cell(x, y);

    if (!getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    // delay areatrigger move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "AreaTrigger (%s) added to moving list from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif
        AddAreaTriggerToMoveList(at, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move at in Map::MoveAllAreaTriggersInMoveList
    }
    else
    {
        at->Relocate(x, y, z, orientation);
        // at->UpdateShape();
        at->UpdateObjectVisibility(false);
        RemoveAreaTriggerFromMoveList(at);
    }
}

void Map::AddCreatureToMoveList(Creature* c, float x, float y, float z, float ang)
{
    _creatureToMoveLock.lock();
    if (c->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
        _creaturesToMove.push_back(c);
    c->SetNewCellPosition(x, y, z, ang);
    _creatureToMoveLock.unlock();
}

void Map::RemoveCreatureFromMoveList(Creature* c)
{
    _creatureToMoveLock.lock();
    if (c->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        c->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
    _creatureToMoveLock.unlock();
}

void Map::AddGameObjectToMoveList(GameObject* go, float x, float y, float z, float ang)
{
    _gameObjectsToMoveLock.lock();
    if (go->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
        _gameObjectsToMove.push_back(go);
    go->SetNewCellPosition(x, y, z, ang);
    _gameObjectsToMoveLock.unlock();
}

void Map::RemoveGameObjectFromMoveList(GameObject* go)
{
    _gameObjectsToMoveLock.lock();
    if (go->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        go->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
    _gameObjectsToMoveLock.unlock();
}

void Map::AddDynamicObjectToMoveList(DynamicObject* dynObj, float x, float y, float z, float ang)
{
    _dynamicObjectsToMoveLock.lock();
    if (dynObj->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
        _dynamicObjectsToMove.push_back(dynObj);
    dynObj->SetNewCellPosition(x, y, z, ang);
    _dynamicObjectsToMoveLock.unlock();
}

void Map::RemoveDynamicObjectFromMoveList(DynamicObject* dynObj)
{
    _dynamicObjectsToMoveLock.lock();
    if (dynObj->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        dynObj->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
    _dynamicObjectsToMoveLock.unlock();
}

void Map::AddAreaTriggerToMoveList(AreaTrigger* at, float x, float y, float z, float ang)
{
    _areaTriggersToMoveLock.lock();
    if (at->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
        _areaTriggersToMove.push_back(at);
    at->SetNewCellPosition(x, y, z, ang);
    _areaTriggersToMoveLock.unlock();
}

void Map::RemoveAreaTriggerFromMoveList(AreaTrigger* at)
{
    _areaTriggersToMoveLock.lock();
    if (at->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        at->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
    _areaTriggersToMoveLock.unlock();
}

void Map::MoveAllCreaturesInMoveList()
{
    std::vector<Creature*> creaturesToMove;
    _creatureToMoveLock.lock();
    std::swap(creaturesToMove, _creaturesToMove);
    _creatureToMoveLock.unlock();

    for (std::vector<Creature*>::iterator itr = creaturesToMove.begin(); itr != creaturesToMove.end(); ++itr)
    {
        Creature* c = *itr;
        if (!c || c->FindMap() != this) //pet is teleported to another map
            continue;

        volatile uint32 creatureEntry = c->GetEntry();

        if (c->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            c->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        c->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!c->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (CreatureCellRelocation(c, Cell(c->_newPosition.m_positionX, c->_newPosition.m_positionY)))
        {
            // update position and visibility for server and client
            c->Relocate(c->_newPosition);
            if (Vehicle* vehicle = c->GetVehicleKit())
                vehicle->RelocatePassengers();
            c->UpdateObjectVisibility(false);
        }
        else
        {
            // if creature can't be move in new cell/grid (not loaded) move it to repawn cell/grid
            // creature coordinates will be updated and notifiers send
            if (!CreatureRespawnRelocation(c, false))
            {
                // ... or unload (if respawn grid also not loaded)
                #ifdef TRINITY_DEBUG
                    TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) cannot be move to unloaded respawn grid.", c->GetGUIDLow(), c->GetEntry());
                #endif
                //AddObjectToRemoveList(Pet*) should only be called in Pet::Remove
                //This may happen when a player just logs in and a pet moves to a nearby unloaded cell
                //To avoid this, we can load nearby cells when player log in
                //But this check is always needed to ensure safety
                //TODO: pets will disappear if this is outside CreatureRespawnRelocation
                //need to check why pet is frequently relocated to an unloaded cell
                if (c->isPet())
                    c->ToPet()->Remove(PET_SAVE_NOT_IN_SLOT, true);
                else
                    AddObjectToRemoveList(c);
            }
        }
    }
}

void Map::MoveAllGameObjectsInMoveList()
{
    std::vector<GameObject*> gameObjectsToMove;
    _gameObjectsToMoveLock.lock();
    std::swap(gameObjectsToMove, _gameObjectsToMove);
    _gameObjectsToMoveLock.unlock();

    for (auto go : gameObjectsToMove)
    {
        if (go->FindMap() != this) //transport is teleported to another map
            continue;

        if (go->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            go->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        go->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!go->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (GameObjectCellRelocation(go, Cell(go->_newPosition.m_positionX, go->_newPosition.m_positionY)))
        {
            // update pos
            go->Relocate(go->_newPosition);
            go->UpdateModelPosition();
            go->UpdateObjectVisibility(false);
        }
        else
        {
            // if GameObject can't be move in new cell/grid (not loaded) move it to repawn cell/grid
            // GameObject coordinates will be updated and notifiers send
            if (!GameObjectRespawnRelocation(go, false))
            {
                // ... or unload (if respawn grid also not loaded)
#ifdef TRINITY_DEBUG
                TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) cannot be move to unloaded respawn grid.", go->GetGUID().ToString().c_str(), go->GetEntry());
#endif
                AddObjectToRemoveList(go);
            }
        }
    }
}

void Map::MoveAllDynamicObjectsInMoveList()
{
    std::vector<DynamicObject*> dynamicObjectsToMove;
    _dynamicObjectsToMoveLock.lock();
    std::swap(dynamicObjectsToMove, _dynamicObjectsToMove);
    _dynamicObjectsToMoveLock.unlock();

    for (auto dynObj : dynamicObjectsToMove)
    {
        if (dynObj->FindMap() != this) //transport is teleported to another map
            continue;

        if (dynObj->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            dynObj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        dynObj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!dynObj->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (DynamicObjectCellRelocation(dynObj, Cell(dynObj->_newPosition.m_positionX, dynObj->_newPosition.m_positionY)))
        {
            // update pos
            dynObj->Relocate(dynObj->_newPosition);
            dynObj->UpdateObjectVisibility(false);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "DynamicObject (%s) cannot be moved to unloaded grid.", dynObj->GetGUID().ToString().c_str());
#endif
        }
    }
}

void Map::MoveAllAreaTriggersInMoveList()
{
    std::vector<AreaTrigger*> areaTriggersToMove;
    _areaTriggersToMoveLock.lock();
    std::swap(areaTriggersToMove, _areaTriggersToMove);
    _areaTriggersToMoveLock.unlock();

    for (auto at : areaTriggersToMove)
    {
        if (at->FindMap() != this) //transport is teleported to another map
            continue;

        if (at->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            at->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        at->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!at->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (AreaTriggerCellRelocation(at, Cell(at->_newPosition.m_positionX, at->_newPosition.m_positionY)))
        {
            // update pos
            at->Relocate(at->_newPosition);
            at->UpdateObjectVisibility(false);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "AreaTrigger (%s) cannot be moved to unloaded grid.", at->GetGUID().ToString().c_str());
#endif
        }
    }
}

bool Map::CreatureCellRelocation(Creature* c, Cell new_cell)
{
    Cell const old_cell(c->GetCurrentCell());
    volatile uint32 creatureEntry = c->GetEntry();
    if (!old_cell.DiffGrid(new_cell))                       // in same grid
    {
        // if in same cell then none do
        if (old_cell.DiffCell(new_cell))
        {
            #ifdef TRINITY_DEBUG
                TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) moved in grid[%u, %u] from cell[%u, %u] to cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.CellX(), new_cell.CellY());
            #endif

            if (c->IsInGrid())
                c->RemoveFromGrid();
            AddToGrid(c, new_cell);
        }
        else
        {
            #ifdef TRINITY_DEBUG
                TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) moved in same grid[%u, %u]cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY());
            #endif
        }

        return true;
    }

    // in diff. grids but active creature
    if (c->isActiveObject())
    {
        EnsureGridLoadedForActiveObject(new_cell, c);

        #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "Active creature (GUID: %u Entry: %u) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (c->IsInGrid())
            c->RemoveFromGrid();
        AddToGrid(c, new_cell);

        return true;
    }

    // in diff. loaded grid normal creature
    if (IsGridLoaded(GridCoord(new_cell.GridX(), new_cell.GridY())))
    {
        #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (c->IsInGrid())
            c->RemoveFromGrid();
        EnsureGridCreated(GridCoord(new_cell.GridX(), new_cell.GridY()));
        AddToGrid(c, new_cell);

        return true;
    }

    // fail to move: normal creature attempt move to unloaded grid
    #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) attempted to move from grid[%u, %u]cell[%u, %u] to unloaded grid[%u, %u]cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
    #endif
    return false;
}

bool Map::GameObjectCellRelocation(GameObject* go, Cell new_cell)
{
    Cell const& old_cell = go->GetCurrentCell();
    if (!old_cell.DiffGrid(new_cell))                       // in same grid
    {
        // if in same cell then none do
        if (old_cell.DiffCell(new_cell))
        {
            #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) moved in grid[%u, %u] from cell[%u, %u] to cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.CellX(), new_cell.CellY());
            #endif

            if (go->IsInGrid())
                go->RemoveFromGrid();
            AddToGrid(go, new_cell);
        }
        else
        {
            #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) moved in same grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY());
            #endif
        }

        return true;
    }

    // in diff. grids but active GameObject
    if (go->isActiveObject())
    {
        EnsureGridLoadedForActiveObject(new_cell, go);

        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Active GameObject (%s Entry: %u) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (go->IsInGrid())
            go->RemoveFromGrid();
        AddToGrid(go, new_cell);

        return true;
    }

    // in diff. loaded grid normal GameObject
    if (IsGridLoaded(GridCoord(new_cell.GridX(), new_cell.GridY())))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (go->IsInGrid())
            go->RemoveFromGrid();
        EnsureGridCreated(GridCoord(new_cell.GridX(), new_cell.GridY()));
        AddToGrid(go, new_cell);

        return true;
    }

    // fail to move: normal GameObject attempt move to unloaded grid
    #ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) attempted to move from grid[%u, %u]cell[%u, %u] to unloaded grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
    #endif
    return false;
}

bool Map::DynamicObjectCellRelocation(DynamicObject* go, Cell new_cell)
{
    Cell const& old_cell = go->GetCurrentCell();
    if (!old_cell.DiffGrid(new_cell))                       // in same grid
    {
        // if in same cell then none do
        if (old_cell.DiffCell(new_cell))
        {
            #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "DynamicObject (%s) moved in grid[%u, %u] from cell[%u, %u] to cell[%u, %u].", go->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.CellX(), new_cell.CellY());
            #endif

            if (go->IsInGrid())
                go->RemoveFromGrid();
            AddToGrid(go, new_cell);
        }
        else
        {
            #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "DynamicObject (%s) moved in same grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY());
            #endif
        }

        return true;
    }

    // in diff. grids but active GameObject
    if (go->isActiveObject())
    {
        EnsureGridLoadedForActiveObject(new_cell, go);

        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Active DynamicObject (%s) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (go->IsInGrid())
            go->RemoveFromGrid();
        AddToGrid(go, new_cell);

        return true;
    }

    // in diff. loaded grid normal GameObject
    if (IsGridLoaded(GridCoord(new_cell.GridX(), new_cell.GridY())))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "DynamicObject (%s) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
        #endif

        if (go->IsInGrid())
            go->RemoveFromGrid();
        EnsureGridCreated(GridCoord(new_cell.GridX(), new_cell.GridY()));
        AddToGrid(go, new_cell);

        return true;
    }

    // fail to move: normal GameObject attempt move to unloaded grid
    #ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "DynamicObject (%s) attempted to move from grid[%u, %u]cell[%u, %u] to unloaded grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
    #endif
    return false;
}

bool Map::AreaTriggerCellRelocation(AreaTrigger* at, Cell new_cell)
{
    Cell const& old_cell = at->GetCurrentCell();
    if (!old_cell.DiffGrid(new_cell))                       // in same grid
    {
        // if in same cell then none do
        if (old_cell.DiffCell(new_cell))
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "AreaTrigger (%s) moved in grid[%u, %u] from cell[%u, %u] to cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.CellX(), new_cell.CellY());
#endif

            if (at->IsInGrid())
                at->RemoveFromGrid();
            AddToGrid(at, new_cell);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "AreaTrigger (%s) moved in same grid[%u, %u]cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY());
#endif
        }

        return true;
    }

    // in diff. grids but active AreaTrigger
    if (at->isActiveObject())
    {
        EnsureGridLoadedForActiveObject(new_cell, at);

#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Active AreaTrigger (%s) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif

        if (at->IsInGrid())
            at->RemoveFromGrid();
        AddToGrid(at, new_cell);

        return true;
    }

    // in diff. loaded grid normal AreaTrigger
    if (IsGridLoaded(GridCoord(new_cell.GridX(), new_cell.GridY())))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "AreaTrigger (%s) moved from grid[%u, %u]cell[%u, %u] to grid[%u, %u]cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif

        if (at->IsInGrid())
            at->RemoveFromGrid();
        EnsureGridCreated(GridCoord(new_cell.GridX(), new_cell.GridY()));
        AddToGrid(at, new_cell);

        return true;
    }

    // fail to move: normal AreaTrigger attempt move to unloaded grid
#ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "AreaTrigger (%s) attempted to move from grid[%u, %u]cell[%u, %u] to unloaded grid[%u, %u]cell[%u, %u].", at->GetGUID().ToString().c_str(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
    return false;
}

bool Map::CreatureRespawnRelocation(Creature* c, bool diffGridOnly)
{
    float resp_x, resp_y, resp_z, resp_o;
    c->GetRespawnPosition(resp_x, resp_y, resp_z, &resp_o);

    Cell const old_cell(c->GetCurrentCell());
    Cell resp_cell(resp_x, resp_y);

    //creature will be unloaded with grid
    if (diffGridOnly && !old_cell.DiffGrid(resp_cell))
        return true;

    c->CombatStop();
    c->GetMotionMaster()->Clear();

    #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Creature (GUID: %u Entry: %u) moved from grid[%u, %u]cell[%u, %u] to respawn grid[%u, %u]cell[%u, %u].", c->GetGUIDLow(), c->GetEntry(), c->GetCurrentCell().GridX(), c->GetCurrentCell().GridY(), c->GetCurrentCell().CellX(), c->GetCurrentCell().CellY(), resp_cell.GridX(), resp_cell.GridY(), resp_cell.CellX(), resp_cell.CellY());
    #endif

    // teleport it to respawn point (like normal respawn if player see)
    if (CreatureCellRelocation(c, resp_cell))
    {
        c->Relocate(resp_x, resp_y, resp_z, resp_o);
        c->GetMotionMaster()->Initialize();                 // prevent possible problems with default move generators
        //CreatureRelocationNotify(c, resp_cell, resp_cell.GetCellCoord());
        c->UpdateObjectVisibility(false);
        return true;
    }

    return false;
}

bool Map::GameObjectRespawnRelocation(GameObject* go, bool diffGridOnly)
{
    float resp_x, resp_y, resp_z, resp_o;
    go->GetRespawnPosition(resp_x, resp_y, resp_z, &resp_o);
    Cell resp_cell(resp_x, resp_y);

    //GameObject will be unloaded with grid
    if (diffGridOnly && !go->GetCurrentCell().DiffGrid(resp_cell))
        return true;

    #ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "GameObject (%s Entry: %u) moved from grid[%u, %u]cell[%u, %u] to respawn grid[%u, %u]cell[%u, %u].", go->GetGUID().ToString().c_str(), go->GetEntry(), go->GetCurrentCell().GridX(), go->GetCurrentCell().GridY(), go->GetCurrentCell().CellX(), go->GetCurrentCell().CellY(), resp_cell.GridX(), resp_cell.GridY(), resp_cell.CellX(), resp_cell.CellY());
    #endif

    // teleport it to respawn point (like normal respawn if player see)
    if (GameObjectCellRelocation(go, resp_cell))
    {
        go->Relocate(resp_x, resp_y, resp_z, resp_o);
        go->UpdateObjectVisibility(false);
        return true;
    }

    return false;
}

uint32 Map::GetInstanceId() const
{
    return i_InstanceId;
}

uint8 Map::GetSpawnMode() const
{
    return uint8(i_difficulty);
}

void Map::SetSpawnMode(Difficulty difficulty)
{
    i_difficulty = difficulty;
    i_lootDifficulty = difficulty;
}

Difficulty Map::GetDifficultyID() const
{
    return i_difficulty;
}

Difficulty Map::GetLootDifficulty() const
{
    return i_lootDifficulty;
}

void Map::SetLootDifficulty(Difficulty difficulty)
{
    i_lootDifficulty = difficulty;
}

bool Map::IsRegularDifficulty() const
{
    return GetDifficultyID() == DIFFICULTY_NONE;
}

bool Map::UnloadGrid(GridContainerType::iterator itr, bool unloadAll)
{
    auto &ngrid = itr->second;

    auto const x = ngrid.getX();
    auto const y = ngrid.getY();

    {
        if (!unloadAll)
        {
            //pets, possessed creatures (must be active), transport passengers
            if (ngrid.GetWorldObjectCountInNGrid<Creature>())
                return false;

            if (ActiveObjectsNearGrid(ngrid))
                return false;
        }

        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Unloading grid[%u, %u] for map %u", x, y, GetId());
        #endif

        if (!unloadAll)
        {
            // Finish creature moves, remove and delete all creatures with delayed remove before moving to respawn grids
            // Must know real mob position before move
            MoveAllCreaturesInMoveList();
            MoveAllGameObjectsInMoveList();
            MoveAllDynamicObjectsInMoveList();
            MoveAllAreaTriggersInMoveList();

            // move creatures to respawn grids if this is diff.grid or to remove list
            Trinity::ObjectGridEvacuator worker;
            ngrid.VisitAllGrids(Trinity::makeGridVisitor(worker));

            // Finish creature moves, remove and delete all creatures with delayed remove before unload
            MoveAllCreaturesInMoveList();
            MoveAllGameObjectsInMoveList();
            MoveAllDynamicObjectsInMoveList();
            MoveAllAreaTriggersInMoveList();
        }

        {
            Trinity::ObjectGridCleaner worker;
            ngrid.VisitAllGrids(Trinity::makeGridVisitor(worker));
        }

        RemoveAllObjectsInRemoveList();

        {
            Trinity::ObjectGridUnloader worker;
            ngrid.VisitAllGrids(Trinity::makeGridVisitor(worker));
        }

        RemoveAllObjectsInRemoveList();

        if (!i_objectsToRemove.empty())
        {
            Trinity::ObjectGridUnloader worker;
            ngrid.VisitAllGrids(Trinity::makeGridVisitor(worker));
        }

        RemoveAllObjectsInRemoveList();

        ASSERT(i_objectsToRemove.empty());

        {
            // Resurrectable corpses are cached in ObjectAccessor and must be
            // removed from grid whenever grid is unloaded to avoid dangling
            // pointers
            CorpseGridReset worker;
            ngrid.VisitAllGrids(Trinity::makeWorldVisitor(worker));
        }

        i_loadedGrids.erase(itr);
        setNGrid(nullptr, x, y);
    }
    int gx = (MAX_NUMBER_OF_GRIDS - 1) - x;
    int gy = (MAX_NUMBER_OF_GRIDS - 1) - y;

    // delete grid map, but don't delete if it is from parent map (and thus only reference)
    //+++if (GridMaps[gx][gy]) don't check for GridMaps[gx][gy], we might have to unload vmaps
    {
        if (m_parentMap == this)
        {
            if (GridMaps[gx][gy])
            {
                GridMaps[gx][gy]->unloadData();
                delete GridMaps[gx][gy];
            }
            // x and y are swapped
            VMAP::VMapFactory::createOrGetVMapManager()->unloadMap(GetId(), gx, gy);
            MMAP::MMapFactory::createOrGetMMapManager()->unloadMap(GetId(), gx, gy);
        }
        else
            static_cast<MapInstanced*>(m_parentMap)->RemoveGridMapReference(GridCoord(gx, gy));

        GridMaps[gx][gy] = nullptr;
    }
    #ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "Unloading grid[%u, %u] for map %u finished", x, y, GetId());
    #endif
    return true;
}

void Map::RemoveAllPlayers()
{
    if (HavePlayers())
    {
        for (auto& itr : m_mapRefManager)
        {
            Player* player = itr.getSource();
            if (!player->IsBeingTeleportedFar())
            {
                // this is happening for bg
                TC_LOG_ERROR("maps", "Map::UnloadAll: player %s is still in map %u during unload, this should not happen!", player->GetName(), GetId());
                player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY, player->m_homebindZ, player->GetOrientation());
            }
        }
    }
}

void Map::UnloadAll()
{
    b_isMapUnload = true;
    m_Functions.Update(120000);

    for (SessionMap::iterator itr = m_sessions.begin(), next; itr != m_sessions.end(); itr = next)
    {
        next = itr;
        ++next;

        if (WorldSessionPtr pSession = itr->second)
        {
            if (pSession->GetPlayer())
                pSession->LogoutPlayer(true);
            pSession->SetMap(nullptr);
        }
    }

    // clear all delayed moves, useless anyway do this moves before map unload.
    _creaturesToMove.clear();
    _gameObjectsToMove.clear();
    _dynamicObjectsToMove.clear();
    _areaTriggersToMove.clear();

    while (!m_activeNonPlayers.empty())
    {
        WorldObject* object = *m_activeNonPlayers.begin();
        if (Creature* creature = object->ToCreature())
            RemoveFromActive(creature);
        else
            RemoveFromActiveHelper(object);
        object->setActive(false);
    }

    for (auto i = i_loadedGrids.begin(); i != i_loadedGrids.end();)
        UnloadGrid(i++, true);

    if (threadPool)
        threadPool->wait();
}

void Map::ResetGridExpiry(NGrid& grid, float factor) const
{
    grid.ResetTimeTracker(i_gridExpiry * factor);
}

time_t Map::GetGridExpiry() const
{
    return i_gridExpiry;
}

uint32 Map::GetId() const
{
    return i_mapEntry->ID;
}

uint32 Map::GetParentMap() const
{
    return i_mapEntry->ParentMapID == -1 ? GetId() : i_mapEntry->ParentMapID;
}

inline GridMap* Map::GetGrid(float x, float y)
{
    // half opt method
    int gx = static_cast<int>(CENTER_GRID_ID - x / SIZE_OF_GRIDS);                       //grid x
    int gy = static_cast<int>(CENTER_GRID_ID - y / SIZE_OF_GRIDS);                       //grid y

    //Crash fix
    if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS || gx < 0 || gy < 0)
        return nullptr;

    // ensure GridMap is loaded
    EnsureGridCreated(GridCoord((MAX_NUMBER_OF_GRIDS - 1) - gx, (MAX_NUMBER_OF_GRIDS - 1) - gy));

    return GridMaps[gx][gy];
}

float Map::GetWaterOrGroundLevel(std::set<uint32> const& phases, float x, float y, float z, float* ground /*= NULL*/, bool /*swim = false*/, WorldObject const* requester) const
{
    if (const_cast<Map*>(this)->GetGrid(x, y))
    {
        // we need ground level (including grid height version) for proper return water level in point
        float ground_z = GetHeight(phases, x, y, z, true, 50.0f, nullptr, requester);
        if (ground)
            *ground = ground_z;

        LiquidData liquid_status;

        ZLiquidStatus res = getLiquidStatus(x, y, ground_z, MAP_ALL_LIQUIDS, &liquid_status);
        switch (res)
        {
            case LIQUID_MAP_ABOVE_WATER:
                return std::max<float>(liquid_status.level, ground_z);
            case LIQUID_MAP_NO_WATER:
                return ground_z;
            default:
                return liquid_status.level;
        }
    }

    return VMAP_INVALID_HEIGHT_VALUE;
}

float Map::GetGridMapHeigh(float x, float y) const
{
    if (GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y))
        return gmap->getHeight(x, y);

    return VMAP_INVALID_HEIGHT_VALUE;
}

float Map::GetHeight(float x, float y, float z, bool checkVMap /*= true*/, float maxSearchDist /*= DEFAULT_HEIGHT_SEARCH*/) const
{
    // find raw .map surface under Z coordinates
    float mapHeight = VMAP_INVALID_HEIGHT_VALUE;
    float gridHeight = GetGridMapHeigh(x, y);
    // look from a bit higher pos to find the floor, ignore under surface case
    if (z + 2.0f > gridHeight)
        mapHeight = gridHeight;

    float vmapHeight = VMAP_INVALID_HEIGHT_VALUE;
    if (checkVMap)
    {
        VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
        if (vmgr->isHeightCalcEnabled())
            vmapHeight = vmgr->getHeight(GetId(), x, y, z + 2.0f, maxSearchDist);   // look from a bit higher pos to find the floor
    }

    // mapHeight set for any above raw ground Z or <= INVALID_HEIGHT
    // vmapheight set for any under Z value or <= INVALID_HEIGHT
    if (vmapHeight > INVALID_HEIGHT)
    {
        if (mapHeight > INVALID_HEIGHT)
        {
            // we have mapheight and vmapheight and must select more appropriate

            // we are already under the surface or vmap height above map heigt
            // or if the distance of the vmap height is less the land height distance
            if (vmapHeight > mapHeight || std::fabs(mapHeight - z) > std::fabs(vmapHeight - z))
                return vmapHeight;

            return mapHeight; // better use .map surface height
        }

        return vmapHeight; // we have only vmapHeight (if have)
    }

    return mapHeight;                               // explicitly use map data
}

float Map::GetMinHeight(Position pos) const
 {
     if (GridMap const* grid = const_cast<Map*>(this)->GetGrid(pos.GetPositionX(), pos.GetPositionY()))
         return grid->getMinHeight(pos.GetPositionX(), pos.GetPositionY());
 
     return -500.0f;
 }

inline bool IsOutdoorWMO(uint32 mogpFlags, int32 /*adtId*/, int32 /*rootId*/, int32 /*groupId*/, WMOAreaTableEntry const* wmoEntry, AreaTableEntry const* atEntry)
{
    bool outdoor = true;

    if (wmoEntry && atEntry)
    {
        if (atEntry->Flags[0] & AREA_FLAG_OUTSIDE)
            return true;
        if (atEntry->Flags[0] & AREA_FLAG_INSIDE)
            return false;
    }

    outdoor = (mogpFlags & 0x8) != 0;

    if (wmoEntry)
    {
        if (wmoEntry->Flags & 4)
            return true;
        if (wmoEntry->Flags & 2)
            outdoor = false;
    }
    return outdoor;
}

bool Map::IsOutdoors(float x, float y, float z) const
{
    uint32 mogpFlags;
    int32 adtId, rootId, groupId;

    // no wmo found? -> outside by default
    if (!GetAreaInfo(x, y, z, mogpFlags, adtId, rootId, groupId))
        return true;

    AreaTableEntry const* atEntry = nullptr;
    WMOAreaTableEntry const* wmoEntry = sDB2Manager.GetWMOAreaTableEntryByTripple(rootId, adtId, groupId);
    if (wmoEntry)
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Got WMOAreaTableEntry! flag %u, AreaTableID %u", wmoEntry->Flags, wmoEntry->AreaTableID);
        #endif
        atEntry = sAreaTableStore.LookupEntry(wmoEntry->AreaTableID);
    }
    return IsOutdoorWMO(mogpFlags, adtId, rootId, groupId, wmoEntry, atEntry);
}

bool Map::GetAreaInfo(float x, float y, float z, uint32 &flags, int32 &adtId, int32 &rootId, int32 &groupId) const
{
    float vmap_z = z;
    float dynamic_z = z;
    float check_z = z;
    VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
    uint32 vflags;
    int32 vadtId;
    int32 vrootId;
    int32 vgroupId;
    uint32 dflags;
    int32 dadtId;
    int32 drootId;
    int32 dgroupId;

    bool hasVmapAreaInfo = vmgr->getAreaInfo(GetId(), x, y, vmap_z, vflags, vadtId, vrootId, vgroupId);
    bool hasDynamicAreaInfo = _dynamicTree.getAreaInfo(x, y, dynamic_z, std::set<uint32>(), false, dflags, dadtId, drootId, dgroupId);
    auto useVmap = [&]() { check_z = vmap_z; flags = vflags; adtId = vadtId; rootId = vrootId; groupId = vgroupId; };
    auto useDyn = [&]() { check_z = dynamic_z; flags = dflags; adtId = dadtId; rootId = drootId; groupId = dgroupId; };

    if (hasVmapAreaInfo)
    {
        if (hasDynamicAreaInfo && dynamic_z > vmap_z)
            useDyn();
        else
            useVmap();
    }
    else if (hasDynamicAreaInfo)
    {
        useDyn();
    }

    if (hasVmapAreaInfo || hasDynamicAreaInfo)
    {
        // check if there's terrain between player height and object height
        if (GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y))
        {
            float mapHeight = gmap->getHeight(x, y);
            // z + 2.0f condition taken from GetHeight(), not sure if it's such a great choice...
            if (z + 2.0f > mapHeight &&  mapHeight > check_z)
                return false;
        }
        return true;
    }
    return false;
}

float Map::GetVmapHeight(float x, float y, float z) const
{
    float mapHeight = GetHeight(x, y, z, false);
    if (fabs(mapHeight - z) < 0.1)
        return mapHeight;

    VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
    if (!vmgr->isLineOfSightCalcEnabled())
        return mapHeight;

    float vmapHeight = vmgr->getHeight(GetId(), x, y, z + 2.0f, z + 2.0f - mapHeight);
    if (vmapHeight > VMAP_INVALID_HEIGHT_VALUE)
        return vmapHeight;

    return mapHeight;
}

uint32 Map::GetAreaId(float x, float y, float z, bool *isOutdoors) const
{
    uint32 mogpFlags;
    int32 adtId, rootId, groupId;
    WMOAreaTableEntry const* wmoEntry = nullptr;
    AreaTableEntry const* atEntry = nullptr;
    bool haveAreaInfo = false;

    GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y);  //Load vmap and grid before get areaInfo.

    if (GetAreaInfo(x, y, z, mogpFlags, adtId, rootId, groupId))
    {
        haveAreaInfo = true;
        wmoEntry = sDB2Manager.GetWMOAreaTableEntryByTripple(rootId, adtId, groupId);
        if (wmoEntry)
            atEntry = sAreaTableStore.LookupEntry(wmoEntry->AreaTableID);
    }

    uint32 areaId = 0;

    if (atEntry)
        areaId = atEntry->ID;
    else
    {
        if (gmap)
            areaId = gmap->getArea(x, y);

        if (!areaId)
            areaId = i_mapEntry->AreaTableID;
    }

    if (isOutdoors)
    {
        if (haveAreaInfo)
            *isOutdoors = IsOutdoorWMO(mogpFlags, adtId, rootId, groupId, wmoEntry, atEntry);
        else
            *isOutdoors = true;
    }
    return areaId;
}

uint32 Map::GetAreaId(float x, float y, float z) const
 {
     return GetAreaId(x, y, z, nullptr);
 }
 
 uint32 Map::GetZoneId(float x, float y, float z) const
 {
     uint32 areaId = GetAreaId(x, y, z);
     if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId))
         if (area->ParentAreaID)
             return area->ParentAreaID;
 
     return areaId;
 }
 
 void Map::GetZoneAndAreaId(uint32& zoneid, uint32& areaid, float x, float y, float z) const
 {
     areaid = zoneid = GetAreaId(x, y, z);
     if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaid))
         if (area->ParentAreaID)
             zoneid = area->ParentAreaID;
 }

uint8 Map::GetTerrainType(float x, float y) const
{
    if (GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y))
        return gmap->getTerrainType(x, y);
    return 0;
}

ZLiquidStatus Map::getLiquidStatus(float x, float y, float z, uint8 ReqLiquidType, LiquidData* data) const
{
    ZLiquidStatus result = LIQUID_MAP_NO_WATER;
    VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
    float liquid_level = INVALID_HEIGHT;
    float ground_level = INVALID_HEIGHT;
    uint32 liquid_type = 0;
    if (vmgr->GetLiquidLevel(GetId(), x, y, z, ReqLiquidType, liquid_level, ground_level, liquid_type))
    {
        #ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "getLiquidStatus(): vmap liquid level: %f ground: %f type: %u", liquid_level, ground_level, liquid_type);
        #endif
        // Check water level and ground level
        if (liquid_level > ground_level && z > ground_level - 2)
        {
            // All ok in water -> store data
            if (data)
            {
                // hardcoded in client like this
                if (GetId() == 530 && liquid_type == 2)
                    liquid_type = 15;

                uint32 liquidFlagType = 0;
                if (LiquidTypeEntry const* liq = sLiquidTypeStore.LookupEntry(liquid_type))
                    liquidFlagType = liq->SoundBank;

                if (liquid_type && liquid_type < 21)
                {
                    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(GetAreaId(x, y, z)))
                    {
                        uint32 overrideLiquid = area->LiquidTypeID[liquidFlagType];
                        if (!overrideLiquid && area->ParentAreaID)
                        {
                            area = sAreaTableStore.LookupEntry(area->ParentAreaID);
                            if (area)
                                overrideLiquid = area->LiquidTypeID[liquidFlagType];
                        }

                        if (LiquidTypeEntry const* liq = sLiquidTypeStore.LookupEntry(overrideLiquid))
                        {
                            liquid_type = overrideLiquid;
                            liquidFlagType = liq->SoundBank;
                        }
                    }
                }

                data->level = liquid_level;
                data->depth_level = ground_level;

                data->entry = liquid_type;
                data->type_flags = 1 << liquidFlagType;
            }

            float delta = liquid_level - z;

            // Get position delta
            if (delta > 2.0f)                   // Under water
                return LIQUID_MAP_UNDER_WATER;
            if (delta > 0.0f)                   // In water
                return LIQUID_MAP_IN_WATER;
            if (delta > -0.1f)                   // Walk on water
                return LIQUID_MAP_WATER_WALK;
            result = LIQUID_MAP_ABOVE_WATER;
        }
    }

    if (GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y))
    {
        LiquidData map_data;
        ZLiquidStatus map_result = gmap->getLiquidStatus(x, y, z, ReqLiquidType, &map_data);
        // Not override LIQUID_MAP_ABOVE_WATER with LIQUID_MAP_NO_WATER:
        if (map_result != LIQUID_MAP_NO_WATER && (map_data.level > ground_level))
        {
            if (data)
            {
                // hardcoded in client like this
                if (GetId() == 530 && map_data.entry == 2)
                    map_data.entry = 15;

                *data = map_data;
            }
            return map_result;
        }
    }
    return result;
}

float Map::GetWaterLevel(float x, float y) const
{
    if (GridMap* gmap = const_cast<Map*>(this)->GetGrid(x, y))
        return gmap->getLiquidLevel(x, y);
    return 0;
}

bool Map::isInLineOfSight(float x1, float y1, float z1, float x2, float y2, float z2, std::set<uint32> const& phases, VMAP::ModelIgnoreFlags ignoreFlags, DynamicTreeCallback* dCallback /*= nullptr*/, WorldObject const* requester) const
{
    QuestCollisionQuery query(requester, dCallback);
    bool playerRules = requester ? requester->IsPlayer() || requester->IsUnitOwnedByPlayer() : dCallback != nullptr;
    return VMAP::VMapFactory::createOrGetVMapManager()->isInLineOfSight(GetId(), x1, y1, z1, x2, y2, z2, ignoreFlags)
        && _dynamicTree.isInLineOfSight({ x1, y1, z1 }, { x2, y2, z2 }, phases, playerRules, &query.Query);
}

bool Map::getObjectHitPos(std::set<uint32> const& phases, bool otherUsePlayerPhasingRules, Position startPos, Position destPos, float modifyDist, DynamicTreeCallback* dCallback /*= nullptr*/, WorldObject const* requester)
{
    QuestCollisionQuery query(requester, dCallback);
    G3D::Vector3 resultPos;
    G3D::Vector3 _startPos = G3D::Vector3(startPos.m_positionX, startPos.m_positionY, startPos.m_positionZ);
    G3D::Vector3 _dstPos = G3D::Vector3(destPos.m_positionX, destPos.m_positionY, destPos.m_positionZ);
    return _dynamicTree.getObjectHitPos(phases, otherUsePlayerPhasingRules, _startPos, _dstPos, resultPos, modifyDist, &query.Query);
}

bool Map::getObjectHitPos(std::set<uint32> const& phases, bool otherUsePlayerPhasingRules, float x1, float y1, float z1, float x2, float y2, float z2, float& rx, float& ry, float& rz, float modifyDist, DynamicTreeCallback* dCallback /*= nullptr*/, WorldObject const* requester)
{
    QuestCollisionQuery query(requester, dCallback);
    G3D::Vector3 startPos = G3D::Vector3(x1, y1, z1);
    G3D::Vector3 dstPos = G3D::Vector3(x2, y2, z2);

    G3D::Vector3 resultPos;
    bool result = _dynamicTree.getObjectHitPos(phases, otherUsePlayerPhasingRules, startPos, dstPos, resultPos, modifyDist, &query.Query);
    rx = resultPos.x;
    ry = resultPos.y;
    rz = resultPos.z;
    return result;
}

float Map::GetHeight(std::set<uint32> const& phases, float x, float y, float z, bool vmap /*= true*/, float maxSearchDist /*= DEFAULT_HEIGHT_SEARCH*/, DynamicTreeCallback* dCallback /*= nullptr*/, WorldObject const* requester) const
{
    QuestCollisionQuery query(requester, dCallback);
    float vmapZ = GetHeight(x, y, z, vmap, maxSearchDist);
    bool playerRules = requester ? requester->IsPlayer() || requester->IsUnitOwnedByPlayer() : dCallback != nullptr;
    float goZ = _dynamicTree.getHeight(x, y, z, maxSearchDist, phases, playerRules, &query.Query);
    if (vmapZ > goZ)
        query.Query.go = nullptr;

    return std::max<float>(vmapZ, goZ);
}

bool Map::IsInWater(float x, float y, float pZ, LiquidData* data) const
{
    // Check surface in x, y point for liquid
    if (const_cast<Map*>(this)->GetGrid(x, y))
    {
        LiquidData liquid_status;
        LiquidData* liquid_ptr = data ? data : &liquid_status;
        if (getLiquidStatus(x, y, pZ, MAP_ALL_LIQUIDS, liquid_ptr))
            return true;
    }
    return false;
}

bool Map::IsUnderWater(G3D::Vector3 pos) const
{
    if (const_cast<Map*>(this)->GetGrid(pos.x, pos.y))
        if (getLiquidStatus(pos.x, pos.y, pos.z, MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN) & LIQUID_MAP_UNDER_WATER)
            return true;

    return false;
}

char const* Map::GetMapName() const
{
    return i_mapEntry ? i_mapEntry->MapName->Str[sObjectMgr->GetDBCLocaleIndex()] : "UNNAMEDMAP\x0";
}

void Map::UpdateObjectVisibility(WorldObject* obj, Cell cell, CellCoord cellpair)
{
    cell.SetNoCreate();
    Trinity::VisibleChangesNotifier notifier(*obj);
    cell.Visit(cellpair, Trinity::makeWorldVisitor(notifier), *this, *obj, obj->GetVisibilityRange());
}

void Map::UpdateObjectsVisibilityFor(Player* player, Cell cell, CellCoord cellpair)
{
    Trinity::VisibleNotifier notifier(*player);

    cell.SetNoCreate();
    cell.Visit(cellpair, Trinity::makeWorldVisitor(notifier), *this, *player, player->GetSightRange());
    cell.Visit(cellpair, Trinity::makeGridVisitor(notifier), *this, *player, player->GetSightRange());

    // send data
    notifier.SendToSelf();
}

void Map::resetMarkedCells()
{
    marked_cells.reset();
}

bool Map::isCellMarked(uint32 pCellId)
{
    return marked_cells.test(pCellId);
}

void Map::markCell(uint32 pCellId)
{
    marked_cells.set(pCellId);
}

bool Map::HavePlayers() const
{
    return !m_mapRefManager.isEmpty();
}

void Map::BuildPlayerArrivalObjects(Player* player, Position const& destination, UpdateData& data, bool notifyMovement)
{
    constexpr float FloorSearchDistance = 5.0f;
    constexpr float StaticFloorTolerance = 0.25f;
    float x = destination.GetPositionX();
    float y = destination.GetPositionY();
    float z = destination.GetPositionZ();
    float range = player->GetSightRange();
    bool close = player->GetExactDist(&destination) <= range;
    CellCoord coord = Trinity::ComputeCellCoord(x, y);
    Cell cell(coord);

    auto hasStaticLanding = [&](float floorHeight)
    {
        float ground = GetHeight(x, y, z, true, FloorSearchDistance);
        return ground > INVALID_HEIGHT && ground <= z && z - ground <= StaticFloorTolerance
            && std::fabs(floorHeight - ground) <= StaticFloorTolerance;
    };

    // A near teleport on a known floor within the active cell does not need
    // to load adjacent grids on the packet's critical path. An unknown floor
    // still needs the full visit: its origin can be in a neighboring grid.
    bool nearTeleport = notifyMovement && player->IsBeingTeleportedNear();
    if (nearTeleport && close && !player->GetTransport()
        && coord == Trinity::ComputeCellCoord(player->GetPositionX(), player->GetPositionY()) && IsGridLoaded(x, y))
    {
        DynamicTreeCallback warmFloor;
        float height = GetHeight(player->GetPhases(), x, y, z + 2.0f, true, FloorSearchDistance, &warmFloor, player);
        bool knownFloor = warmFloor.go && std::fabs(height - z) <= 2.0f && player->HaveAtClient(warmFloor.go)
            && warmFloor.go->IsInWorld() && player->canSeeOrDetect(warmFloor.go, false, false);
        if (knownFloor || (!warmFloor.go && hasStaticLanding(z)))
            cell.SetNoCreate();
    }

    std::list<GameObject*> objects;
    Trinity::GameObjectInRangeCheck check(x, y, z, range);
    Trinity::GameObjectListSearcher<Trinity::GameObjectInRangeCheck> searcher(player, objects, check);
    cell.Visit(coord, Trinity::makeGridVisitor(searcher), *this, range, x, y);

    // Large map-object transports are not ordinary grid objects.
    for (auto const& entry : m_StaticTransports)
        if (entry.second->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_MAP_OBJECT)
            && destination.GetExactDist(entry.second) <= entry.second->GetVisibilityRange())
            objects.push_back(entry.second);

    DynamicTreeCallback floor;
    float height = GetHeight(player->GetPhases(), x, y, z + 2.0f, true, FloorSearchDistance, &floor, player);
    // Moving transports are outside the ordinary grid visitor and can still
    // be waiting for their first dynamic-tree insertion. Query their actual
    // phase-visible models rather than guessing a floor from an entry/map ID.
    for (Transport* transport : _transports)
    {
        if (!transport->IsInWorld() || !player->canSeeOrDetect(transport, false, false))
            continue;
        if (destination.GetExactDist(transport) <= transport->GetVisibilityRange())
            objects.push_back(transport);
        if (transport->m_model)
        {
            float deck = transport->m_model->getHeight(x, y, z + 2.0f, FloorSearchDistance, player->GetPhases(), true);
            if (std::isfinite(deck) && (!std::isfinite(height) || deck > height))
            {
                height = deck;
                floor.go = transport;
            }
        }
    }
    bool supported = floor.go && std::isfinite(height) && std::fabs(height - z) <= 2.0f
        && floor.go->IsInWorld() && player->canSeeOrDetect(floor.go, false, false);
    if (supported)
        objects.push_front(floor.go);

    bool needsArrivalHold = supported && (!notifyMovement || !player->HaveAtClient(floor.go) || !close);
    // Normal client map loading covers baked terrain/WMO. A nearly coincident
    // static floor can catch this landing if the GO streams late.
    // Transport decks keep their own support as they move away from that spot.
    if (needsArrivalHold && (!notifyMovement || nearTeleport) && !player->GetTransport() && !floor.go->ToTransport()
        && !floor.go->ToStaticTransport() && hasStaticLanding(height))
        needsArrivalHold = false;

    for (GameObject* object : objects)
    {
        if (!object->IsInWorld() || player->HaveAtClient(object) || !player->canSeeOrDetect(object, false, false))
            continue;
        object->BuildCreateUpdateBlockForPlayer(&data, player);
        player->AddClient(object->GetGUID());
    }

    // Only an actual phase-visible collision floor qualifies. Air destinations
    // (including deliberate drop portals), vehicles and GM flight keep
    // their normal movement semantics. A short blink on an already-known floor
    // needs no hold. A long same-map teleport can still be streaming that model.
    if (needsArrivalHold)
        player->BeginMapObjectArrival(notifyMovement);
}

void Map::SendInitSelf(Player* player)
{
    #ifdef TRINITY_DEBUG
    TC_LOG_INFO("maps", "Creating player data for himself %u", player->GetGUIDLow());
    #endif

    UpdateData data(player->GetMapId());

    // Geometry creates precede the first self-create, including normal GOs
    // rather than only the old Dalaran map-object special case.
    BuildPlayerArrivalObjects(player, *player, data);

    // attach to player data current transport data
    if (Transport* transport = player->GetTransport())
        if (!player->HaveAtClient(transport))
        {
            transport->BuildCreateUpdateBlockForPlayer(&data, player);
            player->AddClient(transport->GetGUID());
        }

    // build data for self presence in world at own client (one time for map)
    player->BuildCreateUpdateBlockForPlayer(&data, player);

    // build other passengers at transport also (they always visible and marked as visible and will not send at visibility update at add to map
    if (Transport* transport = player->GetTransport())
        for (WorldObject* passenger : transport->GetPassengers())
            if (player != passenger && player->HaveAtClient(passenger))
                passenger->BuildCreateUpdateBlockForPlayer(&data, player);

    WorldPacket packet;
    if (data.BuildPacket(&packet))
        player->GetSession()->SendPacket(&packet);
}

void Map::SendInitTransports(Player* player)
{
    UpdateData transData(player->GetMapId());
    for (Transport* transport : _transports)
        // send data for current transport in other place
        if (transport != player->GetTransport() && transport->GetMapId() == GetId() && player->InSamePhaseId(transport)/* && (player->GetDistance(*i) <= MAX_VISIBILITY_DISTANCE || IsBattlegroundOrArena())*/)
            transport->BuildCreateUpdateBlockForPlayer(&transData, player);

    WorldPacket packet;
    if (transData.BuildPacket(&packet))
        player->GetSession()->SendPacket(&packet);
}

void Map::SendRemoveTransports(Player* player)
{
    UpdateData transData(player->GetMapId());
    // except used transport
    for (Transport* transport : _transports)
        if (transport != player->GetTransport() || transport->GetMapId() != GetId())
            transport->BuildOutOfRangeUpdateBlock(&transData);

    WorldPacket packet;
    if (transData.BuildPacket(&packet))
        player->GetSession()->SendPacket(&packet);
}

void Map::SendUpdateTransportVisibility(Player* player, std::set<uint32> const& /*previousPhases*/)
{
    // Hack to send out transports
    UpdateData transData(player->GetMapId());
    for (Transport* transport : _transports)
    {
        if (transport == player->GetTransport())
            continue;

        if (player->InSamePhaseId(transport) && !player->HaveAtClient(transport))
            (transport)->BuildCreateUpdateBlockForPlayer(&transData, player);
        else if (!player->InSamePhaseId(transport) && player->HaveAtClient(transport))
            (transport)->BuildOutOfRangeUpdateBlock(&transData);
    }

    WorldPacket packet;
    if (transData.BuildPacket(&packet))
        player->GetSession()->SendPacket(&packet);
}

void Map::LoadAllGrids(float minX, float p_MaxX, float minY, float maxY, Player* player)
{
    float curX = minX;
    float curY = minY;

    do
    {
        do
        {
            EnsureGridLoadedForActiveObject(Cell(CellCoord(Trinity::ComputeCellCoord(curX, curY))), player);
            curY += 5.0f;
        }
        while (curY < maxY);

        curY = minY;
        curX += 5.0f;
    }
    while (curX < p_MaxX);
}

void Map::SendZoneDynamicInfo(uint32 zoneId, Player* player) const
{
    auto itr = _zoneDynamicInfo.find(zoneId);
    if (itr == _zoneDynamicInfo.end())
        return;

    if (auto music = itr->second.MusicID)
        player->SendDirectMessage(WorldPackets::Misc::PlayMusic(music).Write());

    SendZoneWeather(itr->second, player);

    if (auto overrideLightID = itr->second.OverrideLightID)
    {
        WorldPackets::Misc::OverrideLight overrideLight;
        overrideLight.AreaLightID = _defaultLight;
        overrideLight.OverrideLightID = overrideLightID;
        overrideLight.TransitionMilliseconds = itr->second.LightFadeInTime;
        player->SendDirectMessage(overrideLight.Write());
    }
}

void Map::SendZoneWeather(uint32 zoneId, Player* player) const
{
    if (!player->HasAuraType(SPELL_AURA_FORCE_WEATHER))
    {
        auto itr = _zoneDynamicInfo.find(zoneId);
        if (itr == _zoneDynamicInfo.end())
            return;

        SendZoneWeather(itr->second, player);
    }
}

void Map::SendZoneWeather(ZoneDynamicInfo const& zoneDynamicInfo, Player* player) const
{
    if (auto weatherId = zoneDynamicInfo.WeatherID)
        player->SendDirectMessage(WorldPackets::Misc::Weather(weatherId, zoneDynamicInfo.WeatherGrade).Write());
    else if (zoneDynamicInfo.DefaultWeather)
        zoneDynamicInfo.DefaultWeather->SendWeatherUpdateToPlayer(player);
    else
        Weather::SendFineWeatherUpdateToPlayer(player);
}

void Map::SetZoneMusic(uint32 zoneID, uint32 musicID)
{
    _zoneDynamicInfo[zoneID].MusicID = musicID;

    WorldPackets::Misc::PlayMusic playMusic(musicID);
    playMusic.Write();

    ApplyOnEveryPlayer([&](Player* player)
    {
        if (player->GetCurrentZoneID() == zoneID && !player->HasAuraType(SPELL_AURA_FORCE_WEATHER))
            player->SendDirectMessage(playMusic.GetRawPacket());
    });
}

Weather* Map::GetOrGenerateZoneDefaultWeather(uint32 zoneId)
{
    auto weatherData = WeatherMgr::GetWeatherData(zoneId);
    if (!weatherData)
        return nullptr;

    auto& info = _zoneDynamicInfo[zoneId];
    if (!info.DefaultWeather)
    {
        info.DefaultWeather = Trinity::make_unique<Weather>(zoneId, weatherData);
        info.DefaultWeather->ReGenerate();
        info.DefaultWeather->UpdateWeather();
    }

    return info.DefaultWeather.get();
}

void Map::SetZoneWeather(uint32 zoneID, WeatherState weatherID, float weatherGrade)
{
    auto& info = _zoneDynamicInfo[zoneID];
    info.WeatherID = weatherID;
    info.WeatherGrade = weatherGrade;

    WorldPackets::Misc::Weather weather(weatherID, weatherGrade);
    weather.Write();

    ApplyOnEveryPlayer([&](Player* player)
    {
        if (player->GetCurrentZoneID() == zoneID)
            player->SendDirectMessage(weather.GetRawPacket());
    });
}

void Map::SetZoneOverrideLight(uint32 zoneID, uint32 lightID, uint32 fadeInTime)
{
    auto& info = _zoneDynamicInfo[zoneID];
    info.OverrideLightID = lightID;
    info.LightFadeInTime = fadeInTime;

    WorldPackets::Misc::OverrideLight overrideLight;
    overrideLight.AreaLightID = _defaultLight;
    overrideLight.OverrideLightID = lightID;
    overrideLight.TransitionMilliseconds = fadeInTime;
    overrideLight.Write();

    ApplyOnEveryPlayer([&](Player* player)
    {
        if (player->GetCurrentZoneID() == zoneID)
            player->SendDirectMessage(overrideLight.GetRawPacket());
    });
}

inline void Map::setNGrid(NGrid *grid, uint32 x, uint32 y)
{
    if (x >= MAX_NUMBER_OF_GRIDS || y >= MAX_NUMBER_OF_GRIDS)
    {
        TC_LOG_ERROR("maps", "map::setNGrid() Invalid grid coordinates found: %d, %d!", x, y);
        //ASSERT(false);
        return;
    }
    i_grids[x][y] = grid;
}

void Map::DelayedUpdate(const uint32 t_diff)
{
    volatile uint32 _mapId = GetId();
    volatile uint32 _instanceId = GetInstanceId();

    RemoveAllObjectsInRemoveList();

    // Don't unload grids if it's battleground, since we may have manually added GOs, creatures, those doesn't load from DB at grid re-load !
    // This isn't really bother us, since as soon as we have instanced BG-s, the whole map unloads as the BG gets ended
    if (!IsBattlegroundOrArena())
    {
        for (auto i = i_loadedGrids.begin(); i != i_loadedGrids.end();)
        {
            auto const state = i->second.GetGridState();
            si_GridStates[state](*this, i++, t_diff);
        }
    }
}

void Map::AddObjectToRemoveList(WorldObject* obj)
{
    if (obj->IsPreDelete() || obj->IsDelete()) // Don`t delete twice
        return;

    ASSERT(obj->GetMapId() == GetId() && obj->GetInstanceId() == GetInstanceId());

    obj->CleanupsBeforeDelete(false);                            // remove or simplify at least cross referenced links

    obj->SetPreDelete();
    std::lock_guard<std::recursive_mutex> guard(i_objectsToRemove_lock);
    i_objectsToRemove.emplace(obj);
    //TC_LOG_DEBUG("maps", "Object (GUID: %u TypeId: %u) added to removing list.", obj->GetGUIDLow(), obj->GetTypeId());
}

void Map::AddObjectToSwitchList(WorldObject* obj, bool on)
{
    ASSERT(obj->GetMapId() == GetId() && obj->GetInstanceId() == GetInstanceId());
    // i_objectsToSwitch is iterated only in Map::RemoveAllObjectsInRemoveList() and it uses
    // the contained objects only if IsCreature() , so we can return in all other cases
    if (!obj->IsCreature() && !obj->IsGameObject())
        return;

    std::map<WorldObject*, bool>::iterator itr = i_objectsToSwitch.find(obj);
    if (itr == i_objectsToSwitch.end())
        i_objectsToSwitch.insert(itr, std::make_pair(obj, on));
    else if (itr->second != on)
        i_objectsToSwitch.erase(itr);
    else
        ASSERT(false);
}

void Map::RemoveAllObjectsInRemoveList()
{
    while (!i_objectsToSwitch.empty())
    {
        std::map<WorldObject*, bool>::iterator itr = i_objectsToSwitch.begin();
        WorldObject* obj = itr->first;
        bool on = itr->second;
        i_objectsToSwitch.erase(itr);

        if (!obj->IsPermanentWorldObject())
        {
            switch (obj->GetTypeId())
            {
                case TYPEID_UNIT:
                    SwitchGridContainers(obj->ToCreature(), on);
                    break;
                case TYPEID_GAMEOBJECT:
                    SwitchGridContainers(obj->ToGameObject(), on);
                    break;
                default:
                    break;
            }
        }
    }

    std::set<WorldObject*> _objectsToRemove;
    {
        std::lock_guard<std::recursive_mutex> guard(i_objectsToRemove_lock);
        std::swap(_objectsToRemove, i_objectsToRemove);
    }
    for (std::set<WorldObject*>::iterator itr = _objectsToRemove.begin(); itr != _objectsToRemove.end(); ++itr)
    {
        WorldObject* obj = *itr;
        if (!obj || obj->IsDelete())
            continue;

        volatile uint32 entryorguid = obj->IsPlayer() ? obj->GetGUIDLow() : obj->GetEntry();
        volatile uint32 mapId = GetId();
        //volatile uint32 instanceId = GetInstanceId();

        switch (obj->GetTypeId())
        {
            case TYPEID_CORPSE:
            {
                // AddObjectToRemoveList already called CleanupsBeforeDelete,
                // which unregisters the corpse from ObjectAccessor. The remove
                // queue still owns the object; finish deleting that exact object
                // instead of looking it up again (or finding replacement bones
                // with the same GUID).
                RemoveFromMap(obj->ToCorpse(), true);
                break;
            }
        case TYPEID_DYNAMICOBJECT:
            RemoveFromMap(static_cast<DynamicObject*>(obj), true);
            break;
        case TYPEID_AREATRIGGER:
            RemoveFromMap(static_cast<AreaTrigger*>(obj), true);
            break;
        case TYPEID_GAMEOBJECT:
            {
                GameObject* go = obj->ToGameObject();
                if (Transport* transport = go->ToTransport())
                    RemoveFromMap(transport, true);
                else
                    RemoveFromMap(go, true);
                break;
            }
        case TYPEID_CONVERSATION:
            RemoveFromMap(static_cast<Conversation*>(obj), true);
            break;
        case TYPEID_EVENTOBJECT:
            RemoveFromMap(static_cast<EventObject*>(obj), true);
            break;
        case TYPEID_UNIT:
        {
            // TC_LOG_DEBUG("spells", "RemoveAllObjectsInRemoveList %u", obj->GetEntry());
            // in case triggered sequence some spell can continue casting after prev CleanupsBeforeDelete call
            // make sure that like sources auras/etc removed before destructor start
            obj->ToCreature()->CleanupsBeforeDelete();
            volatile uint32 isInWorld_ = obj->IsInWorld();

            RemoveFromMap(obj->ToCreature(), true);
            //volatile uint32 appliedAurasCount = obj->ToUnit()->GetAppliedAuras().size();
            //volatile uint32 ownedAurasCount = obj->ToUnit()->GetOwnedAuras().size();
            break;
        }
        default:
            TC_LOG_ERROR("maps", "Non-grid object (TypeId: %u) is in grid object remove list, ignored.", obj->GetTypeId());
            break;
        }
    }
}

uint32 Map::GetPlayersCountExceptGMs() const
{
    uint32 count = 0;
    for (const auto& itr : m_mapRefManager)
        if (!itr.getSource()->isGameMaster())
            ++count;
    return count;
}

void Map::SendToPlayers(WorldPacket const* data) const
{
    for (MapRefManager::const_iterator itr = m_mapRefManager.begin(), next; itr != m_mapRefManager.end(); itr = next)
    {
        next = itr;
        ++next;
        itr->getSource()->SendDirectMessage(data);
    }
}

void Map::ApplyOnEveryPlayer(std::function<void(Player*)> function)
{
    auto const& players = GetPlayers();
    if (players.isEmpty())
        return;

    for (auto const& itr : players)
        if (auto player = itr.getSource())
            if (player->CanContact() && player->GetMap() == this)
                function(player);
}

bool Map::ActiveObjectsNearGrid(NGrid const &ngrid) const
{
    CellCoord cell_min(ngrid.getX() * MAX_NUMBER_OF_CELLS, ngrid.getY() * MAX_NUMBER_OF_CELLS);
    CellCoord cell_max(cell_min.x_coord + MAX_NUMBER_OF_CELLS, cell_min.y_coord+MAX_NUMBER_OF_CELLS);

    //we must find visible range in cells so we unload only non-visible cells...
    float viewDist = m_VisibleDistance;
    int cell_range = static_cast<int>(ceilf(viewDist / SIZE_OF_GRID_CELL)) + 1;

    cell_min.dec_x(cell_range);
    cell_min.dec_y(cell_range);
    cell_max.inc_x(cell_range);
    cell_max.inc_y(cell_range);

    for (const auto& iter : m_mapRefManager)
    {
        Player const * const player = iter.getSource();
        if (!player)
            continue;

        auto const p = Trinity::ComputeCellCoord(player->GetPositionX(), player->GetPositionY());
        if ((cell_min.x_coord <= p.x_coord && p.x_coord <= cell_max.x_coord) && (cell_min.y_coord <= p.y_coord && p.y_coord <= cell_max.y_coord))
            return true;
        
    }

    for (auto const &obj : m_activeNonPlayers)
    {
        auto const p = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
        if ((cell_min.x_coord <= p.x_coord && p.x_coord <= cell_max.x_coord) && (cell_min.y_coord <= p.y_coord && p.y_coord <= cell_max.y_coord))
            return true;
    }

    return false;
}

void Map::AddWorldObject(WorldObject* obj)
{
    i_worldObjects.emplace(obj);
}

void Map::RemoveWorldObject(WorldObject* obj)
{
    i_worldObjects.erase(obj);
}

void Map::AddToActive(Creature* c)
{
    if (m_activeNonPlayers.find(c) != m_activeNonPlayers.end())
        return;

    AddToActiveHelper(c);

    // also not allow unloading spawn grid to prevent creating creature clone at load
    if (!c->isPet() && c->GetDBTableGUIDLow())
    {
        float x, y, z;
        c->GetRespawnPosition(x, y, z);
        GridCoord p = Trinity::ComputeGridCoord(x, y);
        if (getNGrid(p.x_coord, p.y_coord))
            getNGrid(p.x_coord, p.y_coord)->incUnloadActiveLock();
        else
        {
            GridCoord p2 = Trinity::ComputeGridCoord(c->GetPositionX(), c->GetPositionY());
            TC_LOG_ERROR("maps", "Active creature (GUID: %u Entry: %u) added to grid[%u, %u] but spawn grid[%u, %u] was not loaded.",
                c->GetGUIDLow(), c->GetEntry(), p2.x_coord, p2.y_coord, p.x_coord, p.y_coord);
        }
    }
}

void Map::RemoveFromActive(Creature* c)
{
    if (m_activeNonPlayers.find(c) == m_activeNonPlayers.end())
        return;

    RemoveFromActiveHelper(c);

    // also allow unloading spawn grid
    if (!c->isPet() && c->GetDBTableGUIDLow())
    {
        float x, y, z;
        c->GetRespawnPosition(x, y, z);
        GridCoord p = Trinity::ComputeGridCoord(x, y);
        if (getNGrid(p.x_coord, p.y_coord))
            getNGrid(p.x_coord, p.y_coord)->decUnloadActiveLock();
        else
        {
            GridCoord p2 = Trinity::ComputeGridCoord(c->GetPositionX(), c->GetPositionY());
            TC_LOG_ERROR("maps", "Active creature (GUID: %u Entry: %u) removed from grid[%u, %u] but spawn grid[%u, %u] was not loaded.",
                c->GetGUIDLow(), c->GetEntry(), p2.x_coord, p2.y_coord, p.x_coord, p.y_coord);
        }
    }
}

template TC_GAME_API bool Map::AddToMap(Corpse*);
template TC_GAME_API bool Map::AddToMap(Creature*);
template TC_GAME_API bool Map::AddToMap(GameObject*);
template TC_GAME_API bool Map::AddToMap(DynamicObject*);
template TC_GAME_API bool Map::AddToMap(AreaTrigger*);
template TC_GAME_API bool Map::AddToMap(Conversation*);

template TC_GAME_API void Map::RemoveFromMap(Corpse*, bool);
template TC_GAME_API void Map::RemoveFromMap(Creature*, bool);
template TC_GAME_API void Map::RemoveFromMap(GameObject*, bool);
template TC_GAME_API void Map::RemoveFromMap(DynamicObject*, bool);
template TC_GAME_API void Map::RemoveFromMap(AreaTrigger*, bool);
template TC_GAME_API void Map::RemoveFromMap(Conversation*, bool);

/* ******* Dungeon Instance Maps ******* */

InstanceMap::InstanceMap(uint32 id, time_t expiry, uint32 InstanceId, Difficulty difficulty, Map* _parent) : Map(id, expiry, InstanceId, difficulty, _parent)
{
    m_resetAfterUnload = false;
    m_unloadWhenEmpty = false;
    i_data = nullptr;
    i_script_id = 0;

    //lets initialize visibility distance for dungeons
    InstanceMap::InitVisibilityDistance();

    if(float _distMap = GetVisibleDistance(TYPE_VISIBLE_MAP, id))
        m_VisibleDistance = _distMap;

    // the timer is started by default, and stopped when the first player joins
    // this make sure it gets unloaded if for some reason no player joins
    m_unloadTimer = std::max(sWorld->getIntConfig(CONFIG_INSTANCE_UNLOAD_DELAY), static_cast<uint32>(MIN_UNLOAD_DELAY));
}

InstanceMap::~InstanceMap()
{
    delete i_data;
    i_data = nullptr;
}

void InstanceMap::InitVisibilityDistance()
{
    //init visibility distance for instances
    m_VisibleDistance = World::GetMaxVisibleDistanceInInstances();
    m_VisibilityNotifyPeriod = World::GetVisibilityNotifyPeriodInInstances();
}

/*
    Do map specific checks to see if the player can enter
*/
bool InstanceMap::CanEnter(Player* player)
{
    if (player->GetMapRef().getTarget() == this)
    {
        TC_LOG_ERROR("maps", "InstanceMap::CanEnter - player %s(%u) already in map %d, %d, %d!", player->GetName(), player->GetGUIDLow(), GetId(), GetInstanceId(), GetSpawnMode());
        //ASSERT(false);
        return false;
    }

    // allow GM's to enter
    if (player->isGameMaster())
        return Map::CanEnter(player);

    // A group/difficulty change can select another copy of the same map.
    // Only the instance containing this corpse admits its returning ghost.
    if (!player->IsAlive())
        if (Corpse* corpse = player->GetCorpse())
            if (corpse->GetMapId() == GetId() && corpse->GetInstanceId() != GetInstanceId())
            {
                player->SendTransferAborted(GetId(), TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE);
                return false;
            }

    // cannot enter if the instance is full (player cap), GMs don't count
    uint32 maxPlayers = GetMaxPlayers();
    if (GetPlayersCountExceptGMs() >= maxPlayers && GetId() != 1191)
    {
        TC_LOG_INFO("maps", "MAP: Instance '%u' of map '%s' cannot have more than '%u' players. Player '%s' rejected", GetInstanceId(), GetMapName(), maxPlayers, player->GetName());
        player->SendTransferAborted(GetId(), TRANSFER_ABORT_MAX_PLAYERS);
        return false;
    }

    // cannot enter while an encounter is in progress on raids
    /*Group* group = player->GetGroup();
    if (!player->isGameMaster() && group && group->InCombatToInstance(GetInstanceId()) && player->GetMapId() != GetId())*/
    if (IsRaid() && GetInstanceScript() && GetInstanceScript()->IsEncounterInProgress())
    {
        //TC_LOG_INFO("network", "MAP: Instance '%u' of map '%s' IsEncounterInProgress %u", GetInstanceId(), GetMapName(), GetInstanceScript()->IsEncounterInProgress());
        player->SendTransferAborted(GetId(), TRANSFER_ABORT_ZONE_IN_COMBAT);
        return false;
    }

    // Check for challenge
    if (InstanceScript* data_s = GetInstanceScript())
        if (Challenge* challenge = data_s->GetChallenge())
            if (challenge->_run && challenge->_challengers.find(player->GetGUID()) == challenge->_challengers.end())
            {
                player->SendTransferAborted(GetId(), TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE);
                return false;
            }

    // cannot enter if instance is in use by another party/soloer that have a
    // permanent save in the same instance id

    PlayerList const &playerList = GetPlayers();
    if (!playerList.isEmpty())
    {
        if (!player->GetGroup() && GetId() != 1191) // player has not group and there is someone inside, deny entry & except ashran - replace this retarded check a bit later ^^
        {
            player->SendTransferAborted(GetId(), TRANSFER_ABORT_MAX_PLAYERS);
            return false;
        }

        for (const auto& i : playerList)
        {
            if (Player* iPlayer = i.getSource())
            {
                if (iPlayer->isGameMaster()) // bypass GMs
                    continue;

                if (!iPlayer->GetGroup() && GetId() != 1191) // player has not group and there is someone inside, deny entry
                {
                    player->SendTransferAborted(GetId(), TRANSFER_ABORT_MAX_PLAYERS);
                    return false;
                }
                // player inside instance has no group or his groups is different to entering player's one, deny entry
                if (iPlayer->GetGroup() != player->GetGroup() && GetId() != 1191)
                {
                    player->SendTransferAborted(GetId(), TRANSFER_ABORT_MAX_PLAYERS);
                    return false;
                }
                break;
            }
        }
    }

    return Map::CanEnter(player);
}

/*
    Do map specific checks and add the player to the map if successful.
*/
bool InstanceMap::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    // TODO: Not sure about checking player level: already done in HandleAreaTrigger
    // GMs still can teleport player in instance.
    // Is it needed?

    // Dungeon only code
    if (IsDungeon())
    {
        Group* group = player->GetGroup();

        // get or create an instance save for the map
        InstanceSave* mapSave = sInstanceSaveMgr->GetInstanceSave(GetInstanceId());
        if (!mapSave)
        {
            std::string data;
            TC_LOG_INFO("maps", "InstanceMap::Add: creating instance save for map %d spawnmode %d with instance id %d", GetId(), GetSpawnMode(), GetInstanceId());
            mapSave = sInstanceSaveMgr->AddInstanceSave(GetId(), GetInstanceId(), GetDifficultyID(), 0, data, 0, true);
        }

        if (IsScenario() || sObjectMgr->HasScenarioInMap(GetId()))
        {
            TC_LOG_DEBUG("maps", "InstanceMap::Add: creating Scenario map %d spawnmode %d instanceid %d", GetId(), GetSpawnMode(), GetInstanceId());

            if (BrokenShoreClassRoute::Applies(GetId(), player->getClass()))
                if (auto live = sScenarioMgr->GetScenario(GetInstanceId()))
                    if (live->GetScenarioId() != BrokenShoreClassRoute::ScenarioId(player->getClass()))
                    {
                        TC_LOG_ERROR("maps", "Broken Shore class route rejected live scenario %u for class %u", live->GetScenarioId(), player->getClass());
                        return false;
                    }

            if(!sScenarioMgr->GetScenario(GetInstanceId()))
            {
                bool find = false;
                if (BrokenShoreClassRoute::Applies(GetId(), player->getClass()))
                {
                    auto data = BrokenShoreClassRoute::Dungeon(player, GetDifficultyID());
                    if (!data)
                    {
                        TC_LOG_ERROR("maps", "Broken Shore class route missing for class %u difficulty %u; refusing foreign scenario", player->getClass(), uint32(GetDifficultyID()));
                        return false;
                    }
                    // A stale explicit selector must not override this class's
                    // actual route (notably Warrior933 versus DH961).
                    auto route = sObjectMgr->GetScenarioOnMap(GetId(), GetDifficultyID(), player->GetTeam(), player->getClass(), 0);
                    if (player->GetScenarioId() && player->GetScenarioId() != route->ScenarioID)
                    {
                        TC_LOG_WARN("maps", "Broken Shore class route rejected scenario %u for class %u", player->GetScenarioId(), player->getClass());
                        player->SetScenarioId(0);
                    }
                    find = sScenarioMgr->AddScenario(this, data, player) != nullptr;
                    if (!find) return false;
                }
                if (!find && player->GetScenarioId())
                {
                    if (lfg::LFGDungeonData const* data = sLFGMgr->GetLFGDungeon(player->GetScenarioId(), static_cast<uint16>(GetId())))
                    {
                        if (sScenarioMgr->HasScenarioStep(data, player))
                        {
                            sScenarioMgr->AddScenario(this, data, player, true);
                            find = true;
                        }
                    }
                }
                if (!find)
                {
                    lfg::LFGDungeonData const* data = group ? group->m_dungeon : nullptr;
                    if (!data)
                        data = sLFGMgr->GetLFGDungeon(GetId(), GetDifficultyID(), player->GetTeam());
                    if (data)
                        if (sScenarioMgr->HasScenarioStep(data, player))
                            sScenarioMgr->AddScenario(this, data, player);
                }
            }
        }

        // check for existing instance binds
        InstancePlayerBind* playerBind = player->GetBoundInstance(GetId(), GetDifficultyID());
        if (playerBind && playerBind->perm && GetEntry()->ExpansionID < EXPANSION_WARLORDS_OF_DRAENOR)
        {
            if (IsGarrison())
                player->BindToInstance(mapSave, false);
            else if (mapSave->SaveIsOld() && mapSave->GetExtended())
            {
                WorldPackets::Instance::PendingRaidLock lock;
                lock.TimeUntilLock = i_data ? i_data->GetCompletedEncounterMask() : 0;
                lock.CompletedMask = 60000;
                lock.Extending = false;
                lock.WarningOnly = false; // events it throws:  1 : INSTANCE_LOCK_WARNING   0 : INSTANCE_LOCK_STOP / INSTANCE_LOCK_START
                player->SendDirectMessage(lock.Write());
                player->SetPendingBind(mapSave->GetInstanceId(), 60000);
            }
            else if (playerBind->save && playerBind->save->SaveIsOld() && !playerBind->save->GetExtended())
            {
                player->UnbindInstance(GetId(), GetDifficultyID());
                player->BindToInstance(mapSave, false);
            }
            else if (playerBind->save != mapSave) // cannot enter other instances if bound permanently
            {
                if (mapSave && playerBind->save)
                    TC_LOG_ERROR("maps", "InstanceMap::Add: player %s(%d) is permanently bound to instance %d, %d, %d, %d, %d, %d but he is being put into instance %d, %d, %d, %d, %d, %d", player->GetName(), player->GetGUIDLow(), playerBind->save->GetMapId(), playerBind->save->GetInstanceId(), playerBind->save->GetDifficultyID(), playerBind->save->GetPlayerCount(), playerBind->save->GetGroupCount(), playerBind->save->CanReset(), mapSave->GetMapId(), mapSave->GetInstanceId(), mapSave->GetDifficultyID(), mapSave->GetPlayerCount(), mapSave->GetGroupCount(), mapSave->CanReset());
                return false;
            }
        }
        else
        {
            if (group)
            {
                // solo saves should be reset when entering a group
                InstanceGroupBind* groupBind = group->GetBoundInstance(this);
                if (playerBind && playerBind->save != mapSave && GetEntry()->ExpansionID <= EXPANSION_WARLORDS_OF_DRAENOR)
                {
                    TC_LOG_ERROR("maps", "InstanceMap::Add: player %s(%d) is being put into instance %d, %d, %d, %d, %d, %d but he is in group %d and is bound to instance %d, %d, %d, %d, %d, %d!", player->GetName(), player->GetGUIDLow(), mapSave->GetMapId(), mapSave->GetInstanceId(), mapSave->GetDifficultyID(), mapSave->GetPlayerCount(), mapSave->GetGroupCount(), mapSave->CanReset(), group->GetLeaderGUID().GetGUIDLow(), playerBind->save->GetMapId(), playerBind->save->GetInstanceId(), playerBind->save->GetDifficultyID(), playerBind->save->GetPlayerCount(), playerBind->save->GetGroupCount(), playerBind->save->CanReset());
                    if (groupBind)
                        TC_LOG_ERROR("maps", "InstanceMap::Add: the group is bound to the instance %d, %d, %d, %d, %d, %d", groupBind->save->GetMapId(), groupBind->save->GetInstanceId(), groupBind->save->GetDifficultyID(), groupBind->save->GetPlayerCount(), groupBind->save->GetGroupCount(), groupBind->save->CanReset());
                    //ASSERT(false);
                    return false;
                }
                // bind to the group or keep using the group save
                if (!groupBind)
                    group->BindToInstance(mapSave, false);
                else
                {
                    // cannot jump to a different instance without resetting it
                    if (groupBind->save != mapSave)
                    {
                        if (mapSave)
                        {
                            TC_LOG_ERROR("maps", "MapSave players: %d, group count: %d", mapSave->GetPlayerCount(), mapSave->GetGroupCount());
                            TC_LOG_ERROR("maps", "InstanceMap::Add: player %s(%d) is being put into instance %d, %d, %d but he is in group %d which is bound to instance %d, %d, %d!", player->GetName(), player->GetGUIDLow(), mapSave->GetMapId(), mapSave->GetInstanceId(), mapSave->GetDifficultyID(), group->GetLeaderGUID().GetGUIDLow(), groupBind->save->GetMapId(), groupBind->save->GetInstanceId(), groupBind->save->GetDifficultyID());
                        }
                        else
                            TC_LOG_ERROR("maps", "MapSave NULL");
                        if (groupBind->save)
                            TC_LOG_ERROR("maps", "GroupBind save players: %d, group count: %d", groupBind->save->GetPlayerCount(), groupBind->save->GetGroupCount());
                        else
                            TC_LOG_ERROR("maps", "GroupBind save NULL");
                        return false;
                    }
                    // if the group/leader is permanently bound to the instance
                    // players also become permanently bound when they enter
                    if (groupBind->perm || mapSave->SaveIsOld() && mapSave->GetExtended())
                    {
                        WorldPackets::Instance::PendingRaidLock lock;
                        lock.TimeUntilLock = i_data ? i_data->GetCompletedEncounterMask() : 0;
                        lock.CompletedMask = 60000;
                        lock.Extending = false;
                        lock.WarningOnly = false; // events it throws:  1 : INSTANCE_LOCK_WARNING   0 : INSTANCE_LOCK_STOP / INSTANCE_LOCK_START
                        player->SendDirectMessage(lock.Write());
                        player->SetPendingBind(mapSave->GetInstanceId(), 60000);
                    }
                }
            }
            else
            {
                // set up a solo bind or continue using it
                if (!playerBind || IsGarrison())
                {
                    if (!IsScenario())
                        player->BindToInstance(mapSave, false);
                }
                else if (playerBind->save && playerBind->save->SaveIsOld() && !playerBind->save->GetExtended())
                {
                    player->UnbindInstance(GetId(), GetDifficultyID());
                    player->BindToInstance(mapSave, false);
                }
                else if (mapSave->SaveIsOld() && mapSave->GetExtended())
                {
                    WorldPackets::Instance::PendingRaidLock lock;
                    lock.TimeUntilLock = i_data ? i_data->GetCompletedEncounterMask() : 0;
                    lock.CompletedMask = 60000;
                    lock.Extending = false;
                    lock.WarningOnly = false; // events it throws:  1 : INSTANCE_LOCK_WARNING   0 : INSTANCE_LOCK_STOP / INSTANCE_LOCK_START
                    player->SendDirectMessage(lock.Write());
                    player->SetPendingBind(mapSave->GetInstanceId(), 60000);
                }
                else if(playerBind->save != mapSave && GetEntry()->ExpansionID <= EXPANSION_WARLORDS_OF_DRAENOR)
                {
                    // cannot jump to a different instance without resetting it
                    //ASSERT(playerBind->save == mapSave);
                    if (mapSave && playerBind->save)
                        TC_LOG_ERROR("maps", "InstanceMap::Add: player %s(%d) is permanently bound to instance %d, %d, %d, %d, %d, %d but he is being put into instance %d, %d, %d, %d, %d, %d", player->GetName(), player->GetGUIDLow(), playerBind->save->GetMapId(), playerBind->save->GetInstanceId(), playerBind->save->GetDifficultyID(), playerBind->save->GetPlayerCount(), playerBind->save->GetGroupCount(), playerBind->save->CanReset(), mapSave->GetMapId(), mapSave->GetInstanceId(), mapSave->GetDifficultyID(), mapSave->GetPlayerCount(), mapSave->GetGroupCount(), mapSave->CanReset());
                    return false;
                }
            }
        }
    }

    // for normal instances cancel the reset schedule when the
    // first player enters (no players yet)
    SetResetSchedule(false);

    #ifdef TRINITY_DEBUG
    TC_LOG_INFO("maps", "MAP: Player '%s' entered instance '%u' of map '%s'", player->GetName(), GetInstanceId(), GetMapName());
    #endif
    // initialize unload state
    m_unloadTimer = 0;
    m_resetAfterUnload = false;
    m_unloadWhenEmpty = false;

    if (InstanceScript* data_s = GetInstanceScript())
    {
        data_s->OnPlayerEnter(player);
        data_s->OnPlayerEnterForScript(player);
    }

    player->AddDelayedEvent(10, [player]() -> void
    {
        if (player)
            player->OnEnterMap(); // UpdatePhase
    });

    // this will acquire the same mutex so it cannot be in the previous block
    Map::AddPlayerToMap(player, initPlayer);

    SendInstanceGroupSizeChanged();

    return true;
}

void InstanceMap::Update(const uint32 t_diff)
{
    Map::Update(t_diff);

    if (i_data)
    {
        i_data->Update(t_diff);
        i_data->UpdateForScript(t_diff);
    }
}

void InstanceMap::RemovePlayerFromMap(Player* player, bool remove)
{
    #ifdef TRINITY_DEBUG
    TC_LOG_INFO("maps", "MAP: Removing player '%s' from instance '%u' of map '%s' before relocating to another map", player->GetName(), GetInstanceId(), GetMapName());
    #endif
    //if last player set unload timer
    if (!m_unloadTimer && m_mapRefManager.getSize() == 1)
        m_unloadTimer = m_unloadWhenEmpty ? MIN_UNLOAD_DELAY : std::max(sWorld->getIntConfig(CONFIG_INSTANCE_UNLOAD_DELAY), static_cast<uint32>(MIN_UNLOAD_DELAY));

    Map::RemovePlayerFromMap(player, remove);
    // for normal instances schedule the reset after all players have left
    SetResetSchedule(true);
    sInstanceSaveMgr->UnloadInstanceSave(GetInstanceId());

    SendInstanceGroupSizeChanged();
}

void InstanceMap::CreateInstanceData(InstanceSave* save)
{
    if (i_data != nullptr)
        return;

    InstanceTemplate const* mInstance = sObjectMgr->GetInstanceTemplate(GetId());
    if (mInstance)
    {
        i_script_id = mInstance->ScriptId;
        i_data = sScriptMgr->CreateInstanceData(this);
    }

    if (!i_data)
        return;

    i_data->Initialize();
    i_data->CreateInstance();

    if (save)
    {
        std::string data = save->GetData();
        i_data->SetCompletedEncountersMask(save->GetCompletedEncounterMask());
        if (data != "")
        {
            #ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "Loading instance data for `%s` with id %u", sObjectMgr->GetScriptName(i_script_id).c_str(), i_InstanceId);
            #endif
            i_data->Load(data.c_str());
        }
        else
            i_data->Create();
    }
    else
        i_data->Create();
}

/*
    Returns true if there are no players in the instance
*/
bool InstanceMap::Reset(uint8 method)
{
    // note: since the map may not be loaded when the instance needs to be reset
    // the instance must be deleted from the DB by InstanceSaveManager

    if (HavePlayers())
    {
        if (method == INSTANCE_RESET_ALL || method == INSTANCE_RESET_CHANGE_DIFFICULTY)
        {
            // notify the players to leave the instance so it can be reset
            for (auto& itr : m_mapRefManager)
                itr.getSource()->SendResetFailedNotify();
        }
        else
        {
            if (method == INSTANCE_RESET_GLOBAL)
                // set the homebind timer for players inside (1 minute)
                for (auto& itr : m_mapRefManager)
                    itr.getSource()->m_InstanceValid = false;

            // the unload timer is not started
            // instead the map will unload immediately after the players have left
            m_unloadWhenEmpty = true;
            m_resetAfterUnload = true;
        }
    }
    else
    {
        // unloaded at next update
        m_unloadTimer = MIN_UNLOAD_DELAY;
        m_resetAfterUnload = true;
    }

    return m_mapRefManager.isEmpty();
}

void InstanceMap::PermBindAllPlayers(Player* source)
{
    if (!IsDungeon() || IsLfr() || isChallenge())
        return;

    InstanceSave* save = sInstanceSaveMgr->GetInstanceSave(GetInstanceId());
    if (!save)
    {
        TC_LOG_ERROR("maps", "Cannot bind player (GUID: %u, Name: %s), because no instance save is available for instance map (Name: %s, Entry: %u, InstanceId: %u)!", source->GetGUIDLow(), source->GetName(), source->GetMap()->GetMapName(), source->GetMapId(), GetInstanceId());
        return;
    }

    save->SetPerm(true);
    save->SetExtended(false);

    if (MapDifficultyEntry const* mapDiff = sDB2Manager.GetMapDifficultyData(save->GetMapId(), save->GetDifficultyID()))
        save->SetResetTime(sWorld->getInstanceResetTime(mapDiff->GetRaidDuration()));

    Group* group = source->GetGroup();
    // group members outside the instance group don't get bound
    for (auto& itr : m_mapRefManager)
    {
        Player* player = itr.getSource();
        // players inside an instance cannot be bound to other instances
        // some players may already be permanently bound, in this case nothing happens
        InstancePlayerBind* bind = player->GetBoundInstance(save->GetMapId(), save->GetDifficultyID());
        if (!bind || !bind->perm)
        {
            player->BindToInstance(save, true);
            player->SendDirectMessage(WorldPackets::Instance::InstanceSaveCreated(false).Write());
            player->SendCalendarRaidLockout(save, true);
        }

        // if the leader is not in the instance the group will not get a perm bind
        if (group && group->GetLeaderGUID() == player->GetGUID())
            group->BindToInstance(save, true);
    }
}

std::string const& InstanceMap::GetScriptName() const
{
    return sObjectMgr->GetScriptName(i_script_id);
}

bool InstanceHasScript(WorldObject const* obj, char const* scriptName)
{
    if (InstanceMap* instance = obj->GetMap()->ToInstanceMap())
        return instance->GetScriptName() == scriptName;

    return false;
}

void InstanceMap::UnloadAll()
{
    ASSERT(!HavePlayers());

    if (m_resetAfterUnload == true)
        DeleteRespawnTimes();

    volatile uint32 _mspId = GetId();
    volatile uint32 _instanceId = GetInstanceId();

    Map::UnloadAll();
}

void InstanceMap::SendResetWarnings(uint32 timeLeft) const
{
    for (const auto& itr : m_mapRefManager)
        itr.getSource()->SendInstanceResetWarning(GetId(), itr.getSource()->GetDifficultyID(GetEntry()), timeLeft);
}

void InstanceMap::SendInstanceGroupSizeChanged() const
{
    for (const auto& itr : m_mapRefManager)
        itr.getSource()->SendDirectMessage(WorldPackets::Instance::InstanceGroupSizeChanged(GetPlayersCountExceptGMs()).Write());
}

void InstanceMap::SetResetSchedule(bool on)
{
    // only for normal instances
    // the reset time is only scheduled when there are no payers inside
    // it is assumed that the reset time will rarely (if ever) change while the reset is scheduled
    if (IsDungeon() && !HavePlayers() && !IsRaidOrHeroicDungeon())
    {
        if (InstanceSave* save = sInstanceSaveMgr->GetInstanceSave(GetInstanceId()))
            sInstanceSaveMgr->ScheduleReset(on, save->GetResetTime(), InstanceSaveManager::InstResetEvent(0, GetId(), Difficulty(GetSpawnMode()), GetInstanceId()));
        else
            TC_LOG_ERROR("maps", "InstanceMap::SetResetSchedule: cannot turn schedule %s, there is no save information for instance (map [id: %u, name: %s], instance id: %u, difficulty: %u)",
                on ? "on" : "off", GetId(), GetMapName(), GetInstanceId(), Difficulty(GetSpawnMode()));
    }
}

void InstanceMap::UpdatePhasing()
{
    int8 step = -1;
    if (uint32 instanceId = GetInstanceId())
        if (Scenario* progress = sScenarioMgr->GetScenario(instanceId))
            step = progress->GetCurrentStep();

    ApplyOnEveryPlayer([&, step](Player* player)
    {
        if (!player->CanContact())
            return;

        player->AddDelayedEvent(100, [player, step]() -> void
        {
            PhaseUpdateData phaseUdateData;
            phaseUdateData.AddConditionType(CONDITION_INSTANCE_INFO);

            if (step >= 0)
                phaseUdateData.AddScenarioUpdate(step);
            player->GetPhaseMgr().NotifyConditionChanged(phaseUdateData);
        });
    });
}

MapDifficultyEntry const* Map::GetMapDifficulty() const
{
    return sDB2Manager.GetMapDifficultyData(GetId(), GetDifficultyID());
}

uint32 Map::GetDifficultyLootItemContext(bool isQuest, bool maxLevel, bool isBoss) const
{
    if (isBoss || IsRaid())
    {
        if (MapDifficultyEntry const* mapDifficulty = sDB2Manager.GetMapDifficultyData(GetId(), i_lootDifficulty))
            if (mapDifficulty->ItemContext)
            {
                if (mapDifficulty->ItemContext == 17) // option for non max level player
                {
                    if (!maxLevel)
                        return mapDifficulty->ItemContext;
                }
                else
                    return mapDifficulty->ItemContext;
            }

        if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_lootDifficulty))
            return difficulty->ItemContext;
    }

    if (!isQuest && GetEntry()->ExpansionID == EXPANSION_LEGION) // For legion map we use default index 21 for auto scaling item
        return 21;

    return 0;
}

uint16 Map::GetMapMaxPlayers() const
{
    if (i_mapEntry)
        return i_mapEntry->MaxPlayers;

    return 0;
}

bool Map::Instanceable() const
{
    return i_mapEntry && i_mapEntry->Instanceable();
}

bool Map::IsDungeon() const
{
    return i_mapEntry && i_mapEntry->IsDungeon();
}

bool Map::IsDungeonOrRaid() const
{
    return i_mapEntry && i_mapEntry->Is5pplDungeonOrRaid() && !i_mapEntry->IsContinent();
}

bool Map::IsNonRaidDungeon() const
{
    return i_mapEntry && i_mapEntry->IsNonRaidDungeon();
}

bool Map::IsRaid() const
{
    return i_mapEntry && i_mapEntry->IsRaid();
}

bool Map::IsScenario() const
{
    return i_mapEntry && i_mapEntry->IsScenario();
}

bool Map::IsHeroic() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_difficulty))
        return difficulty->Flags & (DIFFICULTY_FLAG_HEROIC | DIFFICULTY_FLAG_DISPLAY_HEROIC);

    return false;
}

bool Map::IsBattleground() const
{
    return i_mapEntry && i_mapEntry->IsBattleground();
}

bool Map::IsBattleArena() const
{
    return i_mapEntry && i_mapEntry->IsBattleArena();
}

bool Map::IsBattlegroundOrArena() const
{
    return i_mapEntry && i_mapEntry->IsBattlegroundOrArena();
}

bool Map::IsGarrison() const
{
    return i_mapEntry && i_mapEntry->IsGarrison();
}

bool Map::IsContinent() const
{
    return i_mapEntry && i_mapEntry->IsContinent();
}

bool Map::IsNeedRecalc() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_difficulty))
        return difficulty->MinPlayers != difficulty->MaxPlayers;

    return true;
}

bool Map::IsCanScale() const
{
    switch (i_difficulty)
    {
        case DIFFICULTY_WORLD_PVP_SCENARIO:
            return GetId() == 1191;
        case DIFFICULTY_NORMAL:
        case DIFFICULTY_HC_SCENARIO:
        case DIFFICULTY_N_SCENARIO:
        case DIFFICULTY_EVENT_DUNGEON:
        case DIFFICULTY_EVENT_SCENARIO:
        case DIFFICULTY_PVEVP_SCENARIO:
        case DIFFICULTY_EVENT_SCENARIO_6:
        case DIFFICULTY_WORLD_PVP_SCENARIO_2:
            return true;
        default:
            break;
    }

    return false;
}

uint32 Map::GetMaxPlayer() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_difficulty))
        return difficulty->MaxPlayers;

    return 10;
}


uint32 Map::GetMinPlayer() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_difficulty))
        return difficulty->MinPlayers;

    return 1;
}

bool Map::GetEntrancePos(int32& mapid, float& x, float& y)
{
    if (!i_mapEntry)
        return false;
    return i_mapEntry->GetEntrancePos(mapid, x, y);
}

uint32 InstanceMap::GetMaxPlayers() const
{
    if (MapDifficultyEntry const* mapDiff = GetMapDifficulty())
    {
        if (mapDiff->MaxPlayers/* || IsRegularDifficulty()*/)    // Normal case (expect that regular difficulty always have correct maxplayers)
            return mapDiff->MaxPlayers;
            // DBC have 0 maxplayers for heroic instances with expansion < 2
        // The heroic entry exists, so we don't have to check anything, simply return normal max players
        MapDifficultyEntry const* normalDiff = sDB2Manager.GetMapDifficultyData(GetId(), DIFFICULTY_NORMAL);
        return normalDiff ? normalDiff->MaxPlayers : 0;
    }
        // I'd rather ASSERT(false);
    return 0;
}

uint32 InstanceMap::GetMaxResetDelay() const
{
    MapDifficultyEntry const* mapDiff = GetMapDifficulty();
    return mapDiff ? mapDiff->GetRaidDuration() : 0;
}

const WorldLocation* InstanceMap::GetClosestGraveYard(float x, float y, float z)
{
    WorldLocation const* location = nullptr;

    if (i_data) // For use in instance script
    {
        location = i_data->GetClosestGraveYard(x, y, z);
        if (location)
            return location;
    }

    float dist = 10000.0f;
    bool found = false;

    if(std::vector<WorldLocation> const* graveYard = sObjectMgr->GetInstanceGraveYard(GetId()))
    {
        for (auto& data : *graveYard)
        {
            float dist2 = (data.GetPositionX() - x)*(data.GetPositionX() - x) + (data.GetPositionY() - y)*(data.GetPositionY() - y) + (data.GetPositionZ() - z)*(data.GetPositionZ() - z);
            if (found)
            {
                if (dist2 < dist)
                {
                    dist = dist2;
                    location = &data;
                }
            }
            else
            {
                found = true;
                dist = dist2;
                location = &data;
            }
        }
    }
    return location;
}
/* ******* Zone Instance Maps ******* */

ZoneMap::ZoneMap(uint32 id, time_t expiry, uint32 zoneId, Map* _parent, Difficulty difficulty) : Map(id, expiry, zoneId, difficulty, _parent)
{
    ZoneMap::InitVisibilityDistance();

    if(float _distMap = GetVisibleDistance(TYPE_VISIBLE_MAP, id))
        m_VisibleDistance = _distMap;
}

ZoneMap::~ZoneMap()
{ }

void ZoneMap::InitVisibilityDistance()
{
    m_VisibleDistance = World::GetMaxVisibleDistanceOnContinents();
    m_VisibilityNotifyPeriod = World::GetVisibilityNotifyPeriodOnContinents();
}

bool ZoneMap::CanEnter(Player* player)
{
    return Map::CanEnter(player);
}

bool ZoneMap::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    player->AddDelayedEvent(10, [player]() -> void
    {
        if (player)
            player->OnEnterMap(); // UpdatePhase
    });

    // player->m_InstanceValid = true;
    return Map::AddPlayerToMap(player, initPlayer);
}

void ZoneMap::RemovePlayerFromMap(Player* player, bool remove)
{
    Map::RemovePlayerFromMap(player, remove);
}

uint32 VoldruneFlamebringer::ActiveQuest(Player const& player)
{
    uint32 const quest = player.GetTeam() == ALLIANCE ? 12255 : 12259;
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE ? quest : 0;
}

bool VoldruneFlamebringer::CanUnchain(Player* player, Creature const* source)
{
    return player && source && player->IsAlive() && !player->GetVehicle() && source->IsAlive() &&
        source->GetMapId() == MapId && source->GetEntry() == Source && source->GetDBTableGUIDLow() == SourceSpawn &&
        ActiveQuest(*player) && player->GetNPCIfCanInteractWith(source->GetGUID(), UNIT_NPC_FLAG_GOSSIP) == source &&
        player->IsWithinLOSInMap(source);
}

bool VoldruneFlamebringer::IsQuestRide(Unit const& ride)
{
    return ride.GetMapId() == MapId && ride.GetEntry() == Ride &&
        ride.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon;
}

bool VoldruneFlamebringer::CanBoard(Player const* player, Creature const* ride)
{
    if (!player || !ride || !IsQuestRide(*ride) || !player->IsAlive() || player->GetVehicle() ||
        !ride->IsAlive() || ride->IsDespawn() || !ride->IsInMap(player) || !ActiveQuest(*player))
        return false;

    auto scope = ride->GetQuestObjectScope().lock();
    return scope && !scope->Cancelled && scope->Owner == player->GetGUID() &&
        ride->IsWithinDistInMap(player, INTERACTION_DISTANCE) && ride->IsWithinLOSInMap(player);
}

bool ScorpidVenom::CanPlace(Player const* owner)
{
    if (!owner || !owner->IsInWorld() || !owner->IsAlive() || owner->GetMapId() != 1 || owner->GetZoneId() != 14 ||
        owner->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || !owner->HasItemCount(Item, 1, false))
        return false;

    std::list<Creature*> scorpids;
    owner->GetCreatureListWithEntryInGrid(scorpids, Scorpid, Range);
    return std::any_of(scorpids.begin(), scorpids.end(), [owner](Creature const* scorpid)
    {
        return scorpid->IsAlive() && owner->InSamePhase(scorpid) && owner->IsWithinLOSInMap(scorpid);
    });
}

bool WestfallStew::IsActive(Player const* owner)
{
    return owner && owner->IsAlive() && owner->IsInWorld() && owner->GetMapId() == 0 && owner->GetAreaId() == SentinelHill &&
        owner->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && owner->HasItemCount(Item, 1, false);
}

std::list<Creature*> WestfallStew::FindHungryResidents(WorldObject const& source, Player const& owner)
{
    std::list<Creature*> residents;
    for (uint32 entry : {42383u, 42384u, 42386u, 42391u, 42400u})
        source.GetCreatureListWithEntryInGridAppend(residents, entry, FeedingRange);
    residents.remove_if([&source, &owner](Creature const* resident)
    {
        return !resident->GetDBTableGUIDLow() || !resident->IsAlive() || resident->IsDespawn() || resident->isInCombat() ||
            resident->GetAreaId() != SentinelHill || resident->HasAura(FullBelly) || resident->IsHostileTo(&owner) ||
            !source.InSamePhase(resident) || !source.IsWithinLOSInMap(resident);
    });
    residents.sort([&source](Creature const* left, Creature const* right)
    {
        return source.GetExactDistSq(left) < source.GetExactDistSq(right);
    });
    return residents;
}

bool CrushcogAssault::CanPlaceMarker(Player const* player, Position const& destination)
{
    CreatureData const* arena = sObjectMgr->GetCreatureData(RazloSpawn);
    return player && player->IsAlive() && player->IsInWorld() && player->GetMapId() == 0 &&
        player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(OrbitalDevice, 1, false) &&
        arena && arena->id == Razlo && arena->mapid == 0 && destination.IsPositionValid() &&
        player->IsWithinDist3d(arena->posX, arena->posY, arena->posZ, 65.0f) &&
        destination.IsInDist(arena->posX, arena->posY, arena->posZ, 45.0f);
}

bool WestfallVision::CanStart(Player* player)
{
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->GetMapId() != Map ||
        player->GetVehicle() || player->isInFlight() || player->HasAura(Ride) ||
        player->FindQuestSlot(Quest) >= MAX_QUEST_LOG_SIZE || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
        !player->HasItemCount(Incense, 1, false))
        return false;

    for (ObjectGuid const& guid : *player->GetSummonList(Camera))
        if (Creature* camera = player->GetMap()->GetCreature(guid); camera && !camera->IsDespawn() && !camera->IsQuestObjectExpired())
            return false;
    return true;
}

bool KezanBankHeist::HasVaultContact(GameObject const& vault, Player const& player)
{
    if (!vault.IsWithinDistInMap(&player, vault.GetInteractionDistance()))
        return false;

    Position const contact = vault.GetHitSpherePointFor(player.GetPosition());
    // The clickable center is inside the solid vault model. Keep the bank's
    // walls and the other vaults in the query.
    DynamicTreeCallback ray;
    ray.filter = [&vault](GameObject const* obstacle) { return obstacle != &vault; };
    return vault.GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
        contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ() + 2.0f, player.GetPhases(),
        VMAP::ModelIgnoreFlags::Nothing, &ray, &player);
}

bool KezanBankHeist::CanStartAt(GameObject const* vault, Player const* player)
{
    if (!vault || !player || !player->IsInWorld() || vault->GetEntry() != Vault ||
        vault->GetMapId() != MapId || vault->GetAreaId() != BankArea || player->GetMap() != vault->GetMap() ||
        vault->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || vault->GetGOInfo()->spellCaster.spell != Interact ||
        !vault->isSpawned() || vault->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
        !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->GetVehicle() ||
        player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || player->HasItemCount(Riches, 1, true) ||
        !player->InSamePhase(vault) || !HasVaultContact(*vault, *player))
        return false;

    switch (vault->GetDBTableGUIDLow())
    {
        case 63242: case 63243: case 63244: case 63245: case 63246: case 63247:
            return true;
        default:
            return false;
    }
}

TempSummon* Map::SummonCreature(uint32 entry, Position const& pos, SummonPropertiesEntry const* properties /*= NULL*/, uint32 duration /*= 0*/, Unit* summoner /*= NULL*/, ObjectGuid targetGuid /*= 0*/, uint32 spellId /*= 0*/, int32 vehId /*= 0*/, ObjectGuid viewerGuid /*= 0*/, GuidUnorderedSet* viewersList /*= NULL*/)
{
    Player* footbombOwner = nullptr;
    uint32 footbombQuest = 0;
    if (entry == KezanFootbomb::Buccaneer && spellId == KezanFootbomb::SummonBuccaneer)
    {
        footbombOwner = summoner ? summoner->ToPlayer() : nullptr;
        auto* source = GetCreature(targetGuid);
        if (!properties || properties->ID != KezanFootbomb::BuccaneerProperties ||
            !KezanFootbomb::CanLaunchRoughness(footbombOwner, source) || source->GetExactDist(&pos) > 1.0f)
            return nullptr;

        for (auto const& guid : *footbombOwner->GetSummonList(entry))
            if (KezanFootbomb::IsRoughnessBuccaneer(GetCreature(guid)))
                return nullptr;
        footbombQuest = KezanFootbomb::Roughness;
    }
    else if (entry == KezanFootbomb::GoalBuccaneer && spellId == KezanFootbomb::SummonGoalBuccaneer)
    {
        using namespace KezanFootbomb;
        footbombOwner = summoner ? summoner->ToPlayer() : nullptr;
        auto* source = GetCreature(targetGuid);
        if (!properties || properties->ID != GoalBuccaneerProperties ||
            !CanUseLauncher(footbombOwner, source) || source->GetExactDist(&pos) > 1.0f)
            return nullptr;

        footbombQuest = GetGoalQuest(*footbombOwner);
        if (!footbombQuest)
            return nullptr;

        for (auto const& guid : *footbombOwner->GetSummonList(entry))
            if (IsGoalBuccaneer(GetCreature(guid)))
                return nullptr;
    }

    Player* bankOwner = nullptr;
    if (entry == KezanBankHeist::Controller && spellId == KezanBankHeist::Summon)
    {
        bankOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != KezanBankHeist::Properties ||
            !KezanBankHeist::CanStartAt(GetGameObject(targetGuid), bankOwner) || bankOwner->GetExactDist(&pos) > 3.0f)
            return nullptr;

        for (auto const& guid : *bankOwner->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return nullptr;

        viewerGuid = bankOwner->GetGUID();
        duration = 180000;
    }

    Player* insuranceOwner = nullptr;
    if (GetId() == KezanInsurance::Map && KezanInsurance::IsSceneActor(entry, spellId))
    {
        insuranceOwner = summoner ? summoner->ToPlayer() : nullptr;
        auto* source = GetGameObject(targetGuid);
        if (!insuranceOwner || !insuranceOwner->IsInWorld() || insuranceOwner->GetMap() != this || !insuranceOwner->IsAlive() ||
            insuranceOwner->HasPendingTeleport() || insuranceOwner->GetQuestStatus(KezanInsurance::Quest) != QUEST_STATUS_INCOMPLETE ||
            !source || source->GetZoneId() != KezanInsurance::Zone || !source->isSpawned() || !insuranceOwner->InSamePhase(source) ||
            !source->IsWithinDistInMap(insuranceOwner, source->GetInteractionDistance()) ||
            !properties || properties->ID != KezanInsurance::Properties || source->GetExactDist(&pos) > 3.0f)
            return nullptr;

        if (entry == KezanInsurance::Gasbot)
        {
            if (source->GetEntry() != KezanInsurance::Panel || source->GetDBTableGUIDLow() != KezanInsurance::PanelSpawn ||
                !KezanInsurance::Prepared(*insuranceOwner) || KezanInsurance::HasGasbotReceipt(*insuranceOwner))
                return nullptr;
        }
        else
        {
            auto const match = std::find_if(KezanInsurance::Appliances.begin(), KezanInsurance::Appliances.end(),
                [entry, source](auto const& appliance) { return appliance.Actor == entry && appliance.Entry == source->GetEntry() &&
                    appliance.Spawn == source->GetDBTableGUIDLow(); });
            if (match == KezanInsurance::Appliances.end() || insuranceOwner->GetQuestObjectiveData(KezanInsurance::Quest, match->Entry) != 1)
                return nullptr;
        }

        for (auto const& guid : *insuranceOwner->GetSummonList(entry))
            if (Creature const* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired())
                return nullptr;

        viewerGuid = insuranceOwner->GetGUID();
    }

    Player* tanaanOwner = nullptr;
    uint32 tanaanQuest = 0;
    if (entry == TanaanFelDefenseCannon::Cannon && spellId == TanaanFelDefenseCannon::SummonSpell)
    {
        using namespace TanaanFelDefenseCannon;
        tanaanOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (GetId() != MapId || !properties || properties->ID != CannonProperties || !tanaanOwner ||
            !tanaanOwner->IsInWorld() || tanaanOwner->GetMap() != this || !tanaanOwner->IsAlive() ||
            !tanaanOwner->CanContact() || tanaanOwner->IsSpectator() || tanaanOwner->HasPendingTeleport() ||
            pos.GetExactDist(Gate) > 1.0f || !NeedsCannon(*tanaanOwner) || FindCannon(*tanaanOwner))
            return nullptr;
        tanaanQuest = QuestFor(*tanaanOwner);
    }
    if (auto const* route = TanaanAssaultBase::ForEscortSpell(spellId); route && entry == route->Escort)
    {
        tanaanOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (GetId() != TanaanAssaultBase::MapId || !properties || properties->ID != TanaanAssaultBase::EscortProperties ||
            !tanaanOwner || tanaanOwner->GetMap() != this || pos.GetExactDist(route->Start) > 1.0f ||
            !TanaanAssaultBase::CanSummonEscort(tanaanOwner, *route))
            return nullptr;
        tanaanQuest = route->Quest;
    }
    if (tanaanOwner)
        viewerGuid = tanaanOwner->GetGUID();

    Player* grappleOwner = nullptr;
    uint32 grappleQuest = 0;
    if (entry == DraenorShipwright::GrappleActor && spellId == DraenorShipwright::GrappleLaunch)
    {
        grappleOwner = summoner ? summoner->ToPlayer() : nullptr;
        auto* grapple = targetGuid.IsGameObject() ? GetGameObject(targetGuid) : nullptr;
        if (!properties || properties->ID != 64 || !grappleOwner || !grapple ||
            !DraenorShipwright::CanUseGrapple(*grappleOwner, *grapple))
            return nullptr;
        grappleQuest = DraenorShipwright::ActiveGrappleQuest(*grappleOwner);
        viewerGuid = grappleOwner->GetGUID();
    }

    Player* torrentRider = nullptr;
    uint32 torrentQuest = 0;
    if ((entry == VashjirTorrent::Possessed || entry == VashjirTorrent::Vengeful) && spellId == VashjirTorrent::Summon)
    {
        torrentRider = summoner ? summoner->ToPlayer() : nullptr;
        auto* source = GetCreature(targetGuid);
        if (!torrentRider || GetId() != VashjirTorrent::MapId || !properties || properties->ID != VashjirTorrent::Properties ||
            !source || !source->IsWithinDist3d(&pos, 5.f))
            return nullptr;
        if (entry == VashjirTorrent::Vengeful && VashjirTorrent::CanContinue(source, *torrentRider))
            torrentQuest = VashjirTorrent::Hallazeal;
        else if (VashjirTorrent::CanBind(source, *torrentRider))
        {
            torrentQuest = VashjirTorrent::QuestFor(source, *torrentRider);
            if ((entry == VashjirTorrent::Vengeful) != (torrentQuest == VashjirTorrent::Hallazeal))
                return nullptr;
        }
        else
            return nullptr;
        for (auto const& guid : *torrentRider->GetSummonList(entry))
            if (auto* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn())
                return nullptr;
        viewerGuid = torrentRider->GetGUID();
    }

    Player* nespirahListener = nullptr;
    uint32 nespirahQuest = 0;
    if (entry == NespirahContact::Voice && spellId == NespirahContact::SummonVoice)
    {
        nespirahListener = summoner ? summoner->ToPlayer() : nullptr;
        if (!nespirahListener || GetId() != 0 || !nespirahListener->IsAlive() || !properties || properties->ID != 492 ||
            !nespirahListener->IsWithinDist3d(&pos, 20.f))
            return nullptr;
        // The WMO area changes at standing height next to the original Duarn.
        // The actual chamber actor already defines the interaction boundary.
        ObjectGuid const duarnGuid = ObjectGuid::Create<HighGuid::Creature>(GetId(), NespirahContact::Duarn, NespirahContact::DuarnSpawn);
        Creature const* duarn = GetCreature(duarnGuid);
        if (!duarn || !duarn->IsAlive() || !duarn->IsWithinDistInMap(nespirahListener, NespirahContact::DialogueRange) ||
            !duarn->IsWithinLOSInMap(nespirahListener) || !duarn->IsWithinDist3d(&pos, 20.f))
            return nullptr;
        nespirahQuest = nespirahListener->GetTeam() == HORDE ? NespirahContact::HordeRitual : NespirahContact::AllianceRitual;
        if (nespirahListener->GetQuestStatus(nespirahQuest) != QUEST_STATUS_INCOMPLETE ||
            nespirahListener->GetQuestObjectiveData(nespirahQuest, NespirahContact::Duarn))
            return nullptr;
        viewerGuid = nespirahListener->GetGUID();
    }

    Player* escapeOwner = nullptr;
    uint32 escapeQuest = 0;
    bool const losingGroundRide = entry == LosingGround::Seahorse && spellId == LosingGround::SummonSeahorse;
    bool const escapeDialogue = (entry == NespirahEscape::Voice && spellId == NespirahEscape::SummonVoice) ||
        (entry == NespirahEscape::Erunak && spellId == NespirahEscape::SummonErunak);
    bool const escapeRide = (entry == NespirahEscape::AllianceSeahorse && spellId == NespirahEscape::SummonAllianceSeahorse) ||
        (entry == NespirahEscape::HordeSeahorse && spellId == NespirahEscape::SummonHordeSeahorse);
    if (losingGroundRide)
    {
        escapeOwner = summoner ? summoner->ToPlayer() : nullptr;
        ObjectGuid const departure = ObjectGuid::Create<HighGuid::Creature>(0, LosingGround::Departure, LosingGround::DepartureSpawn);
        if (!escapeOwner || escapeOwner->GetMap() != this || GetId() != 0 || !properties ||
            properties->ID != LosingGround::SummonProperties || targetGuid != departure || !escapeOwner->IsWithinDist3d(&pos, 10.f) ||
            !LosingGround::CanDepart(*escapeOwner, GetCreature(departure)))
            return nullptr;

        escapeQuest = LosingGround::QuestFor(*escapeOwner);
        for (auto const& guid : *escapeOwner->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return nullptr;
        viewerGuid = escapeOwner->GetGUID();
    }
    else if (escapeDialogue || escapeRide)
    {
        using namespace NespirahEscape;
        escapeOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!escapeOwner || !escapeOwner->IsAlive() || escapeOwner->GetMap() != this || GetId() != 0 || !properties ||
            properties->ID != (escapeRide ? SeahorseProperties : ConversationProperties) || !escapeOwner->IsWithinDist3d(&pos, 20.f))
            return nullptr;

        bool const horde = escapeOwner->GetTeam() == HORDE;
        escapeQuest = horde ? HordeQuest : AllianceQuest;
        if (!escapeOwner->IsActiveQuest(escapeQuest))
            return nullptr;
        bool const heard = escapeOwner->GetQuestObjectiveData(escapeQuest, NespirahContact::Duarn) != 0;
        ObjectGuid const sourceGuid = escapeRide ? ObjectGuid::Create<HighGuid::Creature>(0, Departure, DepartureSpawn) :
            ObjectGuid::Create<HighGuid::Creature>(0, NespirahContact::Duarn, NespirahContact::DuarnSpawn);
        Creature const* source = GetCreature(sourceGuid);
        if (heard != escapeRide || !source || !source->IsAlive() || !source->IsWithinLOSInMap(escapeOwner) ||
            !source->IsWithinDistInMap(escapeOwner, escapeRide ? INTERACTION_DISTANCE : NespirahContact::DialogueRange) ||
            (escapeRide && (targetGuid != sourceGuid || escapeOwner->GetVehicle() || entry != (horde ? HordeSeahorse : AllianceSeahorse))))
            return nullptr;

        for (auto const& guid : *escapeOwner->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return nullptr;
        viewerGuid = escapeOwner->GetGUID();
        if (escapeDialogue)
            duration = std::max(duration, 120000u);
    }

    Player* illusionBearer = nullptr;
    if (entry == CharmingDeception::Harrier && spellId == CharmingDeception::SummonHarrier)
    {
        illusionBearer = summoner ? summoner->ToPlayer() : nullptr;
        if (!CharmingDeception::CanAmbush(illusionBearer) || illusionBearer->GetMap() != this || !properties ||
            properties->ID != CharmingDeception::SummonProperties || targetGuid != illusionBearer->GetGUID())
            return nullptr;
        viewerGuid = illusionBearer->GetGUID();
    }

    Player* primalPlayer = nullptr;
    if ((spellId == PrimalFury::Alliance.SummonGuide && entry == PrimalFury::Alliance.Guide) ||
        (spellId == PrimalFury::Horde.SummonGuide && entry == PrimalFury::Horde.Guide))
    {
        primalPlayer = summoner ? summoner->ToPlayer() : nullptr;
        if (!primalPlayer || primalPlayer->GetMap() != this || !primalPlayer->IsAlive() ||
            PrimalFury::For(*primalPlayer).SummonGuide != spellId || !PrimalFury::CanStartFinale(*primalPlayer) ||
            !properties || properties->ID != PrimalFury::SummonProperties || PrimalFury::FindEscort(*primalPlayer))
            return nullptr;
        viewerGuid = primalPlayer->GetGUID();
    }

    Player* ritualOwner = nullptr;
    if (GetId() == TanaanEyeOfKilrogg::MapId)
    {
        using namespace TanaanEyeOfKilrogg;
        bool const vision = (spellId == SummonGuldan && entry == Guldan) || (spellId == SummonKilrogg && entry == Kilrogg);
        bool const returning = spellId == CallAriok && entry == Ariok;
        if (vision || returning)
        {
            ritualOwner = summoner ? summoner->ToPlayer() : nullptr;
            if (!ritualOwner || !ritualOwner->IsInWorld() || ritualOwner->GetMap() != this || !HasEye(*ritualOwner) ||
                !properties || properties->ID != (vision ? 3379u : 3054u) || HasActor(*ritualOwner, entry))
                return nullptr;
            if (vision && (!CanBegin(*ritualOwner) || !ritualOwner->HasAura(Visions)))
                return nullptr;
            if (returning && !ritualOwner->GetQuestObjectiveData(QuestId, Eye))
                return nullptr;
        }
    }

    Player* denRider = nullptr;
    if (spellId == DenOfWolves::SummonSpell && entry == DenOfWolves::FlyingRylak)
    {
        denRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!denRider || denRider->GetMap() != this || GetId() != DenOfWolves::WorldMap ||
            !DenOfWolves::NeedsRide(*denRider) || !DenOfWolves::HasDeparture(*denRider) || denRider->GetVehicle() ||
            !properties || properties->ID != DenOfWolves::SummonProperties)
            return nullptr;

        for (auto const& guid : *denRider->GetSummonList(entry))
            if (auto* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn())
                return nullptr;
        viewerGuid = denRider->GetGUID();
    }

    Player* felsoulRider = nullptr;
    uint32 felsoulQuest = 0;
    if (spellId == FelsoulHuntRide::Summon && entry == FelsoulHuntRide::Bat)
    {
        felsoulRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!felsoulRider || !felsoulRider->IsInWorld() || !felsoulRider->IsAlive() || felsoulRider->GetMap() != this ||
            GetId() != FelsoulHuntRide::Map || felsoulRider->GetAreaId() != FelsoulHuntRide::Area ||
            felsoulRider->GetVehicle() || felsoulRider->HasPendingTeleport() || !properties || properties->ID != FelsoulHuntRide::Properties)
            return nullptr;
        felsoulQuest = FelsoulHuntRide::GetQuest(*felsoulRider);
        if (!felsoulQuest)
            return nullptr;

        for (auto const& guid : *felsoulRider->GetSummonList(entry))
            if (Creature* bat = GetCreature(guid); bat && bat->IsAlive() && !bat->IsDespawn() && !bat->IsQuestObjectExpired() &&
                bat->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spellId)
                return nullptr;
        viewerGuid = felsoulRider->GetGUID();
    }

    constexpr uint32 outOfDarkness = 41967;
    Player* borosOwner = nullptr;
    if (spellId == 209845 && entry == 105875)
    {
        borosOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!borosOwner || !borosOwner->IsInWorld() || !borosOwner->IsAlive() || borosOwner->GetMap() != this ||
            GetId() != 1220 || borosOwner->GetAreaId() != 8143 || borosOwner->getClass() != CLASS_PRIEST ||
            borosOwner->isInFlight() || borosOwner->HasPendingTeleport() || !properties || properties->ID != 3807 ||
            borosOwner->GetQuestStatus(outOfDarkness) != QUEST_STATUS_INCOMPLETE ||
            !borosOwner->GetQuestObjectiveData(outOfDarkness, 105697) || !borosOwner->HasAura(210010, borosOwner->GetGUID()))
            return nullptr;

        for (ObjectGuid const& guid : *borosOwner->GetSummonList(entry))
            if (Creature* boros = GetCreature(guid); boros && boros->IsAlive() && !boros->IsDespawn() &&
                !boros->IsQuestObjectExpired() && boros->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spellId)
                return nullptr;

        // The native controller remains the source of Boros. Bind its accepted
        // attempt before publishing the actor and starting the original AI.
        viewerGuid = borosOwner->GetGUID();
    }

    Player* toastingRogue = nullptr;
    if (spellId == HonoringSuccess::Toast && entry == HonoringSuccess::Vanessa)
    {
        toastingRogue = summoner ? summoner->ToPlayer() : nullptr;
        if (!HonoringSuccess::IsInChamber(toastingRogue) || viewerGuid != toastingRogue->GetGUID())
            return nullptr;
    }

    Player* dreamwayOwner = nullptr;
    if (GetId() == DreamgroveJourney::Dreamway && (spellId == DreamgroveJourney::SummonEscortGuide ||
        (!spellId && !viewerGuid.IsEmpty() && DreamgroveJourney::IsNightmareActor(entry))))
    {
        using namespace DreamgroveJourney;
        dreamwayOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!dreamwayOwner || dreamwayOwner->getClass() != CLASS_DRUID || !dreamwayOwner->IsAlive() ||
            dreamwayOwner->HasPendingTeleport() || dreamwayOwner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
        if ((spellId == SummonEscortGuide && (entry != EscortGuide || !properties || properties->ID != 3476)) ||
            (!spellId && viewerGuid != dreamwayOwner->GetGUID()))
            return nullptr;
        viewerGuid = dreamwayOwner->GetGUID();
    }

    Player* ariokEscortOwner = nullptr;
    if (spellId == TanaanAriokEscort::Summon)
    {
        using namespace TanaanAriokEscort;
        ariokEscortOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!ariokEscortOwner || GetId() != MapId || entry != Companion || !properties || properties->ID != Properties ||
            !CanAct(*ariokEscortOwner) || !NeedsCompanion(*ariokEscortOwner) || !ariokEscortOwner->HasAura(Controller) ||
            ariokEscortOwner->GetExactDist(pos) > 15.0f)
            return nullptr;

        for (auto const& guid : *ariokEscortOwner->GetSummonList(Companion))
            if (Creature* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsCompanion(*actor->ToTempSummon(), *ariokEscortOwner))
                return nullptr;
        viewerGuid = ariokEscortOwner->GetGUID();
    }

    Player* tankEscortOwner = nullptr;
    if (spellId == TanaanTankEscort::Summon)
    {
        using namespace TanaanTankEscort;
        tankEscortOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!tankEscortOwner || GetId() != MapId || entry != NativeSummon || !properties || properties->ID != SummonProperties ||
            !NeedsEscort(*tankEscortOwner) || !tankEscortOwner->HasAura(Controller) || tankEscortOwner->HasPendingTeleport() ||
            tankEscortOwner->IsFlying() || tankEscortOwner->GetVehicle() || tankEscortOwner->GetExactDist(pos) > 15.0f)
            return nullptr;

        for (auto const& guid : *tankEscortOwner->GetSummonList(Thaelin))
            if (Creature* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsEscort(*actor->ToTempSummon(), *tankEscortOwner))
                return nullptr;
        viewerGuid = tankEscortOwner->GetGUID();
    }

    Player* khadgarOwner = nullptr;
    if (spellId == TanaanKhadgarEscort::Summon)
    {
        using namespace TanaanKhadgarEscort;
        khadgarOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!khadgarOwner || GetId() != TanaanKhadgarEscort::MapId || entry != Khadgar || !properties ||
            properties->ID != TanaanKhadgarEscort::SummonProperties || !NeedsEscort(*khadgarOwner) ||
            (khadgarOwner->GetAreaId() != TrainingGrounds && khadgarOwner->GetAreaId() != TarThogBridge) ||
            khadgarOwner->GetVehicle() || khadgarOwner->IsFlying() || khadgarOwner->GetExactDist(FirstWaypoint) > 65.0f ||
            pos.GetExactDist(&FirstWaypoint) > 65.0f)
            return nullptr;

        for (auto const& guid : *khadgarOwner->GetSummonList(Khadgar))
            if (Creature* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsEscort(*actor->ToTempSummon(), *khadgarOwner))
                return nullptr;
        viewerGuid = khadgarOwner->GetGUID();
    }

    Player* yrelOwner = nullptr;
    if (spellId == UmbralHallsYrel::Summon)
    {
        using namespace UmbralHallsYrel;
        yrelOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!yrelOwner || GetId() != MapId || entry != Companion || !properties || properties->ID != Properties ||
            !NeedsEscort(*yrelOwner) || !IsAtStart(*yrelOwner) || !yrelOwner->HasAura(Controller) || yrelOwner->GetExactDist(pos) > 10.0f)
            return nullptr;
        for (auto const& guid : *yrelOwner->GetSummonList(Companion))
            if (Creature* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->ToTempSummon() && IsCompanion(*actor->ToTempSummon(), *yrelOwner))
                return nullptr;
        viewerGuid = yrelOwner->GetGUID();
    }

    Player* embaariYrelOwner = nullptr;
    if (spellId == EmbaariYrel::SummonSpell)
    {
        using namespace EmbaariYrel;
        embaariYrelOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!embaariYrelOwner || entry != Companion || !properties || properties->ID != Properties ||
            embaariYrelOwner->GetMap() != this || !NeedsCompanion(*embaariYrelOwner) ||
            embaariYrelOwner->GetExactDist(pos) > 10.0f || FindCompanion(*embaariYrelOwner))
            return nullptr;
        viewerGuid = embaariYrelOwner->GetGUID();
    }

    Player* caravanOwner = nullptr;
    if (auto const* caravanActor = CircleTheWagon::PublishedActor(spellId))
    {
        using namespace CircleTheWagon;
        caravanOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!caravanOwner || entry != caravanActor->Entry || !properties || properties->ID != caravanActor->Properties ||
            caravanOwner->GetMap() != this || GetId() != MapId || !caravanOwner->IsAlive() ||
            caravanOwner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || FindActor(*caravanOwner, *caravanActor))
            return nullptr;
        if (caravanActor->Properties == 3133)
        {
            TempSummon* maraad = FindActor(*caravanOwner, Maraad);
            if (!maraad || !maraad->IsWithinDistInMap(caravanOwner, 80.0f) || maraad->GetExactDist(pos) > 90.0f)
                return nullptr;
        }
        else if (!CanBegin(*caravanOwner) || pos.GetExactDist(WagonPosition) > 60.0f)
            return nullptr;
        viewerGuid = caravanOwner->GetGUID();
    }

    Player* rampartsOwner = nullptr;
    if (spellId == 161725 || spellId == 161726 || spellId == 161728)
    {
        using namespace InvisibleRamparts;
        auto const* pylon = FindPylon(entry);
        rampartsOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!pylon || spellId != pylon->SummonSpell || !properties || properties->ID != Properties ||
            !rampartsOwner || rampartsOwner->GetMap() != this || !HasActiveQuest(*rampartsOwner) ||
            rampartsOwner->GetExactDist(FieldCenter) > 115.0f || pos.GetExactDist(FieldCenter) > 60.0f ||
            !NeedsPylon(*rampartsOwner, *pylon))
            return nullptr;
        viewerGuid = rampartsOwner->GetGUID();
    }

    Player* ranchOwner = nullptr;
    uint32 ranchQuest = 0;
    if (GetId() == SunsongRanch::MapId && !viewerGuid.IsEmpty() && properties && properties->ID == SunsongRanch::SummonProperties)
    {
        SunsongRanch::Stage stage = SunsongRanch::FindStage(entry);
        if (stage != SunsongRanch::NoCrop && SunsongRanch::Crops[stage].Summon == spellId &&
            SunsongRanch::PlotIndex(pos) < SunsongRanch::Plots.size())
        {
            ranchOwner = summoner ? summoner->ToPlayer() : nullptr;
            if (!ranchOwner || ranchOwner->GetGUID() != viewerGuid || !SunsongRanch::AtRanch(*ranchOwner))
                return nullptr;
            ranchQuest = SunsongRanch::ActiveQuest(*ranchOwner);
            if (!SunsongRanch::CanPublish(stage, ranchQuest))
                return nullptr;
        }
        else if (SunsongRanch::ScallionStage scallion = SunsongRanch::FindScallionStage(entry);
            scallion < SunsongRanch::NoScallionBed && SunsongRanch::ScallionCrops[scallion].Summon == spellId &&
            SunsongRanch::PlotIndex(pos) < SunsongRanch::Plots.size())
        {
            using namespace SunsongRanch;
            std::size_t const plot = PlotIndex(pos);
            ranchOwner = summoner ? summoner->ToPlayer() : nullptr;
            if (!ranchOwner || ranchOwner->GetGUID() != viewerGuid || !HasScallionBed(*ranchOwner, plot) || ScallionBedStage(*ranchOwner, plot) != scallion)
                return nullptr;
            if (plot == GinaBed)
                ranchQuest = GinasVote;
            else if (QuestStatus status = ranchOwner->GetQuestStatus(WhyNotScallions); status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
                ranchQuest = WhyNotScallions;
        }
    }

    Player* uprisingOwner = nullptr;
    if (spellId == OtaWenUprising::Signal)
    {
        using namespace OtaWenUprising;
        uprisingOwner = summoner ? summoner->ToPlayer() : nullptr;
        Creature const* ota = GetCreature(targetGuid);
        if (!uprisingOwner || !ota || !CanSpeak(*uprisingOwner, *ota) || !uprisingOwner->HasAura(Reveal) ||
            (entry != Rebel && entry != Defender) || !properties || properties->ID != SummonProperties)
            return nullptr;
    }

    Player* mirrorUser = nullptr;
    if (spellId == HillsbradBansheeCapture::SummonSpell)
    {
        using namespace HillsbradBansheeCapture;
        mirrorUser = summoner ? summoner->ToPlayer() : nullptr;
        Creature const* agent = GetCreature(targetGuid);
        CreatureTemplate const* carrier = sObjectMgr->GetCreatureTemplate(entry);
        if (entry != Banshee || !properties || properties->ID != SummonProperties ||
            !IsCaptureTarget(mirrorUser, agent) || agent->GetVehicle() || !carrier || carrier->VehicleId != CarrierVehicle)
            return nullptr;
    }

    Player* funeralOwner = nullptr;
    for (HonoringDead::Rite const& rite : HonoringDead::Rites)
        if (spellId == rite.SummonSpell)
        {
            funeralOwner = summoner ? summoner->ToPlayer() : nullptr;
            if (entry != rite.Spirit || !properties || properties->ID != 64 ||
                !HonoringDead::NeedsRite(funeralOwner, GetCreature(targetGuid), rite))
                return nullptr;
            break;
        }

    Player* extractionOwner = nullptr;
    if (GetId() == 0 && (entry == AgamandExtraction::Spirit || entry == AgamandExtraction::Shadow) &&
        sObjectMgr->GetScriptId(entry == AgamandExtraction::Spirit ? "npc_agamand_extraction_spirit" : "npc_agamand_extraction_shadow"))
    {
        using namespace AgamandExtraction;
        auto* source = summoner ? summoner->ToCreature() : nullptr;
        if (!source || source->GetMap() != this || spellId)
            return nullptr;

        if (entry == Spirit && source->GetEntry() == Malia && source->GetDBTableGUIDLow() == MaliaSpawn && source->IsAIEnabled)
            extractionOwner = ObjectAccessor::GetPlayer(*source, source->AI()->GetGUID(QuestId));
        else if (entry == Shadow && source->GetEntry() == Spirit)
            extractionOwner = AgamandExtraction::GetOwner(*source);
        if (!extractionOwner || !NeedsExtraction(*extractionOwner))
            return nullptr;
    }

    Player* lasherOwner = nullptr;
    if (GetId() == SomeLikeItHot::MapId && spellId == SomeLikeItHot::SummonLasher && entry == SomeLikeItHot::Lasher)
    {
        using namespace SomeLikeItHot;
        auto* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (owner && owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
        {
            if (!owner->IsAlive() || !properties || properties->ID != LasherProperties)
                return nullptr;
            for (auto const& guid : *owner->GetSummonList(Lasher))
                if (auto* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn() &&
                    existing->HasQuestObjectScope() && !existing->IsQuestObjectExpired())
                    return nullptr;
            lasherOwner = owner;
        }
    }

    Player* wardenOwner = nullptr;
    if (spellId == WardensWatching::SummonWarden)
    {
        using namespace WardensWatching;
        wardenOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (GetId() != MapId || entry != WardenEntry || !properties || properties->ID != WardenProperties ||
            !wardenOwner || !wardenOwner->IsAlive() || wardenOwner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
        for (auto const& guid : *wardenOwner->GetSummonList(WardenEntry))
            if (auto* existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn() &&
                existing->HasQuestObjectScope() && !existing->IsQuestObjectExpired())
                return nullptr;
    }

    Player* fableRider = nullptr;
    if (spellId == WolfKodoFable::SummonWolf)
    {
        using namespace WolfKodoFable;
        fableRider = summoner ? summoner->ToPlayer() : nullptr;
        if (entry != Wolf || !properties || properties->ID != WolfProperties || GetId() != MapId ||
            !fableRider || !fableRider->IsAlive() || fableRider->GetVehicle() || fableRider->isInFlight() ||
            fableRider->GetQuestStatus(WolfKodoFable::Quest) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        Creature* guide = fableRider->FindNearestCreature(Guide, INTERACTION_DISTANCE);
        if (!guide || !fableRider->IsWithinLOSInMap(guide))
            return nullptr;

        for (ObjectGuid const& guid : *fableRider->GetSummonList(Wolf))
            if (Creature const* wolf = GetCreature(guid); wolf && wolf->IsAlive() && !wolf->IsDespawn() &&
                wolf->HasQuestObjectScope() && !wolf->IsQuestObjectExpired())
                return nullptr;
    }

    Player* whelpOwner = nullptr;
    if (spellId == FollowingTheYoungHome::SummonWhelp && entry == FollowingTheYoungHome::Whelp)
    {
        using namespace FollowingTheYoungHome;
        whelpOwner = summoner ? summoner->ToPlayer() : nullptr;
        auto* egg = GetGameObject(targetGuid);
        if (!properties || properties->ID != WhelpProperties || !CanOpen(whelpOwner, egg) || egg->GetExactDist(pos) > 3.0f)
            return nullptr;

        uint32 count = 0;
        for (auto const& guid : *whelpOwner->GetSummonList(Whelp))
            if (auto* hatchling = GetCreature(guid); hatchling && hatchling->IsAlive() &&
                hatchling->HasQuestObjectScope() && !hatchling->IsQuestObjectExpired() && !hatchling->IsDespawn() &&
                hatchling->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonWhelp)
                ++count;
        if (count >= WhelpsPerAttempt)
            return nullptr;
        viewerGuid = whelpOwner->GetGUID();
    }

    Player* surrenderOwner = nullptr;
    if (spellId == SurrenderOrElse::SummonAce || spellId == SurrenderOrElse::SummonHatchlings)
    {
        using namespace SurrenderOrElse;
        bool const summoningAce = spellId == SummonAce;
        surrenderOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!surrenderOwner || GetId() != MapId || surrenderOwner->GetQuestStatus(SurrenderOrElse::Quest) != QUEST_STATUS_INCOMPLETE ||
            !surrenderOwner->IsAlive() || surrenderOwner->IsMounted() || surrenderOwner->GetVehicle() ||
            entry != (summoningAce ? Ace : Hatchling) || !properties ||
            properties->ID != (summoningAce ? AceProperties : HatchlingProperties))
            return nullptr;

        auto countOwned = [this, surrenderOwner](uint32 actorEntry, uint32 summonSpell)
        {
            uint32 count = 0;
            for (ObjectGuid const& guid : *surrenderOwner->GetSummonList(actorEntry))
                if (auto const* actor = GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                    actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() &&
                    actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == summonSpell)
                    ++count;
            return count;
        };
        if ((summoningAce && countOwned(Ace, SummonAce)) ||
            (!summoningAce && (!countOwned(Ace, SummonAce) || countOwned(Hatchling, SummonHatchlings) >= HatchlingCount)))
            return nullptr;

        if (summoningAce)
        {
            // A retry without Ace must not reuse hatchlings still following the old summon.
            GuidList const oldHatchlings = *surrenderOwner->GetSummonList(Hatchling);
            for (ObjectGuid const& guid : oldHatchlings)
                if (auto* actor = GetCreature(guid); actor && actor->ToTempSummon() && actor->HasQuestObjectScope() &&
                    actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonHatchlings &&
                    actor->ToTempSummon()->GetSummonerGUID() == surrenderOwner->GetGUID())
                    actor->ToTempSummon()->UnSummon();
        }
        duration = EscortLifetime;
    }
    Player* visionRider = nullptr;
    if (entry == WestfallVision::Camera && spellId == WestfallVision::Summon)
    {
        visionRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != WestfallVision::Properties || !WestfallVision::CanStart(visionRider))
            return nullptr;
    }

    Player* rescueRider = nullptr;
    if (entry == PlaguewoodRescue::Camera && spellId == PlaguewoodRescue::SummonCamera)
    {
        rescueRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != PlaguewoodRescue::CameraProperties || !PlaguewoodRescue::CanEnter(rescueRider))
            return nullptr;
        for (ObjectGuid const& guid : *rescueRider->GetSummonList(entry))
            if (Creature const* camera = GetCreature(guid); camera && !camera->IsDespawn() && !camera->IsQuestObjectExpired())
                return nullptr;
        duration = PlaguewoodRescue::Lifetime;
    }

    Player* northpassRider = nullptr;
    if (spellId == PlaguelandsCaravan::Summon)
    {
        using namespace PlaguelandsCaravan;
        northpassRider = summoner ? summoner->ToPlayer() : nullptr;
        Creature const* wagon = GetCreature(targetGuid);
        if (entry != Harness || !properties || properties->ID != SummonProperties || !northpassRider ||
            !wagon || !CanBoard(*northpassRider, *wagon) || pos.GetExactDist(&Departure) > 2.0f)
            return nullptr;
        for (auto const& guid : *northpassRider->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return nullptr;
        duration = Lifetime;
    }

    Player* marleyPassenger = nullptr;
    if (entry == MarleyFlight::Controller && spellId == MarleyFlight::Launch)
    {
        marleyPassenger = summoner ? summoner->ToPlayer() : nullptr;
        if (!marleyPassenger || !properties || properties->ID != MarleyFlight::LaunchProperties)
            return nullptr;
        auto marley = marleyPassenger->FindNearestCreature(MarleyFlight::Marley, INTERACTION_DISTANCE);
        if (!marley || !MarleyFlight::CanStart(*marleyPassenger, *marley))
            return nullptr;
        for (auto const& guid : *marleyPassenger->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                return nullptr;
        duration = MarleyFlight::RideTimeout;
    }

    Player* pirateRider = nullptr;
    uint32 pirateQuest = 0;
    if (entry == PirateAccuracy::Boat && (spellId == PirateAccuracy::Launch || spellId == PirateAccuracy::CircleLaunch))
    {
        pirateRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!pirateRider || !properties || properties->ID != PirateAccuracy::LaunchProperties ||
            !PirateAccuracy::CanBoard(*pirateRider) || PirateAccuracy::HasLiveBoat(*pirateRider))
            return nullptr;

        auto const& route = PirateAccuracy::GetGuide(*pirateRider);
        Creature const* guide = pirateRider->FindNearestCreature(route.Entry, INTERACTION_DISTANCE);
        bool const fromGuide = guide && PirateAccuracy::CanLaunch(*pirateRider, *guide);
        if (spellId == PirateAccuracy::CircleLaunch)
        {
            if (!fromGuide && !PirateAccuracy::CanSwitchCannons(*pirateRider, pos))
                return nullptr;
            pirateQuest = PirateAccuracy::GetCircleQuest(*pirateRider);
        }
        else if (fromGuide && pirateRider->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE)
            pirateQuest = route.Quest;
        if (!pirateQuest)
            return nullptr;
        duration = PirateAccuracy::Lifetime;
    }

    Player* orbitalOwner = nullptr;
    if (entry == CrushcogAssault::OrbitalMarker && spellId == CrushcogAssault::OrbitalTarget)
    {
        orbitalOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != CrushcogAssault::OrbitalProperties || !CrushcogAssault::CanPlaceMarker(orbitalOwner, pos))
            return nullptr;
    }

    Player* stewOwner = nullptr;
    if (entry == WestfallStew::Pot && spellId == WestfallStew::Offer)
    {
        stewOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != WestfallStew::SummonProperties || !WestfallStew::IsActive(stewOwner) ||
            !stewOwner->IsWithinDist3d(&pos, 5.0f) || WestfallStew::FindHungryResidents(*stewOwner, *stewOwner).empty())
            return nullptr;
    }

    Player* totemOwner = nullptr;
    if (entry == ScorpidVenom::Totem && spellId == ScorpidVenom::PlaceTotem)
    {
        totemOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != ScorpidVenom::SummonProperties || !ScorpidVenom::CanPlace(totemOwner) ||
            !totemOwner->IsWithinDist3d(&pos, 5.0f))
            return nullptr;
    }

    Player* bomberRider = nullptr;
    if (entry == OldFriendsFlight::Bomber && spellId == OldFriendsFlight::Summon)
    {
        bomberRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!bomberRider || GetId() != OldFriendsFlight::Map || !properties ||
            properties->ID != OldFriendsFlight::SummonProperties || !bomberRider->IsAlive() ||
            bomberRider->GetVehicle() || !bomberRider->HasAura(73065) || !bomberRider->GetQuestRewardStatus(24958))
            return nullptr;

        QuestStatus status = bomberRider->GetQuestStatus(OldFriendsFlight::Quest);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return nullptr;

        CreatureData const* cave = sObjectMgr->GetCreatureData(OldFriendsFlight::CaveBomberSpawn);
        if (!cave || cave->id != OldFriendsFlight::CaveBomber ||
            !bomberRider->IsWithinDist3d(cave->posX, cave->posY, cave->posZ, 35.0f))
            return nullptr;

        for (ObjectGuid const& guid : *bomberRider->GetSummonList(entry))
            if (Creature const* bomber = GetCreature(guid))
                if (!bomber->IsDespawn() && !bomber->IsQuestObjectExpired())
                    return nullptr;
        duration = 4 * MINUTE * IN_MILLISECONDS;
    }

    Player* gilneasBatRider = nullptr;
    if (entry == GilneasBatFlight::Bat && spellId == GilneasBatFlight::Summon)
    {
        using namespace GilneasBatFlight;
        gilneasBatRider = summoner ? summoner->ToPlayer() : nullptr;
        Creature const* groundBat = GetCreature(targetGuid);
        if (!gilneasBatRider || GetId() != GilneasBatFlight::Map || !properties || properties->ID != SummonProperties ||
            !gilneasBatRider->IsAlive() || gilneasBatRider->getRace() != RACE_WORGEN || gilneasBatRider->GetVehicle() ||
            gilneasBatRider->isInFlight() || gilneasBatRider->GetQuestStatus(GilneasBatFlight::Quest) != QUEST_STATUS_INCOMPLETE ||
            !groundBat || !groundBat->IsAlive() || groundBat->GetEntry() != GroundBat || groundBat->GetDBTableGUIDLow() != GroundBatSpawn ||
            !gilneasBatRider->IsWithinDistInMap(groundBat, INTERACTION_DISTANCE) || !gilneasBatRider->IsWithinLOSInMap(groundBat))
            return nullptr;

        for (ObjectGuid const& guid : *gilneasBatRider->GetSummonList(entry))
            if (Creature const* bat = GetCreature(guid); bat && !bat->IsDespawn() && !bat->IsQuestObjectExpired())
                return nullptr;
        duration = 4 * MINUTE * IN_MILLISECONDS;
    }

    Player* wildlifeRider = nullptr;
    if (entry == DarkshoreWildlifeFlight::Hippogryph && spellId == DarkshoreWildlifeFlight::Summon)
    {
        using namespace DarkshoreWildlifeFlight;
        wildlifeRider = summoner ? summoner->ToPlayer() : nullptr;
        Creature const* orseus = GetCreature(targetGuid);
        if (!wildlifeRider || GetId() != DarkshoreWildlifeFlight::Map || !properties || properties->ID != SummonProperties ||
            !wildlifeRider->IsAlive() || wildlifeRider->GetVehicle() || wildlifeRider->isInFlight() ||
            wildlifeRider->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !orseus || !orseus->IsAlive() ||
            orseus->GetEntry() != Orseus || orseus->GetDBTableGUIDLow() != OrseusSpawn ||
            !wildlifeRider->IsWithinDistInMap(orseus, INTERACTION_DISTANCE) || !wildlifeRider->IsWithinLOSInMap(orseus) ||
            !orseus->IsWithinDist3d(&pos, 40.0f))
            return nullptr;

        for (ObjectGuid const& guid : *wildlifeRider->GetSummonList(entry))
            if (Creature const* mount = GetCreature(guid))
                if (!mount->IsDespawn() && !mount->IsQuestObjectExpired())
                    return nullptr;
        duration = 5 * MINUTE * IN_MILLISECONDS;
    }

    Player* greymistRider = nullptr;
    if (entry == 34207 && spellId == 64923)
    {
        greymistRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!greymistRider || GetId() != 1 || !properties || properties->ID != 1201 ||
            !greymistRider->IsAlive() || greymistRider->GetVehicle() || greymistRider->IsBeingTeleported() ||
            greymistRider->GetQuestStatus(13560) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        GameObject const* console = greymistRider->FindNearestGameObject(195006, INTERACTION_DISTANCE);
        if (!console || console->GetDBTableGUIDLow() != 37921 || !greymistRider->IsWithinLOSInMap(console))
            return nullptr;

        for (ObjectGuid const& guid : *greymistRider->GetSummonList(entry))
            if (Creature const* decoy = GetCreature(guid))
                if (decoy->IsAlive() && !decoy->IsDespawn() && !decoy->IsQuestObjectExpired())
                    return nullptr;

        duration = 2 * MINUTE * IN_MILLISECONDS;
    }

    Player* botanist = nullptr;
    uint32 botanyQuest = 0;
    if (entry == BrazieBotany::Board && spellId == BrazieBotany::SummonBoard)
    {
        using namespace BrazieBotany;
        botanist = summoner ? summoner->ToPlayer() : nullptr;
        CreatureData const* giver = sObjectMgr->GetCreatureData(GiverSpawn);
        if (!botanist || GetId() != BrazieBotany::Map || !properties || properties->ID != BoardProperties ||
            !botanist->IsAlive() || botanist->GetVehicle() || botanist->IsBeingTeleported() ||
            !giver || giver->id != Giver ||
            !botanist->IsWithinDist3d(giver->posX, giver->posY, giver->posZ, INTERACTION_DISTANCE + 1.0f) ||
            !botanist->IsWithinDist3d(&pos, 1.0f))
            return nullptr;

        for (uint32 quest : Quests)
            if (botanist->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            {
                botanyQuest = quest;
                break;
            }
        if (!botanyQuest)
            return nullptr;

        for (ObjectGuid const& guid : *botanist->GetSummonList(entry))
            if (Creature const* board = GetCreature(guid))
                if (!board->IsDespawn() && !board->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* mastiffOwner = nullptr;
    if (entry == GilneanMastiff::Mastiff && spellId == GilneanMastiff::Summon)
    {
        mastiffOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != 2161 || !pos.IsPositionValid() || !GilneanMastiff::CanSummon(mastiffOwner))
            return nullptr;
    }

    Player* badlandsLeadOwner = nullptr;
    if (spellId == 87262 || spellId == 87263 || spellId == 87264 || spellId == 87589 || spellId == 87590 || spellId == 87591)
    {
        using namespace BadlandsCompanions;
        auto owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || GetId() != MapId || !pos.IsPositionValid() || owner->GetExactDist(&pos) > 12.0f)
            return nullptr;
        auto const& route = GetRoute(*owner);
        auto member = FindMember(route, entry, spellId);
        bool const lead = member == &route.Members[0];
        if (!member || !CanAccompany(*owner, route) || !properties || properties->ID != (lead ? LeadProperties : FollowerProperties))
            return nullptr;
        for (auto guid : *owner->GetSummonList(entry))
            if (auto existing = GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn())
                return nullptr;
        viewerGuid = owner->GetGUID();
        if (lead)
            badlandsLeadOwner = owner;
    }

    Player* trackerOwner = nullptr;
    if (entry == WoodsEndCoffer::Tracker && spellId == WoodsEndCoffer::SummonTracker)
    {
        trackerOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != 66 || !WoodsEndCoffer::IsAtCabin(trackerOwner) ||
            trackerOwner->GetQuestStatus(WoodsEndCoffer::Quest) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
    }

    Player* cannonRider = nullptr;
    if (entry == 45270 && summoner && summoner->GetEntry() == 45263)
    {
        Vehicle* cannon = summoner->GetVehicleKit();
        Unit* seat = cannon ? cannon->GetPassenger(0) : nullptr;
        cannonRider = seat ? seat->ToPlayer() : nullptr;
        if (GetId() != 0 || !properties || properties->ID != 64 || !cannonRider ||
            !cannonRider->IsAlive() || cannonRider->GetQuestStatus(27232) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
    }

    Player* caravanRider = nullptr;
    if (entry == 34577 && spellId == 65662)
    {
        caravanRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!caravanRider || GetId() != 1 || !properties || properties->ID != 64 ||
            !caravanRider->IsAlive() || caravanRider->GetQuestStatus(13975) != QUEST_STATUS_INCOMPLETE ||
            !caravanRider->HasItemCount(46714, 1, false) || caravanRider->GetQuestObjectiveData(13975, 65892))
            return nullptr;

        for (ObjectGuid const& guid : *caravanRider->GetSummonList(entry))
            if (Creature const* kodo = GetCreature(guid))
                if (kodo->IsAlive() && kodo->HasQuestObjectScope() && !kodo->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* shangXiOwner = nullptr;
    uint32 shangXiQuest = 0;
    bool const plantingStave = entry == 56686 && spellId == 106623;
    if ((entry == 56159 && spellId == 105333) || plantingStave)
    {
        shangXiOwner = summoner ? summoner->ToPlayer() : nullptr;
        shangXiQuest = plantingStave ? 29790 : 29787;
        if (!shangXiOwner || GetId() != 860 || !properties || properties->ID != (plantingStave ? 3283 : 3276) ||
            !shangXiOwner->IsAlive() || shangXiOwner->GetQuestStatus(shangXiQuest) != QUEST_STATUS_INCOMPLETE ||
            (plantingStave && shangXiOwner->GetAreaId() != 5832))
            return nullptr;

        for (ObjectGuid const& guid : *shangXiOwner->GetSummonList(entry))
            if (Creature const* actor = GetCreature(guid))
                if (actor->IsAlive() && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* balloonOwner = nullptr;
    bool const shenZinSuBalloon = entry == 55649 && spellId == 105002;
    bool const shenZinSuAysa = entry == 56661 && spellId == 106636;
    if (shenZinSuBalloon || shenZinSuAysa)
    {
        balloonOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!balloonOwner || GetId() != 860 || !properties || properties->ID != (shenZinSuBalloon ? 3283 : 3276) ||
            !balloonOwner->IsAlive() || balloonOwner->GetAreaId() != 5832 || balloonOwner->GetQuestStatus(29791) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        auto hasActiveSummon = [&](uint32 actor)
        {
            for (ObjectGuid const& guid : *balloonOwner->GetSummonList(actor))
                if (Creature const* summon = GetCreature(guid); summon && summon->IsAlive() && summon->HasQuestObjectScope() &&
                    !summon->IsQuestObjectExpired())
                    return true;
            return false;
        };
        if (hasActiveSummon(entry) || (shenZinSuBalloon ? balloonOwner->GetVehicle() != nullptr : !hasActiveSummon(55649)))
            return nullptr;
    }

    Player* forestEscortOwner = nullptr;
    if ((entry == 59986 && spellId == 115332) || (entry == 59988 && spellId == 115335) || (entry == 59989 && spellId == 115337))
    {
        forestEscortOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!forestEscortOwner || GetId() != 860 || !properties || properties->ID != 3276 || !forestEscortOwner->IsAlive() ||
            forestEscortOwner->GetQuestStatus(29792) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
        for (uint32 gateSpell : {115426u, 115435u})
        {
            auto gate = forestEscortOwner->GetGameObject(gateSpell);
            if (!gate || !gate->IsInWorld() || !gate->HasQuestObjectScope() || gate->IsQuestObjectExpired())
                return nullptr;
        }
        for (ObjectGuid const& guid : *forestEscortOwner->GetSummonList(entry))
            if (Creature const* escort = GetCreature(guid); escort && escort->IsAlive() && escort->HasQuestObjectScope() && !escort->IsQuestObjectExpired())
                return nullptr;
    }

    Player* injuredSailorCarrier = nullptr;
    if (entry == 56236 && GetId() == 860 && summoner && summoner->IsPlayer() && summoner->GetVehicleKit() &&
        summoner->GetVehicleKit()->GetRecAura() == 105520)
    {
        injuredSailorCarrier = summoner->ToPlayer();
        if (!injuredSailorCarrier->IsAlive() || injuredSailorCarrier->GetQuestStatus(29794) != QUEST_STATUS_INCOMPLETE)
            return nullptr;
    }

    Player* thornEscortOwner = nullptr;
    if ((entry == 60729 && spellId == 117497) || (entry == 60741 && spellId == 117597))
    {
        thornEscortOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!thornEscortOwner || GetId() != 860 || !properties || properties->ID != 3276 ||
            !thornEscortOwner->IsAlive() || thornEscortOwner->GetQuestStatus(30767) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        bool hasAysa = false;
        for (uint32 escortEntry : {60729u, 60741u})
            for (ObjectGuid const& guid : *thornEscortOwner->GetSummonList(escortEntry))
                if (auto escort = GetCreature(guid); escort && escort->IsAlive() && escort->HasQuestObjectScope() && !escort->IsQuestObjectExpired())
                {
                    if (escortEntry == entry)
                        return nullptr;
                    hasAysa |= escortEntry == 60729;
                }
        if (entry == 60741 && !hasAysa)
            return nullptr;
    }

    Player* clutchSharkRider = nullptr;
    if (entry == WakeOfDestruction::Shark && spellId == WakeOfDestruction::SummonShark)
    {
        using namespace WakeOfDestruction;
        clutchSharkRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!clutchSharkRider || GetId() != MapId || clutchSharkRider->GetZoneId() != ZoneId ||
            !properties || properties->ID != SharkProperties || !clutchSharkRider->IsAlive() || clutchSharkRider->GetVehicle() ||
            clutchSharkRider->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !clutchSharkRider->HasItemCount(Orb))
            return nullptr;

        for (ObjectGuid const& guid : *clutchSharkRider->GetSummonList(Shark))
            if (Creature const* shark = GetCreature(guid); shark && shark->IsAlive() && !shark->IsDespawn() && !shark->IsQuestObjectExpired())
                return nullptr;
    }

    Player* vortexRider = nullptr;
    if (entry == DesolaceVortexFlight::Vortex && spellId == DesolaceVortexFlight::Summon)
    {
        vortexRider = summoner ? summoner->ToPlayer() : nullptr;
        if (!DesolaceVortexFlight::CanStart(vortexRider) || !properties || properties->ID != DesolaceVortexFlight::SummonProperties ||
            pos.GetExactDist(&DesolaceVortexFlight::Ruin) > 1.0f)
            return nullptr;

        for (ObjectGuid const& guid : *vortexRider->GetSummonList(entry))
            if (Creature const* vortex = GetCreature(guid); vortex && vortex->IsAlive() && !vortex->IsQuestObjectExpired())
                return nullptr;
        duration = 180000;
    }

    Player* minerOwner = nullptr;
    if (entry == 35813 && spellId == 68059 && GetId() == 648)
    {
        minerOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!minerOwner || !minerOwner->IsAlive() || !properties || properties->ID != 2261 ||
            minerOwner->GetQuestStatus(14021) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        for (ObjectGuid const& guid : *minerOwner->GetSummonList(entry))
            if (Creature const* miner = GetCreature(guid))
                if (miner->IsAlive() && miner->HasQuestObjectScope() && !miner->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* pillagerCaptor = nullptr;
    if (entry == 34514 && spellId == 65595)
    {
        pillagerCaptor = summoner ? summoner->ToPlayer() : nullptr;
        if (!pillagerCaptor || GetId() != 1 || !properties || properties->ID != 1901 ||
            !pillagerCaptor->IsAlive() || pillagerCaptor->GetQuestStatus(13961) != QUEST_STATUS_INCOMPLETE ||
            !pillagerCaptor->HasItemCount(46722, 1, false))
            return nullptr;

        for (ObjectGuid const& guid : *pillagerCaptor->GetSummonList(entry))
            if (Creature const* captive = GetCreature(guid))
                if (!captive->IsDespawn() && captive->HasQuestObjectScope() && !captive->IsQuestObjectExpired())
                    return nullptr;

        // The spell has an indefinite duration. Give disconnected or stuck
        // captures a finite lifetime so the player can attempt another net.
        duration = 180000;
    }

    Player* tongaOwner = nullptr;
    if ((entry == 34615 && spellId == 65751) || (entry == 34623 && spellId == 65763))
    {
        tongaOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!tongaOwner || !tongaOwner->IsAlive() || !properties || !tongaOwner->HasItemCount(46782, 1, false))
            return nullptr;

        QuestStatus status = tongaOwner->GetQuestStatus(13988);
        if (entry == 34615)
        {
            if (properties->ID != 821 || status != QUEST_STATUS_INCOMPLETE)
                return nullptr;
        }
        else if (GetId() != 1 || properties->ID != 64 || status != QUEST_STATUS_COMPLETE ||
            !tongaOwner->GetQuestObjectiveData(13988, 34631))
            return nullptr;

        for (ObjectGuid const& guid : *tongaOwner->GetSummonList(entry))
            if (Creature const* actor = GetCreature(guid))
                if (!actor->IsDespawn() && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* chargeOwner = nullptr;
    if (entry == 35762 && spellId == 67922)
    {
        chargeOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!chargeOwner || !chargeOwner->IsAlive() || GetId() != 1 || chargeOwner->GetZoneId() != 16 ||
            !properties || properties->ID != 2241 || chargeOwner->GetQuestStatus(14250) != QUEST_STATUS_INCOMPLETE ||
            !chargeOwner->HasItemCount(49038, 1, false))
            return nullptr;
    }

    Player* murlocOwner = nullptr;
    if ((entry == 38923 && spellId == 73109) || (entry == 39078 && spellId == 73433))
    {
        murlocOwner = summoner ? summoner->ToPlayer() : nullptr;
        Creature* source = GetCreature(targetGuid);
        if (!murlocOwner || !murlocOwner->IsAlive() || GetId() != 0 || !properties || properties->ID != 496 ||
            murlocOwner->GetQuestStatus(24974) != QUEST_STATUS_INCOMPLETE || !murlocOwner->HasItemCount(52059, 1, false) ||
            !source || !source->IsAlive() || source->IsDespawn() || source->GetEntry() != (entry == 38923 ? 1543 : 1544) ||
            !source->HasAura(73108, murlocOwner->GetGUID()))
            return nullptr;

        for (uint32 captiveEntry : {38923u, 39078u})
            for (ObjectGuid const& guid : *murlocOwner->GetSummonList(captiveEntry))
                if (Creature const* captive = GetCreature(guid))
                    if (captive->IsAlive() && !captive->IsDespawn() && !captive->IsQuestObjectExpired())
                        return nullptr;
    }

    Player* dozerOwner = nullptr;
    if (spellId == Dozercism::Flare && (entry == Dozercism::Priest || entry == Dozercism::Dozer))
    {
        dozerOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!dozerOwner || GetId() != 1 || !properties || properties->ID != Dozercism::SummonProperties)
            return nullptr;
        if (entry == Dozercism::Priest && !Dozercism::CanStart(dozerOwner))
            return nullptr;
        if (entry == Dozercism::Dozer)
        {
            Creature* priest = Dozercism::FindActor(*dozerOwner, Dozercism::Priest);
            if (!priest || priest->GetGUID() != targetGuid || !Dozercism::CanContinue(*priest) ||
                !Dozercism::CanParticipate(*priest, dozerOwner) || Dozercism::FindActor(*dozerOwner, Dozercism::Dozer))
                return nullptr;
        }
    }

    HallowsEndCrate::Route const* collectorRoute = nullptr;
    if (entry == 54114 && spellId == 100668)
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !owner->IsAlive() || GetId() != 0 || !properties || properties->ID != 2926 || !sGameEventMgr->IsActiveEvent(12))
            return nullptr;
        std::list<Creature*> anchors;
        owner->GetCreatureListWithEntryInGrid(anchors, 54072, 22.0f);
        for (Creature const* anchor : anchors)
            if (auto route = HallowsEndCrate::ForSanath(anchor->GetDBTableGUIDLow()))
                if (anchor->IsAlive() && owner->GetQuestStatus(route->Encounter) == QUEST_STATUS_INCOMPLETE && owner->IsWithinLOSInMap(anchor))
                {
                    collectorRoute = route;
                    break;
                }
        if (!collectorRoute)
            return nullptr;
        for (ObjectGuid const& guid : *owner->GetSummonList(54114))
            if (Creature const* previous = GetCreature(guid))
                if (previous->HasQuestObjectScope() && !previous->IsQuestObjectExpired())
                    return nullptr;
    }
    Player* crystalOwner = nullptr;
    if (entry == 16364 && spellId == 28247)
    {
        crystalOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!crystalOwner || !properties || properties->ID != 64 || GetId() != 530 ||
            !crystalOwner->IsAlive() || crystalOwner->GetQuestRewardStatus(8490) ||
            !crystalOwner->HasItemCount(22693) || crystalOwner->GetQuestObjectiveData(8490, 16364) > 0)
            return nullptr;

        QuestStatus status = crystalOwner->GetQuestStatus(8490);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return nullptr;

        for (ObjectGuid const& guid : *crystalOwner->GetSummonList(16364))
            if (Creature* crystal = GetCreature(guid))
                if (crystal->IsAlive() && crystal->HasQuestObjectScope() && !crystal->IsQuestObjectExpired())
                    return nullptr;
    }

    Player* greblinRescuer = nullptr;
    if (entry == BrokenPrecipice::FallingGreblin && spellId == BrokenPrecipice::Unhook)
    {
        using namespace BrokenPrecipice;
        greblinRescuer = summoner ? summoner->ToPlayer() : nullptr;
        if (GetId() != MapId || !properties || properties->ID != UnhookSummon || !greblinRescuer ||
            !greblinRescuer->IsAlive() || greblinRescuer->GetQuestStatus(Rescue) != QUEST_STATUS_INCOMPLETE ||
            greblinRescuer->GetQuestObjectiveData(Rescue, HangingGreblin) ||
            pos.GetExactDist(3991.61f, 7059.37f, 70.11f) > 2.0f)
            return nullptr;

        for (ObjectGuid const& guid : *greblinRescuer->GetSummonList(FallingGreblin))
            if (Creature* actor = GetCreature(guid); actor && actor->HasQuestObjectScope() &&
                !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return nullptr;
    }

    if (summoner && entry != 114975 && entry != 44548 && entry != 230018 && entry != 230019)  // hack for brawguild
    {
        std::list<Creature*> creatures;
        summoner->GetAliveCreatureListWithEntryInGrid(creatures, entry, 110.0f);
        size_t limit = GetInstanceId() ? 100 : 50;
        // Each private lawn must fit its own forty plots under the usual cap.
        if (summoner->GetEntry() == BrazieBotany::Board && GetId() == BrazieBotany::Map)
            if (auto scope = summoner->GetQuestObjectScope().lock())
                creatures.remove_if([&](Creature const* creature) { return creature->GetQuestObjectScope().lock() != scope; });
        // Krennan's private battle can publish up to 82 members of its three
        // Livery formations plus Genn's. Other attempts have separate scopes.
        if (GetId() == 654 && summoner->GetEntry() == 38218 && summoner->ToTempSummon() &&
            properties && properties->ID == 2912 && !summoner->IsQuestObjectExpired())
            if (auto scope = summoner->GetQuestObjectScope().lock())
            {
                creatures.remove_if([&](Creature const* creature) { return creature->GetQuestObjectScope().lock() != scope; });
                if (entry == 38221)
                    limit = 81;
            }
        if (creatures.size() > limit)
            return nullptr;
    }

    uint32 mask = UNIT_MASK_SUMMON;
    if (properties)
    {
        switch (properties->Control)
        {
            case SUMMON_CATEGORY_PET:
                mask = UNIT_MASK_GUARDIAN;
                break;
            case SUMMON_CATEGORY_PUPPET:
                mask = UNIT_MASK_PUPPET;
                break;
            case SUMMON_CATEGORY_VEHICLE:
            {
                // Gorgrond's tunnel vehicles finish at their waypoint and keep the original
                // summoner for credit. They do not occupy a minion slot or a pet bar.
                bool const gorenTunnel = GorenTunnels::IsRide(GetId(), properties->ID, entry, spellId);
                // The carrier with properties 3384 also needs to survive a seat change.
                if (properties->ID == 3384 || pirateRider || gorenTunnel)
                    mask = UNIT_MASK_SUMMON;
                else
                    mask = UNIT_MASK_MINION;
                break;
            }
            case SUMMON_CATEGORY_WILD:
            case SUMMON_CATEGORY_ALLY:
            case SUMMON_CATEGORY_UNK:
            {
                switch (properties->Title)
                {
                    case SUMMON_TYPE_MINION:
                    case SUMMON_TYPE_GUARDIAN:
                    case SUMMON_TYPE_GUARDIAN2:
                    case SUMMON_TYPE_LIGHTWELL:
                        mask = UNIT_MASK_GUARDIAN;
                        break;
                    case SUMMON_TYPE_TOTEM:
                    case SUMMON_TYPE_BANNER:
                    case SUMMON_TYPE_STATUE:
                        mask = UNIT_MASK_TOTEM;
                        break;
                    case SUMMON_TYPE_VEHICLE:
                    case SUMMON_TYPE_VEHICLE2:
                    case SUMMON_TYPE_GATE:
                        mask = UNIT_MASK_SUMMON;
                        break;
                    case SUMMON_TYPE_MINIPET:
                        mask = UNIT_MASK_MINION;
                        break;
                    default:
                    {
                        if (properties->Flags & 512 || properties->ID == 2921 || properties->ID == 3459 || properties->ID == 3097) // Mirror Image, Summon Gargoyle
                            mask = UNIT_MASK_GUARDIAN;
                        if (properties->ID == 3934 || properties->ID == 3234 || properties->ID == 3712 || properties->ID == 3456 || properties->ID == 3687) // Totem Mastery, Transcendence, Call Dreadstalkers, Efflorescence, Call to the Void
                            mask = UNIT_MASK_TOTEM;
                        break;
                    }
                }
                break;
            }
            default:
                return nullptr;
        }
    }

	if (sWorld->getBoolConfig(CONFIG_PLAYER_CONTROL_GUARDIAN_PETS) && (entry == 121661 || entry == 69791 || entry == 69792))
		mask = UNIT_MASK_GUARDIAN;

    // The rallied Talon Guard must use native player-owned damage and kill credit.
    if (GetId() == 1116 && spellId == 167574 && entry == 83716 && properties && properties->ID == 3231 && summoner)
        if (auto* player = summoner->ToPlayer(); player && player->GetAreaId() == 7145 &&
            player->HasPhaseId(3841) && player->IsActiveQuest(35895))
            mask = UNIT_MASK_GUARDIAN;

    uint32 phase = PHASEMASK_NORMAL;
    uint32 team = 0;
    std::set<uint32> phaseIds;

    if (summoner)
    {
        phase = summoner->GetPhaseMask();
        phaseIds = summoner->GetPhases();
        if (summoner->IsPlayer())
            team = summoner->ToPlayer()->GetTeam();
    }

    TempSummon* summon = nullptr;
    switch (mask)
    {
        case UNIT_MASK_SUMMON:
            summon = new TempSummon(properties, summoner, false);
            break;
        case UNIT_MASK_GUARDIAN:
            summon = new Guardian(properties, summoner, false);
            break;
        case UNIT_MASK_PUPPET:
            summon = new Puppet(properties, summoner);
            break;
        case UNIT_MASK_TOTEM:
            summon = new Totem(properties, summoner);
            break;
        case UNIT_MASK_MINION:
            summon = new Minion(properties, summoner, false);
            break;
        default:
            return nullptr;
    }

    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), this, phase, entry, vehId, team, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation()))
    {
        delete summon;
        return nullptr;
    }

    summon->SetPhaseId(phaseIds, false);

    TempSummon const* krolmirVeranus = GetId() == KrolmirStory::Map && entry == KrolmirStory::Thorim && !spellId && summoner
        ? summoner->ToTempSummon() : nullptr;
    if (krolmirVeranus && (krolmirVeranus->GetEntry() != KrolmirStory::Veranus ||
        krolmirVeranus->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != KrolmirStory::SummonVeranus ||
        !krolmirVeranus->HasQuestObjectScope() || krolmirVeranus->IsQuestObjectExpired()))
        krolmirVeranus = nullptr;

    // The arriving questgiver follows the original attempt until delivery and
    // remains available for the next offer after the first quest is rewarded.
    auto const surveyShadeScope = GetId() == LakeshoreSurvey::MapId && entry == LakeshoreSurvey::Shade &&
        spellId == LakeshoreSurvey::SummonShade && summoner && summoner->GetEntry() == LakeshoreSurvey::Surveyor &&
        summoner->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == LakeshoreSurvey::SummonSurveyor
        ? summoner->GetQuestObjectScope().lock() : nullptr;
    if (surveyShadeScope && !surveyShadeScope->Cancelled)
        summon->BindQuestObjectScope(surveyShadeScope);
    else if (!krolmirVeranus && !summon->InheritQuestObjectScope(summoner))
    {
        delete summon;
        return nullptr;
    }
    if (entry == StormwindImposterSniper::Sniper && spellId == StormwindImposterSniper::Summon)
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        uint32 const quest = owner ? StormwindImposterSniper::ActiveQuest(*owner) : 0;
        if (!quest || !StormwindImposterSniper::IsAirborne(*owner) || !properties || properties->ID != StormwindImposterSniper::Properties)
        {
            delete summon;
            return nullptr;
        }
        owner->BindQuestObject(quest, summon);
    }
    if (GetId() == LakeshoreSurvey::MapId && entry == LakeshoreSurvey::Surveyor && spellId == LakeshoreSurvey::SummonSurveyor)
        if (Player* surveyOwner = summoner ? summoner->ToPlayer() : nullptr)
            surveyOwner->BindQuestObject(LakeshoreSurvey::Quest, summon, false); // The equipment is a shared actor.
    if (GetId() == ProtectorateDemolition::MapId && entry == ProtectorateDemolition::Demolitionist &&
        spellId == ProtectorateDemolition::SummonSpell && properties && properties->ID == ProtectorateDemolition::SummonProperties)
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !owner->IsAlive() || owner->GetQuestStatus(ProtectorateDemolition::QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            delete summon;
            return nullptr;
        }

        for (ObjectGuid const& guid : *owner->GetSummonList(entry))
            if (Creature* previous = GetCreature(guid); previous && previous->IsAlive() && !previous->IsDespawn() &&
                previous->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spellId && !previous->IsQuestObjectExpired())
            {
                delete summon;
                return nullptr;
            }

        owner->BindQuestObject(ProtectorateDemolition::QuestId, summon, false);
        if (Group const* group = owner->GetGroup())
            summon->AddPlayerInPersonnalVisibilityList(group->GetGUID());
    }
    Player* flamebringerOwner = nullptr;
    if (GetId() == VoldruneFlamebringer::MapId && entry == VoldruneFlamebringer::Ride && spellId == VoldruneFlamebringer::Summon)
    {
        flamebringerOwner = summoner ? summoner->ToPlayer() : nullptr;
        if (!properties || properties->ID != VoldruneFlamebringer::SummonProperties ||
            !VoldruneFlamebringer::CanUnchain(flamebringerOwner, GetCreature(targetGuid)))
        {
            delete summon;
            return nullptr;
        }

        for (ObjectGuid const& guid : *flamebringerOwner->GetSummonList(entry))
            if (Creature const* existing = GetCreature(guid); existing && VoldruneFlamebringer::IsQuestRide(*existing) &&
                existing->IsAlive() && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
            {
                delete summon;
                return nullptr;
            }

        // The rider remains private while the Thane and the surrounding enemies remain shared.
        flamebringerOwner->BindQuestObject(VoldruneFlamebringer::ActiveQuest(*flamebringerOwner), summon, false);
    }

    if (borosOwner)
        borosOwner->BindQuestObject(outOfDarkness, summon, false); // The Niskaran Executioner is a shared actor.
    if (felsoulRider)
        felsoulRider->BindQuestObject(felsoulQuest, summon);
    if (denRider)
        denRider->BindQuestObject(DenOfWolves::Quest, summon);
    if (grappleOwner)
        grappleOwner->BindQuestObject(grappleQuest, summon);
    if (tanaanOwner)
        tanaanOwner->BindQuestObject(tanaanQuest, summon);
    if (GetId() == 1116 && properties && summoner &&
        ((spellId == 167335 && entry == 83554 && properties->ID == 3552) ||
         (spellId == 167574 && entry == 83716 && properties->ID == 3231)))
        if (auto* player = summoner->ToPlayer(); player && player->GetAreaId() == 7145 &&
            player->HasPhaseId(3841) && player->IsActiveQuest(35895))
            player->BindQuestObject(35895, summon, false); // The riders and guards fight the original shared Outcasts.

    // Calling Beatface from the personal quest barrier must preserve ownership before publication.
    if (GetId() == 1116 && spellId == 165805 && entry == 82296 && properties && properties->ID == 3054 && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        uint32 const quest = owner->GetTeam() == HORDE ? 33662 : 36438;
        if (owner->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
        {
            auto receipt = owner->GetQuestCancellationReceipt(quest);
            std::list<GameObject*> stones;
            owner->GetGameObjectListWithEntryInGrid(stones, 232258, 8.0f);
            for (auto* callingStone : stones)
            {
                auto scope = callingStone->GetQuestObjectScope().lock();
                if (scope && !scope->Cancelled && scope->Owner == owner->GetGUID() && scope->CancellationReceipt() == receipt &&
                    callingStone->AI() && callingStone->AI()->GetData(169222))
                {
                    owner->BindQuestObject(quest, summon);
                    callingStone->AI()->SetData(169222, 0);
                    break;
                }
            }
        }
    }

    if (GetId() == VashjirConfinement::MapId && spellId == VashjirConfinement::SummonSpell && entry == VashjirConfinement::Totem &&
        properties && properties->ID == VashjirConfinement::Properties)
    {
        auto* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !owner->IsAlive() || owner->GetAreaId() != VashjirConfinement::Area ||
            owner->GetQuestStatus(VashjirConfinement::Quest) != QUEST_STATUS_INCOMPLETE)
        {
            delete summon;
            return nullptr;
        }
        owner->BindQuestObject(VashjirConfinement::Quest, summon, false);
    }

    if (GetId() == PeachickRescue::MapId && spellId == PeachickRescue::RescueSpell && entry == PeachickRescue::Rescued &&
        properties && properties->ID == PeachickRescue::SummonProperties && summoner && summoner->IsPlayer())
        summoner->ToPlayer()->BindQuestObject(PeachickRescue::Quest, summon);

    if (GetId() == KrolmirStory::Map)
    {
        using namespace KrolmirStory;
        if (entry == Ride && spellId == SummonRide && properties && properties->ID == RideProperties)
        {
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (!owner || owner->GetQuestStatus(KrolmirStory::Quest) != QUEST_STATUS_INCOMPLETE || !owner->HasAura(StartAura))
            {
                delete summon;
                return nullptr;
            }
            owner->BindQuestObject(KrolmirStory::Quest, summon);
        }
        else if (entry == Veranus && spellId == SummonVeranus && properties && properties->ID == VeranusProperties)
        {
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            Unit const* ride = owner ? owner->GetVehicleBase() : nullptr;
            if (!owner || !ride || ride->GetEntry() != Ride || ride->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonRide ||
                ride->IsQuestObjectExpired() || !ride->HasQuestObjectScope() ||
                owner->GetQuestStatus(KrolmirStory::Quest) != QUEST_STATUS_INCOMPLETE)
            {
                delete summon;
                return nullptr;
            }
            owner->BindQuestObject(KrolmirStory::Quest, summon);
        }
        else if (krolmirVeranus)
            summon->AddPlayerInPersonnalVisibilityList(krolmirVeranus->GetSummonerGUID());
    }
    if (GetId() == BronzebeardFlight::Map)
    {
        namespace Flight = BronzebeardFlight;
        if ((entry == Flight::Aircraft && spellId == Flight::SummonAircraft && properties && properties->ID == Flight::AircraftProperties) ||
            (entry == Flight::Reunion && spellId == Flight::SummonReunion && properties && properties->ID == Flight::ReunionProperties))
        {
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (!owner || owner->GetQuestStatus(Flight::Quest) != QUEST_STATUS_INCOMPLETE || !owner->GetQuestRewardStatus(Flight::Previous))
            {
                delete summon;
                return nullptr;
            }
            if (entry == Flight::Reunion)
            {
                bool landed = false;
                for (ObjectGuid const& guid : *owner->GetSummonList(Flight::Aircraft))
                    if (Creature* plane = GetCreature(guid); plane && plane->HasQuestObjectScope() && !plane->IsQuestObjectExpired() &&
                        plane->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Flight::SummonAircraft &&
                        plane->AI() && plane->AI()->GetData(Flight::ArrivalReady) && owner->IsWithinDistInMap(plane, 45.0f))
                    {
                        landed = true;
                        break;
                    }
                if (!landed)
                {
                    delete summon;
                    return nullptr;
                }
            }
            owner->BindQuestObject(Flight::Quest, summon, entry == Flight::Reunion);
            summon->AddPlayerInPersonnalVisibilityList(owner->GetGUID());
        }
        else if (summoner && summon->HasQuestObjectScope())
        {
            bool const flightPilot = entry == Flight::Pilot && !spellId && summoner->GetEntry() == Flight::Aircraft &&
                summoner->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Flight::SummonAircraft;
            bool const reunionActor = ((entry == Flight::Yorg && spellId == Flight::SummonYorg) ||
                (entry == Flight::Magni && spellId == Flight::SummonMagni)) && summoner->GetEntry() == Flight::Reunion &&
                summoner->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Flight::SummonReunion;
            if (flightPilot || reunionActor)
                if (auto scope = summon->GetQuestObjectScope().lock())
                    summon->AddPlayerInPersonnalVisibilityList(scope->Owner);
        }
    }
    if (extractionOwner)
    {
        if (entry == AgamandExtraction::Spirit)
            extractionOwner->BindQuestObject(AgamandExtraction::QuestId, summon, false);

        // Publish the viewers together with the summon.
        if (Group* group = extractionOwner->GetGroup())
            group->BroadcastWorker([&](Player* member)
            {
                if (member && AgamandExtraction::NeedsExtraction(*member) && member->IsInMap(extractionOwner) &&
                    member->InSamePhase(extractionOwner) && member->IsAtGroupRewardDistance(summoner))
                    summon->AddPlayerInPersonnalVisibilityList(member->GetGUID());
            });
    }
    // Keep the miner and his spell-summoned cart personal while retaining combat with the cavern.
    if (minerOwner)
        minerOwner->BindQuestObject(14021, summon, false);
    if (clutchSharkRider)
        clutchSharkRider->BindQuestObject(WakeOfDestruction::QuestId, summon, false);
    if (vortexRider)
        vortexRider->BindQuestObject(DesolaceVortexFlight::Quest, summon, false);

    if (caravanRider)
        caravanRider->BindQuestObject(13975, summon, false);

    if (bomberRider)
        bomberRider->BindQuestObject(OldFriendsFlight::Quest, summon);

    if (gilneasBatRider)
        gilneasBatRider->BindQuestObject(GilneasBatFlight::Quest, summon, false);

    if (surrenderOwner)
        surrenderOwner->BindQuestObject(SurrenderOrElse::Quest, summon);

    if (whelpOwner)
        whelpOwner->BindQuestObject(FollowingTheYoungHome::QuestId, summon);

    if (yrelOwner)
        yrelOwner->BindQuestObject(UmbralHallsYrel::QuestFor(*yrelOwner), summon, false);
    if (embaariYrelOwner)
        embaariYrelOwner->BindQuestObject(EmbaariYrel::QuestId, summon, false);
    if (caravanOwner)
        caravanOwner->BindQuestObject(CircleTheWagon::QuestId, summon, true);
    if (rampartsOwner)
        rampartsOwner->BindQuestObject(InvisibleRamparts::QuestId, summon, true);
    if (khadgarOwner)
        khadgarOwner->BindQuestObject(TanaanKhadgarEscort::QuestId, summon, false);
    if (tankEscortOwner)
        tankEscortOwner->BindQuestObject(TanaanTankEscort::QuestId, summon, false);
    if (ariokEscortOwner)
        ariokEscortOwner->BindQuestObject(TanaanAriokEscort::QuestId, summon, false);

    if (ritualOwner)
        ritualOwner->BindQuestObject(TanaanEyeOfKilrogg::QuestId, summon);
    if (dreamwayOwner)
        dreamwayOwner->BindQuestObject(DreamgroveJourney::QuestId, summon);
    if (toastingRogue)
        toastingRogue->BindQuestObject(HonoringSuccess::QuestId, summon, false);

    if (ranchOwner)
    {
        if (ranchQuest)
            ranchOwner->BindQuestObject(ranchQuest, summon);
        summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        summon->SetReactState(REACT_PASSIVE);
        if (entry == SunsongRanch::ScallionCrops[SunsongRanch::ScallionSoil].Entry ||
            entry == SunsongRanch::ScallionCrops[SunsongRanch::ScallionRipe].Entry ||
            entry == SunsongRanch::Crops[SunsongRanch::Untilled].Entry ||
            (entry == SunsongRanch::Crops[SunsongRanch::Ripe].Entry && ranchQuest == SunsongRanch::Harvesting))
            summon->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    if (fableRider)
        fableRider->BindQuestObject(WolfKodoFable::Quest, summon);

    if (wardenOwner)
        wardenOwner->BindQuestObject(WardensWatching::QuestId, summon, false);

    if (lasherOwner)
        lasherOwner->BindQuestObject(SomeLikeItHot::QuestId, summon, false);

    if (wildlifeRider)
        wildlifeRider->BindQuestObject(DarkshoreWildlifeFlight::QuestId, summon, false);

    if (greymistRider)
        greymistRider->BindQuestObject(13560, summon, false);

    if (botanist)
        botanist->BindQuestObject(botanyQuest, summon);

    if (totemOwner)
        totemOwner->BindQuestObject(ScorpidVenom::Quest, summon);

    if (orbitalOwner)
        orbitalOwner->BindQuestObject(CrushcogAssault::Quest, summon);
    if (stewOwner)
        stewOwner->BindQuestObject(WestfallStew::Quest, summon);
    if (funeralOwner)
        funeralOwner->BindQuestObject(HonoringDead::QuestId, summon, false);
    if (mirrorUser)
        mirrorUser->BindQuestObject(HillsbradBansheeCapture::QuestId, summon, false);
    if (uprisingOwner)
        uprisingOwner->BindQuestObject(OtaWenUprising::QuestId, summon);

    if (visionRider)
        visionRider->BindQuestObject(WestfallVision::Quest, summon);

    if (rescueRider)
        rescueRider->BindQuestObject(PlaguewoodRescue::Quest, summon);

    if (northpassRider)
        northpassRider->BindQuestObject(PlaguelandsCaravan::Ride, summon);

    if (nespirahListener)
    {
        nespirahListener->BindQuestObject(nespirahQuest, summon);
        summon->setFaction(2167);
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }

    if (escapeOwner)
    {
        escapeOwner->BindQuestObject(escapeQuest, summon);
        summon->setFaction(2167);
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }

    if (pirateRider)
        pirateRider->BindQuestObject(pirateQuest, summon);

    if (marleyPassenger)
        marleyPassenger->BindQuestObject(MarleyFlight::Quest, summon);

    if (shangXiOwner)
        shangXiOwner->BindQuestObject(shangXiQuest, summon);

    if (balloonOwner)
        balloonOwner->BindQuestObject(29791, summon);

    if (forestEscortOwner)
        forestEscortOwner->BindQuestObject(29792, summon);

    if (injuredSailorCarrier)
        injuredSailorCarrier->BindQuestObject(29794, summon);

    if (thornEscortOwner)
        thornEscortOwner->BindQuestObject(30767, summon);

    if (cannonRider)
        cannonRider->BindQuestObject(27232, summon);

    if (mastiffOwner)
        mastiffOwner->BindQuestObject(GilneanMastiff::Quest, summon, false);

    if (trackerOwner)
    {
        trackerOwner->BindQuestObject(WoodsEndCoffer::Quest, summon, false);
        if (Group const* group = trackerOwner->GetGroup())
            summon->AddPlayerInPersonnalVisibilityList(group->GetGUID());
    }

    if (pillagerCaptor)
        pillagerCaptor->BindQuestObject(13961, summon);

    if (tongaOwner)
        tongaOwner->BindQuestObject(13988, summon);

    if (chargeOwner)
        chargeOwner->BindQuestObject(14250, summon, false);

    if (murlocOwner)
    {
        murlocOwner->BindQuestObject(24974, summon);
        summon->SetReactState(REACT_PASSIVE);
    }

    if (dozerOwner)
    {
        dozerOwner->BindQuestObject(Dozercism::Quest, summon, false);
        if (entry == Dozercism::Dozer)
            summon->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    if (collectorRoute)
    {
        Player* owner = summoner->ToPlayer();
        owner->BindQuestObject(collectorRoute->Encounter, summon, false);
        if (Group const* group = owner->GetGroup())
            summon->AddPlayerInPersonnalVisibilityList(group->GetGUID());
    }
    if (crystalOwner)
    {
        // Legacy completions did not record the runestone objective. A new
        // native cast can replay the defense with the original quest item.
        if (crystalOwner->GetQuestStatus(8490) == QUEST_STATUS_COMPLETE)
            crystalOwner->IncompleteQuest(8490);
        crystalOwner->BindQuestObject(8490, summon);
    }
    // New Blood's personal council actors are summoned directly by the
    // player. Bind BEFORE InitSummon: their AI synchronously creates children.
    // The scope then follows ordinary summons and summoned gameobjects too.
    if (summoner && summoner->IsPlayer() && (GetId() == 1220 || GetId() == 1502))
        switch (entry)
        {
            case 101456: case 98797: case 101454: case 101455: case 101457:
            case 101460: // jailer forcecast 200032 is cast by the player
                summoner->ToPlayer()->BindQuestObject(40729, summon);
                break;
            default:
                break;
        }

    // Sheilun's two native202828 kites install Tak-Tak during AddToWorld,
    // before IsSummonedBy. Bind here so the ordinary accessory summon
    // inherits the same accepted quest/privacy scope before its first create.
    if (entry == 102648 && (GetId() == 1541 || GetId() == 1514) && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        QuestStatus status = owner->GetQuestStatus(41003);
        if (owner->getClass() == CLASS_MONK && !owner->isGameMaster() && !owner->IsQuestRewarded(41003) &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE))
            owner->BindQuestObject(41003, summon);
    }

    // Martek's native seat-three accessory is installed during AddToWorld.
    // Publish the hog and that accessory under the same accepted story.
    if (entry == 46501 && spellId == 86675 && GetId() == 0 && summoner && summoner->IsPlayer() &&
        properties && properties->ID == 161 && viewerGuid == summoner->GetGUID())
    {
        Player* owner = summoner->ToPlayer();
        if (owner->IsAlive() && owner->GetZoneId() == 3 && owner->HasAura(86675) &&
            owner->GetQuestStatus(27715) == QUEST_STATUS_INCOMPLETE)
        {
            owner->BindQuestObject(27715, summon);
            summon->SetPhaseId({310}, false);
        }
    }

    // Slaghammer must expire with this accepted quest attempt, including
    // across AI replacement. His authored finale still targets the shared
    // ward101461 and barrier251349, so retain ordinary map target selection.
    if (entry == 101899 && spellId == 201004 && GetId() == 1539 && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        Scenario* scenario = sScenarioMgr->GetScenario(GetInstanceId());
        QuestStatus status = owner->GetQuestStatus(40710);
        if (owner->getClass() == CLASS_PRIEST && scenario && scenario->GetScenarioId() == 991 &&
            !owner->GetQuestRewardStatus(40710) &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE))
            owner->BindQuestObject(40710, summon, false);
    }

    // The shared1469 hall needs a separate Nobundo for each accepted40225.
    // Non-null2912 keeps the ordinary TempSummon owner list; no pet control.
    // Bind before first AI/world publication, only at the two scoped checkpoints.
    if (entry == 96528 && spellId == 0 && properties && properties->ID == 2912 &&
        GetId() == 1469 && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        QuestStatus status = owner->GetQuestStatus(40225);
        bool circle = pos.GetExactDist2d(824.349f, 1093.92f) < 5.0f;
        bool rock = pos.GetExactDist2d(873.0f, 1109.7f) < 5.0f && owner->GetQuestObjectiveData(40225, 97047) > 0;
        if (owner->getClass() == CLASS_SHAMAN && owner->IsAlive() && !owner->GetQuestRewardStatus(40225) &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) && (circle || rock))
            owner->BindQuestObject(40225, summon);
    }


    // Priest40938's actual lead and native ritual-target checkpoint use the
    // ordinary non-pet2912 owner list, bound before first AI/world publication.
    if (spellId == 0 && properties && properties->ID == 2912 && summoner && summoner->IsPlayer() &&
        ((entry == 101313 && GetId() == 1220 && pos.GetExactDist2d(-698.346f, 4494.7f) < 3.0f) ||
         (entry == 102528 && GetId() == 1512 && pos.GetExactDist2d(1417.67712f, 1343.95483f) < 3.0f)))
    {
        Player* owner = summoner->ToPlayer();
        QuestStatus status = owner->GetQuestStatus(40938);
        if (owner->getClass() == CLASS_PRIEST && owner->IsAlive() && !owner->GetQuestRewardStatus(40938) &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
            (entry == 101313 || (owner->GetQuestObjectiveData(40938, 102466) >= 1 && owner->GetQuestObjectiveData(40938, 102465) >= 1)))
            owner->BindQuestObject(40938, summon);
    }

    // Dargal is created by the real ninth-spirit followup spell. Bind before
    // InitSummon/AddToMap so its native owner-list registration, first create,
    // SmartAI combat and any children share this accepted quest attempt.
    if (entry == 110635 && spellId == 228199 && properties && properties->ID == 2912 &&
        GetId() == 0 && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        if (owner->getClass() == CLASS_PALADIN && owner->IsAlive() &&
            (owner->GetAreaId() == 197 || owner->GetAreaId() == 196) &&
            !owner->GetQuestRewardStatus(42771) && owner->GetQuestStatus(42771) == QUEST_STATUS_INCOMPLETE &&
            owner->GetQuestObjectiveData(42771, 108815) >= 9 && owner->GetQuestObjectiveData(42771, 110635) < 1)
            owner->BindQuestObject(42771, summon, false);
    }

    // These personal return actors must bypass93819's ordinary Dalaran RESET
    // from their first AI initialization, and expire with this quest attempt.
    if (entry == 93819 && (GetId() == 1511 || GetId() == 1495) && summoner && summoner->IsPlayer())
    {
        Player* owner = summoner->ToPlayer();
        uint32 questId = GetId() == 1511 ? 40043 : 39191;
        uint32 scenarioId = GetId() == 1511 ? 944 : 909;
        Scenario* scenario = sScenarioMgr->GetScenario(GetInstanceId());
        QuestStatus status = owner->GetQuestStatus(questId);
        if (owner->getClass() == CLASS_WARRIOR && !owner->GetQuestRewardStatus(questId) &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) && scenario && scenario->GetScenarioId() == scenarioId)
            owner->BindQuestObject(questId, summon);
    }

    if (GetId() == StonecragArchaeology::VaultMap && summoner &&
        ((spellId == StonecragArchaeology::PlaceBeacon && entry == StonecragArchaeology::Beacon) ||
            (spellId == StonecragArchaeology::SummonRelic && entry == StonecragArchaeology::Relic)))
        if (Player* owner = summoner->ToPlayer())
            owner->BindQuestObject(StonecragArchaeology::QuestId, summon);

    if (greblinRescuer)
        greblinRescuer->BindQuestObject(BrokenPrecipice::Rescue, summon);

    if (primalPlayer)
        primalPlayer->BindQuestObject(PrimalFury::For(*primalPlayer).Quest, summon);
    if (illusionBearer)
        illusionBearer->BindQuestObject(CharmingDeception::Quest, summon);
    if (torrentRider)
        torrentRider->BindQuestObject(torrentQuest, summon, false);

    if (insuranceOwner)
        insuranceOwner->BindQuestObject(KezanInsurance::Quest, summon);

    if (bankOwner)
        bankOwner->BindQuestObject(KezanBankHeist::Quest, summon);
    if (footbombOwner)
        // The goal is a real shared world target, while the shark school is private.
        footbombOwner->BindQuestObject(footbombQuest, summon, footbombQuest == KezanFootbomb::Roughness);

    summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spellId);
    if (summoner)
    {
        summon->SetTratsport(summoner->GetTransport());
        summon->SetGuidValue(UNIT_FIELD_DEMON_CREATOR, summoner->GetGUID());
        if (properties && (properties->Flags & SUMMON_PROP_FLAG_PERSONAL_SPAWN) != 0)
            summon->AddPlayerInPersonnalVisibilityList(summoner->GetGUID());
    }

    summon->SetTargetGUID(targetGuid);

    summon->SetHomePosition(pos);

    if (mastiffOwner)
        mastiffOwner->UnsummonPetTemporaryIfAny();
    if (badlandsLeadOwner)
        badlandsLeadOwner->UnsummonPetTemporaryIfAny();
    summon->InitStats(duration);
    if (illusionBearer)
    {
        summon->setFaction(CharmingDeception::AdherentFaction);
        summon->SetReactState(REACT_AGGRESSIVE);
    }

    if (!viewerGuid.IsEmpty())
        summon->AddPlayerInPersonnalVisibilityList(viewerGuid);

    if (viewersList)
        summon->AddPlayersInPersonnalVisibilityList(*viewersList);

    if (entry == 101433 && summon->HasQuestObjectScope())
    {
        // The model's 13s Birth sequence assembles the portal. Include its
        // animation state in the create packet, before the client sees Stand.
        summon->SetAnimKitId(1254); // native full-body ANIM_BIRTH
        summon->SetDisableGravity(true);
        summon->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0); // enabled when built
    }
    if (tongaOwner && entry == 34615)
    {
        summon->SetReactState(REACT_PASSIVE);
        summon->SetCanFly(true);
        summon->SetDisableGravity(true);
    }
    bool const added = AddToMap(summon->ToCreature());
    if (!added && (illusionBearer || torrentRider || tanaanOwner || insuranceOwner || bankOwner || flamebringerOwner))
    {
        auto* owner = illusionBearer ? illusionBearer : (torrentRider ? torrentRider :
            (tanaanOwner ? tanaanOwner : (insuranceOwner ? insuranceOwner : (bankOwner ? bankOwner : flamebringerOwner))));
        owner->GetSummonList(entry)->remove(summon->GetGUID());
        delete summon;
        return nullptr;
    }
    if (toastingRogue)
    {
        if (!added)
        {
            delete summon;
            return nullptr;
        }
        // The native DB event has no SummonProperties row. Track only this actor here.
        toastingRogue->GetSummonList(entry)->push_back(summon->GetGUID());
    }
    if (entry == 101456 && summon->HasQuestObjectScope())
    {
        // The legacy 1220 ritual uses static fire markers. Give this attempt
        // its own copies, preserving the DB positions without modifying the
        // shared markers or another player's fire state.
        std::list<Creature*> markers;
        summon->GetCreatureListWithEntryInGrid(markers, 35845, 50.0f);
        for (Creature* marker : markers)
            if (!marker->isSummon())
                summon->SummonCreature(35845, marker->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
    }
    summon->InitSummon();
    if (tongaOwner && entry == 34615)
        summon->GetMotionMaster()->MoveFollow(tongaOwner, summon->GetFollowDistance(), summon->GetFollowAngle());
    //summon->CastPetAuras(true);

    //TC_LOG_DEBUG("misc", "Map::SummonCreature summoner %u entry %i mask %i", summoner ? summoner->GetGUID() : 0, entry, mask);

    //ObjectAccessor::UpdateObjectVisibility(summon);

    return summon;
}

GameObject* Map::SummonGameObject(uint32 entry, Position pos, float ang, float rotation0, float rotation1, float rotation2, float rotation3, uint32 respawnTime)
{
    return SummonGameObject(entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), ang, rotation0, rotation1, rotation2, rotation3, respawnTime);
}

GameObject* Map::SummonGameObject(uint32 entry, float x, float y, float z, float ang, float rotation0, float rotation1, float rotation2, float rotation3, uint32 respawnTime, ObjectGuid viewerGuid, GuidUnorderedSet* viewersList, bool hasCreator /*= true*/)
{
    GameObjectTemplate const* goinfo = sObjectMgr->GetGameObjectTemplate(entry);
    if (!goinfo)
    {
        TC_LOG_ERROR("sql.sql", "Gameobject template %u not found in database!", entry);
        return nullptr;
    }
    Map* map = this;
    GameObject* go = sObjectMgr->IsStaticTransport(entry) ? new StaticTransport : new GameObject;
    if (!go->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map, 1, Position(x, y, z, ang), G3D::Quat(rotation0, rotation1, rotation2, rotation3), 100, GO_STATE_READY))
    {
        delete go;
        return nullptr;
    }
    go->SetRespawnTime(respawnTime);

    go->SetSpawnedByDefault(false);

    if (!viewerGuid.IsEmpty())
        go->AddPlayerInPersonnalVisibilityList(viewerGuid);

    if (viewersList)
        go->AddPlayersInPersonnalVisibilityList(*viewersList);

    if (!map->AddToMap(go))
    {
        TC_LOG_ERROR("maps", "Map::SummonGameObject: failed to add gameobject %u to map %u at %f %f %f; creation canceled", entry, map->GetId(), x, y, z);
        go->CleanupsBeforeDelete();
        delete go;
        return nullptr;
    }

    return go;
}

void Map::SummonCreatureGroup(uint8 group, std::list<TempSummon*>* list /*= NULL*/)
{
    std::vector<TempSummonData> const* data = sObjectMgr->GetSummonGroup(GetId(), SUMMONER_TYPE_MAP, group);
    if (!data)
        return;

    for (const auto& itr : *data)
        if (TempSummon* summon = SummonCreature(itr.entry, itr.pos, nullptr, itr.time))
            if (list)
                list->push_back(summon);
}

AreaTrigger* Map::GetAreaTrigger(ObjectGuid const& guid)
{
    return ObjectAccessor::GetObjectInMap(guid, this, static_cast<AreaTrigger*>(nullptr));
}

Creature* Map::GetCreature(ObjectGuid const& guid)
{
    return ObjectAccessor::GetObjectInMap(guid, this, static_cast<Creature*>(nullptr));
}

GameObject* Map::GetGameObject(ObjectGuid const& guid)
{
    return ObjectAccessor::GetObjectInMap(guid, this, static_cast<GameObject*>(nullptr));
}

DynamicObject* Map::GetDynamicObject(ObjectGuid const& guid)
{
    return ObjectAccessor::GetObjectInMap(guid, this, static_cast<DynamicObject*>(nullptr));
}

EventObject* Map::GetEventObject(ObjectGuid const& guid)
{
    return ObjectAccessor::GetObjectInMap(guid, this, static_cast<EventObject*>(nullptr));
}

Transport* Map::GetTransport(ObjectGuid const& guid)
{
    GameObject* go = ObjectAccessor::GetObjectInMap(guid, this, static_cast<GameObject*>(nullptr));
    if (!go)
        return nullptr;

    if (Transport* t = go->ToTransport())
        return t;

    return go->ToStaticTransport();
}

Transport* Map::GetMovingTransportByEntry(uint32 entry) const
{
    for (Transport* transport : _transports)
        if (transport->GetEntry() == entry && transport->IsInWorld())
            return transport;

    return nullptr;
}

StaticTransport* Map::GetStaticTransport(ObjectGuid const& guid)
{
    return Trinity::Containers::MapGetValuePtr(m_StaticTransports, guid);
}

MapInstanced* Map::ToMapInstanced()
{
    if (Instanceable())
        return reinterpret_cast<MapInstanced*>(this);
    return nullptr;
}

MapInstanced const* Map::ToMapInstanced() const
{
    if (Instanceable()) 
        return (const MapInstanced*)((MapInstanced*)this);
    return nullptr;
}

InstanceMap* Map::ToInstanceMap()
{
    if (IsDungeon())
        return reinterpret_cast<InstanceMap*>(this);
    return nullptr;
}

const InstanceMap* Map::ToInstanceMap() const
{
    if (IsDungeon())
        return (const InstanceMap*)((InstanceMap*)this);
    return nullptr;
}

void Map::UpdateIteratorBack(Player* player)
{
    if (m_mapRefIter == player->GetMapRef())
        m_mapRefIter = m_mapRefIter->nocheck_prev();
}

void Map::SaveCreatureRespawnTime(ObjectGuid::LowType const& dbGuid, time_t respawnTime)
{
    if (!respawnTime)
    {
        // Delete only
        RemoveCreatureRespawnTime(dbGuid);
        return;
    }

    i_lockCreatureRespawn.lock();
    _creatureRespawnTimes[dbGuid] = respawnTime;
    i_lockCreatureRespawn.unlock();

    if (respawnTime > (GameTime::GetGameTime() + 900))
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CREATURE_RESPAWN);
        stmt->setUInt64(0, dbGuid);
        stmt->setUInt32(1, uint32(respawnTime));
        stmt->setUInt16(2, GetId());
        stmt->setUInt32(3, GetInstanceId());
        CharacterDatabase.Execute(stmt);
    }
}

void Map::RemoveCreatureRespawnTime(ObjectGuid::LowType const& dbGuid)
{
    i_lockCreatureRespawn.lock();
    _creatureRespawnTimes.erase(dbGuid);
    i_lockCreatureRespawn.unlock();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CREATURE_RESPAWN);
    stmt->setUInt64(0, dbGuid);
    stmt->setUInt16(1, GetId());
    stmt->setUInt32(2, GetInstanceId());
    CharacterDatabase.Execute(stmt);
}

void Map::SaveGORespawnTime(ObjectGuid::LowType const& dbGuid, time_t respawnTime)
{
    if (!respawnTime)
    {
        // Delete only
        RemoveGORespawnTime(dbGuid);
        return;
    }

    i_lockGoRespawn.lock();
    _goRespawnTimes[dbGuid] = respawnTime;
    i_lockGoRespawn.unlock();

    if (respawnTime > (GameTime::GetGameTime() + 900))
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_GO_RESPAWN);
        stmt->setUInt64(0, dbGuid);
        stmt->setUInt32(1, uint32(respawnTime));
        stmt->setUInt16(2, GetId());
        stmt->setUInt32(3, GetInstanceId());
        CharacterDatabase.Execute(stmt);
    }
}

void Map::RemoveGORespawnTime(ObjectGuid::LowType const& dbGuid)
{
    i_lockGoRespawn.lock();
    _goRespawnTimes.erase(dbGuid);
    i_lockGoRespawn.unlock();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GO_RESPAWN);
    stmt->setUInt64(0, dbGuid);
    stmt->setUInt16(1, GetId());
    stmt->setUInt32(2, GetInstanceId());
    CharacterDatabase.Execute(stmt);
}

void Map::LoadRespawnTimes()
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CREATURE_RESPAWNS);
    stmt->setUInt16(0, GetId());
    stmt->setUInt32(1, GetInstanceId());
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            ObjectGuid::LowType loguid      = fields[0].GetUInt64();
            uint32 respawnTime = fields[1].GetUInt32();

            _creatureRespawnTimes[loguid] = time_t(respawnTime);
        } while (result->NextRow());
    }

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_GO_RESPAWNS);
    stmt->setUInt16(0, GetId());
    stmt->setUInt32(1, GetInstanceId());
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            ObjectGuid::LowType loguid      = fields[0].GetUInt64();
            uint32 respawnTime = fields[1].GetUInt32();

            _goRespawnTimes[loguid] = time_t(respawnTime);
        } while (result->NextRow());
    }
}

void Map::DeleteRespawnTimes()
{
    i_lockCreatureRespawn.lock();
    _creatureRespawnTimes.clear();
    i_lockCreatureRespawn.unlock();

    i_lockGoRespawn.lock();
    _goRespawnTimes.clear();
    i_lockGoRespawn.unlock();

    DeleteRespawnTimesInDB(GetId(), GetInstanceId());
}

void Map::DeleteRespawnTimesInDB(uint16 mapId, uint32 instanceId)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CREATURE_RESPAWN_BY_INSTANCE);
    stmt->setUInt16(0, mapId);
    stmt->setUInt32(1, instanceId);
    CharacterDatabase.Execute(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GO_RESPAWN_BY_INSTANCE);
    stmt->setUInt16(0, mapId);
    stmt->setUInt32(1, instanceId);
    CharacterDatabase.Execute(stmt);
}

time_t Map::GetLinkedRespawnTime(ObjectGuid const& guid) const
{
    ObjectGuid linkedGuid = sObjectMgr->GetLinkedRespawnGuid(guid);
    switch (linkedGuid.GetHigh())
    {
        case HighGuid::Creature:
            return GetCreatureRespawnTime(linkedGuid.GetCounter());
        case HighGuid::GameObject:
            return GetGORespawnTime(linkedGuid.GetCounter());
        default:
            break;
    }

    return time_t(0);
}

time_t Map::GetCreatureRespawnTime(ObjectGuid::LowType const& dbGuid) const
{
    auto itr = _creatureRespawnTimes.find(dbGuid);
    if (itr != _creatureRespawnTimes.end())
        return itr->second;
    return time_t(0);
}

time_t Map::GetGORespawnTime(ObjectGuid::LowType const& dbGuid) const
{
    auto itr = _goRespawnTimes.find(dbGuid);
    if (itr != _goRespawnTimes.end())
        return itr->second;
    return time_t(0);
}

void Map::loadGridsInRange(Position const &center, float radius)
{
    auto const posX = center.GetPositionX();
    auto const posY = center.GetPositionY();

    CellCoord standingCellCoord(Trinity::ComputeCellCoord(posX, posY));
    if (!standingCellCoord.IsCoordValid())
        return;

    if (radius > SIZE_OF_GRIDS)
        radius = SIZE_OF_GRIDS;

    CellArea area = Cell::CalculateCellArea(posX, posY, radius);
    if (!area)
        return;

    for (uint32 x = area.low_bound.x_coord; x <= area.high_bound.x_coord; ++x)
    {
        for (uint32 y = area.low_bound.y_coord; y <= area.high_bound.y_coord; ++y)
        {
            CellCoord cellCoord(x, y);
            if (cellCoord != standingCellCoord)
                EnsureGridLoaded(Cell(cellCoord));
        }
    }
}

bool Map::IsRemovalGrid(float x, float y) const
{
    GridCoord p = Trinity::ComputeGridCoord(x, y);
    return !getNGrid(p.x_coord, p.y_coord) || getNGrid(p.x_coord, p.y_coord)->GetGridState() == GRID_STATE_REMOVAL;
}

bool Map::IsGridLoaded(float x, float y) const
{
    return IsGridLoaded(Trinity::ComputeGridCoord(x, y));
}

void Map::LoadGrid(Position & pos)
{
    LoadGrid(pos.GetPositionX(), pos.GetPositionY());
}

uint32 Map::GetGridCount()
{
    uint32 count = 0;
    for (auto itr: i_loadedGrids)
        count++;

    return count;
}

WorldObject* Map::GetActiveObjectWithEntry(uint32 entry)
{
    // non-player active objects, increasing iterator in the loop in case of object removal
    for (m_activeNonPlayersIter = m_activeNonPlayers.begin(); m_activeNonPlayersIter != m_activeNonPlayers.end();)
    {
        WorldObject* obj = *m_activeNonPlayersIter;
        ++m_activeNonPlayersIter;

        if (!obj || !obj->IsInWorld() || obj->GetEntry() !=entry)
            continue;

        return obj;
    }
    return nullptr;
}

namespace
{
void RewardDraenorMythicCompletion(Map& map, uint32 encounterId, EncounterCreditType type, Unit* source, Player* credited)
{
    if (map.GetDifficultyID() != DIFFICULTY_MYTHIC_DUNGEON || map.GetLootDifficulty() != DIFFICULTY_MYTHIC_DUNGEON ||
        map.isChallenge() || !credited || std::find(DraenorMythicValor::FinalEncounters.begin(),
            DraenorMythicValor::FinalEncounters.end(), encounterId) == DraenorMythicValor::FinalEncounters.end())
        return;

    Creature const* boss = source->ToCreature();
    if (!boss || !boss->GetDBTableGUIDLow() || boss->GetMap() != &map || !boss->IsDamageEnoughForLootingAndReward())
        return;
    // The ordinary death dispatcher records encounters while the kill is in progress.
    // Scripted multi-actor encounters publish only after the actual last actor dies.
    if (type == ENCOUNTER_CREDIT_KILL_CREATURE ? !boss->IsInKillingProcess() :
        type != ENCOUNTER_CREDIT_SCRIPTED || boss->IsAlive())
        return;

    for (LFGDungeonsEntry const* dungeon : sLfgDungeonsStore)
        if (dungeon->MapID == map.GetId() && dungeon->ExpansionLevel == EXPANSION_WARLORDS_OF_DRAENOR &&
            dungeon->DifficultyID == DIFFICULTY_MYTHIC_DUNGEON)
        {
            auto reward = [&](Player& member)
            {
                if (member.GetMap() == &map && member.IsInWorld() && member.CanContact() && member.getLevel() >= dungeon->MinLevel &&
                    !member.IsSpectator() && !member.isGameMaster() && !member.GetSession()->IsServerControlledPlayer() &&
                    member.InSamePhase(boss) && member.IsAtGroupRewardDistance(boss))
                    member.RewardDraenorMythicValor(dungeon->ID);
            };
            if (Group* group = credited->GetGroup())
            {
                for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                    if (Player* member = ref->getSource())
                        reward(*member);
            }
            else
                reward(*credited);
            return;
        }
}
}

void Map::UpdateEncounterState(EncounterCreditType type, uint32 creditEntry, Unit* source, Unit* unit)
{
    InstanceScript* instance = source->GetInstanceScript();
    Difficulty diff = GetDifficultyID();

    uint32 completedEncounters = 0;
    if (instance)
        completedEncounters = instance->GetCompletedEncounterMask();

    DungeonEncounterList const* encounters = sObjectMgr->GetDungeonEncounterList(GetId(), diff);
    if (!encounters)
    {
        TC_LOG_DEBUG("lfg", "UpdateEncounterState DungeonEncounterList not find");
        return;
    }

    ObjectGuid groupGuid;
    Player* player = unit->ToPlayer();
    if (player)
        if (Group* group = player->GetGroup())
            groupGuid = group->GetGUID();

    uint32 dungeonId = sLFGMgr->GetDungeon(groupGuid);
    auto const* assigned = dungeonId ? sLFGMgr->GetLFGDungeon(dungeonId) : nullptr;
    bool const draenorRaidFinder = assigned && assigned->IsDraenorRaidFinder();
    bool isLFGEncounter = false;
    uint32 fullEncounterIndex = 0;
    if (lfg::LfgReward const* reward = sLFGMgr->GetDungeonReward(dungeonId, unit->getLevel()))
    {
        if (reward->encounterMask)
        {
            isLFGEncounter = true;
            fullEncounterIndex = reward->encounterMask;
        }
    }

    uint32 encounterId = 0;
    bool creditedWingEncounter = false;
    bool findCustomDungeon = false;

    for (auto encounter : *encounters)
    {
        uint32 completedEncounter = 1 << encounter->dbcEntry->Bit;
        if (encounter->creditType == type && encounter->creditEntry == creditEntry)
        {
            if (!isLFGEncounter || (completedEncounter & fullEncounterIndex))
            {
                completedEncounters |= completedEncounter;
                creditedWingEncounter = true;
            }

            encounterId = encounter->dbcEntry->ID;
            if (encounter->lastEncounterDungeon && !isLFGEncounter)
            {
                dungeonId = encounter->lastEncounterDungeon;
                findCustomDungeon = true;
                
                TC_LOG_DEBUG("lfg", "UpdateEncounterState: Instance %s (instanceId %u) completed encounter %s. Credit Dungeon: %u, diff %i, creditEntry %i",
                    GetMapName(), GetInstanceId(), encounter->dbcEntry->Name->Get(LOCALE_enUS), dungeonId, diff, creditEntry);
            }
        }
        if (!isLFGEncounter)
            fullEncounterIndex |= completedEncounter;
    }

    // TC_LOG_DEBUG("lfg", "UpdateEncounterState dungeonId %u fullEncounterIndex %u completedEncounters %u", dungeonId, fullEncounterIndex, completedEncounters);

    bool const complete = draenorRaidFinder
        ? isLFGEncounter && creditedWingEncounter && (completedEncounters & fullEncounterIndex) == fullEncounterIndex
        : fullEncounterIndex == completedEncounters || findCustomDungeon;
    if (dungeonId && complete)
    {
        auto const& players = GetPlayers();
        for (const auto& itr : players)
        {
            if (auto player2 = itr.getSource())
            {
                if (dungeonId)
                {
                    if (auto grp = player2->GetGroup())
                    {
                        if (grp->isLFGGroup())
                        {
                            sLFGMgr->FinishDungeon(grp->GetGUID(), dungeonId, this);
                            break;
                        }

                        if (player)
                            if (auto guild = player->GetGuild())
                                if (grp->IsGuildGroup())
                                    guild->AddGuildNews(GUILD_NEWS_DUNGEON_ENCOUNTER, player->GetGUID(), 0, encounterId);
                    }
                }
                else
                    player2->UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_INSTANCE, static_cast<InstanceMap*>(this)->GetMaxPlayers());
            }
        }
    }

    if (instance)
    {
        instance->SetCompletedEncountersMask(completedEncounters);
        RewardDraenorMythicCompletion(*this, encounterId, type, source, player);
    }

    sLFGMgr->SetCompletedMask(groupGuid, completedEncounters);
}

void Map::AddUpdateObject(Object* obj)
{
    std::lock_guard<std::recursive_mutex> _lock(i_objectLock);
    i_objects.emplace(obj->GetGUID());
}

void Map::RemoveUpdateObject(Object* obj)
{
    std::lock_guard<std::recursive_mutex> _lock(i_objectLock);
    i_objects.erase(obj->GetGUID());
}

void Map::AddToMapWait(Object* obj)
{
    std::lock_guard<std::recursive_mutex> _objectsAddToMap_lock(m_objectsAddToMap_lock);
    i_objectsAddToMap.emplace(obj);
}

void Map::UpdateLoop(uint32 _mapID)
{
    uint32 realCurrTime = 0;
    uint32 realPrevTime = getMSTime();

    uint32 prevSleepTime = 0;

    // TC_LOG_ERROR(LOG_FILTER_WORLDSERVER, "Map::UpdateLoop Run _mapID %u thread %u", _mapID, std::this_thread::get_id());

    while (!b_isMapStop)
    {
        try
        {
            m_mapLoopCounter++;
            uint32 slepp = sWorld->getIntConfig(CONFIG_INTERVAL_MAP_SESSION_UPDATE);
            if (!Instanceable() && !CanCreatedZone() && !HavePlayers())
                slepp = 1000;

            realCurrTime = getMSTime();

            uint32 diff = getMSTimeDiff(realPrevTime, realCurrTime);

            i_timer.Update(diff);
            i_timer_se.Update(diff);

            if (i_timer_se.Passed())
            {
                uint32 _s = getMSTime();
                UpdateSessions(uint32(i_timer_se.GetCurrent()));
                m_sessionTime = GetMSTimeDiffToNow(_s);

                i_timer_se.SetCurrent(0);
            }

            if (i_timer.Passed())
            {
                uint32 _s = getMSTime();
                uint32 curr = uint32(i_timer.GetCurrent());
                Update(curr);
                DelayedUpdate(curr);
                UpdateTransport(curr);
                m_updateTime = GetMSTimeDiffToNow(_s);

                i_timer.SetCurrent(0);
            }

            if (i_timer_bp.Passed())
            {
                PopulateBattlePet(uint32(i_timer_bp.GetCurrent()));
                i_timer_bp.SetCurrent(0);
            }

            realPrevTime = realCurrTime;

            if (diff <= slepp + prevSleepTime)
            {
                prevSleepTime = slepp + prevSleepTime - diff;
                std::this_thread::sleep_for(Milliseconds(prevSleepTime));
            }
            else
                prevSleepTime = 0;
        }
        catch (std::exception& e)
        {
            // sLog->outTryCatch("\n\n//==-----------------------------------------------------------------------------------------------------==//");
            sLog->outTryCatch("Exception caught in Map::UpdateLoop %s _mapID %u InstanceId %u", e.what(), _mapID, i_InstanceId);

            if (m_currentSession)
                m_currentSession->KickPlayer();
        }
        catch (...)
        {
            // sLog->outTryCatch("\n\n//==-----------------------------------------------------------------------------------------------------==//");
            sLog->outTryCatch("Exception caught in Map::UpdateLoop _mapID %u InstanceId %u", _mapID, i_InstanceId);

            if (m_currentSession)
                m_currentSession->KickPlayer();
        }
    }

    //TC_LOG_ERROR(LOG_FILTER_WORLDSERVER, "Map::UpdateLoop Stop _mapID %u thread %u", _mapID, std::this_thread::get_id());
}

void Map::SetMapUpdateInterval()
{
    if (IsBattlegroundOrArena())
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_PVP_MAP_UPDATE));
        i_timer.Reset();
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_PVP_MAP_UPDATE));
        i_timer_obj.Reset();
    }
    else if (IsDungeon())
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_INSTANCE_UPDATE));
        i_timer.Reset();
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_INSTANCE_UPDATE));
        i_timer_obj.Reset();
    }
    else
    {
        i_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_MAPUPDATE));
        i_timer.Reset();
        i_timer_obj.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_OBJECT_UPDATE));
        i_timer_obj.Reset();
    }

    i_timer_se.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_MAP_SESSION_UPDATE));
    i_timer_se.Reset();

    i_timer_op.SetInterval(1000); // OutdoorPvP timer update
    i_timer_op.Reset();

    i_timer_bp.SetInterval(30000); // WildBattlePet timer update
    i_timer_bp.Reset();
}

uint32 Map::GetUpdateTime() const
{
    return m_updateTime;
}

uint32 Map::GetSessionTime() const
{
    return m_sessionTime;
}

void Map::AddSession(WorldSessionPtr s)
{
    if (!s || s->IsServerControlledPlayer())
        return;

    addSessQueue.add(s);
}

void Map::AddSession_(WorldSessionPtr s)
{
    if (!s)
        return;

    SessionMap::const_iterator old = m_sessions.find(s->GetAccountId());
    if (old != m_sessions.end())
        m_sessions.erase(old);

    m_sessions[s->GetAccountId()] = s;
}

/// Find a session by its id
WorldSessionPtr Map::FindSession(uint32 id) const
{
    SessionMap::const_iterator itr = m_sessions.find(id);

    if (itr != m_sessions.end())
        return itr->second;                                 // also can return NULL for kicked session
    return nullptr;
}

void Map::AddStaticTransport(StaticTransport* t)
{
    m_StaticTransports[t->GetGUID()] = t;
}

void Map::RemoveStaticTransport(StaticTransport* t)
{
    m_StaticTransports.erase(t->GetGUID());
}

void Map::UpdateTransport(uint32 diff)
{
    if (b_isMapUnload)
        return;

    for (_transportsUpdateIter = _transports.begin(); _transportsUpdateIter != _transports.end();)
    {
        WorldObject* obj = *_transportsUpdateIter;
        ++_transportsUpdateIter;

        if (!obj->IsInWorld())
            continue;

        obj->Update(diff);
    }
}

bool Map::CanCreatedZone() const
{
    return GetId() == 1220 || GetId() == 1669/* || GetId() == 1779*/;
}

bool Map::CanCreatedThread() const
{
    switch(GetId())
    {
        // case 30: // Alterac Valley
        // case 628: // Isle of Conquest
        // case 1493: // Vault of the Wardens
        // case 1477: // Halls of Valor
        // case 1466: // Darkheart Thicket
        // case 1501: // Black Rook Hold
        // case 1492: // Maw of Souls
        // case 1544: // Assault on Violet Hold
        // case 1456: // Eye of Azshara
        // case 1571: // Court of Stars
        // case 1516: // The Arcway
        // case 1458: // Neltharion's Lair
        // case 1651: // Karazhan
        // case 1520: // The Emerald Nightmare
        // case 1530: // The Nighthold
        // case 1677: // Cathedral of Eternal Night
        // case 1676: // Tomb of Sargeras
        case 1712: // Antorus, the Burning Throne
            return true;
        default:
            break;
    }
    return false;
}

bool Map::CanUnloadMap()
{
    if (IsScenario())
        return false;

    return sWorld->getBoolConfig(CONFIG_GRID_UNLOAD);
}

void Map::TerminateThread()
{
    if (threadPool)
    {
        threadPool->terminate();
        delete threadPool;
        threadPool = new ThreadPoolMap();
        threadPool->start(sWorld->getIntConfig(CONFIG_MAP_NUMTHREADS));
    }
}

void Map::AddBattlePet(Creature* creature)
{
    if (sWildBattlePetMgr->IsBattlePet(creature->GetEntry()))
        m_wildBattlePetPool[creature->GetCurrentZoneID()][creature->GetEntry()].ToBeReplaced.insert(creature);
    else if (creature->isWildBattlePet())
        sWildBattlePetMgr->EnableWildBattle(creature);
}

void Map::RemoveBattlePet(Creature* creature)
{
    if (sWildBattlePetMgr->IsBattlePet(creature->GetEntry()))
        m_wildBattlePetPool[creature->GetCurrentZoneID()][creature->GetEntry()].ToBeReplaced.erase(creature);
}

void Map::PopulateBattlePet(uint32 diff)
{
    uint32 _s = getMSTime();
    for (auto& zone : m_wildBattlePetPool)
    {
        uint16 zoneId = zone.first;
        for (auto& iter : zone.second)
        {
            uint32 entry = iter.first;
            WildPetPoolTemplate* petTemplate = sWildBattlePetMgr->GetWildPetTemplate(GetId(), zoneId, entry);
            if (!petTemplate)
                continue;

            sWildBattlePetMgr->Populate(petTemplate, &iter.second);
        }
    }
    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("Map::PopulateBattlePet mapId %u Update time - %ums diff %u", GetId(), _ms, diff);
}

void Map::DepopulateBattlePet()
{
    for (auto& zone : m_wildBattlePetPool)
        for (auto& iter : zone.second)
            sWildBattlePetMgr->Depopulate(&iter.second);
}

WildBattlePetPool* Map::GetWildBattlePetPool(Creature* creature)
{
    if (!creature)
        return nullptr;

    return &m_wildBattlePetPool[creature->GetCurrentZoneID()][creature->GetEntry()];
}

void Map::AddMaxVisible(Object* obj)
{
    if (b_isMapUnload)
        return;

    std::lock_guard<std::recursive_mutex> guard(i_MaxVisibleList_lock);
    m_MaxVisibleList.insert(obj);
}

void Map::RemoveMaxVisible(Object* obj)
{
    if (b_isMapUnload)
        return;

    std::lock_guard<std::recursive_mutex> guard(i_MaxVisibleList_lock);
    m_MaxVisibleList.erase(obj);
}
