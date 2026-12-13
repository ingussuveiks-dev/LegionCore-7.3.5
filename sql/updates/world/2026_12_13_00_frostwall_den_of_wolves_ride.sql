-- Den of Wolves boards the player on the original Rylak after the Frostwall transfer.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_den_of_wolves_departure' WHERE `entry` = 78320;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_den_of_wolves_flight' WHERE `entry` = 78322;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 78320 AND `source_type` = 0 AND `id` IN (0, 1, 2) AND `event_type` = 73;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 78320 AND `SourceGroup` IN (1, 2, 3) AND `ConditionValue1` = 34379;
DELETE FROM `spell_script_names` WHERE `spell_id` = 158062 AND `ScriptName` = 'spell_den_of_wolves_ride';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (158062, 'spell_den_of_wolves_ride');
UPDATE `spell_scene` SET `ScriptName` = 'scene_den_of_wolves' WHERE `MiscValue` = 607 AND `SceneScriptPackageID` = 793;
