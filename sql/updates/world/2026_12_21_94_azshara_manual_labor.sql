-- Remove the Stolen Manual from the abandoned attempt through normal quest cleanup.
UPDATE `quest_template` SET `ItemDrop1` = 49012, `ItemDropQuantity1` = 1
WHERE `ID` = 14230 AND `ItemDrop1` IN (0, 49012);
