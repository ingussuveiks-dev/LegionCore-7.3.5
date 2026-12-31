START TRANSACTION;

UPDATE creature_template
SET ScriptName = 'npc_krazz_skyshredder_dispatch'
WHERE entry = 48993 AND AIName = '' AND ScriptName = ''
    AND EXISTS (SELECT 1 FROM creature WHERE guid = 153270 AND id = 48993 AND map = 0);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 91959, 'spell_skyshredder_blackout'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 91959 AND ScriptName = 'spell_skyshredder_blackout');

COMMIT;
