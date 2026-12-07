-- Restore the missing 26972 Skinning world states and preserve the original area groups.
START TRANSACTION;

-- The native task area, map 1017 and all existing Musken hide sources are in Stormheim.
UPDATE `quest_template` SET `QuestSortID`=7541
WHERE `ID`=41336 AND `QuestInfoID`=124 AND `AreaGroupID`=4276 AND `QuestSortID`=7558;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41238,43200,10900,0,1,0,'7503',0,0),
    (41322,43200,10986,0,1,0,'7334',0,0),
    (41334,43200,10993,0,1,0,'7558',0,0),
    (41336,43200,10994,0,1,0,'7541',0,0),
    (41337,43200,10995,0,1,0,'7558',0,0),
    (41342,43200,11000,0,1,0,'7541',0,0);

COMMIT;
