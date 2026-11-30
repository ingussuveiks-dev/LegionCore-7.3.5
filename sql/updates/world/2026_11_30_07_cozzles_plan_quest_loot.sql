-- Cozzle's key and the contents of his keyed footlocker are fixed quest loot.
START TRANSACTION;

UPDATE `creature_loot_template` SET `Chance`=100
WHERE `Entry`=4723 AND `Item`=5851 AND ABS(`Chance`-46.4431)<0.0001
  AND `QuestRequired`=1 AND `Reference`=0 AND `Currency`=0 AND `LootMode`=0
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=3309 AND `Item`=5852 AND ABS(`Chance`-98.705)<0.0001
  AND `QuestRequired`=1 AND `Reference`=0 AND `Currency`=0 AND `LootMode`=1
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`Type`=1 AND o.`StorageIndex`=0 AND o.`ObjectID`=5852 AND o.`Amount`=1
SET q.`ItemDrop1`=5852,q.`ItemDropQuantity1`=1
WHERE q.`ID`=26352 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0 AND q.`ItemDrop2`=5851 AND q.`ItemDropQuantity2`=1;

COMMIT;
