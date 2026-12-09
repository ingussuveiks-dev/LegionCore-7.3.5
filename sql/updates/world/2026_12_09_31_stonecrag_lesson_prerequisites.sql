-- The first field jobs follow Gazmolf's introduction. Both field rewards
-- are required before the two independent lessons in the vault.
START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID`=34810
WHERE `ID` IN (34809,34811) AND `PrevQuestID`=0;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 19,0,`stage`.`QuestID`,0,0,8,0,`stage`.`Prerequisite`,0,0,0,0,'','Stonecrag lesson requires the rewarded field job'
FROM (
    SELECT 35632 AS `QuestID`,34809 AS `Prerequisite` UNION ALL SELECT 35632,34811
    UNION ALL SELECT 35663,34809 UNION ALL SELECT 35663,34811
) AS `stage`
WHERE NOT EXISTS (
    SELECT 1 FROM `conditions` AS `c` WHERE `c`.`SourceTypeOrReferenceId`=19
      AND `c`.`SourceGroup`=0 AND `c`.`SourceEntry`=`stage`.`QuestID` AND `c`.`SourceId`=0
      AND `c`.`ElseGroup`=0 AND `c`.`ConditionTypeOrReference`=8 AND `c`.`ConditionTarget`=0
      AND `c`.`ConditionValue1`=`stage`.`Prerequisite`
);

COMMIT;
