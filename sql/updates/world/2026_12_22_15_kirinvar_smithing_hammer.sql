-- Apprentice Andrethan's hammer comes from the Kirin'Var Apprentices.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=257172 AND o.`Type`=1 AND o.`ObjectID`=29365 AND o.`Amount`=1
SET q.`ItemDrop1`=29365, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10331 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=20409 AND c.`lootid`=l.`Entry`
SET l.`Chance`=80
WHERE l.`Item`=29365 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-54.9613)<0.00005;

SELECT COUNT(*) INTO @kirinvar_hammer_source
FROM `creature_loot_template`
WHERE `Entry`=20409 AND `Item`=29365 AND `Chance`=80 AND `QuestRequired`=1
    AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

DELETE FROM `creature_loot_template`
WHERE @kirinvar_hammer_source=1 AND `Item`=29365
    AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=0
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0
    AND ((`Entry`=19544 AND ABS(`Chance`-0.3998)<0.000001)
      OR (`Entry`=19881 AND ABS(`Chance`-0.002)<0.000001)
      OR (`Entry`=20410 AND ABS(`Chance`-0.0472)<0.000001)
      OR (`Entry`=20934 AND ABS(`Chance`-0.0201)<0.000001));

COMMIT;
