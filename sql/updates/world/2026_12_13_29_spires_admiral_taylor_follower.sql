-- Admiral Taylor at Southport after Honoring a Hero.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment)
VALUES (6722,202,0,'3397',0,'Admiral Taylor returns to Southport');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6722,202,0,0,6,0,469,0,0,0,0,'','Admiral Taylor - Alliance'),
(23,6722,202,0,0,8,0,35549,0,0,0,0,'','Admiral Taylor - Honoring a Hero rewarded'),
(23,6722,202,0,0,8,0,36353,0,0,1,0,'','Admiral Taylor - recruitment has not occurred');

-- WoD Hellscream quest run @CGUID+28494.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (146980525,85080,1116,6722,7198,1,1,'3397',-1066.83,2258.36,7.69354,1.89836,120);

UPDATE quest_template_addon SET PrevQuestID=35549 WHERE ID=36353 AND PrevQuestID=0;
