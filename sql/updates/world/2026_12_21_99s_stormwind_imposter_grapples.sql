START TRANSACTION;

-- Use the original Rogue interaction and each ledge's placed anchor.
UPDATE npc_spellclick_spells
SET spell_id=221311
WHERE npc_entry IN (111183,111189) AND spell_id=142506 AND cast_flags=1 AND user_type=0 AND add_npc_flag=1;

INSERT IGNORE INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 221316, map, position_x, position_y, position_z, orientation
FROM creature
WHERE guid=11711853 AND id=111183 AND map=0;

INSERT IGNORE INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 221506, map, position_x, position_y, position_z, orientation
FROM creature
WHERE guid=11711854 AND id=111189 AND map=0;

INSERT IGNORE INTO spell_script_names (spell_id, ScriptName)
VALUES (221311, 'spell_stormwind_imposter_grapple');

DELETE FROM conditions
WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN (111183,111189) AND SourceEntry=221311
  AND SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=37689;

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
    ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES
(18,111183,221311,0,0,9,0,37689,0,0,0,0,'','The Imposter - First grapple requires an active attempt'),
(18,111189,221311,0,0,9,0,37689,0,0,0,0,'','The Imposter - Second grapple requires an active attempt');

-- The second point grants credit after publication of its native jump.
DELETE FROM smart_scripts
WHERE entryorguid=111189 AND source_type=0 AND id=0 AND link=0 AND event_type=73
  AND event_param1=0 AND event_param2=1 AND action_type=33 AND action_param1=111189 AND target_type=7;

COMMIT;
