-- Use the original Alliance banner to start Khadgar's personal portal sequence.
UPDATE `gameobject_template` SET `AIName` = '', `ScriptName` = 'go_lunarfall_portal_banner' WHERE `entry` = 230280;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 230280 AND `source_type` = 1 AND `id` IN (0, 1) AND `event_type` = 64 AND `action_type` = 33;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_lunarfall_portal_khadgar' WHERE `entry` = 82125;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_lunarfall_portal_baros' WHERE `entry` = 79436;
