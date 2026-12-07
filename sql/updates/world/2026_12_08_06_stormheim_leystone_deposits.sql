-- Restore the four Stormheim mining objectives and their 26972 world-state rotations.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`=CASE `ID`
    WHEN 41442 THEN 'Striking Leystone Deposits'
    WHEN 41443 THEN 'Ancient Leystone Deposits'
    WHEN 41444 THEN 'Dark Leystone Deposits'
    WHEN 41445 THEN 'Stormy Leystone Deposits'
END,
    `ItemDrop1`=CASE `ID` WHEN 41442 THEN 141235 WHEN 41443 THEN 141243 WHEN 41444 THEN 141244 WHEN 41445 THEN 141240 END
WHERE (`ID`,`AreaGroupID`) IN ((41442,4420),(41443,4647),(41444,0),(41445,4334))
    AND `QuestSortID`=7541 AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=CASE `ID` WHEN 282382 THEN 141235 WHEN 282383 THEN 141243 WHEN 282384 THEN 141244 WHEN 282385 THEN 141240 END,
    `Flags2`=1, `Description`='', `VerifiedBuild`=CASE `ID` WHEN 282384 THEN 24330 WHEN 282385 THEN 23911 ELSE 25549 END
WHERE (`ID`,`QuestID`) IN ((282382,41442),(282383,41443),(282384,41444),(282385,41445))
    AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41442,43200,11115,0,1,0,'7542',0,0),
    (41443,43200,11116,0,1,0,'7608 7610 7611',0,0),
    (41444,43200,11117,0,1,0,'7603',0,0),
    (41445,43200,11118,0,1,0,'7694 7700 7701 7736',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7541,1722,0,'6360',0,'Striking Leystone Deposits'),
    (7541,1723,0,'6361',0,'Ancient Leystone Deposits'),
    (7541,1724,0,'6368',0,'Dark Leystone Deposits'),
    (7541,1725,0,'6369',0,'Stormy Leystone Deposits');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7541,1722,0,0,60,0,41442,0,0,0,0,'','Striking Leystone Deposits - active rotation'),
    (23,7541,1722,0,0,9,0,41442,0,0,0,0,'','Striking Leystone Deposits - accepted mining task'),
    (4,247915,141235,0,0,60,0,41442,0,0,0,0,'','Striking Leystone Ore - active mining rotation'),
    (23,7541,1723,0,0,60,0,41443,0,0,0,0,'','Ancient Leystone Deposits - active rotation'),
    (23,7541,1723,0,0,9,0,41443,0,0,0,0,'','Ancient Leystone Deposits - accepted mining task'),
    (4,247916,141243,0,0,60,0,41443,0,0,0,0,'','Ancient Leystone Ore - active mining rotation'),
    (23,7541,1724,0,0,60,0,41444,0,0,0,0,'','Dark Leystone Deposits - active rotation'),
    (23,7541,1724,0,0,9,0,41444,0,0,0,0,'','Dark Leystone Deposits - accepted mining task'),
    (4,247917,141244,0,0,60,0,41444,0,0,0,0,'','Dark Leystone Ore - active mining rotation'),
    (23,7541,1725,0,0,60,0,41445,0,0,0,0,'','Stormy Leystone Deposits - active rotation'),
    (23,7541,1725,0,0,9,0,41445,0,0,0,0,'','Stormy Leystone Deposits - accepted mining task'),
    (4,247918,141240,0,0,60,0,41445,0,0,0,0,'','Stormy Leystone Ore - active mining rotation');

-- Dark's ore row exists while its template still has a zero loot key.
UPDATE `gameobject_template`
SET `name`='Dark Leystone Deposit', `Data1`=247917
WHERE `entry`=247917 AND `type`=3 AND `displayId`=29856 AND `Data0`=38
    AND `Data1`=0 AND `Data30`=69038 AND `questItem1`=141244;

INSERT IGNORE INTO `gameobject_template`
    (`entry`,`type`,`displayId`,`name`,`size`,`faction`,`flags`,`Data0`,`Data1`,`Data4`,`Data5`,`Data18`,`Data30`,`questItem1`,`VerifiedBuild`)
VALUES (247916,3,29856,'Ancient Leystone Deposit',1.5,94,2113540,38,247916,1,1,110,69037,141243,0);

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES
    (247915,141235,0,0,100,1,1,0,1,1,'Stormheim - Striking Leystone Ore'),
    (247916,141243,0,0,100,1,1,0,1,1,'Stormheim - Ancient Leystone Ore'),
    (247918,141240,0,0,100,1,1,0,1,1,'Stormheim - Stormy Leystone Ore');

-- Place the deposits on the connected 26972 ground within their local approaches.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310326,247915,1220,7541,7542,1,1,'6360',3057.01,3165.06,488,0,0,0,0,1,60,255,1),
    (25310327,247915,1220,7541,7542,1,1,'6360',2929.34,3066.42,435.608,0,0,0,0,1,60,255,1),
    (25310328,247915,1220,7541,7542,1,1,'6360',2925.47,2996.8,391.932,0,0,0,0,1,60,255,1),
    (25310329,247915,1220,7541,7542,1,1,'6360',3130.51,2961.99,436.57,0,0,0,0,1,60,255,1),
    (25310330,247915,1220,7541,7542,1,1,'6360',3173.07,2903.97,430.117,0,0,0,0,1,60,255,1),
    (25310331,247915,1220,7541,7542,1,1,'6360',3014.45,3170.86,410.864,0,0,0,0,1,60,255,1),
    (25310332,247915,1220,7541,7542,1,1,'6360',3107.3,3086.03,440.499,0,0,0,0,1,60,255,1),
    (25310333,247915,1220,7541,7542,1,1,'6360',3064.74,3086.03,416.213,0,0,0,0,1,60,255,1),
    (25310334,247915,1220,7541,7542,1,1,'6360',3119.17,3072.23,413.613,0,0,0,0,1,60,255,1),
    (25310335,247915,1220,7541,7542,1,1,'6360',3176.94,2983,417.59,0,0,0,0,1,60,255,1),
    (25310336,247916,1220,7541,7608,1,1,'6361',2302.6,2370.18,309.16,0,0,0,0,1,60,255,1),
    (25310337,247916,1220,7541,7610,1,1,'6361',2306.47,2134.49,284.274,0,0,0,0,1,60,255,1),
    (25310338,247916,1220,7541,7611,1,1,'6361',2182.67,2341.16,376.283,0,0,0,0,1,60,255,1),
    (25310339,247916,1220,7541,7611,1,1,'6361',2275.52,2341.16,322.239,0,0,0,0,1,60,255,1),
    (25310340,247916,1220,7541,7611,1,1,'6361',2279.39,2196.11,315.784,0,0,0,0,1,60,255,1),
    (25310341,247916,1220,7541,7611,1,1,'6361',2170.8,2325.16,391.838,0,0,0,0,1,60,255,1),
    (25310342,247916,1220,7541,7611,1,1,'6361',2198.67,2327.36,374.058,0,0,0,0,1,60,255,1),
    (25310343,247916,1220,7541,7611,1,1,'6361',2186.8,2359.36,378.738,0,0,0,0,1,60,255,1),
    (25310344,247916,1220,7541,7611,1,1,'6361',2244.57,2317.96,372.314,0,0,0,0,1,60,255,1),
    (25310345,247916,1220,7541,7611,1,1,'6361',2232.96,2199.72,348.318,0,0,0,0,1,60,255,1),
    (25310346,247917,1220,7541,7603,1,1,'6368',3826.89,3043.22,393.87,0,0,0,0,1,60,255,1),
    (25310347,247917,1220,7541,7603,1,1,'6368',3869.44,3205.67,314.239,0,0,0,0,1,60,255,1),
    (25310348,247917,1220,7541,7603,1,1,'6368',3869.44,3101.24,380.673,0,0,0,0,1,60,255,1),
    (25310349,247917,1220,7541,7603,1,1,'6368',3973.9,3107.04,322.13,0,0,0,0,1,60,255,1),
    (25310350,247917,1220,7541,7603,1,1,'6368',3799.81,3130.25,403.231,0,0,0,0,1,60,255,1),
    (25310351,247917,1220,7541,7603,1,1,'6368',3803.67,3170.86,397.874,0,0,0,0,1,60,255,1),
    (25310352,247917,1220,7541,7603,1,1,'6368',3815.54,3184.66,396.059,0,0,0,0,1,60,255,1),
    (25310353,247917,1220,7541,7603,1,1,'6368',3853.97,2909.77,326.417,0,0,0,0,1,60,255,1),
    (25310354,247917,1220,7541,7603,1,1,'6368',3958.42,3054.82,313.124,0,0,0,0,1,60,255,1),
    (25310355,247917,1220,7541,7603,1,1,'6368',3888.79,2915.57,315.102,0,0,0,0,1,60,255,1),
    (25310356,247918,1220,7541,7694,1,1,'6369',2592.75,1610.1,9.88375,0,0,0,0,1,60,255,1),
    (25310357,247918,1220,7541,7700,1,1,'6369',2573.41,1737.75,5.34724,0,0,0,0,1,60,255,1),
    (25310358,247918,1220,7541,7694,1,1,'6369',2751.37,1662.32,2.42201,0,0,0,0,1,60,255,1),
    (25310359,247918,1220,7541,7694,1,1,'6369',2643.05,1540.48,20.4339,0,0,0,0,1,60,255,1),
    (25310360,247918,1220,7541,7694,1,1,'6369',2438,1499.86,11.9343,0,0,0,0,1,60,255,1),
    (25310361,247918,1220,7541,7694,1,1,'6369',2337.42,1488.26,1.79128,0,0,0,0,1,60,255,1),
    (25310362,247918,1220,7541,7694,1,1,'6369',2592.75,1401.23,19.0259,0,0,0,0,1,60,255,1),
    (25310363,247918,1220,7541,7694,1,1,'6369',2654.66,1372.22,35.944,0,0,0,0,1,60,255,1),
    (25310364,247918,1220,7541,7694,1,1,'6369',2739.77,1203.96,79.7685,0,0,0,0,1,60,255,1),
    (25310365,247918,1220,7541,7694,1,1,'6369',2619.84,1662.32,7.16546,0,0,0,0,1,60,255,1);

COMMIT;
