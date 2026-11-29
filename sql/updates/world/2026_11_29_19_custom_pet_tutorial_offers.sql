-- Custom offers for two existing Legion quest records.
START TRANSACTION;

INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT `id`, `quest` FROM `creature_questender`
WHERE (`id`, `quest`) IN ((63596, 37474), (10051, 31554));

-- Seriadne keeps her stable master and gossip services.
UPDATE `creature_template`
SET `npcflag` = `npcflag` | 2
WHERE `entry` = 10051;

-- Both healing variants follow Learning the Ropes. The positive group prevents
-- taking both, and the addon NextQuestID lets either reward unlock Valeena's Level Up!
UPDATE `quest_template_addon`
SET `ExclusiveGroup` = 31553
WHERE `ID` = 31553;

UPDATE `quest_template_addon`
SET `PrevQuestID` = 31552, `NextQuestID` = 31826, `ExclusiveGroup` = 31553
WHERE `ID` = 31554;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
 `ConditionValue3`, `NegativeCondition`, `Comment`)
VALUES
(19,0,37474,0,0, 6,0,469,0,0,0,'Basics First is an Alliance introduction'),
(19,0,37474,0,0,14,0,31591,0,0,0,'Basics First precedes Learning the Ropes'),
(19,0,37474,0,0,25,0,119467,0,0,1,'Basics First requires no Battle Pet Training'),
(19,0,37474,0,0,25,0,125610,0,0,1,'Basics First also excludes the other Battle Pet Training variant'),
(19,0,31554,0,0, 6,0,469,0,0,0,'Seriadne offers the healing tutorial to Alliance characters');

COMMIT;
