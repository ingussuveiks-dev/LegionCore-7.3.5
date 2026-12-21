UPDATE creature_template
SET ScriptName = 'npc_lakeshore_surveyor'
WHERE entry = 35485 AND AIName = 'SmartAI' AND ScriptName = '';

UPDATE smart_scripts
SET event_flags = event_flags & ~1
WHERE entryorguid = 35485 AND source_type = 0 AND id = 0 AND link = 1
    AND event_type = 1 AND action_type = 11 AND action_param1 = 67588 AND target_type = 11 AND target_param1 = 35484;

UPDATE conditions
SET ScriptName = 'condition_lakeshore_survey_station'
WHERE SourceTypeOrReferenceId = 22 AND SourceEntry = 35485 AND SourceId = 0 AND SourceGroup = 1
    AND ElseGroup = 0 AND ConditionTypeOrReference = 29 AND ConditionTarget = 0
    AND ConditionValue1 = 35484 AND ConditionValue2 = 10 AND ConditionValue3 = 0 AND NegativeCondition = 0 AND ScriptName = '';

-- TEXT_OVER supplies no action invoker, so inspect the surveying actor in target 1.
UPDATE conditions
SET ConditionTarget = 1, ScriptName = 'condition_lakeshore_survey_station'
WHERE SourceTypeOrReferenceId = 22 AND SourceEntry = 35485 AND SourceId = 0
    AND ConditionTypeOrReference = 29 AND ConditionTarget = 0 AND ConditionValue2 = 10
    AND ConditionValue3 = 0 AND NegativeCondition = 0 AND ScriptName = ''
    AND (SourceGroup, ElseGroup, ConditionValue1) IN ((6,1,35487),(7,2,35488),(8,3,35489));

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (17,0,67569,0,0,9,0,14202,0,0,0,0,'','The Surveyor Beacon requires an active lakeshore survey');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (67588,'spell_lakeshore_surveying');
