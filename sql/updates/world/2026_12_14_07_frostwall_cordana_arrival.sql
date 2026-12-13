-- Vouchsafe Our Arrival starts the level-94 Frostfire chapter with Cordana next to the Frostwall bulletin board.
UPDATE quest_template SET MinLevel=94 WHERE ID=34209 AND MinLevel=90;

-- WoD Hellscream quest run @CGUID+48719 and @CGUID+53926.
-- All three Frostwall variants use the same bulletin-board area and ground height.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980549,79252,1152,7004,7096,2,1,'',5643.34,4537.86,118.986,5.7148,120),
(146980550,79252,1330,7004,7210,2,1,'',5643.34,4537.86,118.986,5.7148,120),
(146980551,79252,1153,7004,7103,2,1,'',5643.34,4537.86,118.986,5.7148,120),
(146980552,72814,1116,6720,6742,1,1,'',7612.44,5582.68,122.039,6.23514,120);
