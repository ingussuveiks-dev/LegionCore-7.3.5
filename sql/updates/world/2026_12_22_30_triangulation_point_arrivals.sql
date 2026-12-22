-- Keep the two original trigger volumes, each recording its own exploration objective.
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`)
SELECT e.`id`, 'at_quest_arrival'
FROM `areatrigger_questender` AS e
WHERE ((e.`id`=4473 AND e.`quest`=10269) OR (e.`id`=4475 AND e.`quest`=10275))
    AND NOT EXISTS (SELECT 1 FROM `areatrigger_scripts` AS s WHERE s.`entry`=e.`id`);
