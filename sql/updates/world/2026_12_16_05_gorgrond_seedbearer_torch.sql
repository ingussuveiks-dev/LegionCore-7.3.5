DELETE FROM `spell_script_names`
WHERE (`spell_id`, `ScriptName`) IN
    ((169216, 'spell_gorgrond_seedbearer_torch'), (167108, 'spell_gorgrond_seedbearer_burn'));

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (169216, 'spell_gorgrond_seedbearer_torch'),
    (167108, 'spell_gorgrond_seedbearer_burn');
