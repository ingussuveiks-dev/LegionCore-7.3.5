-- Clear the quest-only laxative when its collection attempt is abandoned.
UPDATE `quest_template` SET `ItemDrop1` = 49230, `ItemDropQuantity1` = 1
WHERE `ID` = 14385 AND `ItemDrop1` IN (0, 49230);
