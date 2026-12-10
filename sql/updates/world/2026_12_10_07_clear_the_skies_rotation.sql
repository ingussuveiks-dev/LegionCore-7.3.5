-- Restore the historical 24-hour rotation from the 2017-04-14 world quest archive.
INSERT INTO `world_quest_update`
    (`QuestID`, `Timer`, `VariableID`, `VariableID1`, `Value`, `Value1`, `AreaID`, `EventID`, `VerifiedBuild`)
SELECT 42151, 86400, 11624, 0, 1, 0, '', 0, 21737
WHERE NOT EXISTS (SELECT 1 FROM `world_quest_update` WHERE `QuestID` = 42151);
