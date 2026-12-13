-- The 26972 click casts Destroying on the clicked circle. Acknowledge the spell hit.
UPDATE creature_template SET AIName='SmartAI'
WHERE entry=73372 AND AIName='' AND ScriptName='';

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(19,0,34277,0,0,8,0,34227,0,0,0,0,'','Stop the Flow - What Must Be Done rewarded'),
(19,0,34277,0,0,8,0,34228,0,0,0,0,'','Stop the Flow - A Clew of Worms rewarded'),
(18,73372,147478,0,0,32,0,16,0,0,0,0,'','Summoning Circle - player clicks'),
(18,73372,147478,0,0,9,0,34277,0,0,0,0,'','Summoning Circle - quest underway'),
(18,73372,147478,0,0,36,0,0,0,0,0,0,'','Summoning Circle - living player'),
(18,73372,147478,0,0,35,0,1,5,4,0,0,'','Summoning Circle - click in range'),
(13,1,147478,0,0,31,0,3,73372,0,0,0,'','Destroying - target the nearby Summoning Circle'),
(13,1,147478,0,0,35,0,1,5,4,0,0,'','Destroying - in interaction range of the caster'),
(22,1,73372,0,0,32,0,16,0,0,0,0,'','Summoning Circle - spell hit from a player'),
(22,1,73372,0,0,9,0,34277,0,0,0,0,'','Summoning Circle - spell hit for active quest'),
(22,1,73372,0,0,36,0,0,0,0,0,0,'','Summoning Circle - living caster'),
(22,1,73372,0,0,35,0,1,5,4,0,0,'','Summoning Circle - spell hit in range');

INSERT INTO smart_scripts
(entryorguid,source_type,id,link,Difficulties,event_type,event_chance,event_flags,event_param1,
 action_type,action_param1,target_type,comment)
VALUES
(73372,0,0,1,'',8,100,1,147478,33,73372,7,'Summoning Circle - credit the real Destroying spell hit once'),
(73372,0,1,0,'',61,100,0,0,41,500,1,'Summoning Circle - remove the destroyed source');
