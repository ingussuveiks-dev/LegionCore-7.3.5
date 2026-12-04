-- Captive at the authored objective POI, with its existing chains, moonbeam and gossip.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (400830, 72871, 1116, 6719, 6796, 1, 1533, 346, 65.8, 4.1, 180)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

UPDATE `creature_template` SET `ScriptName` = 'npc_starfall_captive' WHERE `entry` = 72871 AND `ScriptName` = '';
UPDATE `creature_template` SET `VehicleId` = 3000, `spell1` = 146419, `spell2` = 146420, `ScriptName` = 'npc_starfall_compulsion'
WHERE `entry` = 72906 AND `VehicleId` = 0 AND `spell1` = 0 AND `spell2` = 0 AND `ScriptName` = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (146419, 'spell_starfall_compulsion_action'), (146420, 'spell_starfall_compulsion_action')
ON DUPLICATE KEY UPDATE `spell_id` = `spell_script_names`.`spell_id`;

UPDATE `spell_scene` SET `ScriptName` = 'scene_starfall_portents'
WHERE `MiscValue` = 276 AND `SceneScriptPackageID` = 567 AND COALESCE(`ScriptName`, '') = '';

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (15, 15802, 0, 0, 0, 9, 0, 33112, 0, 0, 0, 0, '', 'Ominous Portents - active quest for the captive gossip')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;
