-- The released Tears of the Moon starts at A'moora without the retired introduction.
UPDATE `quest_template_addon` AS `tears`
INNER JOIN `disables` AS `old_intro` ON `old_intro`.`sourceType` = 1 AND `old_intro`.`entry` = 2519
SET `tears`.`PrevQuestID` = 0
WHERE `tears`.`ID` = 2518 AND `tears`.`PrevQuestID` = 2519;

UPDATE `quest_template_addon` AS `intro`
INNER JOIN `disables` AS `retired` ON `retired`.`sourceType` = 1 AND `retired`.`entry` = `intro`.`ID`
INNER JOIN `quest_template_addon` AS `tears` ON `tears`.`ID` = `intro`.`NextQuestID` AND `tears`.`PrevQuestID` = 0
SET `intro`.`NextQuestID` = 0
WHERE `intro`.`ID` = 2519 AND `intro`.`NextQuestID` = 2518;
