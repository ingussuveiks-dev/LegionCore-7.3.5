INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 73702, 'spell_lost_isles_destroy_soulstone'
WHERE NOT EXISTS (
    SELECT 1 FROM spell_script_names
    WHERE spell_id = 73702 AND ScriptName = 'spell_lost_isles_destroy_soulstone'
);

DELETE FROM smart_scripts
WHERE entryorguid = 39194 AND source_type = 0 AND id = 0 AND link = 0
    AND event_type = 8 AND event_param1 = 73702
    AND action_type = 33 AND action_param1 = 39276 AND target_type = 7;
