-- Gormaul Tower follows Rally the Frostwolves. The shamanstone side quest is optional.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 33784
  AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 8
  AND `ConditionTarget` = 0 AND `ConditionValue1` = 33816 AND `NegativeCondition` = 0;