-- The 26972 task and 735.00 objective identify 10 Bright Leystone Ore in Crystal Fissure.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Bright Leystone Deposits', `ItemDrop1`=141231
WHERE `ID`=41203 AND `QuestInfoID`=120 AND `AreaGroupID`=4539 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141231, `Flags2`=1, `Description`='', `VerifiedBuild`=23911
WHERE `ID`=282018 AND `QuestID`=41203 AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41203,43200,10877,0,1,0,'7845',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1708,0,'6336',0,'Bright Leystone Deposits - Crystal Fissure');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1708,0,0,60,0,41203,0,0,0,0,'','Bright Leystone Deposits - active rotation'),
    (23,7503,1708,0,0,9,0,41203,0,0,0,0,'','Bright Leystone Deposits - accepted mining task'),
    (4,247904,141231,0,0,60,0,41203,0,0,0,0,'','Bright Leystone Ore - active mining rotation');

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (247904,141231,0,0,100,1,1,0,1,1,'Crystal Fissure - Bright Leystone Ore');

-- Both accessible levels of the cave, within the original quest search polygon.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310208,247904,1220,7503,7845,1,1,'6336',4483,4039,744.496,0,0,0,0,1,60,255,1),
    (25310209,247904,1220,7503,7845,1,1,'6336',4435,4007,744.135,0,0,0,0,1,60,255,1),
    (25310210,247904,1220,7503,7845,1,1,'6336',4403,3991,741.377,0,0,0,0,1,60,255,1),
    (25310211,247904,1220,7503,7845,1,1,'6336',4387,3959,742.339,0,0,0,0,1,60,255,1),
    (25310212,247904,1220,7503,7845,1,1,'6336',4419,3903,740.93,0,0,0,0,1,60,255,1),
    (25310213,247904,1220,7503,7845,1,1,'6336',4355,3943,703.167,0,0,0,0,1,60,255,1),
    (25310214,247904,1220,7503,7845,1,1,'6336',4403,3943,706.198,0,0,0,0,1,60,255,1),
    (25310215,247904,1220,7503,7845,1,1,'6336',4435,3927,704.281,0,0,0,0,1,60,255,1),
    (25310216,247904,1220,7503,7845,1,1,'6336',4451,3959,713.068,0,0,0,0,1,60,255,1),
    (25310217,247904,1220,7503,7845,1,1,'6336',4515,3959,702.978,0,0,0,0,1,60,255,1);

COMMIT;
