START TRANSACTION;

UPDATE `creature_template`
SET `ScriptName` = 'npc_blackrock_fireguard_corpse'
WHERE `entry` IN (8909, 8910, 8911) AND `ScriptName` = '' AND `AIName` = '';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (90292, 'spell_blackrock_free_fireguard');

COMMIT;
