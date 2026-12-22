-- Khay'ji asks for one Arklon Crystal Artifact from Pentatharon.
START TRANSACTION;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=256814 AND o.`Type`=1 AND o.`ObjectID`=28829 AND o.`Amount`=1
SET q.`ItemDrop1`=28829, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10265 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=20215 AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=28829 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-79.6006)<0.00005;

SELECT COUNT(*) INTO @arklon_crystal_source
FROM `creature_loot_template`
WHERE `Entry`=20215 AND `Item`=28829 AND `Chance`=100 AND `QuestRequired`=1 AND `LootMode`=0
    AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0;

DELETE FROM `creature_loot_template`
WHERE @arklon_crystal_source=1 AND `Entry`=19853 AND `Item`=28829
    AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=0
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0 AND ABS(`Chance`-0.0396)<0.000001;

COMMIT;
