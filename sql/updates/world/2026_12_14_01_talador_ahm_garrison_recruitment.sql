-- Ahm waits in the player's garrison after Dying Wish.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment) VALUES
(7078,202,0,'3702',0,'Ahm waits at the Lunarfall gate'),
(7004,202,0,'3702',0,'Ahm waits at the Frostwall graveyard');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,7078,202,0,0,6,0,469,0,0,0,0,'','Lunarfall Ahm - Alliance'),
(23,7078,202,0,0,8,0,33973,0,0,0,0,'','Lunarfall Ahm - Dying Wish rewarded'),
(23,7078,202,0,0,8,0,36522,0,0,1,0,'','Lunarfall Ahm - recruitment has not occurred'),
(23,7004,202,0,0,6,0,67,0,0,0,0,'','Frostwall Ahm - Horde'),
(23,7004,202,0,0,8,0,33973,0,0,0,0,'','Frostwall Ahm - Dying Wish rewarded'),
(23,7004,202,0,0,8,0,36522,0,0,1,0,'','Frostwall Ahm - recruitment has not occurred');

-- WoD Hellscream quest run @CGUID+20146 (Lunarfall) and @CGUID+61809 (Frostwall).
-- Garrison tiers share the documented gate/graveyard points.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980533,85777,1158,7078,7085,2,1,'3702',1775.36,180.154,71.9472,1.97073,120),
(146980534,85777,1331,7078,7211,2,1,'3702',1775.36,180.154,71.9472,1.97073,120),
(146980535,85777,1159,7078,7086,2,1,'3702',1775.36,180.154,71.9472,1.97073,120),
(146980536,85777,1152,7004,7096,2,1,'3702',5741.17,4531.68,138.113,4.33364,120),
(146980537,85777,1330,7004,7210,2,1,'3702',5741.17,4531.68,138.113,4.33364,120),
(146980538,85777,1153,7004,7103,2,1,'3702',5741.17,4531.68,138.113,4.33364,120);

UPDATE quest_template_addon SET PrevQuestID=33973 WHERE ID=36522 AND PrevQuestID=0;
