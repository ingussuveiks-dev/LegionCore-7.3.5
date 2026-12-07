-- The 26972 objective and TDB 735.00 use ten Fiery Leystone Ore for this task.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Fiery Leystone Deposits', `ItemDrop1`=141239
WHERE `ID`=41432 AND `QuestInfoID`=120 AND `AreaGroupID`=0
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141239, `Flags2`=1, `Description`='', `VerifiedBuild`=24330
WHERE `ID`=282371 AND `QuestID`=41432 AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41432,43200,11106,0,1,0,'7725',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1713,0,'6341',0,'Fiery Leystone Deposits - Bloodhunt Highland');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1713,0,0,60,0,41432,0,0,0,0,'','Fiery Leystone Deposits - active rotation'),
    (23,7503,1713,0,0,9,0,41432,0,0,0,0,'','Fiery Leystone Deposits - accepted mining task'),
    (4,247906,141239,0,0,60,0,41432,0,0,0,0,'','Fiery Leystone Ore - active mining rotation');

-- Retain the original model and lock, and connect the existing quest loot for this entry.
UPDATE `gameobject_template`
SET `name`='Fiery Leystone Deposit', `Data1`=247906, `Data30`=69031, `questItem1`=141239
WHERE `entry`=247906 AND `type`=3 AND `Data0`=38 AND `Data1`=60576 AND `Data30`=0 AND `questItem1`=128769;

-- Ground placements in the 22908 task polygon on the lower Bloodhunt route.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310236,247906,1220,7503,7725,1,1,'6341',5674,4091,653.026,0,0,0,0,1,60,255,1),
    (25310237,247906,1220,7503,7725,1,1,'6341',5668,4109,650.336,0,0,0,0,1,60,255,1),
    (25310238,247906,1220,7503,7725,1,1,'6341',5656,4127,652.735,0,0,0,0,1,60,255,1),
    (25310239,247906,1220,7503,7725,1,1,'6341',5650,4145,645.459,0,0,0,0,1,60,255,1),
    (25310240,247906,1220,7503,7725,1,1,'6341',5632,4169,653.86,0,0,0,0,1,60,255,1),
    (25310241,247906,1220,7503,7725,1,1,'6341',5620,4181,657.275,0,0,0,0,1,60,255,1),
    (25310242,247906,1220,7503,7725,1,1,'6341',5608,4199,656.952,0,0,0,0,1,60,255,1),
    (25310243,247906,1220,7503,7725,1,1,'6341',5602,4223,653.818,0,0,0,0,1,60,255,1),
    (25310244,247906,1220,7503,7725,1,1,'6341',5590,4235,651.441,0,0,0,0,1,60,255,1),
    (25310245,247906,1220,7503,7725,1,1,'6341',5578,4265,651.522,0,0,0,0,1,60,255,1);

COMMIT;
