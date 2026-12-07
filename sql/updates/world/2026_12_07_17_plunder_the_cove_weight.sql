-- Restore the 7.3.5 Cove Skrog objective to five kills at 20 points each.
UPDATE `quest_objectives`
SET `Amount` = 5, `TaskStep` = 20
WHERE `ID` = 278530 AND `QuestID` = 37495 AND `Type` = 0 AND `ObjectID` = 89097
  AND `StorageIndex` = 1 AND `Flags` = 92 AND `Amount` = 7 AND `TaskStep` = 15;
