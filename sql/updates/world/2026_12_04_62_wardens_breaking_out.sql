-- Keep the existing SmartAI data and attach the private movement milestones to its escort actors.
UPDATE `creature_template` SET `ScriptName`='npc_breaking_out_escort'
WHERE `entry` IN (99631,99632) AND `AIName`='SmartAI' AND COALESCE(`ScriptName`,'')='';

-- Present the original reunion conversation at the lever after all six objectives.
UPDATE `spell_area` SET `quest_end`=0,`quest_end_status`=0
WHERE `spell`=195075 AND `area`=7873 AND `quest_start`=38672 AND `quest_end`=38672
  AND `quest_start_status`=2 AND `quest_end_status`=64 AND `autocast`=1;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (195075, 'spell_breaking_out_complete')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);
