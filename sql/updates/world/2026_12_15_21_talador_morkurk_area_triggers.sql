INSERT INTO areatrigger_scripts (entry, ScriptName) VALUES
(6969, 'at_talador_astral_annihilation'),
(6973, 'at_talador_anti_magic_zone')
ON DUPLICATE KEY UPDATE entry=areatrigger_scripts.entry;
