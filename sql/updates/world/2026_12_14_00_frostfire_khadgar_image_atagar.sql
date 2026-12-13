-- Khadgar's image receives the Heart of Fernus at the first Ata'gar camp point.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,flags,comment)
VALUES (6720,204,0,'4194',0,'Khadgar image at the first Atagar camp point');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6720,204,0,0,6,0,67,0,0,0,0,'','Khadgar image - Horde'),
(23,6720,204,0,0,8,0,34280,0,0,0,0,'','Khadgar image - All is Revealed rewarded'),
(23,6720,204,0,0,14,0,34291,0,0,1,0,'','Khadgar image - Have a Heart has been acquired'),
(23,6720,204,0,0,28,0,34294,0,0,1,0,'','Khadgar image - the crystals have not been destroyed'),
(23,6720,204,0,0,8,0,34294,0,0,1,0,'','Khadgar image - still at the first camp'),
(19,0,34293,0,0,8,0,34291,0,0,0,0,'','Khadgar Shadow Council offer - Heart of Fernus delivered'),
(19,0,34293,0,0,14,0,34292,0,0,0,0,'','Khadgar Shadow Council offer - Cordana variant not acquired'),
(19,0,34292,0,0,14,0,34293,0,0,0,0,'','Cordana Shadow Council offer - Khadgar variant not acquired');

-- WoD Hellscream quest run @CGUID+54288.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (146980532,73480,1116,6720,7018,1,1,'4194',7677.91,6164.17,57.5609,1.5571,120);
