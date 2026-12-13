-- Share Thaelin's roadside story phase with the direct rescue quest and preserve its follow-up.
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
(23,6721,22,0,2,28,0,35828,0,0,0,0,'','Thaelin after completing I Drew Aggro...culture'),
(23,6721,22,0,3,8,0,35828,0,0,0,0,'','Thaelin after turning in I Drew Aggro...culture'),
(23,6721,22,0,3,8,0,35063,0,0,1,0,'','Keep roadside Thaelin until We Need An Outpost is rewarded');
-- Only the alternate quest completes through gossip. The direct offer keeps Thaelin available until acceptance.
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
(22,2,80874,0,0,9,0,36595,0,0,0,0,'','Thaelin gossip departure for the active alternate quest'),
(22,2,80874,0,1,28,0,36595,0,0,0,0,'','Thaelin gossip departure after the alternate quest objective'),
(22,3,80874,0,0,9,0,36595,0,0,0,0,'','Thaelin gossip despawn for the active alternate quest'),
(22,3,80874,0,1,28,0,36595,0,0,0,0,'','Thaelin gossip despawn after the alternate quest objective');

INSERT IGNORE INTO smart_scripts
(entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,action_type,action_param1,target_type,comment)
VALUES
(80874,0,3,4,19,0,100,0,35828,85,163436,7,'Thaelin - on accepting I Drew Aggro...culture - play the departure'),
(80874,0,4,0,61,0,100,0,0,41,0,1,'Thaelin - after accepting the direct quest - despawn the rescued actor');
