START TRANSACTION;

UPDATE creature_template
SET ScriptName = 'npc_brothers_trail_travard'
WHERE entry = 106337 AND AIName = 'SmartAI' AND ScriptName = '';

DELETE s FROM smart_scripts AS s
JOIN creature_template AS c ON c.entry = s.entryorguid
WHERE c.entry = 106337 AND c.ScriptName = 'npc_brothers_trail_travard'
  AND s.source_type = 0 AND s.id = 0 AND s.link = 0
  AND s.event_type = 60 AND s.action_type = 33 AND s.action_param1 = 108801
  AND s.target_type = 18 AND s.target_param1 = 20;

DELETE cond FROM conditions AS cond
JOIN creature_template AS c ON c.entry = cond.SourceEntry
WHERE c.entry = 106337 AND c.ScriptName = 'npc_brothers_trail_travard'
  AND cond.SourceTypeOrReferenceId = 22 AND cond.SourceGroup = 1
  AND cond.SourceId = 0 AND cond.ElseGroup = 0 AND cond.ConditionTarget = 0
  AND cond.ConditionTypeOrReference = 41 AND cond.ConditionValue1 = 42377
  AND cond.ConditionValue2 = 107378 AND cond.ConditionValue3 = 0
  AND cond.NegativeCondition = 0
  AND NOT EXISTS (
      SELECT 1 FROM smart_scripts WHERE entryorguid = 106337 AND source_type = 0 AND id = 0
  );

COMMIT;
