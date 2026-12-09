-- The beacon summons a personal away team before the original relic credit.
START TRANSACTION;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=82455 AND `source_type`=0 AND `id`=0 AND `event_type`=54
  AND `action_type`=33 AND `action_param1`=82502 AND `target_type`=23;
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_stonecrag_beacon'
WHERE `entry`=82455 AND `AIName`='SmartAI' AND `ScriptName`='';
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
  ((166074,'spell_stonecrag_place_beacon'),(166160,'spell_stonecrag_recover_relic'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
  (166074,'spell_stonecrag_place_beacon'),(166160,'spell_stonecrag_recover_relic');
INSERT IGNORE INTO `spell_target_position`
  (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 166160,`map`,`position_x`,`position_y`,`position_z`,`orientation`
FROM `gameobject` WHERE `guid`=120992 AND `id`=232570 AND `map`=1116;
COMMIT;
