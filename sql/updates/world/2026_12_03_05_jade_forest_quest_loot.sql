START TRANSACTION;

-- Restore quest-only loot at the treasure keys selected by the Legion templates.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
VALUES
    (40481, 75214, 0, 0, 100, 1, 1, 0, 1, 1, 'Tidemist Cap - A Humble Offering'),
    (41426, 79884, 0, 0, 100, 1, 1, 0, 1, 1, 'Barrel of Slickies - Sufficient Motivation');

UPDATE `quest_template`
SET `ItemDrop1` = 75214, `ItemDropQuantity1` = 10
WHERE `ID` = 29756 AND `ItemDrop1` = 0 AND `ItemDropQuantity1` = 0;

COMMIT;
