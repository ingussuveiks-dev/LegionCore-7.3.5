-- Defenstrations (34781): start the aftermath separately for each defender.
UPDATE `creature_template` SET `ScriptName`='npc_elodor_defense_witness'
WHERE `entry`=231016 AND `AIName`='SmartAI' AND `ScriptName`='';

-- The original summon spells, actor dialogue, paths and encounter timeline remain native.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=230933 AND `source_type`=1 AND `id`=0
  AND `event_type`=20 AND `event_param1`=34781 AND `action_type`=12 AND `action_param1`=231016;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=231016 AND `source_type`=0 AND `event_type`=10 AND `action_type`=85
  AND ((`id`=0 AND `action_param1`=165611) OR (`id`=1 AND `action_param1`=165619)
    OR (`id`=2 AND `action_param1`=165612));
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup` IN (1,2,3) AND `SourceEntry`=231016
  AND `SourceID`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=8 AND `ConditionTarget`=0
  AND `ConditionValue1`=34781 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;
