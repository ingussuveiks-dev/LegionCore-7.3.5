-- The saboteur loot belongs to The Perfect Prism until its turn-in at the radio.
UPDATE `quest_template` SET `ItemDrop1` = 47819, `ItemDropQuantity1` = 1
WHERE `ID` = 14190 AND `ItemDrop1` IN (0, 47819);
