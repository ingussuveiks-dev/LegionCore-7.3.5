-- Place the original missing campaign receivers at their 26972 hand-in POIs.
-- Jeanine and Rexxar stand just off the marker to avoid the existing actors there.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620008,77928,1116,6720,7014,1,1,'',6027,2725,209.637,2.2,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1116 AND id=77928)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620008);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620009,83051,1116,6755,7469,1,1,'',3523,6476,43.642,4.0,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1116 AND id=83051)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620009);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620010,77982,1116,6719,6910,1,1,'',-1016,-1699,7.879,1.2,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1116 AND id=77982)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620010);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620011,83823,1116,6662,7157,1,1,'',3168,754,81.320,3.8,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=1116 AND id=83823)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011);
