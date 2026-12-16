START TRANSACTION;

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `curhealth`, `spawntimesecs`)
VALUES
(19616250, 66383, 870, 5785, 5853, -772.682, -1748.49, 12.8537, 1.84081, 1, 180),
(19616251, 66384, 870, 5785, 5853, -819.253, -1762.69, 11.2071, 3.22703, 1, 180),
(19616252, 66396, 870, 5785, 5853, -833.631, -1798.49, 4.62255, 1.60125, 1, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_gatrul_confrontation'
WHERE `entry` IN (66396,66406) AND `ScriptName` = '' AND `AIName` = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (130546, 'spell_jade_forest_sully_flaregun')
ON DUPLICATE KEY UPDATE `ScriptName` = `spell_script_names`.`ScriptName`;

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(13, 1, 130546, 0, 0, 31, 0, 3, 66383, 0, 0, 0, '', 'Sully flaregun selects the first barricade'),
(13, 1, 130546, 0, 1, 31, 0, 3, 66384, 0, 0, 0, '', 'Sully flaregun selects the second barricade')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

COMMIT;
