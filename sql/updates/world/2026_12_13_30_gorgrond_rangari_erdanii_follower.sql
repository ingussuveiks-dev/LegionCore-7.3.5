-- Rangari Erdanii after the Alliance Chains of Iron.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment)
VALUES (6721,202,0,'3399',0,'Rangari Erdanii offers to join the garrison');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6721,202,0,0,6,0,469,0,0,0,0,'','Rangari Erdanii - Alliance'),
(23,6721,202,0,0,8,0,35702,0,0,0,0,'','Rangari Erdanii - Alliance Chains of Iron rewarded'),
(23,6721,202,0,0,8,0,36833,0,0,1,0,'','Rangari Erdanii - recruitment has not occurred');

-- WoD Hellscream quest run @CGUID+13599.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (146980526,85278,1116,6721,7158,1,1,'3399',6334.36,707.63,113.864,2.98943,120);

UPDATE quest_template_addon SET PrevQuestID=35702 WHERE ID=36833 AND PrevQuestID=0;
