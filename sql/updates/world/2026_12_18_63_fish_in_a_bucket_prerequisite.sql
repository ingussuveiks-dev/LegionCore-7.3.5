-- The repeatable shellfish exchange survives the retired Catch of the Day quest.
UPDATE `quest_template_addon` AS `shellfish`
INNER JOIN `disables` AS `retired` ON `retired`.`sourceType` = 1 AND `retired`.`entry` = 5386
SET `shellfish`.`PrevQuestID` = 0
WHERE `shellfish`.`ID` = 5421 AND `shellfish`.`PrevQuestID` = -5386;
