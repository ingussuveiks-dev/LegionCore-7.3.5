START TRANSACTION;

-- Keep the authored 23359 SmartAI template transition and the real mini loot.
UPDATE `creature_template` SET `ScriptName`='npc_zorbin_shore_strider'
WHERE `entry`=5359 AND `AIName`='SmartAI' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=5359 AND `source_type`=0 AND `id`=0
              AND `event_type`=8 AND `event_param1`=23359 AND `action_type`=36 AND `action_param1`=14603 AND `target_type`=1);

-- The smaller creature retains the source's native Feralas level. Its
-- existing health/damage multipliers provide the actual shrink benefit.
UPDATE `creature_template` SET `minlevel`=37,`maxlevel`=37
WHERE `entry`=14603 AND `minlevel`=48 AND `maxlevel`=49 AND `faction`=778 AND `lootid`=14603
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `Entry`=14603 AND `Displayid1`=14673 AND `HpMulti`=1.5);

COMMIT;
