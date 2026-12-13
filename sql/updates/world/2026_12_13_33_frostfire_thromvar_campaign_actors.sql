-- The original Frostfire camp actors become visible during Safe Passage.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment)
VALUES (6720,203,0,'3405',0,'Thromvar visitors during and after Safe Passage');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6720,203,0,0,6,0,67,0,0,0,0,'','Thromvar visitors - Horde'),
(23,6720,203,0,0,9,0,34216,0,0,0,0,'','Thromvar visitors - Safe Passage underway'),
(23,6720,203,0,1,6,0,67,0,0,0,0,'','Thromvar visitors - Horde'),
(23,6720,203,0,1,28,0,34216,0,0,0,0,'','Thromvar visitors - Safe Passage complete'),
(23,6720,203,0,2,6,0,67,0,0,0,0,'','Thromvar visitors - Horde'),
(23,6720,203,0,2,8,0,34216,0,0,0,0,'','Thromvar visitors - Safe Passage rewarded'),
(19,0,34230,0,0,8,0,34228,0,0,0,0,'','Eye Need That - A Clew of Worms rewarded'),
(19,0,34278,0,0,8,0,34228,0,0,0,0,'','Desecration of the Dead - A Clew of Worms rewarded');

-- Hellscream 6.x quest run @CGUID+54003, @CGUID+53972 and @CGUID+54004.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980529,72836,1116,6720,6743,1,1,'3405',7792.54,5560.48,111.503,1.03417,120),
(146980530,72837,1116,6720,6743,1,1,'3405',7795.19,5565.04,111.567,3.4318,120),
(146980531,72874,1116,6720,6743,1,1,'3405',7790.77,5566.14,111.382,5.90189,120);

UPDATE quest_template_addon SET PrevQuestID=34216 WHERE ID=34228 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=34227 WHERE ID IN(34230,34278) AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=34280 WHERE ID=34292 AND PrevQuestID=0;
