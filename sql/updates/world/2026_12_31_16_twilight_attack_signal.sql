START TRANSACTION;

-- Attack Signal 61511 casts 85720 on its user. The spell's native focus 1688
-- checks the tower separately from explicit unit or gameobject targeting.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId = 17 AND SourceGroup = 0 AND SourceEntry = 85720 AND SourceId = 0
    AND ElseGroup = 0 AND ConditionTypeOrReference = 31 AND ConditionTarget = 1
    AND ConditionValue1 = 4 AND ConditionValue2 = 0 AND ConditionValue3 = 0
    AND NegativeCondition = 0 AND ScriptName = '';

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, Comment)
SELECT 17, 0, 85720, 0, route.branch, gate.type, 0,
    CASE gate.type WHEN 9 THEN route.quest WHEN 6 THEN route.team ELSE 205822 END,
    IF(gate.type = 30, 15, 0), 'Attack Signal requires the original tower and the caster\'s active faction quest'
FROM (SELECT 0 AS branch, 27588 AS quest, 469 AS team UNION ALL SELECT 1, 27590, 67) route
CROSS JOIN (SELECT 9 AS type UNION ALL SELECT 6 UNION ALL SELECT 30) gate
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 17 AND c.SourceGroup = 0
    AND c.SourceEntry = 85720 AND c.SourceId = 0 AND c.ElseGroup = route.branch
    AND c.ConditionTypeOrReference = gate.type AND c.ConditionTarget = 0
    AND c.ConditionValue1 = CASE gate.type WHEN 9 THEN route.quest WHEN 6 THEN route.team ELSE 205822 END);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 85720, 'spell_twilight_attack_signal'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 85720 AND ScriptName = 'spell_twilight_attack_signal');

COMMIT;
