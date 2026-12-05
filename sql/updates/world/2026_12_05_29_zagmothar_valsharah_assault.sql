UPDATE `world_quest_update` SET `AreaID`='7558'
WHERE `QuestID`=45927 AND `VariableID`=13004 AND `Timer`=21600 AND `AreaID`='';

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7558,1701,0,'7465',0,'Zagmothar - Valsharah assault');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,7558,1701,0,0,60,0,45927,0,0,0,0,'','Zagmothar - active assault rotation'),
       (23,7558,1701,0,0,9,0,45927,0,0,0,0,'','Zagmothar - current assault task');

-- Legion reports a patrol on the Suramar road. Follow the verified surface above Moonclaw Cavern.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
VALUES (25300500,117964,1220,7558,7558,1,1,'7465',2503.73,6013.46,191.46,2.77,60,2);
INSERT IGNORE INTO `creature_addon` (`guid`,`path_id`) VALUES (25300500,25300500);
INSERT IGNORE INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(25300500,1,2503.73,6013.46,191.46),
(25300500,2,2491.73,6013.46,193.823),
(25300500,3,2503.73,6013.46,191.46),
(25300500,4,2515.73,6013.46,190.754);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=117964 AND `AIName`='' AND `ScriptName`='';
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`Difficulties`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`target_type`,`comment`)
VALUES (117964,0,0,'',0,100,7000,9000,13000,17000,11,238586,2,'Zagmothar - cast Legion Hateful Smash on the current victim');
