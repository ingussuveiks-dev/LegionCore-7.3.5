-- Invisible Ramparts (34780): the owner activates one pylon per carried crystal.
UPDATE `creature_template` SET `ScriptName`='npc_invisible_ramparts_pylon'
WHERE `entry` IN (80086,80148,80149) AND `AIName`='SmartAI' AND `ScriptName`='';

-- Retain all original visual, movement and despawn actions.
DELETE FROM `smart_scripts`
WHERE `source_type`=0 AND `entryorguid` IN (80086,80148,80149)
  AND `id`=3 AND `event_type`=10 AND `action_type`=80;
DELETE FROM `smart_scripts`
WHERE `source_type`=9 AND `entryorguid` IN (8008600,8014800,8014900)
  AND ((`id`=2 AND `action_type`=33 AND `action_param1`=`entryorguid` DIV 100)
    OR (`id`=3 AND `action_type`=28 AND `action_param1`=161644));
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceEntry` IN (80086,80148,80149)
  AND `SourceID`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=1 AND `ConditionTarget`=0
  AND `ConditionValue1`=161644 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;
