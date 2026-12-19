-- The two Wavespeaker breadcrumb rewards already lead to the same neutral quest.
-- Restore the three distinct archived positions and Wil'hai's captive placement.
UPDATE `creature` SET `position_x`=-5662.03,`position_y`=5996.5,`position_z`=-1034.64,`orientation`=4.85202,`spawntimesecs`=120
WHERE `guid`=158993 AND `id`=41641 AND `map`=0 AND `areaId`=5102;
UPDATE `creature` SET `position_x`=-5715.53,`position_y`=5936.13,`position_z`=-1032.17,`orientation`=6.23082,`spawntimesecs`=120
WHERE `guid`=158994 AND `id`=41641 AND `map`=0 AND `areaId`=5102;
UPDATE `creature` SET `position_x`=-5597.77,`position_y`=5901.8,`position_z`=-1030.85,`orientation`=2.28638,`spawntimesecs`=120
WHERE `guid`=158997 AND `id`=41641 AND `map`=0 AND `areaId`=5102;
UPDATE `creature` SET `position_x`=-5637.98,`position_y`=5938.73,`position_z`=-944.7,`orientation`=0.541052,`spawntimesecs`=120
WHERE `guid`=158999 AND `id`=41642 AND `map`=0 AND `areaId`=5102;
DELETE FROM `creature`
WHERE `guid` IN (158995,158996,158998) AND `id`=41641 AND `map`=0 AND `areaId`=5102 AND `spawntimesecs`=7200;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
((`entryorguid`=41642 AND `id`=0 AND `link`=1 AND `event_type`=60 AND `action_type`=33 AND `action_param1`=41642) OR
 (`entryorguid`=41642 AND `id`=1 AND `event_type`=61 AND `action_type`=41 AND `action_param1`=5000) OR
 (`entryorguid`=41641 AND `id`=0 AND `event_type`=23 AND `event_param1`=79129 AND `action_type`=36 AND `action_param1`=42395));

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_tentacle_horror'
WHERE `entry`=41641 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_wilhai'
WHERE `entry`=41642 AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`target_type`,`comment`) VALUES
(41641,0,0,0,4,100,513,0,0,0,0,21,0,1,'Tentacle Horror - Stop moving on aggro'),
(41641,0,1,0,0,100,512,2000,3000,12000,19000,11,78331,2,'Tentacle Horror - Cast Shadow Bolt');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(79127,'spell_vashjir_shrinkage_totem'),(79139,'spell_vashjir_shrinkage_beam');
