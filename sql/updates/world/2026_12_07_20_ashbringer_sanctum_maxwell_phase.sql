-- Admit the Ashbringer return to the same Sanctum audience as the generic return.
-- Keep the existing A United Force handoff guards in the rewarded branch.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT c.`SourceTypeOrReferenceId`, c.`SourceGroup`, c.`SourceEntry`, c.`SourceId`, c.`ElseGroup` + 3,
       c.`ConditionTypeOrReference`, c.`ConditionTarget`, IF(c.`ConditionValue1` = 38576, 42811, c.`ConditionValue1`),
       c.`ConditionValue2`, c.`ConditionValue3`, c.`NegativeCondition`, c.`ErrorTextId`, c.`ScriptName`,
       CONCAT('Ashbringer return: ', c.`Comment`)
FROM `conditions` c
LEFT JOIN `conditions` existing
    ON existing.`SourceTypeOrReferenceId` = c.`SourceTypeOrReferenceId` AND existing.`SourceGroup` = c.`SourceGroup`
   AND existing.`SourceEntry` = c.`SourceEntry` AND existing.`SourceId` = c.`SourceId`
   AND existing.`ElseGroup` = c.`ElseGroup` + 3 AND existing.`ConditionTypeOrReference` = c.`ConditionTypeOrReference`
   AND existing.`ConditionTarget` = c.`ConditionTarget`
   AND existing.`ConditionValue1` = IF(c.`ConditionValue1` = 38576, 42811, c.`ConditionValue1`)
   AND existing.`ConditionValue2` = c.`ConditionValue2` AND existing.`ConditionValue3` = c.`ConditionValue3`
WHERE c.`SourceTypeOrReferenceId` = 23 AND c.`SourceGroup` = 139 AND c.`SourceEntry` = 3 AND c.`SourceId` = 0
  AND c.`ElseGroup` IN (0, 1, 2)
  AND existing.`SourceTypeOrReferenceId` IS NULL;
