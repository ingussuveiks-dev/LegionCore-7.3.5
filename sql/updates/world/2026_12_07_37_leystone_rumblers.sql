-- The 26972 work order is a Sylvan Falls mining task for 12 Leystone-Rich Cores.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Leystone Rumblers', `ItemDrop1`=134106
WHERE `ID`=41199 AND `QuestInfoID`=120 AND `AreaGroupID`=4549 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Amount`=12, `Flags2`=1, `Description`='', `VerifiedBuild`=22995
WHERE `ID`=282012 AND `QuestID`=41199 AND `Type`=1 AND `ObjectID`=134106 AND `Amount`=8;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41199,43200,10873,0,1,0,'8050',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1707,0,'6335',0,'Leystone Rumblers - Sylvan Falls');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1707,0,0,60,0,41199,0,0,0,0,'','Sylvan Falls rumblers - active rotation'),
    (23,7503,1707,0,0,9,0,41199,0,0,0,0,'','Sylvan Falls rumblers - accepted task');

-- Restore combat for the live elemental while keeping its native model, spells and both loot stores.
UPDATE `creature_template`
SET `minlevel`=110, `maxlevel`=110, `exp`=6, `HealthScalingExpansion`=6, `faction`=16,
    `unit_flags2`=2048, `baseattacktime`=2000, `rangeattacktime`=2000
WHERE `entry`=103604 AND `minlevel`=1 AND `maxlevel`=1 AND `exp`=0 AND `faction`=35
    AND `lootid`=103604 AND `skinloot`=103604;

INSERT IGNORE INTO `creature_template_scaling`
    (`Entry`,`LevelScalingMin`,`LevelScalingMax`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`LevelScalingDuration`,`VerifiedBuild`)
VALUES (103604,98,110,0,0,100,0);

-- Dry riverbank and slope within the quest polygon, connected in the native 26972 navmesh.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`spawndist`,`MovementType`)
VALUES
    (25310194,103604,1220,7503,8050,1,1,'6335',3963,5398,625.264,1.3,180,0,0),
    (25310195,103604,1220,7503,8050,1,1,'6335',3979,5382,623.213,4.2,180,0,0),
    (25310196,103604,1220,7503,8050,1,1,'6335',3979,5406,644.953,3.8,180,0,0),
    (25310197,103604,1220,7503,8050,1,1,'6335',3995,5398,627.95,0.3,180,0,0),
    (25310198,103604,1220,7503,8050,1,1,'6335',4011,5414,628.955,2.1,180,0,0),
    (25310199,103604,1220,7503,8050,1,1,'6335',4003,5430,661.009,3.4,180,0,0),
    (25310200,103604,1220,7503,8050,1,1,'6335',4019,5438,626.115,5.6,180,0,0),
    (25310201,103604,1220,7503,8050,1,1,'6335',4003,5462,664.293,2.5,180,0,0),
    (25310202,103604,1220,7503,8050,1,1,'6335',4019,5462,639.998,4.3,180,0,0),
    (25310203,103604,1220,7503,8050,1,1,'6335',4035,5454,622.454,3.3,180,0,0),
    (25310204,103604,1220,7503,8050,1,1,'6335',4011,5486,646.152,5.3,180,0,0),
    (25310205,103604,1220,7503,8050,1,1,'6335',4035,5478,623.44,2.6,180,0,0),
    (25310206,103604,1220,7503,8050,1,1,'6335',4027,5494,622.053,1.5,180,0,0),
    (25310207,103604,1220,7503,8050,1,1,'6335',4019,5510,621.787,4.6,180,0,0);

COMMIT;
