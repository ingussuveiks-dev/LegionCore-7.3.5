-- Leyworms uses the original Leyhollow spawns and the released fifteen-spike objective.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Leyworms', `AreaGroupID`=4690, `ItemDrop1`=134104
WHERE `ID`=41500 AND `QuestSortID`=7334 AND `QuestInfoID`=120 AND `AreaGroupID`=4168
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Amount`=15, `Flags2`=1, `Description`='', `VerifiedBuild`=22995
WHERE `ID`=282450 AND `QuestID`=41500 AND `Type`=1 AND `ObjectID`=134104 AND `Amount`=40;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41500,43200,11148,0,1,0,'7943',0,0);

-- The original one-count quest rows exist in both creatures' mining tables.
UPDATE `skinning_loot_template`
SET `Chance`=100
WHERE `Item`=134104 AND `QuestRequired`=1 AND `LootMode`=1 AND `Reference`=0
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1
    AND ((`Entry`=106630 AND ROUND(`Chance`,4)=3.1215) OR (`Entry`=109338 AND ROUND(`Chance`,4)=5.0414));

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (11,106630,134104,0,0,60,0,41500,0,0,0,0,'','Burrowing Leyworm spike - active Leyworms rotation'),
    (11,106630,134104,0,0,9,0,41500,0,0,0,0,'','Burrowing Leyworm spike - accepted Leyworms task'),
    (11,109338,134104,0,0,60,0,41500,0,0,0,0,'','Sorcerite spike - active Leyworms rotation'),
    (11,109338,134104,0,0,9,0,41500,0,0,0,0,'','Sorcerite spike - accepted Leyworms task');

COMMIT;
