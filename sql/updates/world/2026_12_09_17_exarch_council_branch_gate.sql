-- Akama's Exarch Maladaar offer follows both Council branches.
-- The original PrevQuestID keeps the Fun with Fungus prerequisite.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,34787,0,0,8,0,35070,0,0,0,0,'','Akama requires the Shut er Down reward as well as Fun with Fungus');
