-- The original driver spell serves Explosives Shredding's accepted attempt.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (18,33706,63517,0,0,9,0,13698,0,0,0,0,'','Warsong Shredder - active Explosives Shredding');
