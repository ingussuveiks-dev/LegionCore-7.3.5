-- WoD Hellscream quest-run recording, creature @CGUID+43290.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980478,76662,1116,6720,6850,1,1,'',6672.33,6030.29,122.097,3.3177,120);

-- Slaying Slavers is part of the Frostwolf rescue branch after Moving In.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,33898,0,0,6,0,67,0,0,0,0,'','Slaying Slavers - Horde'),
       (19,0,33898,0,0,8,0,33657,0,0,0,0,'','Slaying Slavers - Moving In rewarded');
