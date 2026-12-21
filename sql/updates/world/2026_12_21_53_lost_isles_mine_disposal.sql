UPDATE gameobject_template
SET ScriptName = 'go_lost_isles_land_mine'
WHERE entry = 202472 AND type = 10 AND Data12 = 202463 AND ScriptName = '';

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 73425, 'spell_lost_isles_mine_impact'
WHERE NOT EXISTS (
    SELECT 1 FROM spell_script_names
    WHERE spell_id = 73425 AND ScriptName = 'spell_lost_isles_mine_impact'
);
