UPDATE `creature_template` SET `ScriptName`='npc_burning_steppes_ember_worg'
WHERE `entry`=9697 AND `AIName`='SmartAI' AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89776,'spell_burning_steppes_worgsaw');

-- The two equivalent quests use the same saw-only item. Remove its whole excess stack through native quest cleanup.
UPDATE `quest_template` SET `ItemDrop1`=63424,`ItemDropQuantity1`=0
WHERE `ID` IN (28313,28445) AND `ItemDrop1`=0;
