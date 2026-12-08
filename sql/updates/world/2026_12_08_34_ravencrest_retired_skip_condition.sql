START TRANSACTION;

-- Migration 26 removed the former Ravencrest skip option and its action.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId = 15 AND SourceGroup = 20524 AND SourceEntry = 0 AND SourceId = 0
  AND ElseGroup = 0 AND ConditionTypeOrReference = 9 AND ConditionTarget = 0
  AND ConditionValue1 = 44479 AND ConditionValue2 = 0 AND ConditionValue3 = 0 AND NegativeCondition = 0
  AND NOT EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID = 20524 AND OptionID = 0);

COMMIT;
