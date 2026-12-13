-- Axefall and Southport versions of the brewery storyline's follower offer.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment) VALUES
(6722,203,0,'3401',0,'Dark Ranger Velonara after the Axefall investigation'),
(6722,204,0,'3403',0,'Hulda Shadowblade after the Southport investigation');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6722,203,0,0,6,0,67,0,0,0,0,'','Dark Ranger Velonara - Horde'),
(23,6722,203,0,0,8,0,36166,0,0,0,0,'','Dark Ranger Velonara - No Time to Waste rewarded'),
(23,6722,203,0,0,8,0,36793,0,0,0,0,'','Dark Ranger Velonara - Not Here Not Now rewarded'),
(23,6722,203,0,0,8,0,37276,0,0,1,0,'','Dark Ranger Velonara - recruitment has not occurred'),
(23,6722,204,0,0,6,0,469,0,0,0,0,'','Hulda Shadowblade - Alliance'),
(23,6722,204,0,0,8,0,36165,0,0,0,0,'','Hulda Shadowblade - No Time to Waste rewarded'),
(23,6722,204,0,0,8,0,37281,0,0,1,0,'','Hulda Shadowblade - recruitment has not occurred'),
(19,0,37276,0,0,8,0,36793,0,0,0,0,'','Standing United - Not Here Not Now rewarded');

-- WoD Hellscream quest run @CGUID+65698 and @CGUID+28159.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980527,88179,1116,6722,7197,1,1,'3401',-367.035,2254.57,27.2185,4.88796,120),
(146980528,88195,1116,6722,7198,1,1,'3403',-1076.94,2273.58,6.57285,1.0344,120);

UPDATE quest_template_addon SET PrevQuestID=36166 WHERE ID=37276 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=36165 WHERE ID=37281 AND PrevQuestID=0;
