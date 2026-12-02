-- Orbaz Bloodbane at the Heart of the Citadel, from the original Icecrown placement.
START TRANSACTION;

INSERT INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 391164,31283,571,210,4522,5826.424,2029.934,503.993,5.951573,120
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=31283 AND `map`=571);

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry` IN (31283,31290) AND `AIName`='' AND `ScriptName`='';

-- This Darion is the Ebon Blade counterpart of Orbaz, summoned only by this encounter.
UPDATE `creature_template` SET `faction`=2050 WHERE `entry`=31290 AND `faction`=35;

INSERT IGNORE INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(31283,0,0,'',14,100,31259,'Orbaz Bloodbane'),
(31283,1,0,'',14,100,31261,'Orbaz Bloodbane'),
(31283,2,0,'',14,100,31962,'Orbaz Bloodbane'),
(31283,3,0,'',14,100,31963,'Orbaz Bloodbane'),
(31283,4,0,'',16,100,31966,'Orbaz Bloodbane'),
(31283,5,0,'',14,100,31967,'Orbaz Bloodbane'),
(31283,6,0,'',14,100,31964,'Orbaz Bloodbane'),
(31290,0,0,'',14,100,31975,'Highlord Darion Mograine'),
(31290,1,0,'',14,100,31977,'Highlord Darion Mograine'),
(31290,2,0,'',14,100,31983,'Highlord Darion Mograine'),
(31290,3,0,'',14,100,31978,'Highlord Darion Mograine');

-- Retain the two existing Blood Plague and Death Coil combat schedules.
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,
 `target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(31283,0,2,0,4,0,100,1,0,0,0,0,80,3128300,2,1,0,0,'Orbaz - Aggro - Run the introductory dialogue'),
(31283,0,3,0,0,0,100,0,1500,5000,15000,20000,11,61015,0,1,0,0,'Orbaz - Combat - Empower Runeblade'),
(31283,0,4,0,9,0,100,0,0,5,9000,15000,11,60186,0,2,0,0,'Orbaz - Melee range - Plague Strike'),
(31283,0,5,0,0,0,100,0,15000,20000,7000,9000,11,60987,0,2,0,0,'Orbaz - Combat - Ominous Cloud'),
(31283,0,6,0,2,0,100,1,0,50,0,0,11,58939,0,1,0,0,'Orbaz - Below half health - Summon Darion'),
(31283,0,7,8,6,0,100,1,0,0,0,0,1,5,5000,1,0,0,'Orbaz - Death - Final line'),
(31283,0,8,0,61,0,100,0,0,0,0,0,45,1,1,19,31290,45,'Orbaz - Death - Notify Darion'),
(3128300,9,0,0,0,0,100,0,0,0,0,0,1,0,0,1,0,0,'Orbaz - First line'),
(3128300,9,1,0,0,0,100,0,8000,8000,0,0,1,1,0,1,0,0,'Orbaz - Second line'),
(3128300,9,2,0,0,0,100,0,8000,8000,0,0,1,2,0,1,0,0,'Orbaz - Third line'),
(3128300,9,3,0,0,0,100,0,8000,8000,0,0,1,3,0,1,0,0,'Orbaz - Fourth line'),
(3128300,9,4,0,0,0,100,0,5000,5000,0,0,1,4,0,1,0,0,'Orbaz - Fifth line'),
(31290,0,0,1,54,0,100,0,0,0,0,0,66,0,0,19,31283,45,'Darion - Summoned - Face Orbaz'),
(31290,0,1,0,61,0,100,0,0,0,0,0,80,3129000,2,1,0,0,'Darion - Summoned - Run dialogue and advance'),
(31290,0,2,0,38,0,100,1,1,1,0,0,80,3129001,2,1,0,0,'Darion - Orbaz defeated - Farewell and despawn'),
(3129000,9,0,0,0,0,100,0,0,0,0,0,1,0,0,1,0,0,'Darion - First line'),
(3129000,9,1,0,0,0,100,0,7000,7000,0,0,1,1,0,1,0,0,'Darion - Second line'),
(3129000,9,2,0,0,0,100,0,0,0,0,0,49,0,0,19,31283,45,'Darion - Attack Orbaz'),
(3129000,9,3,0,0,0,100,0,7000,7000,0,0,1,6,0,19,31283,45,'Orbaz - Address Darion'),
(3129000,9,4,0,0,0,100,0,7000,7000,0,0,1,2,0,1,0,0,'Darion - Third line'),
(3129001,9,0,0,0,0,100,0,5000,5000,0,0,1,3,0,1,0,0,'Darion - Farewell after the victory'),
(3129001,9,1,0,0,0,100,0,10000,10000,0,0,41,0,0,1,0,0,'Darion - Despawn after the victory');

COMMIT;
