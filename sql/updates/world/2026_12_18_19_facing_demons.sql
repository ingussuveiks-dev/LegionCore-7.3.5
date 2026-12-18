UPDATE `creature_template` SET `ScriptName` = 'npc_facing_demons_gate' WHERE `entry` = 88397 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_facing_demons_charge' WHERE `entry` = 88399 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_facing_demons_laanda' WHERE `entry` = 81530 AND `ScriptName` = '';
UPDATE `creature_template`
SET `AIName` = 'CombatAI', `spell1` = 170313, `spell2` = 171071, `spell3` = 185293
WHERE `entry` = 81697 AND `ScriptName` = '' AND `AIName` = '' AND `spell1` = 0 AND `spell2` = 0 AND `spell3` = 0;

UPDATE `gameobject_template` SET `ScriptName` = 'go_facing_demons_scroll' WHERE `entry` = 231918 AND `ScriptName` = '';
INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
 (19616932, 231918, 1116, 6719, 6909, -968.2, -1081.8, 108.0, 0.778, 0.3793, 0.9253, 120, 255, 1)
ON DUPLICATE KEY UPDATE `guid` = `gameobject`.`guid`;

-- The scroll offers Socrethar's Fury. Laanda still receives that quest.
DELETE FROM `creature_questender` WHERE `id` = 81530 AND `quest` = 35194;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (176468, 'spell_facing_demons_plant_charge');
INSERT IGNORE INTO `spell_target_position`
(`ID`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
SELECT 176468, `map`, `position_x`, `position_y`, `position_z`, `orientation`
FROM `creature` WHERE `guid` = 313066 AND `id` = 88397 AND `map` = 1116;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`,
 `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
 (18, 88397, 176468, 9, 35194, 0, 0, 0, 'Demon Gate - active Facing Demons quest'),
 (18, 88397, 176468, 41, 35194, 88396, 1, 1, 'Demon Gate - destruction credit is still outstanding');
