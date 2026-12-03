-- A Taste of Iron uses the original scene, seating aura and client weapon bar.
UPDATE `spell_area`
SET `quest_start_status` = 8, `quest_end` = 0, `quest_end_status` = 0
WHERE `area` = 7025 AND `quest_start` = 34445 AND `quest_end` = 34445
 AND `quest_start_status` = 10 AND `quest_end_status` = 64
 AND ((`spell` = 161523 AND `autocast` = 1) OR (`spell` IN (161527, 164042) AND `autocast` = 0));

UPDATE `gameobject_template` SET `ScriptName` = 'go_wod_worldbreaker_turret'
WHERE `entry` = 231261 AND `type` = 10 AND `Data10` = 164042 AND COALESCE(`ScriptName`, '') = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `shot`.`id`, 'spell_worldbreaker_shot' FROM (SELECT 161198 AS `id` UNION ALL SELECT 161500) AS `shot`
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = `shot`.`id` AND `ScriptName` = 'spell_worldbreaker_shot');

-- Credit from package 871 is now checked against the player's native shot.
DELETE FROM `spell_scene_event` WHERE `MiscValue` = 689 AND `Event` = 'Credit' AND `trigerSpell` = 0 AND `MonsterCredit` = 80016;

-- Match the authored native override entries 526/527 for the duration of the seating aura.
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 164042, 'spell_worldbreaker_seat'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = 164042 AND `ScriptName` = 'spell_worldbreaker_seat');
