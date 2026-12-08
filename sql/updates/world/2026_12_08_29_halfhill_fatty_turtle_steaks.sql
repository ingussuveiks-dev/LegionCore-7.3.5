START TRANSACTION;

-- TDB 735.00 objective 270891: 50 Fatty Turtle Steaks, stored in objective slot 0.
INSERT IGNORE INTO `quest_objectives`
(`ID`, `QuestID`, `Type`, `StorageIndex`, `ObjectID`, `Amount`, `Flags`, `Flags2`, `TaskStep`, `Description`, `VerifiedBuild`, `Bugged`)
VALUES (270891, 33026, 1, 0, 101776, 50, 0, 1, 0, '', 25549, 0);

-- The three original Timeless Isle creature loot sources from the 5.4 archive.
INSERT IGNORE INTO `creature_loot_template`
(`Entry`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
VALUES
(72763, 101776, 100, 1, 1, 0, 1, 1, 'Great Turtle Hatchling - Fatty Turtle Steak'),
(72764, 101776, 33.5958, 1, 1, 0, 2, 2, 'Great Turtle - Fatty Turtle Steak'),
(72765, 101776, 1.68293, 1, 1, 0, 5, 5, 'Elder Great Turtle - Fatty Turtle Steak');

UPDATE `quest_template`
SET `ItemDrop1` = 101776, `ItemDropQuantity1` = 60
WHERE `ID` = 33026 AND `ItemDrop1` = 0 AND `ItemDropQuantity1` = 0;

COMMIT;
