-- Liza's round-up begins after Get to High Ground.
UPDATE quest_template_addon SET PrevQuestID=38909
WHERE ID=42596 AND PrevQuestID=0;

-- The native seat and actual arriving animal replace the old nearby-target list.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=97854 AND SourceId=0
  AND ElseGroup=0 AND ConditionTypeOrReference=1 AND ConditionTarget=0
  AND ConditionValue1=214322 AND ConditionValue2=0 AND ConditionValue3=0;

DELETE FROM smart_scripts
WHERE (entryorguid=97854 AND source_type=0 AND id=0 AND event_type=10 AND action_type=80 AND action_param1=9785400)
   OR (entryorguid=9785400 AND source_type=9 AND
       ((id=0 AND action_type=33 AND action_param1=107680) OR
        (id=1 AND action_type=45 AND action_param1=1 AND action_param2=1 AND target_param1=107680) OR
        (id=2 AND action_type=28 AND action_param1=214322)));
