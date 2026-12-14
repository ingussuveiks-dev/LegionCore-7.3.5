-- TDB 735.00 records NPC_FLAG_QUESTGIVER for the original Hunter's Hall ender.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2
WHERE `entry` = 74238 AND (`npcflag` & 2) = 0
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id` = 74238 AND `quest` = 33785);
