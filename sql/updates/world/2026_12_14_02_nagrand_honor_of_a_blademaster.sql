-- Lantresor at the documented Telaar and Wor'var outpost approaches.
-- WoD Hellscream quest run @CGUID+36065 and @CGUID+68308.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980539,81790,1116,6755,7081,1,1,'',2670.02,5662.38,89.6003,2.06323,120),
(146980540,81790,1116,6755,7059,1,1,'',3154.36,4621.58,138.093,3.91661,120);

UPDATE quest_template_addon SET PrevQuestID=34957 WHERE ID=34747 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=34868 WHERE ID=34770 AND PrevQuestID=0;
UPDATE quest_template SET RewardSpell=161361, AllowableRaces=824181837 WHERE ID=34747 AND RewardSpell=0 AND RewardDisplaySpell1=161361;
UPDATE quest_template SET RewardSpell=161361, AllowableRaces=234881970 WHERE ID=34770 AND RewardSpell=0 AND RewardDisplaySpell1=161361;

-- Keep faction checks on acceptance and preserve turn-in for already active quests.
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(19,0,34747,0,0,6,0,469,0,0,0,0,'','Lantresor recruiting - Alliance'),
(19,0,34770,0,0,6,0,67,0,0,0,0,'','Lantresor recruiting - Horde');

-- Native 26972 spells publish the appropriate personal departure actor after turn-in.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=81790 AND AIName='' AND ScriptName='';
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,action_type,action_param1,action_param2,target_type,comment) VALUES
(81790,0,0,0,20,100,34747,85,164664,2,7,'Lantresor - On Alliance reward - Invoker summon departure actor'),
(81790,0,1,0,20,100,34770,85,164666,2,7,'Lantresor - On Horde reward - Invoker summon departure actor');
