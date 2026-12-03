-- A Taste For Eggs (29988): link the original egg chests to their quest loot.
UPDATE `gameobject_template` SET `Data1` = 40536
WHERE `entry` = 209953 AND `type` = 3 AND `Data0` = 1995 AND `Data1` = 0;
UPDATE `gameobject_template` SET `Data1` = 40537
WHERE `entry` = 209954 AND `type` = 3 AND `Data0` = 1994 AND `Data1` = 0;

-- Crane Egg (210520) already uses the same Whitefisher loot key.
INSERT INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Reference`, `Currency`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`)
VALUES
    (40536, 76501, 0, 0, 100, 1, 1, 0, 1, 1),
    (40537, 76503, 0, 0, 100, 1, 1, 0, 1, 1)
ON DUPLICATE KEY UPDATE `Entry` = `Entry`;

-- Remove collected quest-only eggs when the player abandons the quest.
UPDATE `quest_template`
SET `ItemDrop1` = 76501, `ItemDropQuantity1` = 10,
    `ItemDrop2` = 76503, `ItemDropQuantity2` = 4,
    `ItemDrop3` = 76516, `ItemDropQuantity3` = 1
WHERE `ID` = 29988 AND `ItemDrop1` = 0 AND `ItemDrop2` = 0 AND `ItemDrop3` = 0;
