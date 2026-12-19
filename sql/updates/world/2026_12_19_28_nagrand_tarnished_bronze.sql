-- Authored Nagrand ring encounter roles and their personal combat actors.
UPDATE `creature_template` SET `ScriptName`='TarnishedSpiritAI'
WHERE `entry`=84744 AND `AIName`='' AND `ScriptName` IN ('','TarnishedSpiritAI');
UPDATE `creature_template` SET `ScriptName`='TarnishedAllyAI'
WHERE `entry` IN (85591,85592,85616,85618,88398) AND `AIName`='' AND `ScriptName` IN ('','TarnishedAllyAI');
UPDATE `creature_template` SET `ScriptName`='TarnishedHazardAI'
WHERE `entry` IN (88360,88366,88384) AND `AIName`='' AND `ScriptName` IN ('','TarnishedHazardAI');
DELETE FROM `spell_script_names` WHERE `spell_id`=176464 AND `ScriptName`='spell_nagrand_kairoz_ripples';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (176464,'spell_nagrand_kairoz_ripples');
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (170940,170989,170990) AND `ScriptName`='spell_nagrand_tarnished_role') OR (`spell_id`=170975 AND `ScriptName`='spell_nagrand_kairoz_victory');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (170940,'spell_nagrand_tarnished_role'),(170989,'spell_nagrand_tarnished_role'),(170990,'spell_nagrand_tarnished_role'),(170975,'spell_nagrand_kairoz_victory');
INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (8082,'at_nagrand_stinging_sands')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);
DELETE FROM `areatrigger_actions` WHERE `entry`=3460 AND `customEntry`=8082 AND `id`=0 AND `actionType`=15 AND `targetFlags`=4194306;
INSERT INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (3460,8082,0,1,15,4194306,176119,'Stinging Sands: admit only actors in this fight');
