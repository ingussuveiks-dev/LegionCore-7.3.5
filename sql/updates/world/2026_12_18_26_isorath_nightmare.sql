-- Restore the Legion 735.00 teleport destinations for Iso'rath and the nightmare.
INSERT INTO `spell_target_position`
(`ID`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES
(89471, 730, 847.207, 1040.03, -5.66212, 0),
(89651, 730, 928.285, 826.519, 52.9494, 0),
(89659, 0, -2738.46, -5003.31, -127.314, 0)
ON DUPLICATE KEY UPDATE `ID` = `spell_target_position`.`ID`;

UPDATE `creature_template` SET `ScriptName` = 'npc_isorath_yevaa'
WHERE `entry` IN (47991, 48059) AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_isorath_nightmare_blood'
WHERE `entry` = 47994 AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_isorath_nightmare_thrall'
WHERE `entry` = 48051 AND `ScriptName` = '';

DELETE FROM `spell_script_names` WHERE `spell_id` = 89627 AND `ScriptName` = 'spell_isorath_nightmare_breath';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (89627, 'spell_isorath_nightmare_breath');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (89470, 89471, 89657, 89659) AND `ScriptName` = 'spell_isorath_nightmare_transition';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(89470, 'spell_isorath_nightmare_transition'), (89471, 'spell_isorath_nightmare_transition'),
(89657, 'spell_isorath_nightmare_transition'), (89659, 'spell_isorath_nightmare_transition');

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`)
VALUES (19616941, 48059, 0, 4922, 5664, '327', -2740.83, -5004.54, -127.062, 0.296706, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
