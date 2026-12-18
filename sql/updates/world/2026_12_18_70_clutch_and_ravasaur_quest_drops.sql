-- Use the native quest-drop cleanup for the carried objective items.
UPDATE `quest_template`
SET `ItemDrop1`=11477, `ItemDropQuantity1`=5
WHERE `ID`=24719 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_template`
SET `ItemDrop1`=56167, `ItemDropQuantity1`=7
WHERE `ID` IN (25885,26040) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;
