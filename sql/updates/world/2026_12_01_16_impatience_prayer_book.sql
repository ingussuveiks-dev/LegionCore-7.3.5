START TRANSACTION;

-- Register the original quest-only drop for the native abandonment inventory cleanup.
UPDATE `quest_template` q
SET q.`ItemDrop1`=61318,q.`ItemDropQuantity1`=1
WHERE q.`ID`=27488 AND q.`StartItem`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
  AND EXISTS (SELECT 1 FROM `quest_objectives` WHERE `ID`=257505 AND `QuestID`=27488
              AND `Type`=1 AND `ObjectID`=61318 AND `Amount`=1)
  AND EXISTS (SELECT 1 FROM `gameobject_loot_template` WHERE `Entry`=34714 AND `Item`=61318 AND `QuestRequired`=1);

COMMIT;
