-- These empty, unreferenced catalog rows are reserved and have no player route.
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
SELECT 1, `ID`, 0, '', '', 'Unused quest catalog placeholder'
FROM `quest_template`
WHERE `ID` IN (30936, 32290, 32490)
  AND LOWER(`LogTitle`) = 'unused' AND `LogDescription` = '' AND `QuestDescription` = ''
ON DUPLICATE KEY UPDATE `entry` = `disables`.`entry`;
