-- The Examinant opens the Terrace after the crystals and all three inspections.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,24694,0,0,8,0,24720,0,0,0,0,'','Shapers Terrace requires the four power crystal collections'),
(19,0,24694,0,0,8,0,24721,0,0,0,0,'','Shapers Terrace requires the Eastern Pylon inspection'),
(19,0,24694,0,0,8,0,24722,0,0,0,0,'','Shapers Terrace requires the Northern Pylon inspection'),
(19,0,24694,0,0,8,0,24723,0,0,0,0,'','Shapers Terrace requires the Western Pylon inspection');

UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_ungoro_terrace_guide'
WHERE `entry` = 38504 AND `AIName` = 'SmartAI' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_ungoro_terrace_guide'
WHERE `entry` = 38502 AND `AIName` = '' AND `ScriptName` = '';

DELETE FROM `smart_scripts`
WHERE `entryorguid` = 38504 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 62
AND `event_param1` = 38504 AND `action_type` = 85 AND `action_param1` = 72158;
DELETE FROM `gossip_menu_option`
WHERE `MenuID` = 38504 AND `OptionID` = 0 AND `OptionText` = 'I''am ready for teleport to The Shaper''s Terrace.';

-- TDB 735.00 destination for Nablya's 26972 trip back to Marshal's Stand.
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
VALUES (72160,1,-7492.65,-1513.29,-265.952,0)
ON DUPLICATE KEY UPDATE `id` = `spell_target_position`.`id`;
