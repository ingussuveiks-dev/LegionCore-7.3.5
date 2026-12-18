-- The released bridge offer is available without the retired beta breadcrumb.
UPDATE `quest_template_addon` AS `retired`
INNER JOIN `disables` AS `disabled`
    ON `disabled`.`sourceType` = 1 AND `disabled`.`entry` = `retired`.`ID`
INNER JOIN `quest_template_addon` AS `offer`
    ON `offer`.`ID` = `retired`.`NextQuestID` AND `offer`.`PrevQuestID` = 0
SET `retired`.`NextQuestID` = 0
WHERE `retired`.`ID` = 10260 AND `retired`.`NextQuestID` = 10183;
