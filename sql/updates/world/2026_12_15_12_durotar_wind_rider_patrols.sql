-- Bind the captured Durotar patrol paths and the Orgrimmar wyvern to these four riders.
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`)
SELECT c.`guid`, c.`guid`, 17719, 0, 0, 0, NULL
FROM `creature` c
LEFT JOIN `creature_addon` a ON a.`guid` = c.`guid`
WHERE c.`guid` IN (264588, 264589, 264592, 264594)
  AND c.`id` = 114066 AND c.`map` = 1 AND c.`areaId` = 4982 AND c.`MovementType` = 2
  AND a.`guid` IS NULL;
