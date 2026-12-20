UPDATE `fishing_loot_template`
SET `QuestRequired` = 1
WHERE `Entry` = 4720 AND `Item` = 49424 AND `Currency` = 0 AND `Reference` = 0 AND `GroupId` = 1;

-- Reject an ineligible key while rolling the fishing group, so another entry can still be selected.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 30 AND `SourceGroup` = 1 AND `SourceEntry` = 49424
  AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9 AND `ConditionTarget` = 0 AND `ConditionValue1` = 14241
  AND `NegativeCondition` = 0;
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `Comment`)
VALUES (30, 1, 49424, 9, 14241, 'Gyrochoppa Keys require Get to the Gyrochoppa before they can be rolled');
