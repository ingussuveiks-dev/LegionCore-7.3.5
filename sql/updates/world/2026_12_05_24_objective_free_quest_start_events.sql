-- Each of these objective-free introductions has a native command 7 receipt.
-- Collapse identical copies only. Keep active, custom, and objective-bearing event graphs intact.
START TRANSACTION;
DROP TEMPORARY TABLE IF EXISTS `duplicate_objective_free_quest_starts`;
CREATE TEMPORARY TABLE `duplicate_objective_free_quest_starts` (`id` INT UNSIGNED NOT NULL PRIMARY KEY);
INSERT INTO `duplicate_objective_free_quest_starts` (`id`)
SELECT s.`id`
FROM `quest_start_scripts` s
JOIN `quest_template` q ON q.`ID`=s.`id` AND q.`StartScript`=s.`id` AND q.`CompleteScript`=0
JOIN `quest_template_addon` a ON a.`ID`=q.`ID` AND (a.`SpecialFlags` & 2)=2
WHERE s.`id` IN (38913,39579,39988,39991,40112,40388,44137)
  AND NOT EXISTS (SELECT 1 FROM `quest_objectives` o WHERE o.`QuestID`=q.`ID`)
GROUP BY s.`id`
HAVING COUNT(*) > 1 AND SUM(s.`delay`=0 AND s.`command`=7 AND s.`datalong`=s.`id`
  AND s.`datalong2`=0 AND s.`dataint`=0 AND s.`x`=0 AND s.`y`=0 AND s.`z`=0 AND s.`o`=0)=COUNT(*);
DELETE d FROM `duplicate_objective_free_quest_starts` d
WHERE EXISTS (SELECT 1 FROM `quest_template` q WHERE (q.`StartScript`=d.`id` AND q.`ID`<>d.`id`) OR q.`CompleteScript`=d.`id`)
   OR EXISTS (SELECT 1 FROM `quest_end_scripts` e WHERE e.`id`=d.`id`);
DELETE s FROM `quest_start_scripts` s JOIN `duplicate_objective_free_quest_starts` d ON d.`id`=s.`id`;
INSERT INTO `quest_start_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`)
SELECT `id`,0,7,`id`,0,0,0,0,0,0 FROM `duplicate_objective_free_quest_starts`;
DROP TEMPORARY TABLE `duplicate_objective_free_quest_starts`;
COMMIT;
