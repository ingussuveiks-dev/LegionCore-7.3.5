-- Remove Kuruti's response when its quest is abandoned.
UPDATE `quest_template`
SET `ItemDrop1`=24573,`ItemDropQuantity1`=1
WHERE `ID`=9803 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;
