-- 25027: handle the quest item's native dummy hit, retaining Three-Tooth's combat SmartAI.
UPDATE `creature_template` SET `ScriptName`='npc_barrens_three_tooth' WHERE `entry`=38941 AND `ScriptName`='';
UPDATE `creature_template` SET `VehicleId`=588 WHERE `entry`=38942 AND `VehicleId`=0;

DELETE FROM `spell_script_names` WHERE `spell_id`=73141 AND `ScriptName`='spell_barrens_bramblestaff';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (73141, 'spell_barrens_bramblestaff');
