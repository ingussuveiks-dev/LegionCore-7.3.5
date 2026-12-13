-- The original gossip starts the first scene or replays it after the objective.
UPDATE creature_template SET AIName='SmartAI'
WHERE entry=72874 AND AIName='' AND ScriptName='';

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(15,16331,0,0,0,9,0,34280,0,0,0,0,'','All is Revealed - quest underway'),
(15,16331,0,0,0,1,0,147679,0,0,1,0,'','All is Revealed - no active first scene'),
(15,16331,1,0,0,28,0,34280,0,0,0,0,'','All is Revealed - replay before turn-in'),
(15,16331,2,0,0,8,0,34280,0,0,0,0,'','All is Revealed - replay after turn-in');

INSERT INTO smart_scripts
(entryorguid,source_type,id,link,Difficulties,event_type,event_chance,event_flags,event_param1,event_param2,
 action_type,action_param1,target_type,comment)
VALUES
(72874,0,0,0,'',62,100,0,16331,0,85,147679,7,'Archmage Khadgar - start the original All is Revealed vision'),
(72874,0,1,0,'',62,100,0,16331,1,85,158633,7,'Archmage Khadgar - replay the vision before turn-in'),
(72874,0,2,0,'',62,100,0,16331,2,85,158633,7,'Archmage Khadgar - replay the vision after turn-in');

INSERT INTO spell_scene_event (MiscValue,Event,trigerSpell,MonsterCredit,comment)
VALUES (561,'complete',147734,0,'All is Revealed - original 26972 objective spell on completion');
