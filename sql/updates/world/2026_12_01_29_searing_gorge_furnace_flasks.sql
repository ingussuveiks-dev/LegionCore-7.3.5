UPDATE `creature_template` SET `ScriptName`='npc_searing_gorge_furnace_smart_elemental'
WHERE `entry` IN (5852,5855) AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_searing_gorge_furnace_elemental'
WHERE `entry` IN (5850,47553) AND `AIName`='' AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (88418,'spell_searing_gorge_furnace_flasks');
UPDATE `quest_template` SET `ItemDrop1`=62827,`ItemDropQuantity1`=0 WHERE `ID`=27981 AND `ItemDrop1`=0;
