-- Shadowglen's released story continues from Ilthalaine to Dentaria.
INSERT INTO `creature_queststarter` (`id`, `quest`)
SELECT 2079, `ID` FROM `quest_template` WHERE `ID` = 28723
ON DUPLICATE KEY UPDATE `quest` = `creature_queststarter`.`quest`;

UPDATE `quest_template_addon` SET `PrevQuestID` = 28714
WHERE `ID` = 28723 AND `PrevQuestID` = 26949;

DELETE FROM `creature_queststarter`
WHERE (`quest` = 28723 AND `id` IN (3593, 3594, 3595, 3596, 3597, 43006))
   OR (`id` IN (2077, 2079) AND `quest` IN (3116, 3117, 3118, 3119, 3120))
   OR (`id`, `quest`) IN ((3593, 26945), (3594, 26946), (3596, 26947), (3597, 26948), (3595, 26949));

INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
SELECT 1, `ID`, 0, '', '', 'Retired Shadowglen class training quest'
FROM `quest_template` WHERE `ID` IN (3116, 3117, 3118, 3119, 3120, 26945, 26946, 26947, 26948, 26949)
ON DUPLICATE KEY UPDATE `entry` = `disables`.`entry`;
