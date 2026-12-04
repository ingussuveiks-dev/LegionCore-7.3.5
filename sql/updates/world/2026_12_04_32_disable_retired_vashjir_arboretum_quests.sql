-- Preserve the two retired quest rows and historical turn-in relations.
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`)
SELECT 1, q.`ID`, 0, '', '', 'Retired Cataclysm or Pandaria quest'
FROM `quest_template` AS q
WHERE q.`ID` IN (26123,30153)
  AND NOT EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `quest`=q.`ID`)
  AND NOT EXISTS (SELECT 1 FROM `gameobject_queststarter` WHERE `quest`=q.`ID`)
ON DUPLICATE KEY UPDATE `entry` = `disables`.`entry`;
