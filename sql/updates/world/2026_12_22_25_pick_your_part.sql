-- Both original Heap models use the same quest-only Ethereal Technology table.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`ID`=257124 AND o.`Type`=1 AND o.`ObjectID`=28457 AND o.`Amount`=10
SET q.`ItemDrop1`=28457, q.`ItemDropQuantity1`=10
WHERE q.`ID`=10206 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `gameobject_loot_template`
SET `Chance`=100
WHERE `Entry`=20035 AND `Item`=28457 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=1
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND ABS(`Chance`-99.5249)<0.00005;

DELETE FROM `gameobject_loot_template`
WHERE `Entry`=183814 AND `Item`=28457 AND `Reference`=0 AND `Currency`=0 AND `QuestRequired`=1 AND `LootMode`=1
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Chance`=100 AND `Comment` IS NULL
    AND NOT EXISTS (
        SELECT 1 FROM `gameobject_template`
        WHERE (`type` IN (3,25,50) AND `Data1`=183814) OR (`type`=51 AND `Data0`=183814)
    );

COMMIT;
