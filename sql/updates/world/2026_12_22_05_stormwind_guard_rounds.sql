-- Stormwind guards with matching two-stop circuits in TDB 735.00.
START TRANSACTION;

CREATE TEMPORARY TABLE `stormwind_guard_round_bindings` (
    `guid` BIGINT UNSIGNED PRIMARY KEY, `area` INT UNSIGNED NOT NULL, `path` INT UNSIGNED NOT NULL UNIQUE
);
INSERT INTO `stormwind_guard_round_bindings` VALUES
(265185,5154,3138550), (265202,5154,3140150), (265901,5149,3143310), (265910,5149,3142530);

CREATE TEMPORARY TABLE `stormwind_guard_round_points` (
    `id` INT UNSIGNED NOT NULL, `point` MEDIUMINT UNSIGNED NOT NULL,
    `position_x` FLOAT NOT NULL, `position_y` FLOAT NOT NULL, `position_z` FLOAT NOT NULL,
    `orientation` FLOAT NOT NULL, `delay` INT UNSIGNED NOT NULL, `entry` INT NOT NULL,
    PRIMARY KEY (`id`,`point`)
);
INSERT INTO `stormwind_guard_round_points`
(`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`) VALUES
(3138550,1,-8858.68,934.042,101.989,0,0,68),
(3138550,2,-8858.68,934.042,101.989,5.18363,38000,68),
(3138550,3,-8891.83,915.7,110.588,0,0,68),
(3138550,4,-8891.83,915.7,110.588,5.35816,38000,68),
(3140150,1,-8908.29,785.601,88.1807,0,0,68),
(3140150,2,-8908.29,785.601,88.1807,0.715585,38000,68),
(3140150,3,-8885.14,756.491,95.6911,0,0,68),
(3140150,4,-8885.14,756.491,95.6911,0.733038,38000,68),
(3143310,1,-8640.46,479.21,102.553,0,0,68),
(3143310,2,-8640.46,479.21,102.553,2.32129,38000,68),
(3143310,3,-8610.83,502.576,103.423,0,0,68),
(3143310,4,-8610.83,502.576,103.423,2.30383,38000,68),
(3142530,1,-8722.11,506.99,96.6184,0,0,68),
(3142530,2,-8722.11,506.99,96.6184,0.541052,38000,68),
(3142530,3,-8698.25,476.49,95.4213,0,0,68),
(3142530,4,-8698.25,476.49,95.4213,0.593412,0,68);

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
    WHERE w.`id` IN (3138550,3140150,3142530,3143310)
    GROUP BY w.`id` HAVING COUNT(*)=4 AND COUNT(p.`point`)=4
) exact_round ON exact_round.`id`=b.`path`
WHERE c.`id`=68 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2
ON DUPLICATE KEY UPDATE `path_id`=IF(`creature_addon`.`path_id`=0,b.`path`,`creature_addon`.`path_id`);

DROP TEMPORARY TABLE `stormwind_guard_round_points`;
DROP TEMPORARY TABLE `stormwind_guard_round_bindings`;
COMMIT;
