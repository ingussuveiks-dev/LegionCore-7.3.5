-- Both target types retain their original quest-only wrapping.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=261872 AND o.`Type`=1 AND o.`ObjectID`=29591 AND o.`Amount`=1
SET q.`ItemDrop1`=29591, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10405 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=l.`Entry` AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=29591 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0
    AND ((l.`Entry`=20458 AND ABS(l.`Chance`-6.2751)<0.00005)
      OR (l.`Entry`=20459 AND ABS(l.`Chance`-7.0614)<0.00005));

COMMIT;
