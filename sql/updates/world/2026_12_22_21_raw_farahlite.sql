-- Four pieces of Raw Farahlite from the three original Farahlon creatures.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=253880 AND o.`Type`=1 AND o.`ObjectID`=29163 AND o.`Amount`=4
SET q.`ItemDrop1`=29163, q.`ItemDropQuantity1`=4
WHERE q.`ID`=10290 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=l.`Entry` AND c.`lootid`=l.`Entry`
SET l.`Chance`=80
WHERE l.`Item`=29163 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0
    AND ((l.`Entry`=18885 AND ABS(l.`Chance`-66.7486)<0.00005)
      OR (l.`Entry`=18886 AND ABS(l.`Chance`-84.8993)<0.00005)
      OR (l.`Entry`=20202 AND ABS(l.`Chance`-5.939)<0.00001));

COMMIT;
