INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 73703, 'spell_lost_isles_summon_soulstone'
WHERE NOT EXISTS (
    SELECT 1 FROM spell_script_names
    WHERE spell_id = 73703 AND ScriptName = 'spell_lost_isles_summon_soulstone'
);
