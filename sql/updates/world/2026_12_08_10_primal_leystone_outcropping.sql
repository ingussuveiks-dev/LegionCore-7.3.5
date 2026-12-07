-- Restore the Haustvald ridge source and its matching Leyspeaker Carvers.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Primal Leystone Outcropping', `ItemDrop1`=141245
WHERE `ID`=41460 AND `QuestSortID`=7541 AND `QuestInfoID`=120 AND `AreaGroupID`=0
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141245, `Flags2`=1, `Description`='', `VerifiedBuild`=24330
WHERE `ID`=282408 AND `QuestID`=41460 AND `Type`=0 AND `ObjectID`=103578 AND `Amount`=1;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41460,43200,11129,0,1,0,'7653',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7541,1734,0,'6388',0,'Primal Leystone Outcropping - Haustvald ridge');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7541,1734,0,0,60,0,41460,0,0,0,0,'','Primal Leystone Outcropping - active rotation'),
    (23,7541,1734,0,0,9,0,41460,0,0,0,0,'','Primal Leystone Outcropping - accepted mining task'),
    (4,247942,141245,0,0,60,0,41460,0,0,0,0,'','Primal Leystone Ore - active mining rotation');

-- Retain the original lock, outcropping model and one-count ore loot row.
UPDATE `gameobject_template`
SET `name`='Primal Leystone Outcropping', `flags`=2113540, `Data1`=247942, `Data18`=110,
    `Data30`=69035, `questItem1`=141245
WHERE `entry`=247942 AND `type`=3 AND `displayId`=29856 AND `Data0`=38 AND `Data1`=60576
    AND `flags`=0 AND `Data18`=100 AND `Data30`=0 AND `questItem1`=128769;

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES (25310389,247942,1220,7541,7653,1,1,'6388',3583.16,704.979,129.75,0,0,0,0,1,60,255,1);

-- Creature template WDB 110466 already provides the native display and name.
-- Use the nearby hostile Bonespeaker profile and preserve the Carver's own loot.
INSERT IGNORE INTO `creature_template`
    (`entry`,`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,`lootid`,
     `unit_class`,`speed_walk`,`speed_run`,`dmg_multiplier`,`baseattacktime`,`rangeattacktime`,`AIName`)
SELECT 110466,110,110,6,6,16,110466,`unit_class`,`speed_walk`,`speed_run`,`dmg_multiplier`,
    `baseattacktime`,`rangeattacktime`,'AggressorAI'
FROM `creature_template`
WHERE `entry`=98411;

INSERT IGNORE INTO `creature_template_scaling`
    (`Entry`,`LevelScalingMin`,`LevelScalingMax`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`LevelScalingDuration`,`VerifiedBuild`)
VALUES (110466,98,110,0,0,0,0);

-- The companion actors share the rotation phase and remain separate from the ore objective.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`spawndist`,`MovementType`)
VALUES
    (25310390,110466,1220,7541,7653,1,1,'6388',3590.1,708.583,130.681,3.8,180,0,0),
    (25310391,110466,1220,7541,7653,1,1,'6388',3575.42,716.583,125.003,4.7,180,0,0),
    (25310392,110466,1220,7541,7653,1,1,'6388',3567.68,716.583,123.588,0.2,180,0,0),
    (25310393,110466,1220,7541,7653,1,1,'6388',3575.42,704.979,128.748,2.1,180,0,0),
    (25310394,110466,1220,7541,7653,1,1,'6388',3567.68,704.979,126.354,0.9,180,0,0);

COMMIT;
