START TRANSACTION;

-- These two on-enter roots belong to EventObject, not scene scripts.
UPDATE conditions SET SourceId=13
WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry IN (503,504) AND SourceId=10
  AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=37689
  AND ConditionValue2=0 AND ConditionValue3=0 AND NegativeCondition=0;

-- The courtyard credit is a single action. Preserve the separate linked barracks dialogue.
UPDATE smart_scripts SET link=0
WHERE entryorguid=503 AND source_type=13 AND id=0 AND link=1 AND event_type=89
  AND action_type=33 AND action_param1=111190 AND target_type=7;

COMMIT;
