-- The original shared controller delegates to a player-scoped caravan.
UPDATE `creature_template` SET `ScriptName`='npc_circle_the_wagon_controller'
WHERE `entry`=88274 AND `AIName`='SmartAI' AND `ScriptName`='';

DELETE FROM `smart_scripts`
WHERE `entryorguid`=88274 AND `source_type`=0 AND `id`=0 AND `event_type`=10
  AND `action_type`=80 AND `action_param1`=8827400
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=88274 AND `ScriptName`='npc_circle_the_wagon_controller');

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=88274
  AND `ConditionValue1`=34779 AND `ConditionTypeOrReference` IN (9,41)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=88274 AND `ScriptName`='npc_circle_the_wagon_controller');

DELETE FROM `smart_scripts`
WHERE `entryorguid`=8827400 AND `source_type`=9
  AND ((`id`=0 AND `action_type`=33 AND `action_param1`=81956)
    OR (`id` BETWEEN 1 AND 6 AND `action_type`=85 AND `action_param1` BETWEEN 164797 AND 164802))
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=88274 AND `ScriptName`='npc_circle_the_wagon_controller');
