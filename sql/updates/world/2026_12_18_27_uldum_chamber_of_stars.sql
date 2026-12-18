-- The original world destination is the exterior camera, above the walkable exit.
INSERT INTO `spell_target_position`
(`ID`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (89322, 1, -9328.38, -1590.56, 130.016, 0)
ON DUPLICATE KEY UPDATE `ID` = `spell_target_position`.`ID`;

-- Item spell 89314 requires the existing Ancient Mechanism focus 1690.
INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
 `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
VALUES (202612181, 206023, 1, 5034, 5431, 1, 1, -9310.85, -1552.06, -169.209, 0, 0, 0, 0, 1, 120, 255, 1)
ON DUPLICATE KEY UPDATE `guid` = `gameobject`.`guid`;

UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_stars_camera'
WHERE `entry` = 46289 AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_stars_harrison'
WHERE `entry` = 48034 AND `ScriptName` = '';

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (19616942, 48034, 1, 5034, 5423, -9323.75, -1587.1, 65.4516, 4.75, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((89314, 'spell_uldum_orbs_of_the_stars'), (89314, 'aura_uldum_orbs_of_the_stars'), (89324, 'spell_uldum_stars_credit'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(89314, 'spell_uldum_orbs_of_the_stars'), (89314, 'aura_uldum_orbs_of_the_stars'), (89324, 'spell_uldum_stars_credit');
