-- Karg Unchained is optional, including on the way to Return to the Pack.
-- Keep the Where's My Wolf?! requirement on The Master Siegesmith.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 33828 AND `SourceId` = 0
  AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 8 AND `ConditionTarget` = 0
  AND `ConditionValue1` = 33785 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0
  AND `NegativeCondition` = 0 AND `ScriptName` = '';
