-- Bloodthorn Cave positions use the WoD cave coordinates mapped to the 26972 cave mesh.
INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(146980569,70902,1116,6719,6976,1,1,1187.81,722.038,112.558,0,180),
(146980570,78889,1116,6719,6976,1,1,1136.25,749.065,97.0965,0,180),
(146980571,78890,1116,6719,6976,1,1,1139.69,816.841,101.609,0,180),
(146980572,78891,1116,6719,6976,1,1,1102.54,757.381,102.563,0,180);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN(70902,78889,78890,78891) AND `AIName`='' AND `ScriptName`='';
-- Cast the original spell from the captive onto the actual rescuer.
UPDATE `npc_spellclick_spells` SET `cast_flags`=2 WHERE `npc_entry` IN (78889,78890,78891) AND `spell_id`=159378 AND `cast_flags`=0;

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`comment`) VALUES
(70902,0,0,'',12,0,100,0,0,0,81295,'Roona thanks the rescuer after the reward'),
(78889,0,0,'',12,0,100,0,0,0,81280,'Diaani rescue'),
(78890,0,0,'',12,0,100,0,0,0,81279,'Arekk rescue'),
(78891,0,0,'',12,0,100,0,0,0,81281,'Zuulo rescue');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,78889,159378,0,0,9,0,33419,0,0,0,0,'','Diaani requires an active rescue quest'),
(18,78890,159378,0,0,9,0,33419,0,0,0,0,'','Arekk requires an active rescue quest'),
(18,78891,159378,0,0,9,0,33419,0,0,0,0,'','Zuulo requires an active rescue quest'),
(18,78889,159378,0,0,41,0,33419,78889,1,1,0,'','Diaani has not been rescued'),
(18,78890,159378,0,0,41,0,33419,78890,1,1,0,'','Arekk has not been rescued'),
(18,78891,159378,0,0,41,0,33419,78891,1,1,0,'','Zuulo has not been rescued'),
(22,1,78889,0,0,9,0,33419,0,0,0,0,'','Only the current rescuer can receive Diaani credit'),
(22,1,78890,0,0,9,0,33419,0,0,0,0,'','Only the current rescuer can receive Arekk credit'),
(22,1,78891,0,0,9,0,33419,0,0,0,0,'','Only the current rescuer can receive Zuulo credit');

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(70902,0,0,0,20,100,33419,1,0,7,'Roona thanks the player after the original reward'),
(78889,0,0,1,31,100,159378,33,78889,7,'Diaani credits the actual rescue interaction'),
(78890,0,0,1,31,100,159378,33,78890,7,'Arekk credits the actual rescue interaction'),
(78891,0,0,1,31,100,159378,33,78891,7,'Zuulo credits the actual rescue interaction'),
(78889,0,1,0,61,100,0,1,0,7,'Diaani thanks the rescuer'),
(78890,0,1,0,61,100,0,1,0,7,'Arekk thanks the rescuer'),
(78891,0,1,0,61,100,0,1,0,7,'Zuulo thanks the rescuer');
