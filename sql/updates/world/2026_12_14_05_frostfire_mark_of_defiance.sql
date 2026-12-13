-- The Battle-Worn Frostwolf Banner at Agurak's Fall, from the WoD Hellscream gameobject archive.
INSERT INTO gameobject (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,animprogress,state)
VALUES (146980548,227806,1116,6720,6994,1,1,'',5428.11,2453.44,170.801,1.09234,120,255,1);

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(19,0,34102,0,0,8,0,34070,0,0,0,0,'','The Mark of Defiance - At the End of Your Rope rewarded'),
(19,0,34102,0,0,8,0,34072,0,0,0,0,'','The Mark of Defiance - Tar Get of Opportunity rewarded'),
(13,1,156222,0,0,31,0,3,77045,0,0,0,'','Place Banner - Thunderlord Sky-Slasher'),
(13,1,156222,0,0,36,0,0,0,0,1,0,'','Place Banner - Sky-Slasher corpse');

-- Restore the missing live Sky-Slasher from the WoD Hellscream quest run @CGUID+47024.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (146980553,77045,1116,6720,6995,1,1,'',5233.83,2428.79,121.89,0.529248,120);