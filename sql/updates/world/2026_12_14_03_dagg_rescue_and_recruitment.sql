-- Dagg waits at the outer gates after both native rescue flag spells have landed.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment) VALUES
(7078,203,0,'3701',0,'Dagg waits at the Lunarfall gate'),
(7004,203,0,'3701',0,'Dagg waits at the Frostwall gate');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,7078,203,0,0,6,0,469,0,0,0,0,'','Lunarfall Dagg - Alliance'),
(23,7078,203,0,0,8,0,34651,0,0,0,0,'','Lunarfall Dagg - freed from Gromgar'),
(23,7078,203,0,0,8,0,34654,0,0,0,0,'','Lunarfall Dagg - freed from Daggermaw Ravine'),
(23,7078,203,0,0,8,0,34733,0,0,1,0,'','Lunarfall Dagg - recruitment has not occurred'),
(23,7004,203,0,0,6,0,67,0,0,0,0,'','Frostwall Dagg - Horde'),
(23,7004,203,0,0,8,0,34651,0,0,0,0,'','Frostwall Dagg - freed from Gromgar'),
(23,7004,203,0,0,8,0,34654,0,0,0,0,'','Frostwall Dagg - freed from Daggermaw Ravine'),
(23,7004,203,0,0,8,0,34733,0,0,1,0,'','Frostwall Dagg - recruitment has not occurred'),
(19,0,34733,0,0,8,0,34651,0,0,0,0,'','Services of Dagg - freed from Gromgar'),
(19,0,34733,0,0,8,0,34654,0,0,0,0,'','Services of Dagg - freed from Daggermaw Ravine'),
(13,1,160520,0,0,31,0,3,79473,0,0,0,'','Gromgar cage - rescue scene uses the nearby captive'),
(13,1,160588,0,0,31,0,3,79488,0,0,0,'','Daggermaw cage - rescue scene uses the nearby captive');

-- 2017 WoW-Pro gate waypoints converted using WorldMapArea and 26972 ground tiles.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980541,79492,1158,7078,7085,2,1,'3701',1750.392,126.267,77.616,3.8,120),
(146980542,79492,1331,7078,7211,2,1,'3701',1750.392,126.267,76.556,3.8,120),
(146980543,79492,1159,7078,7086,2,1,'3701',1750.392,126.267,76.556,3.8,120),
(146980544,79492,1152,7004,7096,2,1,'3701',5741.317,4483.263,134.274,4.7,120),
(146980545,79492,1330,7004,7210,2,1,'3701',5741.317,4483.263,134.274,4.7,120),
(146980546,79492,1153,7004,7103,2,1,'3701',5741.317,4483.263,134.152,4.7,120);
