UPDATE `gameobject_template` SET `ScriptName`='go_draenor_war_planning'
WHERE (`entry`,`type`,`Data10`) IN ((236165,10,171252),(236206,10,172141)) AND `ScriptName`='';

-- Each level-two board belongs beside its faction's existing scout. The level-three boards are already placed.
INSERT IGNORE INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
    `position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES (25394059,236165,1159,7078,7086,2,1,'',1950.43,330.899,91.3188,0.482405,0.23887,0.971051,7200,255,1),
    (25394060,236206,1153,7004,7103,2,1,'',5576.45,4597.65,143.205,0.582408,0.287106,0.957899,7200,255,1);

-- Recover the base quest strings from the original English locale rows.
UPDATE `quest_template` q JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
SET q.`LogTitle`=l.`LogTitle`, q.`LogDescription`=COALESCE(q.`LogDescription`,l.`LogDescription`),
    q.`QuestDescription`=COALESCE(q.`QuestDescription`,l.`QuestDescription`),
    q.`QuestCompletionLog`=COALESCE(q.`QuestCompletionLog`,l.`QuestCompletionLog`)
WHERE q.`ID` IN (36648,36649,36667,36669,36674,36675,36676,36677,36678,36679,36680,36681,36682,36683,
    36685,36686,36688,36689,36690,36691,36692,36693,36694,36695,36696,36697,36699,36701,37523,37524,
    38176,38177,38178,38179,38180,38181,38182,38183,38184,38185,38186,38187,38189,38190,38191,38192,
    38193,38194,38195,38196,38197,38198,38199,38200,38201,38202,40941,40942,40943,40944)
AND q.`LogTitle` IS NULL AND l.`LogTitle` IS NOT NULL;

-- The board orders share a daily selection. Missives retain their own acquisition path.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=36648, `SpecialFlags`=`SpecialFlags` | 1
WHERE `ExclusiveGroup`=0 AND `ID` IN (36648,36649,36667,36669,36674,36675,36676,36677,36678,36679,
    36680,36681,36682,36683,36685,36686,36688,36689,36690,36691,36692,36693,36694,36695,36696,36697,
    36699,36701,37523,37524);

UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 1
WHERE `ID` IN (38176,38177,38178,38179,38180,38181,38182,38183,38184,38185,38186,38187,38189,38190,
    38191,38192,38193,38194,38195,38196,38197,38198,38199,38200,38201,38202,40941,40942,40943,40944);

UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID` IN (36648,36649,36674,36675,36676,36677,36678,36679,36680,36681,36682,36683,36685,36686,37523,
    38189,38190,38191,38192,38193,38194,38195,38196,38197,38198,38199,38200,38201,40942,40944);
UPDATE `quest_template` SET `AllowableRaces`=234881970
WHERE `ID` IN (36667,36669,36688,36689,36690,36691,36692,36693,36694,36695,36696,36697,36699,36701,37524,
    38176,38177,38178,38179,38180,38181,38182,38183,38184,38185,38186,38187,38202,40941,40943);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=36649 AND
    `ElseGroup`=0 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=38201;

-- The 26972 Gorian tasks use the same area and credit sources as the existing bonus objectives.
INSERT IGNORE INTO `quest_template` (`ID`,`QuestType`,`QuestLevel`,`QuestMaxScalingLevel`,`MinLevel`,`QuestSortID`,
    `Flags`,`FlagsEx`,`AreaGroupID`,`AllowableRaces`,`LogTitle`,`LogDescription`,`QuestDescription`,`QuestCompletionLog`,`VerifiedBuild`)
SELECT IF(`ID`=36820,38204,38205),`QuestType`,`QuestLevel`,`QuestMaxScalingLevel`,`MinLevel`,`QuestSortID`,
    37294080,524288,`AreaGroupID`,`AllowableRaces`,`LogTitle`,'','','',26972
FROM `quest_template` WHERE `ID` IN (36820,36821);
INSERT IGNORE INTO `quest_template_addon` (`ID`,`SpecialFlags`) VALUES (38204,1),(38205,1);

INSERT IGNORE INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,
    `TaskStep`,`Description`,`VerifiedBuild`,`Bugged`)
SELECT CASE `ObjectID` WHEN 0 THEN 277506 WHEN 88200 THEN 277507 WHEN 88201 THEN 277508
        WHEN 88202 THEN 277509 WHEN 88203 THEN 277510 WHEN 88204 THEN 277511 WHEN 237669 THEN 277512 WHEN 88931 THEN 277513
    END + IF(`QuestID`=36820,0,8),IF(`QuestID`=36820,38204,38205),`Type`,`StorageIndex`,`ObjectID`,`Amount`,
    `Flags`,`Flags2`,`TaskStep`,`Description`,26972,`Bugged`
FROM `quest_objectives` WHERE `QuestID` IN (36820,36821) AND `ObjectID` IN (0,88200,88201,88202,88203,88204,237669,88931);

DELETE FROM `disables` WHERE `sourceType`=1 AND `entry` IN (36807,36809) AND `flags`=0 AND `comment`='Deprecated quest';

-- These four sites do not have a complete choice pair in the retained 26972 world data.
INSERT IGNORE INTO `playerchoice` (`ChoiceId`,`UiTextureKitId`,`Question`,`HideWarboardHeader`,`VerifiedBuild`) VALUES
    (5101,0,'Choose an assault',0,0), (5102,0,'Choose an assault',0,0),
    (5103,0,'Choose an assault',0,0), (5104,0,'Choose an assault',0,0);

CREATE TEMPORARY TABLE `draenor_war_planning_choices` (`ChoiceId` INT, `ResponseId` INT,
    `Index` INT, `QuestId` INT, `Art` INT, PRIMARY KEY (`ChoiceId`,`ResponseId`));
INSERT INTO `draenor_war_planning_choices` VALUES
    (5101,5101,0,36677,0), (5101,5102,1,36686,1042005),
    (5102,5103,0,37523,0), (5102,5104,1,36685,1041980),
    (5103,5105,0,36678,0), (5103,5106,1,36686,1042005),
    (5104,5107,0,36681,0), (5104,5108,1,36685,1041980);
INSERT IGNORE INTO `playerchoice_response` (`ChoiceId`,`ResponseId`,`Index`,`ChoiceArtFileId`,`Header`,`Answer`,`Description`,`Confirmation`,`VerifiedBuild`)
SELECT c.`ChoiceId`,c.`ResponseId`,c.`Index`,c.`Art`,'',q.`LogTitle`,LEFT(COALESCE(q.`QuestDescription`,q.`LogDescription`,''),2047),'',0
FROM `draenor_war_planning_choices` c JOIN `quest_template` q ON q.`ID`=c.`QuestId`;
INSERT IGNORE INTO `playerchoice_response_reward` (`ChoiceId`,`ResponseId`,`Money`)
SELECT c.`ChoiceId`,c.`ResponseId`,q.`RewardMoney`
FROM `draenor_war_planning_choices` c JOIN `quest_template` q ON q.`ID`=c.`QuestId`;
INSERT IGNORE INTO `playerchoice_response_reward_currency` (`ChoiceId`,`ResponseId`,`Index`,`CurrencyId`,`Quantity`,`VerifiedBuild`)
SELECT c.`ChoiceId`,c.`ResponseId`,0,q.`RewardCurrencyID1`,q.`RewardCurrencyQty1`,0
FROM `draenor_war_planning_choices` c JOIN `quest_template` q ON q.`ID`=c.`QuestId` WHERE q.`RewardCurrencyID1`<>0;
DROP TEMPORARY TABLE `draenor_war_planning_choices`;
