UPDATE `creature_template` SET `ScriptName` = 'npc_kun_lai_burlap_guide'
WHERE `entry` = 59556 AND `AIName` = '' AND `ScriptName` = '';

-- Brother Trailscenter's original MoP spawn, checked against the Legion waystation.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (202612187, 59703, 870, 5841, 6111, 2788.24, 1606.6, 655.38, 5.93192, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (114516, 'spell_kun_lai_burlap_waystation_blessing');
