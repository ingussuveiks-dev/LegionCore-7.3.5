START TRANSACTION;

-- Secure the Cargo! 27348 is the active version that already leads to this delivery.
UPDATE `quest_template_addon` AS `delivery`
JOIN `quest_template` AS `cargo` ON `cargo`.`ID`=27348 AND `cargo`.`RewardNextQuest`=11208
JOIN `quest_template_addon` AS `chain` ON `chain`.`ID`=`cargo`.`ID` AND `chain`.`NextQuestID`=11208
SET `delivery`.`PrevQuestID`=`cargo`.`ID`
WHERE `delivery`.`ID`=11208 AND `delivery`.`PrevQuestID`=11207;

-- Abandoning the collection discards the cargo gathered for that attempt.
UPDATE `quest_template`
SET `ItemDrop1`=33163,`ItemDropQuantity1`=8
WHERE `ID`=27348 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
