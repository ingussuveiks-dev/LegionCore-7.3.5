UPDATE `creature_template` SET `ScriptName`='npc_holdfast_tony_two_tusk'
WHERE `entry`=40958 AND `lootid`=40958 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature` WHERE `guid`=141130 AND `id`=40958 AND `map`=1 AND `zoneId`=400 AND `areaId`=5029)
  AND EXISTS (SELECT 1 FROM `creature_loot_template` WHERE `Entry`=40958 AND `Item`=55160 AND `Chance`=100);
