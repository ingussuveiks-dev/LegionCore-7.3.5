START TRANSACTION;

-- 154933 uses scene misc 457. Package 720 is the Tomb of Souls ritual in build 26972.
INSERT IGNORE INTO spell_scene (SceneScriptPackageID, MiscValue, PlaybackFlags, CustomDuration, comment) VALUES
(720, 457, 16, 0, 'Terongor feasting at Tomb of Souls');

-- Tagar can aggro before the first tick of timed action list 7674500.
UPDATE smart_scripts SET action_param2=2
WHERE entryorguid=76745 AND source_type=0 AND id=0 AND event_type=10
  AND action_type=80 AND action_param1=7674500 AND action_param2=0;

-- The first line-of-sight check can also occur before the approach event is armed.
INSERT INTO smart_scripts (entryorguid, source_type, id, event_type, event_param2, event_param3, event_param4,
    action_type, action_param1, action_param2, target_type, comment) VALUES
(76745, 0, 2, 26, 100, 1000, 1000, 80, 7674500, 2, 1, 'Tagar - In combat line of sight - Run the ritual when still needed');

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
    ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment) VALUES
(22, 1, 76745, 0, 0, 41, 0, 33530, 75112, 1, 1, 0, '', 'Tagar approach requires the unfinished ritual'),
(22, 3, 76745, 0, 0, 9, 0, 33530, 0, 0, 0, 0, '', 'Tagar combat approach requires Nightmare in the Tomb'),
(22, 3, 76745, 0, 0, 41, 0, 33530, 75112, 1, 1, 0, '', 'Tagar combat approach requires the unfinished ritual');

COMMIT;
