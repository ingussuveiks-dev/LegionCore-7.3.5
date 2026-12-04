-- The authentic prisoner receives the completed quest. The three private waves now use the actual gossip invoker.
START TRANSACTION;
UPDATE `creature_template` SET `npcflag`=`npcflag` | 2,`ScriptName`='npc_uldum_ramkahen_prisoner'
  WHERE `entry`=46425 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_uldum_neferset_rescue_enemy'
  WHERE `entry` IN(46432,46441) AND `AIName`='SmartAI' AND `ScriptName`='';

-- Remove only the original route replaced by the scoped controller and its public-captain callback.
DELETE FROM `smart_scripts` WHERE
 (`entryorguid`=46425 AND `source_type`=0 AND
   ((`id`=0 AND `event_type`=62 AND `action_type`=80 AND `action_param1`=4642500) OR
    (`id`=1 AND `event_type`=61 AND `action_type`=1 AND `action_param1`=0) OR
    (`id`=2 AND `event_type`=61 AND `action_type`=72) OR
    (`id`=3 AND `event_type`=61 AND `action_type`=81 AND `action_param1`=0) OR
    (`id`=4 AND `event_type`=38 AND `action_type`=33 AND `action_param1`=46461) OR
    (`id`=5 AND `event_type`=61 AND `action_type`=1 AND `action_param1`=1) OR
    (`id`=6 AND `event_type`=61 AND `action_type`=81 AND `action_param1`=1))) OR
 (`entryorguid`=4642500 AND `source_type`=9 AND `id` BETWEEN 0 AND 4 AND `action_type`=12 AND `action_param1` IN(46432,46441)) OR
 (`entryorguid`=46441 AND `source_type`=0 AND `id`=1 AND `event_type`=6 AND `action_type`=45 AND `target_param1`=46425);
COMMIT;
