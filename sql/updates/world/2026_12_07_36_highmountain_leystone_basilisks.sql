-- Restore the two Highmountain variants while retaining the shared wild basilisk and loot template.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Leystone Basilisks', `ItemDrop1`=134104
WHERE `ID` IN (41196,41198) AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Amount`=60, `Flags2`=1, `Description`='', `VerifiedBuild`=23911
WHERE `ID`=281999 AND `QuestID`=41196 AND `Type`=1 AND `ObjectID`=134104 AND `Amount`=40;

UPDATE `quest_objectives`
SET `Amount`=60, `Flags2`=1, `Description`='', `VerifiedBuild`=24330
WHERE `ID`=282011 AND `QuestID`=41198 AND `Type`=1 AND `ObjectID`=134104 AND `Amount`=40;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41196,43200,10871,0,1,0,'8019',0,0),
    (41198,43200,10872,0,1,0,'7836',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7503,1705,0,'6333',0,'Leystone Basilisks - Stonecrown Cavern'),
    (7503,1706,0,'6334',0,'Leystone Basilisks - Mucksnout Den');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1705,0,0,60,0,41196,0,0,0,0,'','Stonecrown basilisks - active rotation'),
    (23,7503,1705,0,0,9,0,41196,0,0,0,0,'','Stonecrown basilisks - accepted task'),
    (23,7503,1706,0,0,60,0,41198,0,0,0,0,'','Mucksnout basilisks - active rotation'),
    (23,7503,1706,0,0,9,0,41198,0,0,0,0,'','Mucksnout basilisks - accepted task');

-- Lower cave floors inside both 22908 quest polygons and reachable in the matching 26972 navmesh.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`spawndist`,`MovementType`)
VALUES
    (25310170,103514,1220,7503,8019,1,1,'6333',2718,3690,1353.31,3.8,180,0,0),
    (25310171,103514,1220,7503,8019,1,1,'6333',2638,3690,1353.65,5.2,180,0,0),
    (25310172,103514,1220,7503,8019,1,1,'6333',2662,3650,1353.37,2.1,180,0,0),
    (25310173,103514,1220,7503,8019,1,1,'6333',2686,3634,1352.1,0.2,180,0,0),
    (25310174,103514,1220,7503,8019,1,1,'6333',2662,3610,1349.08,3.1,180,0,0),
    (25310175,103514,1220,7503,8019,1,1,'6333',2622,3634,1327.51,0.9,180,0,0),
    (25310176,103514,1220,7503,8019,1,1,'6333',2590,3610,1319.46,4.7,180,0,0),
    (25310177,103514,1220,7503,8019,1,1,'6333',2558,3634,1312.17,0.6,180,0,0),
    (25310178,103514,1220,7503,8019,1,1,'6333',2534,3650,1352.53,5.1,180,0,0),
    (25310179,103514,1220,7503,8019,1,1,'6333',2558,3578,1354.8,1.4,180,0,0),
    (25310180,103514,1220,7503,8019,1,1,'6333',2590,3578,1350.58,2.5,180,0,0),
    (25310181,103514,1220,7503,8019,1,1,'6333',2638,3554,1355.88,0.4,180,0,0),
    (25310182,103514,1220,7503,7836,1,1,'6334',4822,4790,705.79,4.2,180,0,0),
    (25310183,103514,1220,7503,7836,1,1,'6334',4854,4790,698.859,2.5,180,0,0),
    (25310184,103514,1220,7503,7836,1,1,'6334',4886,4822,694.785,0.1,180,0,0),
    (25310185,103514,1220,7503,7836,1,1,'6334',4918,4806,692.754,3.2,180,0,0),
    (25310186,103514,1220,7503,7836,1,1,'6334',4942,4822,688.32,2.7,180,0,0),
    (25310187,103514,1220,7503,7836,1,1,'6334',4958,4854,690.328,1.2,180,0,0),
    (25310188,103514,1220,7503,7836,1,1,'6334',4918,4870,693.014,2.4,180,0,0),
    (25310189,103514,1220,7503,7836,1,1,'6334',4886,4854,692.847,0.7,180,0,0),
    (25310190,103514,1220,7503,7836,1,1,'6334',4918,4902,692.871,4.1,180,0,0),
    (25310191,103514,1220,7503,7836,1,1,'6334',4942,4934,692.742,3.6,180,0,0),
    (25310192,103514,1220,7503,7836,1,1,'6334',5062,4790,681.409,0.6,180,0,0),
    (25310193,103514,1220,7503,7836,1,1,'6334',5094,4822,682.786,2.7,180,0,0);

COMMIT;
