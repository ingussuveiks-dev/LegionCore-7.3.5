-- Restored from the 2017-04-14 world_quest_update archive. Native expression 19093 tests 11447 == 1.
INSERT INTO `world_quest_update`
    (`QuestID`, `Timer`, `VariableID`, `VariableID1`, `Value`, `Value1`, `AreaID`, `EventID`, `VerifiedBuild`)
SELECT 41925, 86400, 11447, 0, 1, 0, '', 0, 22594
WHERE NOT EXISTS (SELECT 1 FROM `world_quest_update` WHERE `QuestID` = 41925);
