-- Connect Petrifying Breath's native periodic dummy to the Glade encounter.
DELETE FROM `spell_script_names`
WHERE `spell_id`=176473 AND `ScriptName`='spell_nagrand_kairoz_petrifying_breath';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (176473,'spell_nagrand_kairoz_petrifying_breath');
