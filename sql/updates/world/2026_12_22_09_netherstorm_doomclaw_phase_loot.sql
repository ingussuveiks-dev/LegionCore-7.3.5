-- Doomclaw's original unphased spawn and guaranteed quest-only corpse loot.
START TRANSACTION;

UPDATE `creature`
SET `phaseMask`=1
WHERE `guid`=24264 AND `id`=19738 AND `map`=530 AND `zoneId`=3523 AND `areaId`=3727
  AND `spawnMask`=1 AND `phaseMask`=2 AND COALESCE(`PhaseId`,'') IN ('','0');

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=261551 AND o.`Type`=1 AND o.`ObjectID`=28563 AND o.`Amount`=1
SET q.`ItemDrop1`=28563, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10235 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
  AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=19738 AND c.`lootid`=l.`Entry`
JOIN `quest_template` q ON q.`ID`=10235 AND q.`ItemDrop1`=28563 AND q.`ItemDropQuantity1`=1
SET l.`Chance`=100
WHERE l.`Item`=28563 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1
  AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND ABS(l.`Chance`-77.0825)<0.00005;

COMMIT;
