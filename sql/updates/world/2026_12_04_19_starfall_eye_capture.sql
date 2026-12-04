-- Restore the existing Starfall Outpost quest receiver at the native POI.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (400829, 77184, 1116, 6719, 6796, 1, 1511, 312, 66.8, 2.58, 180)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

UPDATE `creature_template` SET `ScriptName` = 'npc_starfall_khadgar' WHERE `entry` = 77184 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_watchers_den_eye' WHERE `entry` = 72783 AND `ScriptName` = '';

-- The warden's native nearby-entry selection needs the original cave eye.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 148719 AND `SourceId` = 0 AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 3 AND `ConditionValue2` = 72783;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (13, 1, 148719, 0, 0, 31, 0, 3, 72783, 0, 0, 0, '', 'Warden Chain - nearby All-Seeing Eye');

-- The non-legendary Starfall breadcrumb still exists in the Legion storyline.
DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` = 33359 AND `flags` = 0 AND `comment` = '';
