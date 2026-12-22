-- Trade District, Dwarven District, Keep and adjacent canal guards with matching TDB 735.00 circuits.
START TRANSACTION;

CREATE TEMPORARY TABLE `stormwind_guard_round_bindings` (
    `guid` BIGINT UNSIGNED PRIMARY KEY, `area` INT UNSIGNED NOT NULL, `path` INT UNSIGNED NOT NULL UNIQUE
);
INSERT INTO `stormwind_guard_round_bindings` VALUES
(265245,5148,3140480), (265335,5151,3137580), (265759,5150,3146300),
(265787,5150,3144210), (266033,5390,3141190), (266160,5151,3140690);

CREATE TEMPORARY TABLE `stormwind_guard_round_points` (
    `id` INT UNSIGNED NOT NULL, `point` MEDIUMINT UNSIGNED NOT NULL,
    `position_x` FLOAT NOT NULL, `position_y` FLOAT NOT NULL, `position_z` FLOAT NOT NULL,
    `orientation` FLOAT NOT NULL, `delay` INT UNSIGNED NOT NULL, `entry` INT NOT NULL,
    PRIMARY KEY (`id`,`point`)
);
INSERT INTO `stormwind_guard_round_points`
(`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`) VALUES
(3140480,1,-8824.81,683.625,97.1527,0,0,68),
(3140480,2,-8824.81,683.625,97.1527,3.54302,38000,68),
(3140480,3,-8840.42,717.938,97.7169,0,0,68),
(3140480,4,-8840.42,717.938,97.7169,3.52556,38000,68),
(3137580,1,-8677.32,875.776,97.1262,0,0,68),
(3137580,2,-8677.32,875.776,97.1262,3.85718,38000,68),
(3137580,3,-8653.88,846.043,97.0388,0,0,68),
(3137580,4,-8653.88,846.043,97.0388,3.89208,38000,68),
(3146300,1,-8471,685.602,99.5979,0,0,68),
(3146300,2,-8471,685.602,99.5979,0.663225,38000,68),
(3146300,3,-8447.56,655.849,93.387,0,0,68),
(3146300,4,-8447.56,655.849,93.387,0.680678,0,68),
(3144210,1,-8510.24,525.635,98.3494,0,0,68),
(3144210,2,-8510.24,525.635,98.3494,2.21657,38000,68),
(3144210,3,-8539.5,502.309,98.6891,0,0,68),
(3144210,4,-8539.5,502.309,98.6891,2.23402,0,68),
(3141190,1,-8765.54,607.7,97.0107,0,0,68),
(3141190,2,-8765.54,607.7,97.0107,3.83972,38000,68),
(3141190,3,-8738.67,580.521,97.6671,0,0,68),
(3141190,4,-8738.67,580.521,97.6671,3.89208,0,68),
(3140690,1,-8693.63,715.87,97.0443,0,0,68),
(3140690,2,-8693.63,715.87,97.0443,2.25148,38000,68),
(3140690,3,-8664.26,739.443,96.9903,0,0,68),
(3140690,4,-8664.26,739.443,96.9903,2.23402,38000,68);

INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`)
SELECT p.`id`,p.`point`,p.`position_x`,p.`position_y`,p.`position_z`,p.`orientation`,p.`delay`,p.`entry`
FROM `stormwind_guard_round_points` p
JOIN `stormwind_guard_round_bindings` b ON b.`path`=p.`id`
JOIN `creature` c ON c.`guid`=b.`guid` AND c.`areaId`=b.`area`
LEFT JOIN `creature_addon` a ON a.`guid`=c.`guid`
WHERE c.`id`=68 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2
  AND COALESCE(a.`path_id`,0) IN (0,b.`path`)
ON DUPLICATE KEY UPDATE `point`=`waypoint_data`.`point`;

INSERT INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
SELECT c.`guid`,b.`path`,COALESCE(t.`mount`,0),COALESCE(t.`bytes1`,0),COALESCE(t.`bytes2`,0),COALESCE(t.`emote`,0),t.`auras`
FROM `stormwind_guard_round_bindings` b
JOIN `creature` c ON c.`guid`=b.`guid` AND c.`areaId`=b.`area`
LEFT JOIN `creature_template_addon` t ON t.`entry`=c.`id`
JOIN (
    SELECT w.`id` FROM `waypoint_data` w
    LEFT JOIN `stormwind_guard_round_points` p ON p.`id`=w.`id` AND p.`point`=w.`point`
      AND p.`position_x`=w.`position_x` AND p.`position_y`=w.`position_y` AND p.`position_z`=w.`position_z`
      AND p.`orientation`=w.`orientation` AND p.`delay`=w.`delay` AND p.`entry`=w.`entry`
      AND w.`move_type`=0 AND w.`speed`=0 AND w.`delay_chance`=0 AND w.`action`=0
    WHERE w.`id` IN (3140480,3137580,3146300,3144210,3141190,3140690)
    GROUP BY w.`id` HAVING COUNT(*)=4 AND COUNT(p.`point`)=4
) exact_round ON exact_round.`id`=b.`path`
WHERE c.`id`=68 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2
ON DUPLICATE KEY UPDATE `path_id`=IF(`creature_addon`.`path_id`=0,b.`path`,`creature_addon`.`path_id`);

DROP TEMPORARY TABLE `stormwind_guard_round_points`;
DROP TEMPORARY TABLE `stormwind_guard_round_bindings`;
COMMIT;
