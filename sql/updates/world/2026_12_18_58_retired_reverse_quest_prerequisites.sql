-- The world loader turns NextQuestID into an incoming prerequisite.
-- These six quests already have independent offers and no direct prerequisite.
UPDATE `quest_template_addon` AS `retired`
INNER JOIN `disables` AS `disabled`
    ON `disabled`.`sourceType` = 1 AND `disabled`.`entry` = `retired`.`ID`
INNER JOIN `quest_template_addon` AS `active`
    ON `active`.`ID` = `retired`.`NextQuestID` AND `active`.`PrevQuestID` = 0
SET `retired`.`NextQuestID` = 0
WHERE (`retired`.`ID`, `retired`.`NextQuestID`) IN
    ((1260, 1204), (5381, 5581), (7221, 7141), (7222, 7142), (9344, 9345), (27081, 25021));
