-- The original Valormok offers also admit players who arrive directly.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceId` = 0 AND `ElseGroup` = 0
  AND `ConditionTypeOrReference` = 8 AND `ConditionTarget` = 0 AND `ConditionValue1` = 24497
  AND `ConditionValue2` = 0 AND `ConditionValue3` = 0 AND `NegativeCondition` = 0 AND `ErrorTextId` = 0 AND `ScriptName` = ''
  AND ((`SourceEntry` = 14462 AND `Comment` = 'Where''s My Head? - Airborne Again rewarded')
    OR (`SourceEntry` = 24433 AND `Comment` = 'Let Them Feast on Fear - Airborne Again rewarded')
    OR (`SourceEntry` = 24434 AND `Comment` = 'Commando Drop - Airborne Again rewarded'));
