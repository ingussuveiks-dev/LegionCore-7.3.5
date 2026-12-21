START TRANSACTION;

UPDATE creature_template SET ScriptName='npc_stormwind_imposter_shaw'
WHERE entry=111313 AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_dalaran_imposter_taoshi'
WHERE entry=98100 AND AIName='SmartAI' AND ScriptName='';

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (221776,'spell_stormwind_imposter_return');

DELETE FROM smart_scripts
WHERE source_type=0 AND
    ((entryorguid=111313 AND id=0 AND event_type=62 AND event_param1=20161 AND event_param2=0 AND action_type=85 AND action_param1=221776) OR
     (entryorguid=98100 AND id=2 AND event_type=60 AND action_type=33 AND action_param1=112266 AND target_type=18 AND target_param1=10));

COMMIT;
