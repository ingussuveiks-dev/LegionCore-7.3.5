START TRANSACTION;

UPDATE creature_template
SET ScriptName = 'npc_highmountain_dalaran_oro'
WHERE entry = 97666 AND AIName = 'SmartAI' AND ScriptName = '';

DELETE s FROM smart_scripts AS s
JOIN creature_template AS c ON c.entry = s.entryorguid
WHERE c.entry = 97666 AND c.ScriptName = 'npc_highmountain_dalaran_oro'
  AND s.source_type = 0 AND
  ((s.id = 3 AND s.link = 4 AND s.event_type = 10 AND s.action_type = 15 AND s.action_param1 = 39733)
   OR (s.id = 4 AND s.link = 0 AND s.event_type = 61 AND s.action_type = 33 AND s.action_param1 = 97377));

DELETE cond FROM conditions AS cond
JOIN creature_template AS c ON c.entry = cond.SourceEntry
WHERE c.entry = 97666 AND c.ScriptName = 'npc_highmountain_dalaran_oro'
  AND cond.SourceTypeOrReferenceId = 22 AND cond.SourceGroup = 4
  AND cond.SourceId = 0 AND cond.ElseGroup = 0 AND cond.ConditionTarget = 0
  AND cond.ConditionTypeOrReference = 36 AND cond.Comment = 'The Lone Mountain - living player at Oro'
  AND NOT EXISTS (
      SELECT 1 FROM smart_scripts WHERE entryorguid = 97666 AND source_type = 0 AND id = 3
  );

COMMIT;
