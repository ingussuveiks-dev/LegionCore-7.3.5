-- Normal and Heroic Botanica use the same placed Commander Sarannis and loot template.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=253153 AND o.`Type`=1 AND o.`ObjectID`=28769 AND o.`Amount`=1
SET q.`ItemDrop1`=28769, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10257 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=17976 AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=28769 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=3
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-3.5841)<0.00005;

COMMIT;
