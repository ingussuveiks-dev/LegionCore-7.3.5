-- Gretta starts the genuine Hyldsmeet trial vehicle and its original Temple of Storms loop.
-- Duplicate rows are retained on replay so applying the migration twice preserves the same route.
START TRANSACTION;

INSERT IGNORE INTO `spell_area`
(`spell`,`area`,`quest_start`,`quest_end`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(55012,4422,12841,0,1,64,0),
(55012,4425,12841,0,1,64,0),
(55012,4535,12841,0,1,64,0),
(55012,4455,12841,0,1,64,0),
(55012,4437,12841,12924,1,64,1),
(55012,4438,12841,12924,1,64,1),
(55012,4430,12886,13064,1,74,1);

INSERT IGNORE INTO `spell_linked_spell` (`spell_trigger`,`spell_effect`,`type`,`comment`) VALUES
(-55012,-72914,0,'Remove the Hyldnir appearance when Loklira''s Bargain ends');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(54952,'spell_drakkensryd_start');

-- The native starter boards the rider itself. Clicking an existing trial drake must not cast another summon.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=29679 AND `spell_id`=54952;

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (29796,29694) AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_hyldsmeet_trial_drake',`speed_run`=3.2
WHERE `entry`=29679 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(29796,0,0,0,19,0,100,0,12886,0,0,0,85,55253,7,'Gretta - On actual quest acceptance - Invoker cast the native trial starter');

-- Recovery is an explicit choice at Gretta while the quest is still active.
INSERT IGNORE INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`) VALUES
(9989,0,0,'I need another proto-drake for the Drakkensryd.');

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(29796,0,1,2,62,0,100,0,9989,0,0,0,85,55253,7,'Gretta - On choosing another ride - Invoker cast the native trial starter'),
(29796,0,2,0,61,0,100,0,0,0,0,0,72,0,7,'Gretta - Linked - Close gossip');

UPDATE `creature_template_wdb` SET `KillCredit1`=29800 WHERE `entry`=29694 AND `KillCredit1`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,54952,0,0,9,0,12886,0,0,0,0,'','The starting trial drake belongs to an active Drakkensryd quest'),
(15,9989,0,0,0,9,0,12886,0,0,0,0,'','Only active Drakkensryd players may ask Gretta for another flight');

INSERT IGNORE INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(29679,1,6985.165039,-1662.842163,868.941956),
(29679,2,6935.585449,-1516.853760,968.493896),
(29679,3,6926.762207,-1282.424927,1127.864380),
(29679,4,7365.684082,-644.429688,1928.750610),
(29679,5,7388.145508,-652.783569,1909.863647),
(29679,6,7439.698730,-661.380981,1887.756714),
(29679,7,7494.946777,-650.403015,1883.039795),
(29679,8,7548.416992,-601.006348,1882.505737),
(29679,9,7575.110352,-541.134949,1881.668701),
(29679,10,7550.558594,-458.574036,1877.870972),
(29679,11,7482.576172,-404.054077,1878.095581),
(29679,12,7390.999023,-404.312683,1882.240234),
(29679,13,7324.988770,-455.605713,1874.051270),
(29679,14,7289.477051,-552.180786,1879.989258),
(29679,15,7332.199707,-623.493713,1887.427734),
(29679,16,7367.857910,-647.534546,1895.689453),
(29679,17,7388.145508,-652.783569,1909.863647),
(29679,18,7439.698730,-661.380981,1887.756714),
(29679,19,7494.946777,-650.403015,1883.039795),
(29679,20,7548.416992,-601.006348,1882.505737),
(29679,21,7575.110352,-541.134949,1881.668701),
(29679,22,7550.558594,-458.574036,1877.870972),
(29679,23,7482.576172,-404.054077,1878.095581),
(29679,24,7390.999023,-404.312683,1882.240234),
(29679,25,7324.988770,-455.605713,1874.051270),
(29679,26,7289.477051,-552.180786,1879.989258),
(29679,27,7332.199707,-623.493713,1887.427734),
(29679,28,6926.762207,-1282.424927,1127.864380),
(29679,29,6935.585449,-1516.853760,968.493896),
(29679,30,6985.165039,-1662.842163,868.941956),
(29679,31,6998.042969,-1664.234253,867.953247),
(29679,32,7037.400879,-1725.409302,838.695618),
(29679,33,7076.637695,-1770.263184,825.775391);

COMMIT;
