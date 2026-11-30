START TRANSACTION;

-- Use the matching Legion quest POI and the extracted chapel floor.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190042,45417,0,139,2268,1,1,'',2303.0,-5260.0,82.174,4.35,120,0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45417 AND `map`=0 AND `areaId`=2268)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=45417 AND `quest`=27527)
  AND EXISTS (SELECT 1 FROM `quest_poi_points` WHERE `QuestID`=27527 AND `Idx1`=0 AND `Idx2`=0 AND `X`=2303 AND `Y`=-5260);

COMMIT;
