-- The 5.2 PTR test has no player route, while its conflicting objective rows are historical data.
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
SELECT 1, 32482, 0, '', '', 'Internal PTR quest: Shwayder test'
WHERE EXISTS (SELECT 1 FROM `quest_template` WHERE `ID` = 32482 AND `LogTitle` = 'Shwayder''s Test Quest')
    AND NOT EXISTS (SELECT 1 FROM `disables` WHERE `sourceType` = 1 AND `entry` = 32482);
