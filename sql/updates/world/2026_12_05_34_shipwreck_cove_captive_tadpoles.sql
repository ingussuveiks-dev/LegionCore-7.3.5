-- Place three of the native, combat-immune Captured Tadpoles inside each restored cage.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
 `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 25300616+(cage.`guid`-25300600)*3+slot.`number`,captive.`entry`,cage.`map`,cage.`zoneId`,cage.`areaId`,
       cage.`spawnMask`,cage.`phaseMask`,cage.`PhaseId`,
       cage.`position_x`+slot.`offsetX`,cage.`position_y`+slot.`offsetY`,cage.`position_z`,cage.`orientation`,cage.`spawntimesecs`
FROM `gameobject` cage
JOIN `creature_template` captive ON captive.`entry`=119630 AND (captive.`unit_flags` & 768)=768
CROSS JOIN (SELECT 0 AS `number`,-0.45 AS `offsetX`,-0.30 AS `offsetY`
            UNION ALL SELECT 1,0.45,-0.30
            UNION ALL SELECT 2,0,0.40) slot
WHERE cage.`guid` BETWEEN 25300600 AND 25300602 AND cage.`id`=268380
  AND cage.`map`=1220 AND cage.`areaId`=7883 AND cage.`PhaseId`='7466';
