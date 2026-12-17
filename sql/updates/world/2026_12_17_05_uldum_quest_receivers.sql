-- Restore the two Uldum receivers at the native quest POI coordinates.
-- The 26972 collision maps place Harrison on the upper Obelisk platform.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620006,46978,1,5034,5597,1,1,'',-10386,-282,336.644,2.4,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1 AND id=46978)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620006);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620007,46883,1,5034,5500,1,1,'',-9984,-1248,41.908,0.7,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1 AND id=46883)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620007);
