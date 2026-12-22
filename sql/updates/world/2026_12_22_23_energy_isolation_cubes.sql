-- The original shared Coruu cubes each contain one quest-only Energy Isolation Cube.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=252494 AND o.`Type`=1 AND o.`ObjectID`=28564 AND o.`Amount`=10
SET q.`ItemDrop1`=28564, q.`ItemDropQuantity1`=10
WHERE q.`ID`=10239 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `gameobject_loot_template` l
JOIN `gameobject_template` g ON g.`entry`=183945 AND g.`type`=3 AND g.`Data1`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Entry`=20053 AND l.`Item`=28564 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=1
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND ABS(l.`Chance`-99.2503)<0.00005;

COMMIT;
