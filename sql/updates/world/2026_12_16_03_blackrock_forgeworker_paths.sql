-- Reconnect the six Forgeworkers to the recorded paths belonging to their spawn GUIDs.
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`)
SELECT c.`guid`, c.`guid`, t.`mount`, t.`bytes1`, t.`bytes2`, t.`emote`, t.`auras`
FROM `creature` c
JOIN `creature_template_addon` t ON t.`entry` = c.`id`
WHERE c.`guid` IN (258941, 259005, 259008, 259020, 259021, 259250)
  AND c.`id` = 81367 AND c.`map` = 1265 AND c.`areaId` = 7043 AND c.`MovementType` = 2
  AND EXISTS (SELECT 1 FROM `waypoint_data` w WHERE w.`id` = c.`guid` AND w.`entry` = c.`id`)
ON DUPLICATE KEY UPDATE `path_id` = `creature_addon`.`path_id`;
