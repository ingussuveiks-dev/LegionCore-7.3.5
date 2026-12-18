UPDATE `creature_template` SET `ScriptName` = 'npc_kun_lai_neverest_cart', `spell1` = 115660, `spell2` = 115759,
`minlevel` = 88, `maxlevel` = 88
WHERE `entry` = 60001 AND `AIName` = '' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_kun_lai_neverest_turnin'
WHERE `entry` = 60175 AND `AIName` = '' AND `ScriptName` = '';

-- The stationary click target launches a personal moving cart.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 60094 AND `spell_id` = 46598;
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `Comment`)
VALUES (18, 60094, 120741, 9, 0, 30487, 'Ji-Lu cart - click with active Neverest escort');

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
(202612185, 60094, 870, 5841, 6085, 3046, 1252, 654.943, 0.94, 120),
(202612186, 60175, 870, 5841, 6186, 3572, 1830.5, 878.015, 3.9, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

INSERT INTO `spell_target_position`
(`ID`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (120741, 870, 3046, 1252, 654.943, 0.94)
ON DUPLICATE KEY UPDATE `ID` = `spell_target_position`.`ID`;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (120741, 'spell_kun_lai_neverest_start_cart');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `Comment`)
VALUES (13, 1, 115660, 31, 0, 3, 60138, 'Spiced Punch targets Knucklethump Attackers');
