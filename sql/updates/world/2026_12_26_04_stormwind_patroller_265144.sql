-- Restart the original 265144 circuit at the spawn and route both stairway legs along the 26972 navmesh.
START TRANSACTION;

CREATE TEMPORARY TABLE `stormwind_patroller_265144_points` (
    `point` MEDIUMINT UNSIGNED PRIMARY KEY,
    `position_x` FLOAT NOT NULL, `position_y` FLOAT NOT NULL, `position_z` FLOAT NOT NULL,
    `orientation` FLOAT NOT NULL DEFAULT 0, `delay` INT UNSIGNED NOT NULL DEFAULT 0
);
INSERT INTO `stormwind_patroller_265144_points`
(`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`) VALUES
(1,-9011.56,778.205,137.193,0,0),
(2,-9016.52,790.815,138.004,0,0),
(3,-9016.52,790.815,138.004,5.14872,11000),
(4,-9005.79,771.358,134.272,0,0),
(5,-9002.66602,767.99988,132.64719,0,0),
(6,-8995.19922,761.33325,131.44478,0,0),
(7,-8979.82,751.514,126.193,0,0),
(8,-8969.11,747.618,126.193,0,0),
(9,-8969.11,747.618,126.193,2.87979,17000),
(10,-8972.82031,749.11224,126.10194,0,0),
(11,-8976.53027,750.60645,126.10194,0,0),
(12,-8980.24023,752.10065,126.10194,0,0),
(13,-8983.95117,753.59479,126.87764,0,0),
(14,-8987.66113,755.08899,128.26672,0,0),
(15,-8991.37207,756.58313,129.55481,0,0),
(16,-8995.08203,758.07739,130.74979,0,0),
(17,-8997.55,759.071,131.732,0,0),
(18,-9003.54,764.872,132.221,0,0);

INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`)
SELECT 3138730,p.`point`,p.`position_x`,p.`position_y`,p.`position_z`,p.`orientation`,p.`delay`,1976
FROM `stormwind_patroller_265144_points` p
JOIN `creature` c ON c.`guid`=265144
LEFT JOIN `creature_addon` a ON a.`guid`=c.`guid`
LEFT JOIN `creature_template_addon` t ON t.`entry`=c.`id`
WHERE c.`id`=1976 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`areaId`=5154 AND c.`MovementType`=2
  AND ABS(c.`position_x` + 9011.56)<0.01 AND ABS(c.`position_y` - 778.205)<0.01 AND ABS(c.`position_z` - 137.193)<0.01
  AND COALESCE(a.`path_id`,0) IN (0,3138730) AND COALESCE(t.`path_id`,0)=0
ON DUPLICATE KEY UPDATE `point`=`waypoint_data`.`point`;

INSERT INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
SELECT c.`guid`,3138730,COALESCE(t.`mount`,0),COALESCE(t.`bytes1`,0),COALESCE(t.`bytes2`,0),COALESCE(t.`emote`,0),t.`auras`
FROM `creature` c
LEFT JOIN `creature_template_addon` t ON t.`entry`=c.`id`
WHERE c.`guid`=265144 AND c.`id`=1976 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`areaId`=5154 AND c.`MovementType`=2
  AND ABS(c.`position_x` + 9011.56)<0.01 AND ABS(c.`position_y` - 778.205)<0.01 AND ABS(c.`position_z` - 137.193)<0.01
  AND COALESCE(t.`path_id`,0)=0
  AND (
      SELECT COUNT(*)=18 AND COUNT(p.`point`)=18
      FROM `waypoint_data` w
      LEFT JOIN `stormwind_patroller_265144_points` p ON p.`point`=w.`point`
        AND p.`position_x`=w.`position_x` AND p.`position_y`=w.`position_y` AND p.`position_z`=w.`position_z`
        AND p.`orientation`=w.`orientation` AND p.`delay`=w.`delay`
        AND w.`entry`=1976 AND w.`move_type`=0 AND w.`speed`=0 AND w.`delay_chance`=0
        AND w.`action`=0 AND w.`action_chance`=100 AND w.`wpguid`=0
      WHERE w.`id`=3138730
  )
ON DUPLICATE KEY UPDATE `path_id`=IF(`creature_addon`.`path_id`=0,3138730,`creature_addon`.`path_id`);

DROP TEMPORARY TABLE `stormwind_patroller_265144_points`;
COMMIT;
