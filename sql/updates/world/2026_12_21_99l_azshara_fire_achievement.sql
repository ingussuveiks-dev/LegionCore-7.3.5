-- Preserve the existing Fire Dancing expiry hook and add the native wave and hit hooks.
DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
    ((66212,'spell_azshara_trial_fire_safe_wave'),(66190,'spell_azshara_trial_flame_strike'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
    (66212,'spell_azshara_trial_fire_safe_wave'),
    (66190,'spell_azshara_trial_flame_strike');
