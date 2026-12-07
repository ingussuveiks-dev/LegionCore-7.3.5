-- TDB 735.00 uses AreaGroupID 0 for these three quests. Use the actual deposit areas
-- as the rotation areas instead of admitting the task at Moonrest or all over Val'sharah.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`=CASE `ID`
    WHEN 41439 THEN 'Exquisite Leystone Deposits'
    WHEN 41440 THEN 'Magnificent Leystone Deposits'
    WHEN 41441 THEN 'Superior Leystone Deposits'
END,
    `ItemDrop1`=CASE `ID` WHEN 41439 THEN 141233 WHEN 41440 THEN 141234 WHEN 41441 THEN 141236 END,
    `AreaGroupID`=0
WHERE (`ID`,`AreaGroupID`) IN ((41439,4667),(41440,4273),(41441,0))
    AND `QuestSortID`=7558 AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=CASE `ID` WHEN 282379 THEN 141233 WHEN 282380 THEN 141234 WHEN 282381 THEN 141236 END,
    `Flags2`=1, `Description`='', `VerifiedBuild`=CASE WHEN `ID`=282381 THEN 23911 ELSE 25549 END
WHERE (`ID`,`QuestID`) IN ((282379,41439),(282380,41440),(282381,41441))
    AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41439,43200,11112,0,1,0,'7666',0,0),
    (41440,43200,11113,0,1,0,'7642',0,0),
    (41441,43200,11114,0,1,0,'7780',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7558,1719,0,'6357',0,'Exquisite Leystone Deposits'),
    (7558,1720,0,'6358',0,'Magnificent Leystone Deposits'),
    (7558,1721,0,'6359',0,'Superior Leystone Deposits');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7558,1719,0,0,60,0,41439,0,0,0,0,'','Exquisite Leystone Deposits - active rotation'),
    (23,7558,1719,0,0,9,0,41439,0,0,0,0,'','Exquisite Leystone Deposits - accepted mining task'),
    (4,247912,141233,0,0,60,0,41439,0,0,0,0,'','Exquisite Leystone Ore - active mining rotation'),
    (23,7558,1720,0,0,60,0,41440,0,0,0,0,'','Magnificent Leystone Deposits - active rotation'),
    (23,7558,1720,0,0,9,0,41440,0,0,0,0,'','Magnificent Leystone Deposits - accepted mining task'),
    (4,247913,141234,0,0,60,0,41440,0,0,0,0,'','Magnificent Leystone Ore - active mining rotation'),
    (23,7558,1721,0,0,60,0,41441,0,0,0,0,'','Superior Leystone Deposits - active rotation'),
    (23,7558,1721,0,0,9,0,41441,0,0,0,0,'','Superior Leystone Deposits - accepted mining task'),
    (4,247914,141236,0,0,60,0,41441,0,0,0,0,'','Superior Leystone Ore - active mining rotation');

-- The quest ore loot rows already exist. Reconnect these deposits to them.
UPDATE `gameobject_template`
SET `name`=CASE `entry`
    WHEN 247912 THEN 'Exquisite Leystone Deposit'
    WHEN 247913 THEN 'Magnificent Leystone Deposit'
    WHEN 247914 THEN 'Superior Leystone Deposit'
END,
    `flags`=2113540, `Data1`=`entry`, `Data18`=110,
    `Data30`=CASE `entry` WHEN 247912 THEN 69021 WHEN 247913 THEN 69022 WHEN 247914 THEN 69023 END,
    `questItem1`=CASE `entry` WHEN 247912 THEN 141233 WHEN 247913 THEN 141234 WHEN 247914 THEN 141236 END
WHERE (`entry`,`flags`) IN ((247912,0),(247913,2097152),(247914,0))
    AND `type`=3 AND `displayId`=29856 AND `Data0`=38 AND `Data1`=60576
    AND `Data18`=100 AND `Data30`=0 AND `questItem1`=128769;

-- Each location is connected to its local ground approach in the 26972 navmesh.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310296,247912,1220,7558,7666,1,1,'6357',3098.74,6018.97,275.982,0,0,0,0,1,60,255,1),
    (25310297,247912,1220,7558,7666,1,1,'6357',3157.51,5996.93,275.137,0,0,0,0,1,60,255,1),
    (25310298,247912,1220,7558,7666,1,1,'6357',3039.98,5947.33,276.16,0,0,0,0,1,60,255,1),
    (25310299,247912,1220,7558,7666,1,1,'6357',3080.38,5903.25,301.352,0,0,0,0,1,60,255,1),
    (25310300,247912,1220,7558,7666,1,1,'6357',3050.99,5842.63,307.955,0,0,0,0,1,60,255,1),
    (25310301,247912,1220,7558,7666,1,1,'6357',3003.9,5875.7,276.084,0,0,0,0,1,60,255,1),
    (25310302,247912,1220,7558,7666,1,1,'6357',2987.9,5891.7,281.788,0,0,0,0,1,60,255,1),
    (25310303,247912,1220,7558,7666,1,1,'6357',3114.74,6002.97,275.401,0,0,0,0,1,60,255,1),
    (25310304,247912,1220,7558,7666,1,1,'6357',3141.51,6012.93,275.182,0,0,0,0,1,60,255,1),
    (25310305,247912,1220,7558,7666,1,1,'6357',3141.51,5980.93,278.747,0,0,0,0,1,60,255,1),
    (25310306,247913,1220,7558,7642,1,1,'6358',2724.1,7143.09,41.268,0,0,0,0,1,60,255,1),
    (25310307,247913,1220,7558,7642,1,1,'6358',2680.03,7324.94,14.9182,0,0,0,0,1,60,255,1),
    (25310308,247913,1220,7558,7642,1,1,'6358',2669.01,7187.18,73.6116,0,0,0,0,1,60,255,1),
    (25310309,247913,1220,7558,7642,1,1,'6358',2688.68,7189.67,53.9904,0,0,0,0,1,60,255,1),
    (25310310,247913,1220,7558,7642,1,1,'6358',2647.63,7346.98,24.629,0,0,0,0,1,60,255,1),
    (25310311,247913,1220,7558,7642,1,1,'6358',2636.61,7121.05,123.536,0,0,0,0,1,60,255,1),
    (25310312,247913,1220,7558,7642,1,1,'6358',2680.68,7275.34,25.0375,0,0,0,0,1,60,255,1),
    (25310313,247913,1220,7558,7642,1,1,'6358',2600.53,7349.47,38.5906,0,0,0,0,1,60,255,1),
    (25310314,247913,1220,7558,7642,1,1,'6358',2633.59,7244.77,69.9929,0,0,0,0,1,60,255,1),
    (25310315,247913,1220,7558,7642,1,1,'6358',2656.68,7275.34,43.5186,0,0,0,0,1,60,255,1),
    (25310316,247914,1220,7558,7780,1,1,'6359',3197.91,7699.65,82.4332,0,0,0,0,1,60,255,1),
    (25310317,247914,1220,7558,7780,1,1,'6359',2981.21,7572.91,33.5937,0,0,0,0,1,60,255,1),
    (25310318,247914,1220,7558,7780,1,1,'6359',3003.25,7677.6,2.18808,0,0,0,0,1,60,255,1),
    (25310319,247914,1220,7558,7780,1,1,'6359',3139.14,7633.52,61.7631,0,0,0,0,1,60,255,1),
    (25310320,247914,1220,7558,7780,1,1,'6359',3039.98,7600.46,51.5763,0,0,0,0,1,60,255,1),
    (25310321,247914,1220,7558,7780,1,1,'6359',3016.63,7600.46,43.0756,0,0,0,0,1,60,255,1),
    (25310322,247914,1220,7558,7780,1,1,'6359',3139.14,7594.95,79.6031,0,0,0,0,1,60,255,1),
    (25310323,247914,1220,7558,7780,1,1,'6359',3039.98,7578.95,8.4503,0,0,0,0,1,60,255,1),
    (25310324,247914,1220,7558,7780,1,1,'6359',3036.3,7618.95,40.9646,0,0,0,0,1,60,255,1),
    (25310325,247914,1220,7558,7780,1,1,'6359',3084.05,7784.79,2.60128,0,0,0,0,1,60,255,1);

COMMIT;
