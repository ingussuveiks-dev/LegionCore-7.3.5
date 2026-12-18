UPDATE `creature_template` SET `ScriptName` = 'npc_townlong_sha_reward_taoshi'
WHERE `entry` = 62802 AND `AIName` = '' AND `ScriptName` = '';

-- Retain the original death-triggered Taoshi and permit its cleanup.
UPDATE `smart_scripts` SET `action_param2` = 3, `action_param3` = 180000
WHERE `entryorguid` = 62541 AND `source_type` = 0 AND `id` = 2 AND `event_type` = 6 AND
`action_type` = 12 AND `action_param1` = 62802 AND `action_param2` = 8;

-- Recovery for players whose legitimate completed quest outlasts the death scene.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (202612184, 62802, 870, 5842, 6196, 1402.58, 4423.08, 86.52, 1.4, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
