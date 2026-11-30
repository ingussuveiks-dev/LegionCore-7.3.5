START TRANSACTION;

-- Tarenar's Plaguewood receiver and questgiver is missing from the road.
-- The matching Legion Blind Fury quest POI gives X/Y; Z comes from the extracted terrain.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190041,45729,0,139,2277,1,1,'',3131.0,-3397.0,139.778,4.4,120,0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45729 AND `map`=0 AND `areaId`=2277)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `quest`=27524 AND `id`=45729)
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `quest`=27525 AND `id`=45729)
  AND EXISTS (SELECT 1 FROM `quest_poi_points` WHERE `QuestID`=27524 AND `Idx1`=0 AND `Idx2`=0 AND `X`=3131 AND `Y`=-3397);

COMMIT;
