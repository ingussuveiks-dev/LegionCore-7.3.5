-- Restore the six-ore world quests and their matching 26972 cave and terrain areas.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`=CASE `ID`
    WHEN 41495 THEN 'Brilliant Leystone Seams'
    WHEN 41496 THEN 'Raw Leystone Seams'
    WHEN 41497 THEN 'Wild Leystone Seams'
END,
    `ItemDrop1`=CASE `ID` WHEN 41495 THEN 141228 WHEN 41496 THEN 141218 WHEN 41497 THEN 141241 END
WHERE (`ID`,`QuestSortID`,`AreaGroupID`) IN ((41495,7334,4238),(41496,7558,4490),(41497,7541,4627))
    AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Flags2`=1, `Description`='', `VerifiedBuild`=22995
WHERE `ID`=282445 AND `QuestID`=41496 AND `Type`=1 AND `ObjectID`=141218 AND `Amount`=6 AND `Flags2`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=CASE `ID` WHEN 282444 THEN 141228 WHEN 282446 THEN 141241 END,
    `Flags2`=1, `Description`='', `VerifiedBuild`=25549
WHERE (`ID`,`QuestID`) IN ((282444,41495),(282446,41497))
    AND `Type`=0 AND `ObjectID`=103552 AND `Amount`=6;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41495,43200,11144,0,1,0,'7339 7361',0,0),
    (41496,43200,11145,0,1,0,'7910',0,0),
    (41497,43200,11146,0,1,0,'8095 8103 8167',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7334,1731,0,'6385',0,'Brilliant Leystone Seams'),
    (7558,1732,0,'6386',0,'Raw Leystone Seams'),
    (7541,1733,0,'6387',0,'Wild Leystone Seams');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7334,1731,0,0,60,0,41495,0,0,0,0,'','Brilliant Leystone Seams - active rotation'),
    (23,7334,1731,0,0,9,0,41495,0,0,0,0,'','Brilliant Leystone Seams - accepted mining task'),
    (4,247987,141228,0,0,60,0,41495,0,0,0,0,'','Brilliant Leystone Ore - active mining rotation'),
    (23,7558,1732,0,0,60,0,41496,0,0,0,0,'','Raw Leystone Seams - active rotation'),
    (23,7558,1732,0,0,9,0,41496,0,0,0,0,'','Raw Leystone Seams - accepted mining task'),
    (4,247988,141218,0,0,60,0,41496,0,0,0,0,'','Raw Leystone Ore - active mining rotation'),
    (23,7541,1733,0,0,60,0,41497,0,0,0,0,'','Wild Leystone Seams - active rotation'),
    (23,7541,1733,0,0,9,0,41497,0,0,0,0,'','Wild Leystone Seams - accepted mining task'),
    (4,247989,141241,0,0,60,0,41497,0,0,0,0,'','Wild Leystone Ore - active mining rotation');

-- All three item loot rows already exist. Preserve each visible seam model and lock.
UPDATE `gameobject_template`
SET `Data1`=247987, `Data18`=110, `Data30`=69012, `questItem1`=141228
WHERE `entry`=247987 AND `type`=3 AND `displayId`=31070 AND `Data0`=38
    AND `Data1`=60576 AND `Data18`=100 AND `Data30`=0 AND `questItem1`=128769;

UPDATE `gameobject_template`
SET `Data1`=247988, `questItem1`=141218
WHERE `entry`=247988 AND `type`=3 AND `displayId`=36277 AND `Data0`=38
    AND `Data1`=0 AND `Data18`=110 AND `Data30`=69019 AND `questItem1`=0;

UPDATE `gameobject_template`
SET `name`='Wild Leystone Seam', `Data1`=247989
WHERE `entry`=247989 AND `type`=3 AND `displayId`=36277 AND `Data0`=38
    AND `Data1`=0 AND `Data18`=110 AND `Data30`=69033 AND `questItem1`=141241;

-- The Raw seam positions are on the connected Sleeper's Barrow floor below Steelclaw Vale.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310371,247987,1220,7334,7361,1,1,'6385',1257.03,6239.93,75.4101,0,0,0,0,1,60,255,1),
    (25310372,247987,1220,7334,7361,1,1,'6385',1191.12,6226.75,86.828,0,0,0,0,1,60,255,1),
    (25310373,247987,1220,7334,7361,1,1,'6385',1147.19,5917.04,82.1131,0,0,0,0,1,60,255,1),
    (25310374,247987,1220,7334,7361,1,1,'6385',1112.04,6193.8,95.7794,0,0,0,0,1,60,255,1),
    (25310375,247987,1220,7334,7361,1,1,'6385',1270.21,6127.9,86.3263,0,0,0,0,1,60,255,1),
    (25310376,247987,1220,7334,7361,1,1,'6385',1142.79,6094.96,51.5644,0,0,0,0,1,60,255,1),
    (25310377,247988,1220,7558,7910,1,1,'6386',1721.4,6856.55,0.00260115,0,0,0,0,1,60,255,1),
    (25310378,247988,1220,7558,7910,1,1,'6386',1769.15,6845.53,5.37306,0,0,0,0,1,60,255,1),
    (25310379,247988,1220,7558,7910,1,1,'6386',1676.67,6922.68,-9.47983,0,0,0,0,1,60,255,1),
    (25310380,247988,1220,7558,7910,1,1,'6386',1753.15,6845.53,1.65352,0,0,0,0,1,60,255,1),
    (25310381,247988,1220,7558,7910,1,1,'6386',1785.15,6845.53,9.66423,0,0,0,0,1,60,255,1),
    (25310382,247988,1220,7558,7910,1,1,'6386',1737.4,6856.55,-0.44326,0,0,0,0,1,60,255,1),
    (25310383,247989,1220,7541,8095,1,1,'6387',4086.09,2573.25,236.424,0,0,0,0,1,60,255,1),
    (25310384,247989,1220,7541,8095,1,1,'6387',4090.22,2551.45,251.106,0,0,0,0,1,60,255,1),
    (25310385,247989,1220,7541,8095,1,1,'6387',4089.96,2277.34,327.968,0,0,0,0,1,60,255,1),
    (25310386,247989,1220,7541,8095,1,1,'6387',3722.43,2201.92,304.553,0,0,0,0,1,60,255,1),
    (25310387,247989,1220,7541,8095,1,1,'6387',4128.65,2532.63,215.243,0,0,0,0,1,60,255,1),
    (25310388,247989,1220,7541,8095,1,1,'6387',3679.87,2463.01,342.752,0,0,0,0,1,60,255,1);

COMMIT;
