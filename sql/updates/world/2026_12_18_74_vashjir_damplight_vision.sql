-- Keep the original phase spells and the spirit's quest reward and return links.
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_gadra_spirit'
WHERE `entry`=40398 AND `AIName`='SmartAI' AND `ScriptName`='';

-- The spirit belongs to the Earthen Ring, like Gadra in Damplight Chamber.
UPDATE `creature_template` SET `faction`=2167 WHERE `entry`=40398 AND `faction`=1;

-- The original shared list let a late visitor receive credit from another player's vision.
DELETE FROM `smart_scripts` WHERE `entryorguid`=40398 AND `source_type`=0 AND `id`=0
  AND `link`=0 AND `event_type`=10 AND `action_type`=80 AND `action_param1`=4039800;

DELETE FROM `smart_scripts` WHERE `entryorguid`=4039800 AND `source_type`=9 AND
((`id` BETWEEN 1 AND 4 AND `event_type`=0 AND `action_type`=1 AND `action_param1`=`id` AND `target_type`=1)
OR (`id`=5 AND `event_type`=0 AND `action_type`=33 AND `action_param1`=40307 AND `target_type`=18));
