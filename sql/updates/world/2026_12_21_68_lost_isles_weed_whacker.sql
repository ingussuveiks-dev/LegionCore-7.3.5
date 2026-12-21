INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(68212, 'aura_lost_isles_weed_whacker'), (68213, 'spell_lost_isles_weed_whacker_damage');

UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_weed_whacker_channel'
WHERE `entry`=35903 AND `AIName`='' AND `ScriptName`='';

-- INCOMPLETE | COMPLETE. Keep manual toggling while returning to Kilag and end the effect at the Vale boundary.
UPDATE `spell_area` SET `area`=4780,`quest_start_status`=10
WHERE `spell` IN(68212,68824) AND `area`=4720 AND `quest_start`=14236 AND `quest_start_status`=8
  AND `quest_end`=0 AND `aura_spell`=0 AND `autocast`=0;
