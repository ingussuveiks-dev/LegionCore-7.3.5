UPDATE creature_template SET AIName='SmartAI' WHERE entry=78390 AND AIName='' AND ScriptName='';
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_flags,event_param1,action_type,action_param1,target_type,comment) VALUES (78390,0,0,1,8,1,158647,41,20000,1,'Frenzied Manafeeder - Arcane Dissipation - Schedule return'),
(78390,0,1,2,61,0,0,36,78598,1,'Frenzied Manafeeder - Become soothed'),
(78390,0,2,0,61,0,0,24,0,1,'Soothed Manafeeder - Leave combat');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(17,0,158647,0,0,9,0,34400,0,0,0,0,'','Arcane Dissipation requires Frenzied Manafeeders'),
(17,0,158647,0,0,31,1,3,78390,0,0,0,'','Arcane Dissipation requires a frenzied manafeeder'),
(17,0,158647,0,0,36,1,0,0,0,0,0,'','Arcane Dissipation requires a living manafeeder'),
(17,0,158647,0,0,38,1,35,4,0,0,0,'','Arcane Dissipation requires 35 percent health or less');
