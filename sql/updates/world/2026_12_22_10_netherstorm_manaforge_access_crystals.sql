-- Both reputation branches use the crystal looted from their forge's overseer.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`Type`=1 AND o.`Amount`=1
    AND (q.`ID`,o.`ID`,o.`ObjectID`) IN (
        (10299,258236,29366),(10329,262309,29366),
        (10321,261909,29396),(10330,259094,29396),
        (10322,262047,29397),(10338,261773,29397),
        (10323,261791,29411),(10365,260806,29411))
SET q.`ItemDrop1`=o.`ObjectID`, q.`ItemDropQuantity1`=1
WHERE q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

-- TDB 735.00 records one guaranteed quest-only crystal per overseer.
UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=l.`Entry` AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0
    AND ((l.`Entry`=20416 AND l.`Item`=29366 AND ABS(l.`Chance`-83.8561)<0.00005)
      OR (l.`Entry`=20397 AND l.`Item`=29396 AND ABS(l.`Chance`-57.2553)<0.00005)
      OR (l.`Entry`=20435 AND l.`Item`=29397 AND ABS(l.`Chance`-92.4099)<0.00005)
      OR (l.`Entry`=20685 AND l.`Item`=29411 AND ABS(l.`Chance`-73.1757)<0.00005));

-- Remove the incidental sources after confirming the corresponding overseer loot.
CREATE TEMPORARY TABLE `manaforge_crystal_sources` AS
SELECT `Item` FROM `creature_loot_template`
WHERE (`Entry`,`Item`) IN ((20416,29366),(20397,29396),(20685,29411))
    AND `Chance`=100 AND `QuestRequired`=1 AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0
    AND `MinCount`=1 AND `MaxCount`=1;

DELETE stray
FROM `creature_loot_template` stray
JOIN `manaforge_crystal_sources` overseer ON overseer.`Item`=stray.`Item`
WHERE stray.`Currency`=0 AND stray.`Reference`=0 AND stray.`QuestRequired`=1 AND stray.`LootMode`=0
    AND stray.`GroupId`=0 AND stray.`MinCount`=1 AND stray.`MaxCount`=1 AND stray.`Shared`=0
    AND ((stray.`Entry`=18857 AND stray.`Item`=29366 AND ABS(stray.`Chance`-0.0491)<0.000001)
      OR (stray.`Entry`=20136 AND stray.`Item`=29396 AND ABS(stray.`Chance`-0.0812)<0.000001)
      OR (stray.`Entry`=20248 AND stray.`Item`=29411 AND ABS(stray.`Chance`-0.0086)<0.000001)
      OR (stray.`Entry`=20326 AND stray.`Item`=29411 AND ABS(stray.`Chance`-0.0319)<0.000001));

DROP TEMPORARY TABLE `manaforge_crystal_sources`;

COMMIT;
