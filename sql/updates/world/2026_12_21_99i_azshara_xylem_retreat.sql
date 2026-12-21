-- Use the native Tower Portal spell to arrive on Joanna's quest floor.
INSERT INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
VALUES (69953, 1, 3986.3, -4781.5, 270.42, 6.03)
ON DUPLICATE KEY UPDATE target_map=1, target_position_x=3986.3, target_position_y=-4781.5,
    target_position_z=270.42, target_orientation=6.03;

UPDATE gameobject_template SET ScriptName='go_azshara_pinnacle_trial_portal'
WHERE entry=195364 AND type=10 AND Data10=68699 AND ScriptName IN ('','go_azshara_pinnacle_trial_portal');
UPDATE gameobject_template SET ScriptName='go_azshara_xylem_retreat'
WHERE entry=201606 AND type=22 AND Data0=69953 AND ScriptName IN ('','go_azshara_xylem_retreat');

DELETE FROM spell_script_names WHERE spell_id=69952 AND ScriptName='spell_azshara_reveal_retreat';
INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (69952,'spell_azshara_reveal_retreat');

-- The reveal is cast by the summit image. The area row limits its lifetime.
INSERT IGNORE INTO spell_area
    (spell, area, quest_start, quest_end, aura_spell, racemask, classmask, active_event, gender, autocast,
     quest_start_status, quest_end_status)
VALUES (69952,4801,14299,0,0,0,0,0,2,0,10,0);
