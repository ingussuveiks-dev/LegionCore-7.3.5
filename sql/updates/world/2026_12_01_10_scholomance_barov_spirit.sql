START TRANSACTION;

UPDATE `creature_template` SET `npcflag`=`npcflag` | 2
WHERE `entry`=64660 AND `faction`=35
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `Entry`=64660 AND `Displayid1`=43616)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=64660 AND `quest`=31447);

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
SELECT 64660,0,0,'It''s over. The curse is lifted. Thank you, $p. Thank you!',14,0,100,65225,'Spirit of Lord Alexei Barov - Gandling defeated'
WHERE EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=64660 AND `quest`=31447)
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=64660 AND `GroupID`=0);

COMMIT;
