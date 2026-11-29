-- The four capital-city trainers already receive both specialization quests.
UPDATE `creature_template` t
JOIN (
    SELECT `id` FROM `creature_questender` WHERE `quest` IN(29475,29477)
    GROUP BY `id` HAVING COUNT(DISTINCT `quest`)=2
) r ON r.`id`=t.`entry`
SET t.`npcflag`=t.`npcflag` | 2
WHERE t.`entry` IN(11031,16667,16726,52636) AND t.`npcflag` IN(80,81);
