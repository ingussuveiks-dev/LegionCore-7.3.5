UPDATE `creature_template` SET `ScriptName`='npc_winterspring_earth_totem'
WHERE `entry`=49177 AND `AIName`='SmartAI' AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(91647,'spell_winterspring_totem_overcharge'),(91633,'spell_winterspring_earthsurge');
