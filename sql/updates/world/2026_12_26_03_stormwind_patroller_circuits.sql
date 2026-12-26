-- Restore the archived 7.3.5 Stormwind City Patroller circuits, starting each loop at the live spawn.
START TRANSACTION;

CREATE TEMPORARY TABLE `stormwind_guard_round_bindings` (
    `guid` BIGINT UNSIGNED PRIMARY KEY, `area` INT UNSIGNED NOT NULL, `path` INT UNSIGNED NOT NULL UNIQUE,
    `points` INT UNSIGNED NOT NULL, `x` FLOAT NOT NULL, `y` FLOAT NOT NULL, `z` FLOAT NOT NULL
);
INSERT INTO `stormwind_guard_round_bindings` VALUES
(265133,1519,3138060,14,-9034.1,807.434,138.393),
(265183,5154,3138400,12,-8882.01,984.314,148.593),
(265741,5314,3145080,12,-8417.32,715.094,115.029),
(266017,1617,3141220,12,-8819.23,448.913,138.93),
(266119,5314,3143460,16,-8284.35,802.997,126.24);

CREATE TEMPORARY TABLE `stormwind_guard_round_points` (
    `id` INT UNSIGNED NOT NULL, `point` MEDIUMINT UNSIGNED NOT NULL,
    `position_x` FLOAT NOT NULL, `position_y` FLOAT NOT NULL, `position_z` FLOAT NOT NULL,
    `orientation` FLOAT NOT NULL, `delay` INT UNSIGNED NOT NULL, `entry` INT NOT NULL,
    PRIMARY KEY (`id`,`point`)
);
INSERT INTO `stormwind_guard_round_points`
(`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`) VALUES
(3138060,1,-9034.1,807.434,138.393,0,0,1976),
(3138060,2,-9034.1,807.434,138.393,2.49582,12000,1976),
(3138060,3,-9048.33,818.599,138.393,0,0,1976),
(3138060,4,-9056.62,827.274,138.393,0,0,1976),
(3138060,5,-9064.21,844.91,140.128,0,0,1976),
(3138060,6,-9066.21,868.2,140.524,0,0,1976),
(3138060,7,-9059.28,889,140.54,0,0,1976),
(3138060,8,-9048.19,903.668,140.593,0,0,1976),
(3138060,9,-9048.19,903.668,140.593,4.11898,20000,1976),
(3138060,10,-9055.5,889.243,140.44,0,0,1976),
(3138060,11,-9063.17,868.023,140.56,0,0,1976),
(3138060,12,-9062.08,848.616,140.193,0,0,1976),
(3138060,13,-9054.19,828.701,138.393,0,0,1976),
(3138060,14,-9039.76,814.233,138.393,0,0,1976),
(3138400,1,-8882.01,984.314,148.593,0,0,1976),
(3138400,2,-8882.01,984.314,148.593,2.09439,18000,1976),
(3138400,3,-8894.38,1003.39,148.593,0,0,1976),
(3138400,4,-8914.75,1012.68,148.593,0,0,1976),
(3138400,5,-8935.24,1014.32,152.025,0,0,1976),
(3138400,6,-8954.93,1008.29,152.35,0,0,1976),
(3138400,7,-8964.17,998.965,152.635,0,0,1976),
(3138400,8,-8964.17,998.965,152.635,0.767945,10000,1976),
(3138400,9,-8954.93,1008.29,152.35,0,0,1976),
(3138400,10,-8935.57,1015.06,152.076,0,0,1976),
(3138400,11,-8914.98,1012.43,148.593,0,0,1976),
(3138400,12,-8894.77,1004.38,148.593,0,0,1976),
(3145080,1,-8417.32,715.094,115.029,0,0,1976),
(3145080,2,-8435.28,700.156,115.098,0,0,1976),
(3145080,3,-8435.28,700.156,115.098,0.628318,20000,1976),
(3145080,4,-8422.67,710.502,115.098,0,0,1976),
(3145080,5,-8413.84,717.092,114.922,0,0,1976),
(3145080,6,-8405.17,723.368,114.324,0,0,1976),
(3145080,7,-8394.24,732.28,114.41,0,0,1976),
(3145080,8,-8381.44,716.314,114.748,0,0,1976),
(3145080,9,-8381.44,716.314,114.748,2.19912,16000,1976),
(3145080,10,-8389.73,727.092,114.321,0,0,1976),
(3145080,11,-8393.94,731.59,114.371,0,0,1976),
(3145080,12,-8403.7,724.245,114.139,0,0,1976),
(3141220,1,-8819.23,448.913,138.93,0,0,1976),
(3141220,2,-8819.23,448.913,138.93,2.3911,11000,1976),
(3141220,3,-8843.83,474.033,138.907,0,0,1976),
(3141220,4,-8854.68,487.203,138.883,0,0,1976),
(3141220,5,-8863.21,501.262,138.902,0,0,1976),
(3141220,6,-8872.91,511.175,138.903,0,0,1976),
(3141220,7,-8872.91,511.175,138.903,5.58505,20000,1976),
(3141220,8,-8858.91,500.276,138.902,0,0,1976),
(3141220,9,-8850.22,489.236,138.9,0,0,1976),
(3141220,10,-8840.06,476.578,138.847,0,0,1976),
(3141220,11,-8831.41,467.128,138.935,0,0,1976),
(3141220,12,-8821.76,456.269,138.955,0,0,1976),
(3143460,1,-8284.35,802.997,126.24,0,0,1976),
(3143460,2,-8289.78,793.363,127.898,0,0,1976),
(3143460,3,-8289.78,793.363,127.898,0.977384,0,1976),
(3143460,4,-8277.72,813.681,123.463,0,0,1976),
(3143460,5,-8267.59,827.589,119.64,0,0,1976),
(3143460,6,-8254.39,840.236,111.059,0,0,1976),
(3143460,7,-8247.42,847.557,108.478,0,0,1976),
(3143460,8,-8232.86,865.71,106.07,0,0,1976),
(3143460,9,-8224.96,878.291,106.383,0,0,1976),
(3143460,10,-8219.1,891.293,106.698,0,0,1976),
(3143460,11,-8219.1,891.293,106.698,4.36332,11000,1976),
(3143460,12,-8232.23,869.372,106.138,0,0,1976),
(3143460,13,-8245.39,850.807,108.246,0,0,1976),
(3143460,14,-8255.57,839.934,111.595,0,0,1976),
(3143460,15,-8266.31,829.708,118.399,0,0,1976),
(3143460,16,-8272.24,823.774,121.045,0,0,1976);

INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`entry`)
SELECT p.`id`,p.`point`,p.`position_x`,p.`position_y`,p.`position_z`,p.`orientation`,p.`delay`,p.`entry`
FROM `stormwind_guard_round_points` p
JOIN `stormwind_guard_round_bindings` b ON b.`path`=p.`id`
JOIN `creature` c ON c.`guid`=b.`guid` AND c.`areaId`=b.`area`
LEFT JOIN `creature_addon` a ON a.`guid`=c.`guid`
WHERE c.`id`=1976 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2 AND c.`position_x`=b.`x` AND c.`position_y`=b.`y` AND c.`position_z`=b.`z`
  AND COALESCE(a.`path_id`,0) IN (0,b.`path`)
ON DUPLICATE KEY UPDATE `point`=`waypoint_data`.`point`;

INSERT INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
SELECT c.`guid`,b.`path`,COALESCE(t.`mount`,0),COALESCE(t.`bytes1`,0),COALESCE(t.`bytes2`,0),COALESCE(t.`emote`,0),t.`auras`
FROM `stormwind_guard_round_bindings` b
JOIN `creature` c ON c.`guid`=b.`guid` AND c.`areaId`=b.`area`
LEFT JOIN `creature_template_addon` t ON t.`entry`=c.`id`
JOIN (
    SELECT w.`id`,COUNT(*) AS total,COUNT(p.`point`) AS matching FROM `waypoint_data` w
    LEFT JOIN `stormwind_guard_round_points` p ON p.`id`=w.`id` AND p.`point`=w.`point`
      AND p.`position_x`=w.`position_x` AND p.`position_y`=w.`position_y` AND p.`position_z`=w.`position_z`
      AND p.`orientation`=w.`orientation` AND p.`delay`=w.`delay` AND p.`entry`=w.`entry`
      AND w.`move_type`=0 AND w.`speed`=0 AND w.`delay_chance`=0 AND w.`action`=0 AND w.`action_chance`=100 AND w.`wpguid`=0
    WHERE w.`id` IN (3138060,3138400,3145080,3141220,3143460)
    GROUP BY w.`id`
) exact_round ON exact_round.`id`=b.`path` AND exact_round.total=b.`points` AND exact_round.matching=b.`points`
WHERE c.`id`=1976 AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2 AND c.`position_x`=b.`x` AND c.`position_y`=b.`y` AND c.`position_z`=b.`z`
ON DUPLICATE KEY UPDATE `path_id`=IF(`creature_addon`.`path_id`=0,b.`path`,`creature_addon`.`path_id`);

DROP TEMPORARY TABLE `stormwind_guard_round_points`;
DROP TEMPORARY TABLE `stormwind_guard_round_bindings`;
COMMIT;
