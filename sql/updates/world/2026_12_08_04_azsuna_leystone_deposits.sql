-- Restore the four released Azsuna mining objectives, using the corresponding native rotations.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`=CASE `ID`
    WHEN 41434 THEN 'Glowing Leystone Deposits'
    WHEN 41435 THEN 'Smooth Leystone Deposits'
    WHEN 41437 THEN 'Fine Leystone Deposits'
    WHEN 41438 THEN 'Charged Leystone Deposits'
END,
    `ItemDrop1`=CASE `ID` WHEN 41434 THEN 141223 WHEN 41435 THEN 141224 WHEN 41437 THEN 141225 WHEN 41438 THEN 141238 END
WHERE (`ID`,`AreaGroupID`) IN ((41434,4194),(41435,4219),(41437,0),(41438,4190))
    AND `QuestSortID`=7334 AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=CASE `ID` WHEN 282373 THEN 141223 WHEN 282374 THEN 141224 WHEN 282377 THEN 141225 WHEN 282378 THEN 141238 END,
    `Flags2`=1, `Description`='', `VerifiedBuild`=CASE `ID` WHEN 282373 THEN 25549 WHEN 282374 THEN 25549 ELSE 24330 END
WHERE (`ID`,`QuestID`) IN ((282373,41434),(282374,41435),(282377,41437),(282378,41438))
    AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41434,43200,11108,0,1,0,'7348',0,0),
    (41435,43200,11109,0,1,0,'7352',0,0),
    (41437,43200,11110,0,1,0,'7341 7360',0,0),
    (41438,43200,11111,0,1,0,'7344',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7334,1715,0,'6347',0,'Glowing Leystone Deposits'),
    (7334,1716,0,'6348',0,'Smooth Leystone Deposits'),
    (7334,1717,0,'6349',0,'Fine Leystone Deposits'),
    (7334,1718,0,'6351',0,'Charged Leystone Deposits');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7334,1715,0,0,60,0,41434,0,0,0,0,'','Glowing Leystone Deposits - active rotation'),
    (23,7334,1715,0,0,9,0,41434,0,0,0,0,'','Glowing Leystone Deposits - accepted mining task'),
    (4,247908,141223,0,0,60,0,41434,0,0,0,0,'','Glowing Leystone Ore - active mining rotation'),
    (23,7334,1716,0,0,60,0,41435,0,0,0,0,'','Smooth Leystone Deposits - active rotation'),
    (23,7334,1716,0,0,9,0,41435,0,0,0,0,'','Smooth Leystone Deposits - accepted mining task'),
    (4,247909,141224,0,0,60,0,41435,0,0,0,0,'','Smooth Leystone Ore - active mining rotation'),
    (23,7334,1717,0,0,60,0,41437,0,0,0,0,'','Fine Leystone Deposits - active rotation'),
    (23,7334,1717,0,0,9,0,41437,0,0,0,0,'','Fine Leystone Deposits - accepted mining task'),
    (4,247910,141225,0,0,60,0,41437,0,0,0,0,'','Fine Leystone Ore - active mining rotation'),
    (23,7334,1718,0,0,60,0,41438,0,0,0,0,'','Charged Leystone Deposits - active rotation'),
    (23,7334,1718,0,0,9,0,41438,0,0,0,0,'','Charged Leystone Deposits - accepted mining task'),
    (4,247911,141238,0,0,60,0,41438,0,0,0,0,'','Charged Leystone Ore - active mining rotation');

-- Reconnect the Smooth deposit to its existing quest loot and restore the missing Fine template.
UPDATE `gameobject_template`
SET `name`='Smooth Leystone Deposit', `flags`=2113540, `Data1`=247909, `Data18`=110,
    `Data30`=69016, `questItem1`=141224
WHERE `entry`=247909 AND `type`=3 AND `displayId`=29856 AND `Data0`=38 AND `Data1`=60576
    AND `flags`=2097152 AND `Data18`=100 AND `Data30`=0 AND `questItem1`=128769;

INSERT IGNORE INTO `gameobject_template`
    (`entry`,`type`,`displayId`,`name`,`size`,`faction`,`flags`,`Data0`,`Data1`,`Data18`,`Data30`,`questItem1`,`VerifiedBuild`)
VALUES (247910,3,29856,'Fine Leystone Deposit',1.5,94,2113540,38,247910,110,69017,141225,0);

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES
    (247908,141223,0,0,100,1,1,0,1,1,'Azsuna - Glowing Leystone Ore'),
    (247910,141225,0,0,100,1,1,0,1,1,'Azsuna - Fine Leystone Ore'),
    (247911,141238,0,0,100,1,1,0,1,1,'Azsuna - Charged Leystone Ore');

-- Positions use 7.3.5 collision and area data, including the cave and the shallow sea floor.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310256,247908,1220,7334,7348,1,1,'6347',-542,6778,-0.338083,0,0,0,0,1,60,255,1),
    (25310257,247908,1220,7334,7348,1,1,'6347',-597,6743,0.00281799,0,0,0,0,1,60,255,1),
    (25310258,247908,1220,7334,7348,1,1,'6347',-477,6703,0.76664,0,0,0,0,1,60,255,1),
    (25310259,247908,1220,7334,7348,1,1,'6347',-532,6693,-4.09426,0,0,0,0,1,60,255,1),
    (25310260,247908,1220,7334,7348,1,1,'6347',-647,6653,0.472691,0,0,0,0,1,60,255,1),
    (25310261,247908,1220,7334,7348,1,1,'6347',-617,6633,-2.63842,0,0,0,0,1,60,255,1),
    (25310262,247908,1220,7334,7348,1,1,'6347',-632,6623,-8.03514,0,0,0,0,1,60,255,1),
    (25310263,247908,1220,7334,7348,1,1,'6347',-642,6563,-1.3303,0,0,0,0,1,60,255,1),
    (25310264,247908,1220,7334,7348,1,1,'6347',-692,6558,-2.22556,0,0,0,0,1,60,255,1),
    (25310265,247908,1220,7334,7348,1,1,'6347',-717,6503,-1.72867,0,0,0,0,1,60,255,1),
    (25310266,247909,1220,7334,7352,1,1,'6348',110.263,6411.26,-7.37414,0,0,0,0,1,60,255,1),
    (25310267,247909,1220,7334,7352,1,1,'6348',145.412,6404.67,-16.0463,0,0,0,0,1,60,255,1),
    (25310268,247909,1220,7334,7352,1,1,'6348',250.862,6398.08,-18.8013,0,0,0,0,1,60,255,1),
    (25310269,247909,1220,7334,7352,1,1,'6348',338.737,6384.9,-5.64711,0,0,0,0,1,60,255,1),
    (25310270,247909,1220,7334,7352,1,1,'6348',220.106,6365.13,-30.3268,0,0,0,0,1,60,255,1),
    (25310271,247909,1220,7334,7352,1,1,'6348',299.194,6338.77,-7.81057,0,0,0,0,1,60,255,1),
    (25310272,247909,1220,7334,7352,1,1,'6348',215.713,6272.88,-7.15425,0,0,0,0,1,60,255,1),
    (25310273,247909,1220,7334,7352,1,1,'6348',268.438,6266.29,-9.132,0,0,0,0,1,60,255,1),
    (25310274,247909,1220,7334,7352,1,1,'6348',215.713,6239.93,-5.8999,0,0,0,0,1,60,255,1),
    (25310275,247909,1220,7334,7352,1,1,'6348',141.019,6220.16,-3.62001,0,0,0,0,1,60,255,1),
    (25310276,247910,1220,7334,7341,1,1,'6349',338,7159,96.95,0,0,0,0,1,60,255,1),
    (25310277,247910,1220,7334,7341,1,1,'6349',258,7151,81.9052,0,0,0,0,1,60,255,1),
    (25310278,247910,1220,7334,7341,1,1,'6349',378,7151,118.634,0,0,0,0,1,60,255,1),
    (25310279,247910,1220,7334,7360,1,1,'6349',170,7103,100.715,0,0,0,0,1,60,255,1),
    (25310280,247910,1220,7334,7360,1,1,'6349',306,7087,82.9577,0,0,0,0,1,60,255,1),
    (25310281,247910,1220,7334,7360,1,1,'6349',242,7023,80.7166,0,0,0,0,1,60,255,1),
    (25310282,247910,1220,7334,7360,1,1,'6349',370,7015,96.1877,0,0,0,0,1,60,255,1),
    (25310283,247910,1220,7334,7360,1,1,'6349',466,6975,103.775,0,0,0,0,1,60,255,1),
    (25310284,247910,1220,7334,7360,1,1,'6349',434,6967,106.525,0,0,0,0,1,60,255,1),
    (25310285,247910,1220,7334,7360,1,1,'6349',202,6895,89.3527,0,0,0,0,1,60,255,1),
    (25310286,247911,1220,7334,7344,1,1,'6351',-249,6679,42.8719,0,0,0,0,1,60,255,1),
    (25310287,247911,1220,7334,7344,1,1,'6351',-351,6679,-0.530235,0,0,0,0,1,60,255,1),
    (25310288,247911,1220,7334,7344,1,1,'6351',-213,6631,5.76486,0,0,0,0,1,60,255,1),
    (25310289,247911,1220,7334,7344,1,1,'6351',-357,6625,0.242023,0,0,0,0,1,60,255,1),
    (25310290,247911,1220,7334,7344,1,1,'6351',-255,6607,7.5499,0,0,0,0,1,60,255,1),
    (25310291,247911,1220,7334,7344,1,1,'6351',-423,6595,0.365921,0,0,0,0,1,60,255,1),
    (25310292,247911,1220,7334,7344,1,1,'6351',-153,6571,44.3738,0,0,0,0,1,60,255,1),
    (25310293,247911,1220,7334,7344,1,1,'6351',-201,6523,-0.252945,0,0,0,0,1,60,255,1),
    (25310294,247911,1220,7334,7344,1,1,'6351',-249,6523,0.566196,0,0,0,0,1,60,255,1),
    (25310295,247911,1220,7334,7344,1,1,'6351',-159,6517,2.96314,0,0,0,0,1,60,255,1);

COMMIT;
