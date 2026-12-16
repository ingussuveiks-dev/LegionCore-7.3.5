-- Ashran map 1191 uses its own event state rather than a battleground flag carrier.
UPDATE gameobject_template SET ScriptName = 'go_ashran_empowered_ore' WHERE entry IN (233143, 233168) AND ScriptName = '';
INSERT IGNORE INTO spell_script_names (spell_id, ScriptName) VALUES (177584, 'spell_ashran_capture_risen_spirit');
-- The marked Ashran ghost had a template with level 1 and no native spawn.
UPDATE creature_template SET minlevel = 100, maxlevel = 100 WHERE entry = 91919 AND minlevel = 1 AND maxlevel = 1;
