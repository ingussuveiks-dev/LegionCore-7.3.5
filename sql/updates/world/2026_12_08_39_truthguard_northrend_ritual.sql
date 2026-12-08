START TRANSACTION;

-- Tahu's native Create Tahu Stone supplies both the item and the conversation credit.
UPDATE smart_scripts SET action_type = 85, action_param1 = 209570, action_param2 = 3,
    comment = 'Tahu Sagewind - Give the original Aura Stone after gossip'
WHERE entryorguid = 105727 AND source_type = 0 AND id = 0 AND event_type = 62
  AND event_param1 = 19517 AND event_param2 = 0 AND action_type = 33 AND action_param1 = 108669 AND target_type = 7;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
     ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES (15, 19517, 0, 0, 0, 9, 0, 42005, 0, 0, 0, 'Tahu Sagewind - active The End of the Saga');

UPDATE gameobject_template SET Data1 = 42005, ScriptName = 'go_truthguard_saga_grave'
WHERE type = 10 AND Data0 = 2173 AND Data1 = 0 AND ScriptName = ''
  AND ((entry IN (249044, 249045) AND Data10 = 209575) OR (entry = 251288 AND Data10 = 209576));

-- Do not remove the scene or grant the ritual when the correct gravestone opens.
DELETE FROM spell_linked_spell
WHERE spell_trigger = 209576 AND spell_effect = 209726 AND type = 0 AND caster = 0 AND target = 0
  AND actiontype = 0 AND `group` = 0 AND param = 0 AND comment = 'Timer Over - Screen Effect';

UPDATE spell_scene SET ScriptName = 'scene_truthguard_northrend_ritual'
WHERE SceneScriptPackageID = 1610 AND MiscValue = 1256 AND (ScriptName IS NULL OR ScriptName = '');

COMMIT;
