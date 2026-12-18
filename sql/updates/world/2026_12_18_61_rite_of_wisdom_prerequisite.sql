-- The renewed Rite of Vision is the active prerequisite for the Red Rocks handoff.
UPDATE `quest_template_addon` AS `wisdom`
INNER JOIN `quest_template` AS `vision` ON `vision`.`ID` = 20441
INNER JOIN `disables` AS `old_vision` ON `old_vision`.`sourceType` = 1 AND `old_vision`.`entry` = 772
LEFT JOIN `disables` AS `new_vision` ON `new_vision`.`sourceType` = 1 AND `new_vision`.`entry` = `vision`.`ID`
SET `wisdom`.`PrevQuestID` = `vision`.`ID`
WHERE `wisdom`.`ID` = 773 AND `wisdom`.`PrevQuestID` = 772 AND `new_vision`.`entry` IS NULL;
