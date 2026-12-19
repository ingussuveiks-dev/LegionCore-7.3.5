-- Keep the wildlife's original combat AI while extracting oil through native item use.
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_oil_wildlife'
WHERE `entry` IN (42108,42112,42113) AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (78547,'spell_vashjir_extract_oil');

DELETE FROM `smart_scripts`
WHERE `source_type`=0 AND
((`entryorguid`=42108 AND `id`=1 AND `link`=2 AND `action_type`=56 AND `action_param1`=56818) OR
 (`entryorguid`=42112 AND `id`=2 AND `link`=3 AND `action_type`=56 AND `action_param1`=56819) OR
 (`entryorguid`=42113 AND `id`=0 AND `link`=1 AND `action_type`=56 AND `action_param1`=56820))
AND `event_type`=8 AND `event_param1`=78547;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `event_type`=61 AND `action_type`=47 AND `action_param1`=0 AND
((`entryorguid`=42108 AND `id`=2) OR (`entryorguid`=42112 AND `id`=3) OR (`entryorguid`=42113 AND `id`=1));
