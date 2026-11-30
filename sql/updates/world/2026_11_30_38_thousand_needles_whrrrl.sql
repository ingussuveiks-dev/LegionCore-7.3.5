START TRANSACTION;

UPDATE `gameobject_template`
SET `AiName`='',`ScriptName`='go_thousand_needles_horn'
WHERE `entry`=203248 AND `type`=10 AND `Data0`=1690 AND `Data22`=9692
  AND `AiName`='SmartGameObjectAI' AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_thousand_needles_whrrrl'
WHERE `entry`=41334 AND `AIName`='SmartAI' AND `ScriptName`='';

-- Retain Whrrrl's native talk/attack LINK; replace the orphaned GO summon.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=203248 AND `source_type`=1 AND `id`=0 AND `link`=0
  AND `event_type`=64 AND `action_type`=12 AND `action_param1`=41334 AND `target_type`=8;
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=203248 AND `SourceId`=1
  AND `ElseGroup` IN (0,1) AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0
  AND `ConditionValue1` IN (25813,25814) AND `NegativeCondition`=0;

-- The horn is the source of the quest actor. Remove the separately wandering copy.
DELETE FROM `creature`
WHERE `guid`=152299 AND `id`=41334 AND `map`=1 AND `zoneId`=400 AND `areaId`=5027 AND `MovementType`=1
  AND `position_x` BETWEEN -5387.85 AND -5387.83 AND `position_y` BETWEEN -4213.33 AND -4213.31;

-- The native lightning visual needs a destination for its nearby-entry effect.
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 77435,`map`,`position_x`,`position_y`,`position_z`,`orientation`
FROM `gameobject`
WHERE `guid`=40937 AND `id`=203248 AND `map`=1 AND `areaId`=5027
  AND NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id`=77435);

COMMIT;
