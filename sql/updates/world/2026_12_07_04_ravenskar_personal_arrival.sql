-- Sekara's authored arrival spell tracks the scene on each player through quest 35028.
UPDATE `smart_scripts`
SET `event_flags` = `event_flags` & ~1
WHERE `entryorguid` = 80740 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 10
  AND `action_type` = 85 AND `action_param1` = 163348 AND `target_type` = 7;

-- SourceGroup is the SmartAI event ID plus one. Preserve the existing Words of
-- the Raven Mother condition and allow the same return scene for The Bloodmane.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = 80740
  AND `SourceId` = 0 AND `ElseGroup` = 1 AND `ConditionTypeOrReference` = 28 AND `ConditionTarget` = 0
  AND `ConditionValue1` = 34923;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
  `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
  `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (22, 1, 80740, 0, 1, 28, 0, 34923, 0, 0, 0, 0, '', 'Sekara arrival scene if The Bloodmane is complete');
