-- The scoped script carries the original bundle to the rack on the recorded patrol.
UPDATE `creature_template` SET `ScriptName` = 'npc_tanaan_quarry_forgeworker'
WHERE `entry` = 81367 AND `AIName` = '' AND `ScriptName` = ''
  AND EXISTS (SELECT 1 FROM `creature_addon` WHERE `guid` = 259005 AND `path_id` = 259005);

-- Preserve the ordinary quest roll. The carried bundle raises the generated stack to five.
UPDATE `creature_loot_template` l JOIN `creature_template` c ON c.`lootid` = l.`Entry`
SET l.`MaxCount` = 1
WHERE c.`entry` = 81367 AND c.`ScriptName` = 'npc_tanaan_quarry_forgeworker'
  AND l.`Entry` = 81367 AND l.`Item` = 112337 AND l.`Currency` = 0 AND l.`Reference` = 0
  AND l.`QuestRequired` = 1 AND l.`MinCount` = 1 AND l.`MaxCount` = 5;
