-- Coach Crosscheck offers the 7.3.5 variant. The older quest remains turn-in eligible.
UPDATE quest_template SET RewardNextQuest=28414 WHERE ID=24502 AND RewardNextQuest=24503;
UPDATE quest_template SET StartScript=0 WHERE (ID=24503 AND StartScript=41) OR (ID=28414 AND StartScript=19);
UPDATE quest_template_addon SET NextQuestID=28414 WHERE ID=24502 AND NextQuestID=24503;
UPDATE quest_template_addon SET PrevQuestID=24502 WHERE ID=28414 AND PrevQuestID=24503;
DELETE FROM creature_queststarter WHERE id=37106 AND quest=24503;
DELETE FROM quest_start_scripts
WHERE id=19 AND delay=0 AND command=15 AND datalong=70075 AND datalong2=0 AND dataint=0 AND x=0 AND y=0 AND z=0 AND o=0;

-- Only an aimed goal kick starts each participant's scene.
DELETE FROM smart_scripts
WHERE entryorguid=37203 AND source_type=0 AND event_type=8 AND event_param1=70052
  AND ((id=0 AND link=0 AND action_type=33 AND action_param1=37203 AND target_type=7)
    OR (id=1 AND link=0 AND action_type=12 AND action_param1=423070 AND target_type=8));

UPDATE smart_scripts SET event_param1=28414
WHERE entryorguid=37106 AND source_type=0 AND id=2 AND event_type=19 AND event_param1=24503 AND action_type=1 AND action_param1=0;
INSERT IGNORE INTO smart_scripts
(entryorguid,source_type,id,event_type,event_chance,event_param1,action_type,action_param1,target_type,comment)
VALUES (37106,0,150,20,100,28414,1,1,1,'Coach Crosscheck congratulates the player after Fourth and Goal');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (70052,'spell_kezan_goal_impact');
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(13,1,70052,0,0,31,0,3,37203,0,0,0,'','Kick Footbomb impacts the Fourth and Goal target'),
(18,48526,63151,0,0,9,0,24503,0,0,1,0,'','The older Fourth and Goal uses the goal Buccaneer'),
(18,48526,63151,0,0,28,0,24503,0,0,1,0,'','Allow recovery of the older quest with an empty objective'),
(18,48526,63151,0,0,9,0,28414,0,0,1,0,'','Fourth and Goal uses the goal Buccaneer'),
(18,48526,63151,0,0,28,0,28414,0,0,1,0,'','Allow recovery of Fourth and Goal with an empty objective'),
(19,0,28414,0,0,14,0,24503,0,0,0,0,'','Preserve an active or rewarded Fourth and Goal from the older route');
