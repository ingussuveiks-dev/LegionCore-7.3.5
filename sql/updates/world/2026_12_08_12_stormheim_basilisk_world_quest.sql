-- The native objective polygon lies inside Stormheim's parent area 7541.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Leystone Basilisks', `AreaGroupID`=0, `ItemDrop1`=134104
WHERE `ID`=41505 AND `QuestSortID`=7541 AND `QuestInfoID`=120 AND `AreaGroupID`=4276
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Amount`=60, `Flags2`=1, `Description`='', `VerifiedBuild`=23911
WHERE `ID`=282455 AND `QuestID`=41505 AND `Type`=1 AND `ObjectID`=134104 AND `Amount`=40;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41505,43200,11153,0,1,0,'7541',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7541,1741,0,'6398',0,'Leystone Basilisks - Stormheim eastern coast');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7541,1741,0,0,60,0,41505,0,0,0,0,'','Stormheim coast basilisks - active rotation'),
    (23,7541,1741,0,0,9,0,41505,0,0,0,0,'','Stormheim coast basilisks - accepted task');

-- Use the existing Basilisk entry and its native corpse-looting and mining routes.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`spawndist`,`MovementType`)
VALUES
    (25310463,103514,1220,7541,7541,1,1,'6398',2608.23,414.875,59.9476,3.8,180,0,0),
    (25310464,103514,1220,7541,7541,1,1,'6398',2554.07,438.083,56.6672,5.2,180,0,0),
    (25310465,103514,1220,7541,7541,1,1,'6398',2577.28,368.458,41.1985,2.1,180,0,0),
    (25310466,103514,1220,7541,7541,1,1,'6398',2631.44,333.645,32.7989,0.2,180,0,0),
    (25310467,103514,1220,7541,7541,1,1,'6398',2515.38,464.895,51.3873,3.1,180,0,0),
    (25310468,103514,1220,7541,7541,1,1,'6398',2608.23,430.875,62.3699,0.9,180,0,0),
    (25310469,103514,1220,7541,7541,1,1,'6398',2570.07,438.083,60.8806,4.7,180,0,0),
    (25310470,103514,1220,7541,7541,1,1,'6398',2624.23,414.875,66.3435,0.6,180,0,0),
    (25310471,103514,1220,7541,7541,1,1,'6398',2554.07,454.083,62.769,5.1,180,0,0),
    (25310472,103514,1220,7541,7541,1,1,'6398',2577.28,384.458,44.9942,1.4,180,0,0),
    (25310473,103514,1220,7541,7541,1,1,'6398',2538.07,438.083,53.858,2.5,180,0,0),
    (25310474,103514,1220,7541,7541,1,1,'6398',2561.28,368.458,42.977,0.4,180,0,0);

COMMIT;
