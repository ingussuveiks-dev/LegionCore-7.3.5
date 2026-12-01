START TRANSACTION;

-- Convert the native ride and interrogation points of interest to placements on the Northpass floor.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190073,45729,0,139,2275,1,1,'',3155.0,-4325.0,131.394,4.0,120,0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45729 AND `map`=0 AND `areaId`=2275)
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=45729 AND `quest`=27522)
  AND EXISTS (SELECT 1 FROM `quest_poi_points` WHERE `QuestID`=27489 AND `Idx1`=0 AND `Idx2`=0 AND `X`=3155 AND `Y`=-4325);

INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190074,45417,0,139,2275,1,1,'',3162.0,-4325.0,132.354,4.0,120,0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45417 AND `map`=0 AND `areaId`=2275)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=45417 AND `quest`=27522)
  AND EXISTS (SELECT 1 FROM `quest_poi_points` WHERE `QuestID`=27522 AND `Idx1`=1 AND `Idx2`=0 AND `X`=3162 AND `Y`=-4325);

-- The original BroadcastText rows provide the localized lines to the player receiving each kill.
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
SELECT 17878,p.line,0,'',12,0,100,p.broadcast,'Scourge Siege Engineer - Beat it Out of Them'
FROM (SELECT 0 AS line,45873 AS broadcast UNION ALL SELECT 1,45874 UNION ALL SELECT 2,45875
      UNION ALL SELECT 3,45877 UNION ALL SELECT 4,45878 UNION ALL SELECT 5,45879) p
WHERE EXISTS (SELECT 1 FROM `quest_objectives` WHERE `QuestID`=27522 AND `ObjectID`=17878 AND `Amount`=6)
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=17878 AND `GroupID`=p.line);

COMMIT;
