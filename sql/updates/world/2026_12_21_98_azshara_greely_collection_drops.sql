-- Each collection attempt owns its own quest-only drops.
UPDATE `quest_template` SET `ItemDrop1` = 49207, `ItemDropQuantity1` = 5
WHERE `ID` = 14370 AND `ItemDrop1` IN (0, 49207);

UPDATE `quest_template` SET `ItemDrop1` = 49208, `ItemDropQuantity1` = 8
WHERE `ID` = 14371 AND `ItemDrop1` IN (0, 49208);
