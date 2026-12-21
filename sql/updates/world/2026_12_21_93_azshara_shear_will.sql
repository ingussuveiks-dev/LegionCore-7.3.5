-- A Thunderhead can drop more feathers than the final objective needs. Clear the complete stack on abandon or turn-in.
UPDATE `quest_template` SET `ItemDrop1` = 49068, `ItemDropQuantity1` = 0
WHERE `ID` = 14249 AND `ItemDrop1` IN (0, 49068);
