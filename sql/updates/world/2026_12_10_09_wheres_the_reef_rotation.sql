-- Restore the historical 24-hour rotation from the 2017-04-14 world quest archive.
INSERT INTO `world_quest_update`
    (`QuestID`, `Timer`, `VariableID`, `VariableID1`, `Value`, `Value1`, `AreaID`, `EventID`, `VerifiedBuild`)
SELECT 43759, 86400, 12319, 0, 2, 0, '', 0, 21863
WHERE NOT EXISTS (SELECT 1 FROM `world_quest_update` WHERE `QuestID` = 43759);
