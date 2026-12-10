-- Free Soul is the existing spell-click spell for Unworthy Soul.
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (182355, 'spell_helheim_free_soul')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);
