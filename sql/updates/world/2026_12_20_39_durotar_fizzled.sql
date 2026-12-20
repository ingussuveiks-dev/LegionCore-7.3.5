-- Fizzle's existing drowned actor opens the two original gossip menus.
UPDATE creature_template
SET gossip_menu_id = 11240, AIName = '', ScriptName = 'npc_fizzle_darkclaw'
WHERE entry = 3203 AND gossip_menu_id = 0 AND AIName = 'SmartAI' AND ScriptName = '';

UPDATE gossip_menu_option SET ActionMenuID = 11239
WHERE MenuID = 11240 AND OptionID = 0 AND OptionBroadcastTextID = 39581 AND ActionMenuID = 0;

DELETE FROM smart_scripts
WHERE entryorguid = 3203 AND source_type = 0 AND id = 0 AND event_type = 64
  AND action_type = 86 AND action_param1 = 74024 AND action_param3 = 7 AND target_type = 7;

INSERT INTO conditions
  (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget,
   ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES
  (15, 11240, 0, 0, 0, 9, 0, 25260, 0, 0, 0, 'Fizzle Darkclaw - inspecting the orb requires Fizzled in progress'),
  (15, 11239, 0, 0, 0, 9, 0, 25260, 0, 0, 0, 'Fizzle Darkclaw - removing the hand requires Fizzled in progress'),
  (15, 11239, 1, 0, 0, 9, 0, 25260, 0, 0, 0, 'Fizzle Darkclaw - retreat choice for the active attempt')
ON DUPLICATE KEY UPDATE Comment = conditions.Comment;

INSERT IGNORE INTO spell_script_names (spell_id, ScriptName) VALUES (74024, 'spell_remove_fizzle_hand');
