-- Forging an Alliance opens its working phase at Fjorn's Anvil before the final turn-in.
START TRANSACTION;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(55858,4495,12924,12924,0,0,0,0,2,1,10,11),
(61209,4495,12924,12924,0,0,0,0,2,1,10,11),
(55952,4495,12924,0,0,0,0,0,2,1,64,11)
ON DUPLICATE KEY UPDATE `spell`=`spell`;

-- Keep Jokkum's field dispatch in the original active alliance step.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,12966,0,0,9,0,12924,0,0,0,0,'','Dispatch while Forging an Alliance is active'),
(19,0,12966,0,1,28,0,12924,0,0,0,0,'','Dispatch before Forging an Alliance has been rewarded'),
(18,30123,55957,0,0,9,0,12967,0,0,0,0,'','Snorri ride requires Battling the Elements in progress'),
(22,2,30120,0,0,31,0,3,30124,0,0,0,'','Only the actual Snorri vehicle receives the death spell')
ON DUPLICATE KEY UPDATE `SourceGroup`=`SourceGroup`;
UPDATE `npc_spellclick_spells` SET `cast_flags`=3 WHERE `npc_entry`=30123 AND `spell_id`=55957 AND `cast_flags`=0;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (30120,30124) AND `AIName`='' AND `ScriptName`='';

-- Keep the existing Seething Flames combat row. A real vehicle kill passes through both native credit spells.
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(30120,0,1,0,6,0,100,0,0,0,0,0,11,56755,2,0,0,0,0,7,0,0,0,0,0,0,0,'Seething Revenant - On Death to Snorri - Cast KC toTarget Master'),
(30124,0,0,0,54,0,100,1,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Snorri - On Spawn - Say'),
(30124,0,1,0,60,0,100,0,30000,60000,30000,60000,11,32951,0,0,0,0,0,1,0,0,0,0,0,0,0,'Snorri - Update - Sleep'),
(30124,0,2,0,8,0,100,0,56755,0,0,0,11,56754,2,0,0,0,0,23,0,0,0,0,0,0,0,'Snorri - On native death spell - Credit its own rider')
ON DUPLICATE KEY UPDATE `id`=`id`;

-- Fjorn's Anvil quest actors and the original snowball spell focuses.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`modelid`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`curhealth`) VALUES
(480390, 30099, 571, 67, 4495, 1, 4, 24531, 7183.295, -3519.859, 827.4118, 0.03490658, 300, 0, 0, 1),
(480391, 30123, 571, 67, 4495, 1, 4, 26772, 7167.375, -3543.059, 827.746, 6.056293, 300, 0, 0, 1),
(480392, 30120, 571, 67, 4495, 1, 4, 25680, 7268.63, -3640.36, 825.267, 2.37365, 120, 5, 1, 1),
(480393, 30120, 571, 67, 4495, 1, 4, 25680, 7192.8, -3665, 824.727, 6.05783, 120, 5, 1, 1),
(480394, 30120, 571, 67, 4495, 1, 4, 25680, 7250.05, -3636.57, 825.872, -1.4385, 120, 5, 1, 1),
(480395, 30120, 571, 67, 4495, 1, 4, 25680, 7201.55, -3622.78, 823.52, 5.55015, 120, 5, 1, 1),
(480396, 30120, 571, 67, 4495, 1, 4, 25680, 7223.84, -3676.14, 828.727, 2.17625, 120, 5, 1, 1)
ON DUPLICATE KEY UPDATE `guid`=`guid`;

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(480415, 192075, 571, 67, 4495, 1, 4, 7218.64,-3529.71,828.539,-1.93732,0,0,-0.824127,0.566404,300,100,1),
(480416, 192075, 571, 67, 4495, 1, 4, 7201.17,-3556.13,828.03,2.18166,0,0,0.88701,0.461749,300,100,1),
(480417, 192075, 571, 67, 4495, 1, 4, 7230.44,-3555.63,841.772,1.85005,0,0,0.798636,0.601815,300,100,1),
(480418, 192075, 571, 67, 4495, 1, 4, 7169.6,-3615.71,830.249,-2.89724,0,0,-0.992546,0.121873,300,100,1),
(480419, 192075, 571, 67, 4495, 1, 4, 7121.83,-3542.56,835.008,-0.750491,0,0,-0.366501,0.930418,300,100,1),
(480420, 192075, 571, 67, 4495, 1, 4, 7131.5,-3584.22,840.195,-1.91986,0,0,-0.819151,0.573577,300,100,1),
(480421, 192075, 571, 67, 4495, 1, 4, 7162.55,-3582.66,830.36,1.11701,0,0,0.529919,0.848048,300,100,1),
(480422, 192075, 571, 67, 4495, 1, 4, 7176.21,-3511.2,833.381,1.93731,0,0,0.824125,0.566409,300,100,1),
(480423, 192075, 571, 67, 4495, 1, 4, 7148.73,-3559.17,830.36,-2.72271,0,0,-0.978147,0.207914,300,100,1),
(480424, 192075, 571, 67, 4495, 1, 4, 7165.47,-3639.53,832.157,0.890117,0,0,0.430511,0.902586,300,100,1)
ON DUPLICATE KEY UPDATE `guid`=`guid`;
COMMIT;
