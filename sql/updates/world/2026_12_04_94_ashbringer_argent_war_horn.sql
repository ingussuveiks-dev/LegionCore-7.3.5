-- Ashbringer scenario 775 shows the native horn in its opening objective tracker.
-- The instance supplies the native override; the non-autocast area row keeps
-- that temporary aura out of saved character auras.
START TRANSACTION;

INSERT INTO scenario_step_spells (scenarioId, step, spell)
SELECT 775, 0, 190359
WHERE NOT EXISTS (SELECT 1 FROM scenario_step_spells WHERE scenarioId = 775 AND step = 0 AND spell = 190359);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 190359, 'spell_ashbringer_argent_war_horn'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 190359 AND ScriptName = 'spell_ashbringer_argent_war_horn');

INSERT INTO spell_area (spell, area, quest_start, quest_end, aura_spell, racemask, classmask, active_event, gender, autocast, quest_start_status, quest_end_status)
SELECT 190360, 7796, 38376, 0, 0, 0, 2, 0, 2, 0, 8, 0
WHERE NOT EXISTS (SELECT 1 FROM spell_area WHERE spell = 190360 AND area = 7796 AND quest_start = 38376);

COMMIT;
