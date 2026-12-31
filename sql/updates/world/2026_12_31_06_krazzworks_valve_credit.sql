START TRANSACTION;

-- A sealed valve is moved to world phase 2 by its existing linked action.
-- Accept spell-hit credit only from an active quest while that valve is still in phase 1.
INSERT INTO `conditions`
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 22, 1, 49451, 0, 0, guard.Kind, guard.Target, guard.Value, 0, 0, 0, 0, '', guard.Reason
FROM (
    SELECT 9 AS Kind, 0 AS Target, 28584 AS Value, 'Quality Construction - the actual caster has an incomplete quest' AS Reason
    UNION ALL SELECT 26, 1, 1, 'Quality Construction - the actual valve is still unsealed'
) guard
JOIN `smart_scripts` hit ON hit.entryorguid = 49451 AND hit.source_type = 0 AND hit.id = 0 AND hit.link = 1
    AND hit.event_type = 8 AND hit.event_param1 = 92245 AND hit.action_type = 33 AND hit.action_param1 = 49451
JOIN `smart_scripts` seal ON seal.entryorguid = 49451 AND seal.source_type = 0 AND seal.id = 1
    AND seal.event_type = 61 AND seal.action_type = 44 AND seal.action_param1 = 2 AND seal.target_type = 1
WHERE NOT EXISTS (
    SELECT 1 FROM `conditions` c WHERE c.SourceTypeOrReferenceId = 22 AND c.SourceGroup = 1 AND c.SourceEntry = 49451
      AND c.SourceId = 0 AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = guard.Kind
      AND c.ConditionTarget = guard.Target AND c.ConditionValue1 = guard.Value
);

COMMIT;
