START TRANSACTION;

-- The retired delivery 1260 was a breadcrumb, and Morgan still offers the collection directly.
UPDATE `quest_template_addon`
SET `PrevQuestID`=0
WHERE `ID`=1204 AND `PrevQuestID`=1260 AND `NextQuestID`=1258
  AND EXISTS (SELECT 1 FROM `disables` WHERE `sourceType`=1 AND `entry`=1260)
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=4794 AND `quest`=1204);

-- Leave the existing loot rates, receivers and active predecessor for ... and Bugs in place.
UPDATE `quest_template`
SET `ItemDrop1`=5883,`ItemDropQuantity1`=8
WHERE `ID`=1204 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_template`
SET `ItemDrop1`=5938,`ItemDropQuantity1`=12
WHERE `ID`=1258 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
