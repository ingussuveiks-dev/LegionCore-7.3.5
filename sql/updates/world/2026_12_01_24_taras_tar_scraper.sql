-- Retain the existing tar elementals' SmartAI. Gormashh already has two authored SmartAI events.
UPDATE `creature_template` SET `ScriptName`='npc_ungoro_tar_source'
WHERE `entry` IN (6517,6518,6519,6527) AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_ungoro_tar_source'
WHERE `entry`=38307 AND `AIName`='' AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(71969,'spell_taras_tar_scraper'),(71978,'spell_taras_tar_scraper');
