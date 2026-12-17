-- Recover two absent quest receivers at their archived Pandaria positions.
-- 29909 remains a delivery to Ang; Trixel retains the existing fuel and iron relations.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620001,56207,870,5805,5939,1,1,'',435.889,-523.404,243.888,4.06074,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE id=56207 AND map=870)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620001);

INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620002,67535,870,6134,6612,1,1,'',-1855.79,2301.39,9.61424,1.58704,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE id=67535 AND map=870)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620002);
