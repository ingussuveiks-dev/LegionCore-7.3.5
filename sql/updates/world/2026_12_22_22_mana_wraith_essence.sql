-- The 37 original Netherstorm Mana Wraith placements are shared world spawns.
START TRANSACTION;

UPDATE `creature`
SET `PhaseId`=''
WHERE `guid` BETWEEN 21164 AND 21200 AND `id`=18864 AND `map`=530 AND `zoneId`=3523
    AND `spawnMask`=1 AND `phaseMask`=1 AND `PhaseId`='5001';

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=260921 AND o.`Type`=1 AND o.`ObjectID`=28527 AND o.`Amount`=7
SET q.`ItemDrop1`=28527, q.`ItemDropQuantity1`=7
WHERE q.`ID`=10224 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=18864 AND c.`lootid`=l.`Entry`
SET l.`Chance`=80
WHERE l.`Item`=28527 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-32.8936)<0.00005;

SELECT COUNT(*) INTO @mana_wraith_essence_source
FROM `creature_loot_template`
WHERE `Entry`=18864 AND `Item`=28527 AND `Chance`=80 AND `QuestRequired`=1 AND `LootMode`=0
    AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0;

DELETE FROM `creature_loot_template`
WHERE @mana_wraith_essence_source=1 AND `Item`=28527
    AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=0
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0
    AND ((`Entry`=18872 AND ABS(`Chance`-0.0037)<0.000001)
      OR (`Entry`=18881 AND ABS(`Chance`-0.4154)<0.000001));

COMMIT;
