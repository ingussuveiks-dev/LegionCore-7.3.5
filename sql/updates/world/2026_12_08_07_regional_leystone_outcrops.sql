-- Restore the five single-origin Leystone world quests across Azsuna, Val'sharah and Stormheim.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`=CASE `ID`
    WHEN 41454 THEN 'Luminous Leystone Outcropping'
    WHEN 41455 THEN 'Gleaming Leystone Outcropping'
    WHEN 41457 THEN 'Radiant Leystone Outcropping'
    WHEN 41458 THEN 'Hardened Leystone Outcropping'
    WHEN 41459 THEN 'Dense Leystone Outcropping'
END,
    `ItemDrop1`=CASE `ID` WHEN 41454 THEN 141226 WHEN 41455 THEN 141229 WHEN 41457 THEN 141230 WHEN 41458 THEN 141227 WHEN 41459 THEN 141242 END
WHERE (`ID`,`QuestSortID`) IN ((41454,7334),(41455,7334),(41457,7558),(41458,7558),(41459,7541))
    AND `QuestInfoID`=120 AND `AreaGroupID`=0 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Flags2`=1, `Description`='', `VerifiedBuild`=24330
WHERE `ID`=282403 AND `QuestID`=41454 AND `Type`=1 AND `ObjectID`=141226 AND `Amount`=1 AND `Flags2`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=CASE `ID` WHEN 282404 THEN 141229 WHEN 282405 THEN 141230 WHEN 282406 THEN 141227 WHEN 282407 THEN 141242 END,
    `Flags2`=1, `Description`='', `VerifiedBuild`=CASE `ID` WHEN 282404 THEN 25549 WHEN 282406 THEN 23911 ELSE 24330 END
WHERE (`ID`,`QuestID`) IN ((282404,41455),(282405,41457),(282406,41458),(282407,41459))
    AND `Type`=0 AND `ObjectID`=103578 AND `Amount`=1;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41454,43200,11124,0,1,0,'7361',0,0),
    (41455,43200,11125,0,1,0,'7345',0,0),
    (41457,43200,11126,0,1,0,'8333',0,0),
    (41458,43200,11127,0,1,0,'7659',0,0),
    (41459,43200,11128,0,1,0,'7563',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7334,1726,0,'6371',0,'Luminous Leystone Outcropping'),
    (7334,1727,0,'6377',0,'Gleaming Leystone Outcropping'),
    (7558,1728,0,'6378',0,'Radiant Leystone Outcropping'),
    (7558,1729,0,'6380',0,'Hardened Leystone Outcropping'),
    (7541,1730,0,'6384',0,'Dense Leystone Outcropping');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7334,1726,0,0,60,0,41454,0,0,0,0,'','Luminous Leystone Outcropping - active rotation'),
    (23,7334,1726,0,0,9,0,41454,0,0,0,0,'','Luminous Leystone Outcropping - accepted mining task'),
    (4,247937,141226,0,0,60,0,41454,0,0,0,0,'','Luminous Leystone Ore - active mining rotation'),
    (23,7334,1727,0,0,60,0,41455,0,0,0,0,'','Gleaming Leystone Outcropping - active rotation'),
    (23,7334,1727,0,0,9,0,41455,0,0,0,0,'','Gleaming Leystone Outcropping - accepted mining task'),
    (4,247938,141229,0,0,60,0,41455,0,0,0,0,'','Gleaming Leystone Ore - active mining rotation'),
    (23,7558,1728,0,0,60,0,41457,0,0,0,0,'','Radiant Leystone Outcropping - active rotation'),
    (23,7558,1728,0,0,9,0,41457,0,0,0,0,'','Radiant Leystone Outcropping - accepted mining task'),
    (4,247939,141230,0,0,60,0,41457,0,0,0,0,'','Radiant Leystone Ore - active mining rotation'),
    (23,7558,1729,0,0,60,0,41458,0,0,0,0,'','Hardened Leystone Outcropping - active rotation'),
    (23,7558,1729,0,0,9,0,41458,0,0,0,0,'','Hardened Leystone Outcropping - accepted mining task'),
    (4,247940,141227,0,0,60,0,41458,0,0,0,0,'','Hardened Leystone Ore - active mining rotation'),
    (23,7541,1730,0,0,60,0,41459,0,0,0,0,'','Dense Leystone Outcropping - active rotation'),
    (23,7541,1730,0,0,9,0,41459,0,0,0,0,'','Dense Leystone Outcropping - accepted mining task'),
    (4,247941,141242,0,0,60,0,41459,0,0,0,0,'','Dense Leystone Ore - active mining rotation');

-- The Hardened deposit uses the same mining lock and personal loot as the adjacent templates.
UPDATE `gameobject_template`
SET `name`='Hardened Leystone Outcropping', `flags`=2113540, `Data1`=247940, `Data18`=110,
    `Data30`=69024, `questItem1`=141227
WHERE `entry`=247940 AND `type`=3 AND `displayId`=29856 AND `Data0`=38 AND `Data1`=60576
    AND `flags`=2097152 AND `Data18`=100 AND `Data30`=0 AND `questItem1`=128769;

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES
    (247937,141226,0,0,100,1,1,0,1,1,'Luminous Leystone Outcropping - quest ore'),
    (247938,141229,0,0,100,1,1,0,1,1,'Gleaming Leystone Outcropping - quest ore'),
    (247939,141230,0,0,100,1,1,0,1,1,'Radiant Leystone Outcropping - quest ore'),
    (247941,141242,0,0,100,1,1,0,1,1,'Dense Leystone Outcropping - quest ore');

-- Gleaming is underwater in Mak'rana. Hardened is on the underground Heroes' Rest floor.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310366,247937,1220,7334,7361,1,1,'6371',1208.7,5969.75,38.5149,0,0,0,0,1,60,255,1),
    (25310367,247938,1220,7334,7345,1,1,'6377',-843.181,5739.12,-29.9584,0,0,0,0,1,60,255,1),
    (25310368,247939,1220,7558,8333,1,1,'6378',3517.45,6762.88,152.051,0,0,0,0,1,60,255,1),
    (25310369,247940,1220,7558,7659,1,1,'6380',2998.92,7501.27,-22.1205,0,0,0,0,1,60,255,1),
    (25310370,247941,1220,7541,7563,1,1,'6384',4670.27,3049.02,11.5114,0,0,0,0,1,60,255,1);

COMMIT;
