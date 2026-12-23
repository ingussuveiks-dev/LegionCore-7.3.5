-- Restore the two quest-only halves for both original Netherstorm branches.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS first_half ON first_half.`QuestID`=q.`ID` AND first_half.`Type`=1
    AND first_half.`ObjectID`=29624 AND first_half.`Amount`=1
    AND first_half.`ID`=CASE q.`ID` WHEN 10407 THEN 261994 WHEN 10508 THEN 262117 END
JOIN `quest_objectives` AS second_half ON second_half.`QuestID`=q.`ID` AND second_half.`Type`=1
    AND second_half.`ObjectID`=29625 AND second_half.`Amount`=1
    AND second_half.`ID`=CASE q.`ID` WHEN 10407 THEN 261995 WHEN 10508 THEN 262118 END
SET q.`ItemDrop1`=29624, q.`ItemDropQuantity1`=1, q.`ItemDrop2`=29625, q.`ItemDropQuantity2`=1
WHERE q.`ID` IN (10407,10508) AND q.`StartItem`=0
    AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0 AND q.`ItemDrop2`=0 AND q.`ItemDropQuantity2`=0
    AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template`
SET `Chance`=100, `QuestRequired`=1
WHERE `Currency`=0 AND `Reference`=0 AND `QuestRequired`=0 AND `LootMode`=0 AND `GroupId`=0
    AND `MinCount`=1 AND `MaxCount`=1
    AND ((`Entry`=20800 AND `Item`=29624 AND ABS(`Chance`-92.4869)<0.00005)
      OR (`Entry`=20801 AND `Item`=29625 AND ABS(`Chance`-74.8796)<0.00005));

COMMIT;
