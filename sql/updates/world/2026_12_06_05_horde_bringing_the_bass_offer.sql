-- Drix is already placed in Frostwall and receives the Horde quest.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT receiver.`id`, receiver.`quest`
FROM `creature_questender` receiver
JOIN `creature_template` actor ON actor.`entry` = receiver.`id` AND (actor.`npcflag` & 2) <> 0
JOIN `quest_template` quest ON quest.`ID` = receiver.`quest` AND quest.`QuestSortID` = 7490
WHERE receiver.`id` = 91072 AND receiver.`quest` = 37961
  AND EXISTS (SELECT 1 FROM `creature` spawn WHERE spawn.`id` = actor.`entry` AND spawn.`map` = 1153 AND spawn.`spawnMask` <> 0);
