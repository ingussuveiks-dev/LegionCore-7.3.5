-- Warp Splinter and Pathaleon each supply their own quest fragment in both difficulties.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS bottom ON bottom.`QuestID`=q.`ID` AND bottom.`ID`=255417
    AND bottom.`Type`=1 AND bottom.`ObjectID`=31085 AND bottom.`Amount`=1
JOIN `quest_objectives` AS top ON top.`QuestID`=q.`ID` AND top.`ID`=255418
    AND top.`Type`=1 AND top.`ObjectID`=31086 AND top.`Amount`=1
SET q.`ItemDrop1`=31085, q.`ItemDropQuantity1`=1, q.`ItemDrop2`=31086, q.`ItemDropQuantity2`=1
WHERE q.`ID`=10704 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDropQuantity2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template`
SET `Chance`=100
WHERE `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=3 AND `GroupId`=0
    AND `MinCount`=1 AND `MaxCount`=1 AND
    ((`Entry`=17977 AND `Item`=31085 AND ABS(`Chance`-4.042)<0.00005) OR
     (`Entry`=19220 AND `Item`=31086 AND ABS(`Chance`-4.3907)<0.00005));

COMMIT;
