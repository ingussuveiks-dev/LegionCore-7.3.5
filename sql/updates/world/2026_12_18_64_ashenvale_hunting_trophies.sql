-- The three hunting trophies remain Horde item starts after the original hunt was retired.
UPDATE `conditions` AS `trophy`
INNER JOIN `disables` AS `retired` ON `retired`.`sourceType` = 1 AND `retired`.`entry` = 6383
SET `trophy`.`ConditionTypeOrReference` = 6, `trophy`.`ConditionValue1` = 67,
    `trophy`.`Comment` = 'Ashenvale hunting trophy - Horde only'
WHERE `trophy`.`SourceTypeOrReferenceId` = 1 AND `trophy`.`SourceId` = 0 AND `trophy`.`ElseGroup` = 0
    AND `trophy`.`ConditionTypeOrReference` = 8 AND `trophy`.`ConditionTarget` = 0
    AND `trophy`.`ConditionValue1` = 6383 AND `trophy`.`ConditionValue2` = 0 AND `trophy`.`ConditionValue3` = 0
    AND `trophy`.`NegativeCondition` = 0
    AND (`trophy`.`SourceGroup`, `trophy`.`SourceEntry`) IN ((12676,16305), (12677,16304), (12678,16303));

UPDATE `quest_template_addon` AS `trophy`
INNER JOIN `disables` AS `retired` ON `retired`.`sourceType` = 1 AND `retired`.`entry` = 6383
SET `trophy`.`PrevQuestID` = 0
WHERE `trophy`.`ID` IN (2,23,24) AND `trophy`.`PrevQuestID` = 6383;

DELETE FROM `creature_questender` WHERE `id` = 12696 AND `quest` IN (23,24)
    AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID` = 23 AND `PrevQuestID` = 0)
    AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID` = 24 AND `PrevQuestID` = 0);

INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
SELECT 1, `ID`, 0, '', '', 'Retired Ashenvale Hunt finale'
FROM `quest_template` WHERE `ID` = 247
ON DUPLICATE KEY UPDATE `entry` = `disables`.`entry`;
