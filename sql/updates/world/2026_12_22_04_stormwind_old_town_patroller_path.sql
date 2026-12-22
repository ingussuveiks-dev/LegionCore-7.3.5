-- Reconnect the Old Town patroller to its existing 7.3.5 waypoint data.
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`)
SELECT c.`guid`, 265950, COALESCE(a.`mount`, 0), COALESCE(a.`bytes1`, 0), COALESCE(a.`bytes2`, 0),
       COALESCE(a.`emote`, 0), a.`auras`
FROM `creature` c
LEFT JOIN `creature_template_addon` a ON a.`entry` = c.`id`
JOIN (
    SELECT `id` FROM `waypoint_data` WHERE `id` = 265950
    GROUP BY `id` HAVING COUNT(*) = 8 AND MIN(`entry`) = 1976 AND MAX(`entry`) = 1976
) w ON w.`id` = c.`guid`
WHERE c.`guid` = 265950 AND c.`id` = 1976 AND c.`map` = 0 AND c.`zoneId` = 1519
  AND c.`areaId` = 5149 AND c.`MovementType` = 2
ON DUPLICATE KEY UPDATE `path_id` = IF(`creature_addon`.`path_id` = 0, 265950, `creature_addon`.`path_id`);
