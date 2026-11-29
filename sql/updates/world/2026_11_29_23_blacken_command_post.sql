-- Scope 24430 command-post credit to the real bomb impact and original placements.
START TRANSACTION;

UPDATE `creature_template`
SET `ScriptName`='npc_azshara_blacken_blast'
WHERE `entry`=36654 AND `AIName`='SmartAI' AND `ScriptName`='';

UPDATE `smart_scripts`
SET `link`=3
WHERE `entryorguid`=36654 AND `source_type`=0 AND `id`=1 AND `link`=4
  AND `event_type`=61 AND `action_type`=11 AND `action_param1`=69118;

DELETE FROM `smart_scripts`
WHERE `entryorguid`=36654 AND `source_type`=0 AND `id`=4 AND `link`=3
  AND `event_type`=61 AND `action_type`=33 AND `action_param1`=36906 AND `target_type`=7;

COMMIT;
