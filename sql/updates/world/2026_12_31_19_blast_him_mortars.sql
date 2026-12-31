START TRANSACTION;

UPDATE creature_template
SET ScriptName = 'npc_heth_jatar_mortar'
WHERE entry = 46009 AND AIName = '' AND ScriptName = ''
    AND EXISTS (SELECT 1 FROM event_scripts WHERE id = 26466 AND command = 10 AND datalong = 46009);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 85774, 'spell_heth_jatar_mortar'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 85774 AND ScriptName = 'spell_heth_jatar_mortar');

COMMIT;
