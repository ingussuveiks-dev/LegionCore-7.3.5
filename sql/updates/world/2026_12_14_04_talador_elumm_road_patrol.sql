-- Elumm patrols the Talador road toward Duskfall Island for both quest variants.
-- The four 2014 guide waypoints use the 26972 WorldMapArea transform and terrain heights.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,MovementType)
VALUES (146980547,79724,1116,6662,6928,1,1,'',2627.30,1740.08,111.708,0.83,120,2);

INSERT INTO creature_addon (guid,path_id,mount,bytes1,bytes2,emote,auras)
VALUES (146980547,146980547,0,0,1,0,'');

INSERT INTO waypoint_data (id,point,position_x,position_y,position_z,move_type) VALUES
(146980547,1,2690.106,1808.645,110.823,0),
(146980547,2,2627.301,1740.077,111.708,0),
(146980547,3,2601.861,1720.400,103.621,0),
(146980547,4,2545.813,1613.075,114.714,0),
(146980547,5,2601.861,1720.400,103.621,0),
(146980547,6,2627.301,1740.077,111.708,0);
