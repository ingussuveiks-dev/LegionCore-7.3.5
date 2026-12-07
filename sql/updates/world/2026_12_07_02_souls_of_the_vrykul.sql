UPDATE world_quest_update SET AreaID='7541'
WHERE QuestID=45839 AND VariableID=13005 AND (AreaID='' OR AreaID IS NULL);

-- Storm's Reach uses the two values in 26972 QuestV2CliTask expression 21108.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (45390,21600,13005,12834,1,1,'8168',0,26972);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7541,1703,0,'7473',0,'Souls of the Vrykul - Storms Reach');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,1703,0,0,60,0,45390,0,0,0,0,'','Souls of the Vrykul - active assault rotation'),
(23,7541,1703,0,0,9,0,45390,0,0,0,0,'condition_stormheim_assault_attempt','Souls of the Vrykul - active task');

-- Valnithar has an existing client template. Use the same server combat profile as Halvonoth.
INSERT IGNORE INTO `creature_template`
(`entry`,`minlevel`,`maxlevel`,`exp`,`faction`,`baseattacktime`,`rangeattacktime`,`unit_class`,`unit_flags`,`unit_flags2`)
SELECT 116848,`minlevel`,`maxlevel`,`exp`,`faction`,`baseattacktime`,`rangeattacktime`,`unit_class`,`unit_flags`,`unit_flags2`
FROM `creature_template` WHERE `entry`=116842;
INSERT IGNORE INTO `creature_template_scaling`
(`Entry`,`LevelScalingMin`,`LevelScalingMax`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`LevelScalingDuration`)
SELECT 116848,`LevelScalingMin`,`LevelScalingMax`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`LevelScalingDuration`
FROM `creature_template_scaling` WHERE `Entry`=116842;

-- The AI factory delegates every other Kormag spawn to the normal selector.
UPDATE `creature_template` SET `ScriptName`='npc_stormheim_kormag' WHERE `entry`=117673 AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(232677,'spell_stormheim_soul_device'),(232678,'spell_stormheim_soul_device'),(232680,'spell_stormheim_soul_device'),
(232682,'spell_stormheim_soul_device'),(232683,'spell_stormheim_soul_device'),(234177,'spell_stormheim_soul_device');

-- Reconstructed placements near the 7.3.5 quest POIs, sampled against the 26972 terrain.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(25301000,117673,1220,7541,8168,1,1,'7473',4235,1360,167.61,3.8,150),
(25301001,116800,1220,7541,8168,1,1,'7473',4224,1350,165.97,0.75,90),
(25301002,116800,1220,7541,8168,1,1,'7473',4246,1350,166.81,2.4,90),
(25301003,116809,1220,7541,8168,1,1,'7473',3983,1669,199.08,1,60),
(25301004,116810,1220,7541,8168,1,1,'7473',4021,1624,189.63,3.1,60),
(25301005,116811,1220,7541,8168,1,1,'7473',4051,1544,186.52,2.1,60),
(25301006,116812,1220,7541,8168,1,1,'7473',4090,1512,173.22,2.7,60),
(25301007,116813,1220,7541,8168,1,1,'7473',4127,1489,163.43,4.6,60),
(25301008,116809,1220,7541,8168,1,1,'7473',4158,1453,162.82,3.4,60),
(25301009,116810,1220,7541,8168,1,1,'7473',4192,1459,180.85,3.8,60),
(25301010,116811,1220,7541,8168,1,1,'7473',4204,1427,180.57,4.2,60),
(25301011,116812,1220,7541,8168,1,1,'7473',4209,1382,171.35,2,60),
(25301012,116813,1220,7541,8168,1,1,'7473',4262,1370,172.32,4.6,60),
(25301013,116825,1220,7541,8168,1,1,'7473',4220,1350,166.21,0.5,60),
(25301014,116825,1220,7541,8168,1,1,'7473',4250,1352,167.38,3,60),
(25301015,116823,1220,7541,8168,1,1,'7473',4265,1368,172.42,4,60),
(25301016,116823,1220,7541,8168,1,1,'7473',4207,1387,172.93,5,60),
(25301017,117080,1220,7541,8168,1,1,'7473',4214,1424,180.76,5,60),
(25301018,116825,1220,7541,8168,1,1,'7473',4198,1461,181.07,3,60),
(25301019,116823,1220,7541,8168,1,1,'7473',4163,1457,175.77,2,60),
(25301020,115379,1220,7541,8168,1,1,'7473',4161,1448,166.59,1,60),
(25301021,116842,1220,7541,8168,1,1,'7473',4122,1494,164.44,1,90),
(25301022,117080,1220,7541,8168,1,1,'7473',4095,1515,173.07,1.3,60),
(25301023,116825,1220,7541,8168,1,1,'7473',4055,1548,186.53,1.8,60),
(25301024,116823,1220,7541,8168,1,1,'7473',4047,1540,186.73,3.5,60),
(25301025,116848,1220,7541,8168,1,1,'7473',4026,1630,188.40,4,90),
(25301026,116825,1220,7541,8168,1,1,'7473',4017,1620,190.49,4.3,60),
(25301027,117080,1220,7541,8168,1,1,'7473',3978,1663,198.40,1.7,60),
(25301028,115379,1220,7541,8168,1,1,'7473',3990,1667,198.10,0.6,60);

-- Keep Kormag airborne during the ward without changing any other occurrence of his template.
INSERT IGNORE INTO `creature_movement_override` (`SpawnId`,`Ground`,`Flight`) VALUES (25301000,1,1);
