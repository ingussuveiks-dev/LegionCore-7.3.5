-- Restore the 7.3.5 progress for the Legion Portal and three elite enemies.
UPDATE `quest_objectives`
SET `Amount` = CASE `Type` WHEN 2 THEN 20 ELSE 4 END,
    `TaskStep` = CASE `Type` WHEN 2 THEN 5 ELSE 25 END
WHERE `QuestID` = 36811 AND `Flags` = 92
  AND (`ID`, `Type`, `ObjectID`, `StorageIndex`, `Amount`, `TaskStep`) IN
    ((277308, 2, 239676, 2, 40, 2.5), (277309, 0, 90662, 3, 7, 15),
     (277310, 0, 90663, 4, 7, 15), (283837, 0, 106629, 7, 5, 20));
