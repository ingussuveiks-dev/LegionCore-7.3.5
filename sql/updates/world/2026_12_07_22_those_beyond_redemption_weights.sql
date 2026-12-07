-- Restore only the leveling bonus task. Its native shared kill credits also serve a separate world quest.
UPDATE `quest_objectives`
SET `Amount` = CASE `ID` WHEN 277215 THEN 13 WHEN 277216 THEN 10 ELSE 34 END,
    `TaskStep` = CASE `ID` WHEN 277215 THEN 8 WHEN 277216 THEN 10 ELSE 3 END
WHERE `QuestID` = 37963 AND `Flags` = 92
  AND (`ID`, `Type`, `ObjectID`, `StorageIndex`, `Amount`, `TaskStep`) IN
    ((277214, 0, 90467, 0, 50, 2), (277215, 0, 90468, 2, 25, 4),
     (277216, 0, 90469, 1, 14, 7.5), (277523, 2, 239910, 3, 40, 2.5));
