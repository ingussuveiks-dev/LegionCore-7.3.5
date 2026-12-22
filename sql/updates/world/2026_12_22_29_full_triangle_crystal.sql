-- The original Ata'mal Crystal source is Culuthas 20138.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`ID`=256250 AND o.`Type`=1 AND o.`ObjectID`=29026 AND o.`Amount`=1
SET q.`ItemDrop1`=29026, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10276 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template`
SET `Chance`=100
WHERE `Entry`=20138 AND `Item`=29026 AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1
    AND `LootMode`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND ABS(`Chance`-50.5761)<0.00005;

DELETE FROM `creature_loot_template`
WHERE `Entry`=20141 AND `Item`=29026 AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1
    AND `LootMode`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND ABS(`Chance`-0.0272)<0.00005;

COMMIT;
