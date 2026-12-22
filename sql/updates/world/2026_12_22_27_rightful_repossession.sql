-- The original Manaforge Duro boxes each contain one quest-only surveying equipment item.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`ID`=251741 AND o.`Type`=1 AND o.`ObjectID`=28913 AND o.`Amount`=10
SET q.`ItemDrop1`=28913, q.`ItemDropQuantity1`=10
WHERE q.`ID`=10267 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `gameobject_loot_template` AS l
JOIN `gameobject_template` AS g ON g.`entry`=184031 AND g.`type`=3 AND g.`Data1`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Entry`=20076 AND l.`Item`=28913 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=1
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND ABS(l.`Chance`-99.3906)<0.00005;

COMMIT;
