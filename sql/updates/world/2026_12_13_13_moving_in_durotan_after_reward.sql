-- The throne-room Durotan must remain available for the quest following Last Steps.
-- Keep the existing pre-reward summon and the two separate lieutenant/companion casts.
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
(22,2,231004,0,1,8,0,33527,0,0,0,0,'','Throne-room Durotan after Last Steps is rewarded'),
(22,2,231004,0,1,8,0,33657,0,0,1,0,'','Do not republish Durotan after Moving In is rewarded'),
(22,2,231004,0,1,28,0,33657,0,0,1,0,'','Do not republish Durotan when the ride is complete');
