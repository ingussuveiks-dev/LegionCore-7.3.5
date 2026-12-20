-- Only the summoned surrender actor belongs in the revived dock dialogue.
DELETE FROM creature
WHERE guid = 243044 AND id = 39582 AND map = 648 AND phaseMask = 32768;

-- Keep the hostile dock actor in the same phase as the original Thrall and uniform.
UPDATE creature SET phaseMask = 32768
WHERE guid = 146736042 AND id = 395820 AND map = 648 AND phaseMask = 65535;

UPDATE creature_template SET ScriptName = 'FinalUniformAI'
WHERE entry = 39598 AND VehicleId = 696 AND ScriptName = '' AND AIName = '';

UPDATE creature_template SET ScriptName = 'FinalPrinceAI', AIName = ''
WHERE entry = 395820 AND ScriptName = '' AND AIName = 'SmartAI';

UPDATE creature_template_wdb SET KillCredit1 = 0 WHERE entry = 395820 AND KillCredit1 = 39592;

-- The owner-aware surrender replaces the death chain. Keep the combat spell and speech rows.
DELETE FROM smart_scripts
WHERE entryorguid = 395820 AND source_type = 0 AND
  ((id = 8 AND event_type = 6 AND action_type = 12 AND action_param1 = 39582)
   OR (id = 9 AND event_type = 61 AND action_type = 33 AND action_param1 = 39582)
   OR (id = 10 AND event_type = 61 AND action_type = 41));

INSERT INTO spell_script_names (spell_id, ScriptName) VALUES
    (73991,'spell_lost_isles_summon_final_uniform'),
    (73989,'spell_lost_isles_board_final_uniform');
