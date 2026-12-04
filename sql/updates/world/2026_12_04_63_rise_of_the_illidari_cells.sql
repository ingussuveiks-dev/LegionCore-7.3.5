-- Award the native Warden Cell spell credit once for each real cell and eligible quest log.
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (193119, 'spell_warden_prison_open_cell')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);
