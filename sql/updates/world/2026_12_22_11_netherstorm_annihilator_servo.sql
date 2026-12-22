-- The Area 52 poster asks for a servo from an Arcane Annihilator.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=254968 AND o.`Type`=1 AND o.`ObjectID`=28787 AND o.`Amount`=1
SET q.`ItemDrop1`=28787, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10261 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=18856 AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=28787 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-55.9175)<0.00005;

SELECT COUNT(*) INTO @annihilator_servo_source
FROM `creature_loot_template`
WHERE `Entry`=18856 AND `Item`=28787 AND `Chance`=100 AND `QuestRequired`=1
    AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

-- TDB 735.00 has no servo rows on the blood elf guards or researchers.
DELETE FROM `creature_loot_template`
WHERE @annihilator_servo_source=1 AND `Item`=28787 AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1
    AND `LootMode`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0
    AND ((`Entry`=18853 AND ABS(`Chance`-0.003)<0.000001)
      OR (`Entry`=18855 AND ABS(`Chance`-0.004)<0.000001)
      OR (`Entry`=20136 AND ABS(`Chance`-0.0154)<0.000001));

COMMIT;
