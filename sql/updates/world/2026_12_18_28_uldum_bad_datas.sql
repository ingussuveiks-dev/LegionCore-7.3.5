UPDATE `creature_template` SET `gossip_menu_id` = 48528, `ScriptName` = 'npc_uldum_bad_datas_start'
WHERE `entry` = 48528 AND `AIName` = '' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_bad_datas_escort'
WHERE `entry` = 48547 AND `AIName` = '' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_uldum_bad_datas_receiver'
WHERE `entry` = 48558 AND `AIName` = '' AND `ScriptName` = '';

DELETE FROM `smart_scripts` WHERE `entryorguid` = 48528 AND `source_type` = 0 AND
((`id` = 0 AND `event_type` = 62 AND `action_type` = 72 AND `link` = 1) OR
 (`id` = 1 AND `event_type` = 61 AND `action_type` = 33 AND `action_param1` = 48547));

INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES (48528, 1, 48770, 26972)
ON DUPLICATE KEY UPDATE `ID` = `npc_text`.`ID`;
INSERT IGNORE INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (48528, 48528);
INSERT IGNORE INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`)
VALUES (48528, 0, 0, '', 48787, 26972);
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `Comment`)
VALUES (15, 48528, 0, 9, 0, 28403, 'Harrison - ready dialogue while Bad Datas is active');

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (202612182, 48558, 1, 5034, 5672, -8987.54, 27.3462, -17.9603, 1.57, 120)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (90430, 'spell_uldum_bad_datas_credit');
