-- The original Aggra gossip leads to the native teleport and the Uldum bluff.
UPDATE `creature_template` SET `ScriptName` = 'npc_slashing_winds_aggra'
WHERE `entry` = 54312 AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_slashing_winds_bluff'
WHERE `entry` IN (53519, 53524) AND `ScriptName` = '';

INSERT IGNORE INTO `spell_target_position`
(`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (100509, 1, -11694.9, -513.4, 122.35, 3.9);

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`)
VALUES
(19616937, 53524, 1, 5034, 5824, -11700.4, -508.4, 120.7, 5.57, 180),
(19616938, 53519, 1, 5034, 5824, -11697.0, -511.7, 121.74, 2.37, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
