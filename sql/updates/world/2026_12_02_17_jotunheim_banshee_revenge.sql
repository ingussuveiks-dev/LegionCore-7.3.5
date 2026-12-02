-- Restore the War Horn of Jotunheim's authored challenge and native vehicle passenger.
START TRANSACTION;

INSERT IGNORE INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`) VALUES
(20108,0,10,31029,480000,0,7116.824,4308.362,883.3842,2.46227);

UPDATE `creature_template` SET `ScriptName`='npc_jotunheim_possessed_vardmadra'
WHERE `entry`=31029 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `faction`=14,`unit_flags`=`unit_flags`|256,`AIName`='SmartAI',`ScriptName`='npc_jotunheim_overthane'
WHERE `entry`=31016 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=31077 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (31050,46598,1,0);

INSERT IGNORE INTO `vehicle_template_accessory` (`EntryOrAura`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
(31050,31016,0,0,'Safirdrang - Overthane Balargarde',6,30000);

INSERT IGNORE INTO `creature_template_addon` (`entry`,`auras`) VALUES (31016,'61081'),(31029,'58102');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,4020,0,0,31,0,3,31077,0,0,0,'','Safirdrang targets the original Chill actors'),
(18,31050,46598,0,0,31,0,3,31016,0,0,0,'','Only the original Overthane may use the drake seat');

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(31077,0,0,0,8,0,100,0,4020,0,0,0,11,4307,2,1,'Safirdrang Chill actor - On Chill spell hit - Cast area effect');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Emote`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(31016,1,0,'',14,100,25,15633,31597,'Overthane Balargarde'),
(31016,2,0,'',14,100,66,15634,31599,'Overthane Balargarde'),
(31016,3,0,'',14,100,0,15635,31600,'Overthane Balargarde'),
(31016,4,0,'',14,100,0,15636,31601,'Overthane Balargarde'),
(31016,5,0,'',14,100,0,15637,31627,'Overthane Balargarde'),
(31016,6,0,'',14,100,0,15638,31635,'Overthane Balargarde'),
(31016,7,0,'',14,100,0,15639,31637,'Overthane Balargarde'),
(31029,0,0,'',14,100,457,15643,31595,'Possessed Vardmadra'),
(31029,1,0,'',14,100,457,15644,31598,'Possessed Vardmadra'),
(31029,2,0,'',14,100,457,15645,31631,'Possessed Vardmadra'),
(31029,3,0,'',14,100,0,15646,31633,'Possessed Vardmadra'),
(31083,0,0,'',14,100,1,15600,31628,'The Lich King'),
(31083,1,0,'',14,100,6,15601,31629,'The Lich King'),
(31083,2,0,'',14,100,5,15602,31632,'The Lich King'),
(31083,3,0,'',14,100,25,15603,31634,'The Lich King'),
(31083,4,0,'',14,100,5,15604,31636,'The Lich King'),
(31083,5,0,'',14,100,1,15605,31693,'The Lich King'),
(31083,6,0,'',14,100,1,15606,31695,'The Lich King');

-- Sniff-derived flight and ground paths from TrinityCore 0492a47, using the Legion waypoint loader.
INSERT IGNORE INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(31029,1,7119.714,4305.82,883.7371),
(31029,2,7119.045,4306.563,883.7371),
(31029,3,7094.592,4326.246,879.7935),
(31029,4,7094.592,4326.246,879.7935),
(3102900,1,7094.592,4326.246,871.4232),
(31087,1,7079.599,4301.017,874.3533),
(31087,2,7082.374,4283.685,878.2528),
(31087,3,7093.269,4251.247,855.1418),
(31050,1,7097.518,4417.555,831.8486),
(31050,2,7097.292,4416.581,831.8486),
(31050,3,7097.876,4416.293,832.2352),
(31050,4,7096.67,4412.85,892.0963),
(31050,5,7083.72,4365.534,886.1511),
(31050,6,7083.72,4365.534,886.1511),
(3105000,1,7053.937,4377.317,901.5513),
(3105000,2,7020.913,4415.733,938.7733),
(3105000,3,7014.491,4475.228,933.1346),
(3105000,4,7053.163,4507.731,899.1902),
(3103001,1,7108.212,4429.457,837.8948),
(3103001,2,7108.282,4428.459,837.8948),
(3103001,3,7106.677,4418.644,890.2556),
(3103001,4,7105.132,4316.933,890.2556),
(3103001,5,7105.132,4316.933,890.2556),
(3103002,1,7092.335,4432.937,836.562),
(3103002,2,7092.213,4431.944,836.562),
(3103002,3,7088.707,4422.627,890.4507),
(3103002,4,7042.402,4334.195,890.4507),
(3103002,5,7042.402,4334.195,890.4507),
(3103003,1,7118.292,4433.163,837.6826),
(3103003,2,7118.448,4432.175,837.6826),
(3103003,3,7118.339,4415.652,891.2397),
(3103003,4,7116.423,4360.689,891.2397),
(3103003,5,7116.423,4360.689,891.2397),
(3103004,1,7084.022,4439.456,834.9834),
(3103004,2,7083.883,4438.466,834.9834),
(3103004,3,7084.125,4439.286,835.0841),
(3103004,4,7078.116,4422.103,891.0005),
(3103004,5,7052.648,4376.112,891.0005),
(3103004,6,7052.648,4376.112,891.0005),
(3103005,1,7111.17,4446.118,838.3093),
(3103005,2,7111.292,4445.125,838.3093),
(3103005,3,7097.193,4415.753,886.4199),
(3103005,4,7091.205,4393.473,886.4199),
(3103005,5,7091.205,4393.473,886.4199),
(3103006,1,7095.478,4449.356,836.9002),
(3103006,2,7095.443,4448.357,836.9002),
(3103006,3,7052.521,4434.108,838.8722),
(3103006,4,7003.175,4398.929,844.0392),
(3103006,5,6988.518,4335.11,856.9001),
(3103006,6,7018.119,4279.629,875.7885),
(3103006,7,7067.475,4300.513,892.5076),
(3103006,8,7067.475,4300.513,892.5076),
(31083,1,7092.936,4343.906,871.9753),
(31083,2,7094.104,4331.222,871.5023),
(31083,3,7092.936,4343.906,871.9331),
(31083,4,7088.768,4385.59,872.3639),
(3108300,1,7091.374,4344.362,871.9679);

COMMIT;
