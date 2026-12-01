-- Admit the quest-only peon drop and clean up torches left from an abandoned attempt.
UPDATE `quest_template`
SET `ItemDrop1`=31347, `ItemDropQuantity1`=4, `ItemDrop2`=31346, `ItemDropQuantity2`=0
WHERE `ID`=10792 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0
  AND `ItemDrop2`=0 AND `ItemDropQuantity2`=0;
