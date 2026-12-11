-- A rewarded Cost of War is durable proof of reaching Khadgar at the Blood Bowl.
-- Recover only the handoff before Blaze of Glory, without replaying scene 621.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7025,9,0,1,8,0,34420,0,0,0,0,'','The Cost of War - recovered Blood Bowl arrival after reward'),
    (23,7025,9,0,1,14,0,34422,0,0,0,0,'','The Cost of War - recovery before Blaze of Glory begins'),
    (23,7025,9,0,1,8,0,34423,0,0,1,0,'','The Cost of War - recovery ends before the later altar stage');
