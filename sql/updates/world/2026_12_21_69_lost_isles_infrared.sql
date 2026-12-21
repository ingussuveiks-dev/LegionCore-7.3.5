-- Restore the Wild Overlook scout replacement selection while retaining Kilag's SmartAI.
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_infrared_kilag'
WHERE `entry`=35917 AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (68338, 'aura_lost_isles_infrared_scout'),
       (69303, 'spell_lost_isles_infrared_focals');

-- Let players switch off the goggles at Kilag after the tenth kill.
UPDATE `spell_area` SET `quest_start_status`=10
WHERE `spell`=69303 AND `area`=4720 AND `quest_start`=14238 AND `quest_end`=0 AND `autocast`=0 AND `quest_start_status`=8;
