-- Restore Chief Hawkwind's acceptance dialogue without granting offering credit from it.
UPDATE creature_template
SET ScriptName = 'npc_mulgore_chief_hawkwind'
WHERE entry = 2981 AND AIName = '' AND ScriptName = '';

DELETE FROM smart_scripts
WHERE entryorguid = 2981 AND source_type = 0 AND id = 0 AND event_type = 19 AND event_param1 = 24861
  AND action_type = 80 AND action_param1 = 298100;

UPDATE creature_text
SET GroupID = BroadcastTextID - 38303
WHERE CreatureID = 2981 AND GroupID = 3 AND ID = 0 AND BroadcastTextID BETWEEN 38303 AND 38305;

-- Keep the original dummy effect and credit script tied to the placed offering target.
INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (71898, 'spell_mulgore_funeral_offering')
ON DUPLICATE KEY UPDATE ScriptName = spell_script_names.ScriptName;

INSERT INTO conditions
  (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget,
   ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES (13, 2, 71898, 0, 0, 31, 0, 3, 38438, 0, 0, 'Last Rites, First Rites - placed offering credit target')
ON DUPLICATE KEY UPDATE Comment = conditions.Comment;
