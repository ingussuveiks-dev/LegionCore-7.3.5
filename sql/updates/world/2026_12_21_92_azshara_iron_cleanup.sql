-- A stockpile can yield several ingots in the last loot slot. Remove the entire remainder on abandon or turn-in.
UPDATE `quest_template` SET `ItemDrop1` = 48128, `ItemDropQuantity1` = 0
WHERE `ID` = 14197 AND `ItemDrop1` IN (0, 48128);
