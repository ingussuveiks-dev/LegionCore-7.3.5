-- Alliance Assault on the Iron Siegeworks: native QuestObjective 275934 and 276496.
-- Kullah uses slot 4; slot 0 belongs to the minor Grom'kar credit (87624).
UPDATE `quest_objectives`
SET `StorageIndex` = 4
WHERE ((`ID` = 275934 AND `QuestID` = 36822) OR (`ID` = 276496 AND `QuestID` = 37585))
  AND `Type` = 0 AND `StorageIndex` = 0 AND `ObjectID` = 84384;
