-- Larthogg's 7.3.5 WDB entry already supplies the elite classification and display.
-- Restore the server rows using the same Legion combat profile as Zargrom.
INSERT IGNORE INTO `creature_template`
(`entry`,`minlevel`,`maxlevel`,`exp`,`faction`,`baseattacktime`,`rangeattacktime`,`unit_class`,
 `unit_flags`,`unit_flags2`,`lootid`,`AIName`)
VALUES (117962,110,110,6,90,2500,2000,1,32832,2099200,117962,'SmartAI');

INSERT IGNORE INTO `creature_template_scaling`
(`Entry`,`LevelScalingMin`,`LevelScalingMax`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`LevelScalingDuration`)
VALUES (117962,100,110,0,0,100);

-- Reconstruct a walkable Burial Ground patrol around the original quest POI (4850, 5882).
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
VALUES (25300501,117962,1220,7503,7987,1,1,'7471',4850,5882,27.17,1.11,180,2);

INSERT IGNORE INTO `creature_addon` (`guid`,`path_id`) VALUES (25300501,25300501);
INSERT IGNORE INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(25300501,1,4850,5882,27.17),
(25300501,2,4857,5896,26.86),
(25300501,3,4870,5904,27.09),
(25300501,4,4877,5894,27.93),
(25300501,5,4866,5883,27.49);

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`Difficulties`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`target_type`,`comment`)
VALUES (117962,0,0,'',0,100,7000,8000,14000,19000,11,238586,2,'Larthogg - cast Legion Hateful Smash on the current victim');

INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(46187,21600,13003,13099,1,1,'7987',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1702,0,'7471',0,'Larthogg - Highmountain assault');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7503,1702,0,0,60,0,46187,0,0,0,0,'','Larthogg - active assault rotation'),
(23,7503,1702,0,0,9,0,46187,0,0,0,0,'','Larthogg - current assault task');
