-- Markaru's one quest heart is handled by the ordinary corpse and quest-item cleanup paths.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=261949 AND o.`Type`=1 AND o.`ObjectID`=29768 AND o.`Amount`=1
SET q.`ItemDrop1`=29768, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10429 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
  AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

-- The matching TDB 735.00 row awards it on every eligible Markaru kill.
UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=20775 AND c.`lootid`=l.`Entry`
JOIN `quest_template` q ON q.`ID`=10429 AND q.`ItemDrop1`=29768 AND q.`ItemDropQuantity1`=1
SET l.`Chance`=100
WHERE l.`Item`=29768 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1
  AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND ABS(l.`Chance`-91.4894)<0.00005;

COMMIT;
