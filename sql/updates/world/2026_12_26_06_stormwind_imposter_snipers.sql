-- Restore the 735 SI:7 Sniper template. Its model and name come from the matching creature WDB.
START TRANSACTION;

INSERT INTO `creature_template` (`entry`,`minlevel`,`maxlevel`,`faction`,`unit_flags`,`PassiveSpells`,`WorldEffects`,`ScriptName`)
VALUES (111248,1,1,35,1049600,'','','npc_stormwind_imposter_sniper')
ON DUPLICATE KEY UPDATE `ScriptName`=IF(`ScriptName`='', 'npc_stormwind_imposter_sniper', `ScriptName`);

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (221448,'spell_stormwind_imposter_summon_sniper'),
       (221479,'spell_stormwind_imposter_sniper_shot')
ON DUPLICATE KEY UPDATE `spell_id`=`spell_script_names`.`spell_id`;

COMMIT;
