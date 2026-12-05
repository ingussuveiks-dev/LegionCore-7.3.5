-- The native credit spell is independent of the invisible Map entry. Use the existing Legion battle-map display.
INSERT IGNORE INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`size`,`Data0`)
SELECT 502031,22,`displayId`,'Map',`size`,234183
FROM `gameobject_template` WHERE `entry`=259998 AND `type`=5 AND `displayId`=26338;

-- Place the maps beside existing assault camps, using the extracted ground height at each point.
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
 `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT sites.`guid`,map.`entry`,1220,7334,7556,1,1,phase.`phaseId`,sites.`x`,sites.`y`,sites.`z`,0,
       0,0,0,1,60,255,1
FROM (SELECT 25300730 AS `guid`,875.47 AS `x`,5538.58 AS `y`,79.6476 AS `z`
      UNION ALL SELECT 25300731,817.982,5715.82,83.9746
      UNION ALL SELECT 25300732,939.145,5874.76,98.7287) sites
JOIN `gameobject_template` map ON map.`entry`=502031 AND map.`type`=22 AND map.`Data0`=234183
JOIN `phase_definitions` phase ON phase.`zoneId`=7334 AND phase.`entry`=1701 AND phase.`phaseId`='7467'
JOIN `quest_objectives` objective ON objective.`ID`=288472 AND objective.`QuestID`=45058
    AND objective.`Type`=0 AND objective.`ObjectID`=117757 AND objective.`Amount`=1 AND objective.`Flags`=28;
