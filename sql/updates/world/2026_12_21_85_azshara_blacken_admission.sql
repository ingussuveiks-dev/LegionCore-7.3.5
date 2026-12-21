-- Hackel opens the bombing mission after both Valormok operations are rewarded.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (19,0,24430,0,0,8,0,14477,0,0,0,0,'','Blacken the Skies - Push the Button rewarded'),
    (19,0,24430,0,0,8,0,24433,0,0,0,0,'','Blacken the Skies - Let Them Feast on Fear rewarded');
