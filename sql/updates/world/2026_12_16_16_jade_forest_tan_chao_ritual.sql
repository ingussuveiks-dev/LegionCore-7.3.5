START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_pei_zhi_start'
WHERE `entry` = 55614 AND `AIName` = '' AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_pei_zhi_ritual'
WHERE `entry` = 55963 AND `AIName` = '' AND `ScriptName` = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (105120, 'spell_jade_forest_tan_chao_energize')
ON DUPLICATE KEY UPDATE `ScriptName` = `spell_script_names`.`ScriptName`;

COMMIT;
