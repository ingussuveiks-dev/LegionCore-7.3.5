START TRANSACTION;

-- Each ordinary alemental supplies one quest Slosh of Brew in either Brewery difficulty.
UPDATE `creature_loot_template`
SET `Chance` = 100
WHERE `Entry` IN (59518, 59519, 59520, 59521, 59522, 66413)
  AND `Item` = 103651 AND `LootMode` = 3 AND `QuestRequired` = 1
  AND `GroupId` = 0 AND `MinCount` = 1 AND `MaxCount` = 1;

UPDATE `quest_template`
SET `ItemDrop1` = 103651, `ItemDropQuantity1` = 20
WHERE `ID` = 33024 AND `ItemDrop1` = 0 AND `ItemDropQuantity1` = 0;

COMMIT;
