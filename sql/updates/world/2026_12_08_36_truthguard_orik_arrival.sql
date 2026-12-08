-- Orik's original Shield Hill phase also admits the active discovery quest.
-- Keep the existing COMPLETE and REWARDED branches for turn-in and the ritual.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
     ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
     NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 23, 495, 2, 0, 2, 9, 0, 42002, 0, 0, 0, 0, '', 'Shield Hill - show Orik during To Northrend'
FROM phase_definitions
WHERE zoneId = 495 AND entry = 2 AND phaseId = 6285;
