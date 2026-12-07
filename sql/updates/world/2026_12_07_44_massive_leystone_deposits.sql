-- The 26972 objective and TDB 735.00 use ten Massive Leystone Ore for this task.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Massive Leystone Deposits', `ItemDrop1`=141232
WHERE `ID`=41433 AND `QuestInfoID`=120 AND `AreaGroupID`=0
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141232, `Flags2`=1, `Description`='', `VerifiedBuild`=23911
WHERE `ID`=282372 AND `QuestID`=41433 AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41433,43200,11107,0,1,0,'7833',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1714,0,'6342',0,'Massive Leystone Deposits - Rockaway Coast');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1714,0,0,60,0,41433,0,0,0,0,'','Massive Leystone Deposits - active rotation'),
    (23,7503,1714,0,0,9,0,41433,0,0,0,0,'','Massive Leystone Deposits - accepted mining task'),
    (4,247907,141232,0,0,60,0,41433,0,0,0,0,'','Massive Leystone Ore - active mining rotation');

-- The original model, mining lock and loot key are already correct.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (247907,141232,0,0,100,1,1,0,1,1,'Rockaway Coast - Massive Leystone Ore');

-- Dry, ground-connected placements along Rockaway Coast below Highmountain Burial Ground.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310246,247907,1220,7503,7833,1,1,'6342',4742,5759,2.62371,0,0,0,0,1,60,255,1),
    (25310247,247907,1220,7503,7833,1,1,'6342',4727,5739,7.85484,0,0,0,0,1,60,255,1),
    (25310248,247907,1220,7503,7833,1,1,'6342',4712,5719,11.9924,0,0,0,0,1,60,255,1),
    (25310249,247907,1220,7503,7833,1,1,'6342',4702,5699,18.5413,0,0,0,0,1,60,255,1),
    (25310250,247907,1220,7503,7833,1,1,'6342',4727,5779,1.545,0,0,0,0,1,60,255,1),
    (25310251,247907,1220,7503,7833,1,1,'6342',4712,5774,1.23387,0,0,0,0,1,60,255,1),
    (25310252,247907,1220,7503,7833,1,1,'6342',4677,5779,0.445629,0,0,0,0,1,60,255,1),
    (25310253,247907,1220,7503,7833,1,1,'6342',4637,5804,0.506729,0,0,0,0,1,60,255,1),
    (25310254,247907,1220,7503,7833,1,1,'6342',4632,5774,13.2415,0,0,0,0,1,60,255,1),
    (25310255,247907,1220,7503,7833,1,1,'6342',4622,5764,19.9288,0,0,0,0,1,60,255,1);

COMMIT;
