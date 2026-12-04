-- Use the existing lair Mauti and Kilnara apparition while retaining their native presentation actions.
UPDATE `creature_template` SET `ScriptName`='npc_stranglethorn_mauti_lair' WHERE `entry`=52372 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_stranglethorn_mauti_apparition' WHERE `entry`=52390 AND `AIName`='SmartAI' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=52372 AND `source_type`=0 AND
    ((`id`=1 AND `event_type`=10 AND `action_type`=85 AND `action_param1`=96591) OR
     (`id`=2 AND `event_type`=60 AND `action_type`=33 AND `action_param1`=52911) OR
     (`id`=3 AND `event_type`=6 AND `action_type`=12 AND `action_param1`=52390));

-- Keep each authored cue and delay, routing its speaker and inspection to the bound attempt.
UPDATE `smart_scripts` SET `action_type`=45, `action_param2`=52234, `target_type`=1, `target_param1`=0, `target_param2`=0
    WHERE `entryorguid`=5239000 AND `source_type`=9 AND `id` IN (0,3,7) AND `action_type`=84;
UPDATE `smart_scripts` SET `action_type`=45, `action_param2`=52390
    WHERE `entryorguid`=5239000 AND `source_type`=9 AND `id` IN (1,2,4) AND `action_type`=84;
UPDATE `smart_scripts` SET `action_type`=45, `action_param2`=1, `target_type`=1, `target_param1`=0, `target_param2`=0
    WHERE `entryorguid`=5239000 AND `source_type`=9 AND `id`=5 AND `action_type`=33 AND `action_param1`=52384;

-- The two launch-spell quest IDs use the same local invisibility detection as their older alternatives.
INSERT IGNORE INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,
    `gender`,`autocast`,`quest_start_status`,`quest_end_status`)
SELECT `spell`,`area`,CASE `quest_start` WHEN 29118 THEN 29116 ELSE 29228 END,`quest_end`,`aura_spell`,`racemask`,
    `classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`
FROM `spell_area` WHERE `spell`=60922 AND `quest_start` IN (29118,29229) AND `area` IN (19,33,101,105);
