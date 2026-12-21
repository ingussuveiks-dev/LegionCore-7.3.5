-- Match the authored force cast for Latent Energy instead of the foreign spell ID.
UPDATE gameobject_template SET Data3=68584
WHERE entry=196407 AND type=6 AND Data2=3 AND Data3=329607;

DELETE FROM spell_script_names WHERE spell_id=68583 AND ScriptName='spell_azshara_pinnacle_jump';
INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (68583,'spell_azshara_pinnacle_jump');

UPDATE creature_template SET ScriptName='npc_azshara_pinnacle_xylem'
WHERE entry=36361 AND AIName='SmartAI' AND ScriptName IN ('','npc_azshara_pinnacle_xylem');

-- Supersede only the summit timer. Keep the existing turn-in and Asylum dialogue.
DELETE FROM smart_scripts
WHERE entryorguid=36361 AND source_type=0 AND id=0 AND event_type=60 AND action_type=33 AND action_param1=35171;
