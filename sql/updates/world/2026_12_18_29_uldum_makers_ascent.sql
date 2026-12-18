UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_makers_ascent_start'
WHERE `entry` = 48698 AND `AIName` = '' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_makers_ascent_camera'
WHERE `entry` = 50392 AND `AIName` = '' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_makers_ascent_receiver'
WHERE `entry` = 47158 AND `AIName` = '' AND `ScriptName` = '';

-- Legion quest POI at the lower approach to the summit, on the ground by the landslide.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (202612183, 47158, 1, 5034, 5671, -8681, 204, 338.874, 2.33, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
