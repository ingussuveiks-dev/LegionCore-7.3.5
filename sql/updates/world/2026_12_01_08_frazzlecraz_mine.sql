START TRANSACTION;

-- Both mine jobs follow Twinbraid's report. The later Theramore lead follows
-- the original miner assignment and remains independent of the reward choice.
UPDATE `quest_template_addon` SET `PrevQuestID`=25174 WHERE `ID`=25183 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=25182 WHERE `ID`=26687 AND `PrevQuestID`=0;

-- Preserve the genuine charge activation, replace its repeatable click credit.
UPDATE `gameobject_template` SET `AIName`='',`ScriptName`='go_frazzlecraz_charge',`data2`=10000
WHERE `entry`=202596 AND `type`=0 AND `data0`=1 AND `data2`=0
  AND `AIName`='SmartGameObjectAI' AND `ScriptName`=''
  AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `entryorguid`=202596 AND `source_type`=1)=1
  AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=202596 AND `source_type`=1 AND `id`=0
              AND `link`=0 AND `event_type`=64 AND `action_type`=33 AND `action_param1`=39315 AND `target_type`=7);
DELETE old FROM `smart_scripts` old JOIN `gameobject_template` go ON go.`entry`=old.`entryorguid`
WHERE go.`entry`=202596 AND go.`ScriptName`='go_frazzlecraz_charge' AND go.`AIName`=''
  AND old.`source_type`=1 AND old.`id`=0 AND old.`link`=0 AND old.`event_type`=64
  AND old.`action_type`=33 AND old.`action_param1`=39315 AND old.`target_type`=7;

-- The broad-phase duplicates are at the same physical placements as the
-- retained original phase-1 charges. Keep both unique end placements.
DELETE duplicate FROM `gameobject` duplicate JOIN `gameobject` original
  ON original.`id`=duplicate.`id` AND original.`map`=duplicate.`map` AND original.`zoneId`=duplicate.`zoneId`
 AND original.`position_x`=duplicate.`position_x` AND original.`position_y`=duplicate.`position_y`
 AND original.`position_z`=duplicate.`position_z` AND original.`orientation`=duplicate.`orientation`
 AND original.`state`=duplicate.`state` AND original.`animprogress`=duplicate.`animprogress`
WHERE duplicate.`id`=202596 AND duplicate.`map`=1 AND duplicate.`zoneId`=4709 AND duplicate.`areaId`=4948
  AND duplicate.`guid` BETWEEN 102063 AND 102077 AND duplicate.`phaseMask`=65535 AND duplicate.`PhaseId`=''
  AND original.`guid` BETWEEN 418 AND 432 AND original.`phaseMask`=1 AND original.`PhaseId`='';

-- The collapse now uses this real authored location and template through the
-- player's accepted report quest. The public opened model cannot be a receipt.
DELETE FROM `gameobject` WHERE `guid`=102128 AND `id`=202595 AND `map`=1 AND `zoneId`=4709 AND `areaId`=4948
  AND `spawnMask`=1 AND `phaseMask`=65535 AND `PhaseId`='' AND `state`=0
  AND ABS(`position_x`-(-3616.36))<0.01 AND ABS(`position_y`-(-1631.54))<0.01 AND ABS(`position_z`-106.092)<0.001;

COMMIT;
