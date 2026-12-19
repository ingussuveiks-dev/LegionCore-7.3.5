-- Discovery uses the native credit and the personal Finding Kairoz conversation.
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 169363,'spell_nagrand_discover_kairozdormu' WHERE NOT EXISTS (
    SELECT 1 FROM `spell_script_names` WHERE `spell_id`=169363 AND `ScriptName`='spell_nagrand_discover_kairozdormu');
